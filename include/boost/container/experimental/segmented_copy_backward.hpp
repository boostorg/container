//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_BACKWARD_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_BACKWARD_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/detail/std_fwd.hpp>
#include <boost/container/detail/iterator.hpp>

namespace boost {
namespace container {

template <class BidirIter, class BidirOutIter>
BidirOutIter segmented_copy_backward(BidirIter first, BidirIter last, BidirOutIter d_last);

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// The functions below copy (Move=false) or move (Move=true) the elements:
// segmented_copy_backward and segmented_move_backward share them.
// They walk both ranges from the end.
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// Bounded destination helper: copies the elements of [first, last), from the
// last one, to the range that ends at dst_last, stopping when the source is
// exhausted or the destination reaches dst_first.  Returns
// segduo<SrcIter, DstIter>: the end of the source elements not copied and the
// final position of the destination.  Recursively walks destination segments
// when dst is segmented.
//
// When dst_first is unreachable_sentinel_t the destination-full check
// is optimised away, giving the same code as an unbounded loop.
//////////////////////////////////////////////////////////////////////////////

template <bool Move, class SrcIter, class DstIter, class DstSent, class DstTag, class SrcCat>
BOOST_CONTAINER_FORCEINLINE typename algo_enable_if_c<!DstTag::value, segduo<SrcIter, DstIter> >::type
segmented_copy_backward_dst_bounded
   (SrcIter first, SrcIter last, DstIter dst_last, DstSent dst_first, DstTag, SrcCat)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(last != first) {
      if(BOOST_UNLIKELY(dst_last == dst_first))
         break;
      --dst_last;
      --last;
      transfer_it_op<Move>::apply(dst_last, last);
   }

   return segduo<SrcIter, DstIter>(last, dst_last);
}

//The destination is not bounded, so all of [first, last) is copied: when both
//iterators are contiguous and the elements are trivially copy (or move)
//assignable, a single memmove copies them (the ranges can overlap).
template <bool Move, class SrcIter, class DstIter, class SrcCat>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_memtransfer_assignable<Move, SrcIter, DstIter>::value
   , segduo<SrcIter, DstIter> >::type
segmented_copy_backward_dst_bounded
   (SrcIter first, SrcIter last, DstIter dst_last, unreachable_sentinel_t, non_segmented_iterator_tag, SrcCat)
{
   typedef typename iterator_traits<DstIter>::difference_type dst_difference_type;
   dst_last -= static_cast<dst_difference_type>(last - first);
   (void)dtl::memmove(first, last, dst_last);
   return segduo<SrcIter, DstIter>(first, dst_last);
}

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
template <bool Move, class RASrcIter, class RADstIter>
BOOST_CONTAINER_FORCEINLINE
typename iterator_enable_if_tag
   <RADstIter, std::random_access_iterator_tag, segduo<RASrcIter, RADstIter> >::type
segmented_copy_backward_dst_bounded
   (RASrcIter first, RASrcIter last, RADstIter dst_last, RADstIter dst_first,
    const non_segmented_iterator_tag &, const std::random_access_iterator_tag &src_tag)
{
   typedef typename iterator_traits<RASrcIter>::difference_type difference_type;
   const difference_type src_n = last - first;
   const difference_type dst_n = difference_type(dst_last - dst_first);
   const difference_type n = src_n < dst_n ? src_n : dst_n;
   return (segmented_copy_backward_dst_bounded<Move>)(last - n, last, dst_last, unreachable_sentinel_t(),
      non_segmented_iterator_tag(), src_tag);
}
#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//Walks the segments of [dst_first, dst_last) from the last one
template <bool Move, class SrcIter, class SegDstIter, class SrcCat>
segduo<SrcIter, SegDstIter> segmented_copy_backward_dst_bounded
   (SrcIter first, SrcIter last, SegDstIter dst_last, SegDstIter dst_first,
    segmented_iterator_tag, SrcCat)
{
   typedef segmented_iterator_traits<SegDstIter>  dst_traits;
   typedef typename dst_traits::local_iterator    dst_local_iterator;
   typedef typename dst_traits::segment_iterator  dst_segment_iterator;
   typedef typename segmented_iterator_traits<dst_local_iterator>::is_segmented_iterator dst_is_local_seg_t;

   dst_segment_iterator       slast  = dst_traits::segment(dst_last);
   const dst_segment_iterator sfirst = dst_traits::segment(dst_first);

   dst_local_iterator de = dst_traits::local(dst_last);

   for(;;) {
      const bool first_seg = slast == sfirst;
      const dst_local_iterator db = first_seg ? dst_traits::local(dst_first) : dst_traits::begin(slast);
      {
         const segduo<SrcIter, dst_local_iterator> r = (segmented_copy_backward_dst_bounded<Move>)
            (first, last, de, db, dst_is_local_seg_t(), SrcCat());
         last = r.first;
         if(first_seg || BOOST_UNLIKELY(first == last))
            return segduo<SrcIter, SegDstIter>(last, dst_traits::compose(slast, r.second));
      }

      for(--slast; slast != sfirst; --slast) {
         const segduo<SrcIter, dst_local_iterator> r = (segmented_copy_backward_dst_bounded<Move>)
            (first, last, dst_traits::end(slast), dst_traits::begin(slast), dst_is_local_seg_t(), SrcCat());
         last = r.first;
         if(BOOST_UNLIKELY(first == last))
            return segduo<SrcIter, SegDstIter>(last, dst_traits::compose(slast, r.second));
      }

      de = dst_traits::end(slast);
   }
}

//////////////////////////////////////////////////////////////////////////////
// Destination dispatch: routes to bounded helper.
// Non-segmented destination: single unbounded call (unreachable_sentinel_t).
// Segmented destination: loop over destination segments from the one of
// d_last, bounded per segment.
//////////////////////////////////////////////////////////////////////////////

template <bool Move, class SrcIter, class DstIter, class Cat>
BOOST_CONTAINER_FORCEINLINE DstIter segmented_copy_backward_dst_dispatch
   (SrcIter first, SrcIter last, DstIter d_last,
    const non_segmented_iterator_tag &, Cat)
{
   return (segmented_copy_backward_dst_bounded<Move>)
      (first, last, d_last, unreachable_sentinel_t(), non_segmented_iterator_tag(), Cat()).second;
}

template <bool Move, class SrcIter, class SegDstIter, class Cat>
SegDstIter segmented_copy_backward_dst_dispatch
   (SrcIter first, SrcIter last, SegDstIter d_last,
    const segmented_iterator_tag &, Cat)
{
   typedef segmented_iterator_traits<SegDstIter>  dst_traits;
   typedef typename dst_traits::local_iterator    dst_local_iterator;
   typedef typename dst_traits::segment_iterator  dst_segment_iterator;
   typedef typename segmented_iterator_traits<dst_local_iterator>::is_segmented_iterator dst_is_local_seg_t;

   if(BOOST_UNLIKELY(first == last))
      return d_last;

   dst_segment_iterator dst_seg   = dst_traits::segment(d_last);
   dst_local_iterator   dst_local = dst_traits::local(d_last);

   while(1) {
      const segduo<SrcIter, dst_local_iterator> r = (segmented_copy_backward_dst_bounded<Move>)
         (first, last, dst_local, dst_traits::begin(dst_seg), dst_is_local_seg_t(), Cat());
      last = r.first;
      if(last != first) {
         --dst_seg;
         dst_local = dst_traits::end(dst_seg);
      }
      else {
         return dst_traits::compose(dst_seg, r.second);
      }
   }
}

//////////////////////////////////////////////////////////////////////////////
// Source dispatch: walks the source segments from the one of last
//////////////////////////////////////////////////////////////////////////////

template <bool Move, class SrcIter, class OutIter, class Cat>
BOOST_CONTAINER_FORCEINLINE OutIter segmented_copy_backward_dispatch
   (SrcIter first, SrcIter last, OutIter d_last, non_segmented_iterator_tag, Cat)
{
   typedef segmented_iterator_traits<OutIter> dst_traits;
   return (segmented_copy_backward_dst_dispatch<Move>)
      (first, last, d_last, typename dst_traits::is_segmented_iterator(), Cat());
}

template <bool Move, class SegIter, class OutIter, class Cat>
OutIter segmented_copy_backward_dispatch
   (SegIter first, SegIter last, OutIter d_last, segmented_iterator_tag, Cat)
{
   typedef segmented_iterator_traits<SegIter>  src_traits;
   typedef typename src_traits::local_iterator   src_local_iterator;
   typedef typename src_traits::segment_iterator src_segment_iterator;
   typedef typename segmented_iterator_traits<src_local_iterator>::is_segmented_iterator src_is_local_seg_t;
   typedef typename iterator_traits<src_local_iterator>::iterator_category src_local_cat_t;

   src_segment_iterator       slast  = src_traits::segment(last);
   const src_segment_iterator sfirst = src_traits::segment(first);

   src_local_iterator le = src_traits::local(last);

   for(;;) {
      //Partial segments (last and first) share this call site
      const bool first_seg = slast == sfirst;
      const src_local_iterator lb = first_seg ? src_traits::local(first) : src_traits::begin(slast);
      d_last = (segmented_copy_backward_dispatch<Move>)
         (lb, le, d_last, src_is_local_seg_t(), src_local_cat_t());
      if(BOOST_UNLIKELY(first_seg))
         return d_last;

      //Middle segments keep their own call site: begin/end both come from
      //slast, so the leaf can be specialised for full segments
      for(--slast; slast != sfirst; --slast)
         d_last = (segmented_copy_backward_dispatch<Move>)
            (src_traits::begin(slast), src_traits::end(slast), d_last, src_is_local_seg_t(), src_local_cat_t());

      le = src_traits::end(slast);
   }
}

} // namespace detail_algo

//! Copies the elements of [first, last) to the range that ends at \c d_last,
//! from the last element to the first one, and returns the beginning of the
//! destination range. The ranges can overlap when \c d_last is not in
//! <code>(first, last]</code>. Exploits segmentation on both input and output.
//! Trivially copyable elements are copied with memmove when the iterators of
//! both ranges (or of their segments) are contiguous.
template <class BidirIter, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
BidirOutIter segmented_copy_backward(BidirIter first, BidirIter last, BidirOutIter d_last)
{
   typedef segmented_iterator_traits<BidirIter> traits;
   return detail_algo::segmented_copy_backward_dispatch<false>(first, last, d_last,
      typename traits::is_segmented_iterator(), typename iterator_traits<BidirIter>::iterator_category());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_BACKWARD_HPP
