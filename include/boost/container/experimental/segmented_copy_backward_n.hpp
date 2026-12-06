//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_BACKWARD_N_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_BACKWARD_N_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <cstddef>
#include <boost/container/detail/std_fwd.hpp>
#include <boost/container/detail/iterator.hpp>

namespace boost {
namespace container {

template <class BidirIter, class Size, class BidirOutIter>
BidirOutIter segmented_copy_backward_n(BidirIter last, Size count, BidirOutIter d_last);

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// The functions below copy (Move=false) or move (Move=true) the elements:
// segmented_copy_backward_n and segmented_move_backward_n share them.
// They walk both ranges from the end: each one receives the end of a range
// ("last") and the lower bound of the walk ("first").
//////////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////////
// Bounded helper: copies up to n elements that end at last into the range
// that ends at dst_last, stopping when n reaches zero, the source reaches
// first or the destination reaches dst_first.  Returns
// segtrio<SrcIter, DstIter, std::size_t> with the final positions of both
// iterators and the count of elements not copied.
//
// When first and dst_first are unreachable_sentinel_t the bound checks are
// optimised away, giving the same code as an unbounded loop.
//////////////////////////////////////////////////////////////////////////////

template <bool Move, class SrcIter, class SrcSent, class DstIter, class DstSent>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIter, DstIter, std::size_t>
segmented_copy_backward_n_src_dst_bounded
   (SrcIter last, SrcSent first, std::size_t n, DstIter dst_last, DstSent dst_first)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(n) {
      if(BOOST_UNLIKELY(dst_last == dst_first || last == first))
         break;
      --dst_last;
      --last;
      transfer_it_op<Move>::apply(dst_last, last);
      --n;
   }

   return segtrio<SrcIter, DstIter, std::size_t>(last, dst_last, n);
}

//Neither range is bounded, so all n elements are copied: when both iterators
//are contiguous and the elements are trivially copy (or move) assignable,
//a single memmove copies them (the ranges can overlap).
template <bool Move, class SrcIter, class DstIter>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_memtransfer_assignable<Move, SrcIter, DstIter>::value
   , segtrio<SrcIter, DstIter, std::size_t> >::type
segmented_copy_backward_n_src_dst_bounded
   (SrcIter last, unreachable_sentinel_t, std::size_t n, DstIter dst_last, unreachable_sentinel_t)
{
   typedef typename iterator_traits<SrcIter>::difference_type src_difference_type;
   typedef typename iterator_traits<DstIter>::difference_type dst_difference_type;
   last     -= static_cast<src_difference_type>(n);
   dst_last -= static_cast<dst_difference_type>(n);
   (void)dtl::memmove_n(last, n, dst_last);
   return segtrio<SrcIter, DstIter, std::size_t>(last, dst_last, std::size_t(0));
}

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
template <bool Move, class SrcIter, class SrcSent, class DstIter, class DstSent>
BOOST_CONTAINER_FORCEINLINE
   typename iterator_disable_if_tag
      <DstIter, std::random_access_iterator_tag, segtrio<SrcIter, DstIter, std::size_t> >::type
segmented_copy_backward_n_dst_bounded
   (SrcIter last, SrcSent first, std::size_t count, DstIter dst_last, DstSent dst_first, const non_segmented_iterator_tag &)
{
   return (segmented_copy_backward_n_src_dst_bounded<Move>)(last, first, count, dst_last, dst_first);
}

template <bool Move, class RASrcIter, class SrcSent, class RADstIter>
BOOST_CONTAINER_FORCEINLINE
typename iterator_enable_if_tag
   <RADstIter, std::random_access_iterator_tag, segtrio<RASrcIter, RADstIter, std::size_t> >::type
segmented_copy_backward_n_dst_bounded
   (RASrcIter last, SrcSent first, std::size_t count, RADstIter dst_last, RADstIter dst_first, const non_segmented_iterator_tag &)
{
   //count and the segment length are std::size_t (see segmented_copy_backward_n): no truncation
   const std::size_t dst_n = static_cast<std::size_t>(dst_last - dst_first);
   const std::size_t n = count < dst_n ? count : dst_n;
   //The inner helper may exit early if last == first (bounded src), so
   //count is adjusted by the number of elements actually written.
   const segtrio<RASrcIter, RADstIter, std::size_t> r = (segmented_copy_backward_n_src_dst_bounded<Move>)
      (last, first, n, dst_last, unreachable_sentinel_t());
   return segtrio<RASrcIter, RADstIter, std::size_t>(r.first, r.second, count - (n - r.third));
}
#else
template <bool Move, class SrcIter, class SrcSent, class DstIter, class DstSent>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIter, DstIter, std::size_t>
segmented_copy_backward_n_dst_bounded
   (SrcIter last, SrcSent first, std::size_t count, DstIter dst_last, DstSent dst_first, const non_segmented_iterator_tag &)
{
   return (segmented_copy_backward_n_src_dst_bounded<Move>)(last, first, count, dst_last, dst_first);
}
#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//Walks the segments of [dst_first, dst_last) from the last one
template <bool Move, class SrcIter, class SrcSent, class SegDstIter>
segtrio<SrcIter, SegDstIter, std::size_t> segmented_copy_backward_n_dst_bounded
   (SrcIter last, SrcSent first, std::size_t count, SegDstIter dst_last, SegDstIter dst_first, const segmented_iterator_tag &)
{
   typedef segmented_iterator_traits<SegDstIter>  dst_traits;
   typedef typename dst_traits::local_iterator    dst_local_iterator;
   typedef typename dst_traits::segment_iterator  dst_segment_iterator;
   typedef typename segmented_iterator_traits<dst_local_iterator>::is_segmented_iterator dst_is_local_seg_t;
   typedef segtrio<SrcIter, dst_local_iterator, std::size_t> local_result_t;
   typedef segtrio<SrcIter, SegDstIter, std::size_t>         result_t;

   dst_segment_iterator       sdlast  = dst_traits::segment(dst_last);
   const dst_segment_iterator sdfirst = dst_traits::segment(dst_first);

   dst_local_iterator de = dst_traits::local(dst_last);

   for(;;) {
      const bool first_seg = sdlast == sdfirst;
      const dst_local_iterator db = first_seg ? dst_traits::local(dst_first) : dst_traits::begin(sdlast);
      {
         const local_result_t r = (segmented_copy_backward_n_dst_bounded<Move>)
            (last, first, count, de, db, dst_is_local_seg_t());
         last  = r.first;
         count = r.third;
         if (first_seg || BOOST_UNLIKELY(count == 0 || last == first))
            return result_t(last, dst_traits::compose(sdlast, r.second), count);
      }

      for (--sdlast; sdlast != sdfirst; --sdlast) {
         const local_result_t r = (segmented_copy_backward_n_dst_bounded<Move>)
            (last, first, count, dst_traits::end(sdlast), dst_traits::begin(sdlast), dst_is_local_seg_t());
         last  = r.first;
         count = r.third;
         if (BOOST_UNLIKELY(count == 0 || last == first))
            return result_t(last, dst_traits::compose(sdlast, r.second), count);
      }

      de = dst_traits::end(sdlast);
   }
}

//////////////////////////////////////////////////////////////////////////////
// Destination dispatch: routes to bounded helper and returns the source and
// destination positions and the count of elements not copied.
// Non-segmented destination: single unbounded call (unreachable_sentinel_t).
// Segmented destination: loop over destination segments, bounded per segment.
//////////////////////////////////////////////////////////////////////////////

template <bool Move, class SrcIter, class SrcSent, class DstIter>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIter, DstIter, std::size_t> segmented_copy_backward_n_dst_dispatch
   (SrcIter last, SrcSent first, std::size_t count, DstIter d_last, const non_segmented_iterator_tag &)
{
   return (segmented_copy_backward_n_src_dst_bounded<Move>)
      (last, first, count, d_last, unreachable_sentinel_t());
}

template <bool Move, class SrcIter, class SrcSent, class SegDstIter>
segtrio<SrcIter, SegDstIter, std::size_t> segmented_copy_backward_n_dst_dispatch
   (SrcIter last, SrcSent first, std::size_t count, SegDstIter d_last, const segmented_iterator_tag &)
{
   typedef segmented_iterator_traits<SegDstIter>  dst_traits;
   typedef typename dst_traits::local_iterator    dst_local_iterator;
   typedef typename dst_traits::segment_iterator  dst_segment_iterator;
   typedef typename segmented_iterator_traits<dst_local_iterator>::is_segmented_iterator dst_is_local_seg_t;

   if(BOOST_UNLIKELY(!count))
      return segtrio<SrcIter, SegDstIter, std::size_t>(last, d_last, count);

   dst_segment_iterator dst_seg   = dst_traits::segment(d_last);
   dst_local_iterator   dst_local = dst_traits::local(d_last);

   while(1) {
      const segtrio<SrcIter, dst_local_iterator, std::size_t> r = (segmented_copy_backward_n_dst_bounded<Move>)
         (last, first, count, dst_local, dst_traits::begin(dst_seg), dst_is_local_seg_t());
      last  = r.first;
      count = r.third;
      //Exit when count is satisfied or the source range is exhausted
      //(see segmented_copy_n_dst_dispatch).
      if(BOOST_UNLIKELY(count == 0 || last == first))
         return segtrio<SrcIter, SegDstIter, std::size_t>(last, dst_traits::compose(dst_seg, r.second), count);
      --dst_seg;
      dst_local = dst_traits::end(dst_seg);
   }
}

//////////////////////////////////////////////////////////////////////////////
// copy_backward_n_scan: scans the source segments of [first, last) from the
// last one, clipping to both segment boundaries and count, then delegates to
// the destination dispatch layer.  Returns the source and destination
// positions and the count of elements not copied.
//////////////////////////////////////////////////////////////////////////////

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
template <bool Move, class InIter, class OutIter>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c<seg_is_ra_iterator<InIter>::value, segtrio<InIter, OutIter, std::size_t> >::type
copy_backward_n_scan
   ( InIter first, InIter last, std::size_t count
   , OutIter d_last, non_segmented_iterator_tag)
{
   //count and the segment length are std::size_t (see segmented_copy_backward_n): no truncation
   const std::size_t range_sz = static_cast<std::size_t>(last - first);
   const std::size_t min_count = count <= range_sz ? count : range_sz;
   typedef segmented_iterator_traits<OutIter> dst_traits;
   //The source is not bounded, so all min_count elements are copied
   const segtrio<InIter, OutIter, std::size_t> r = (segmented_copy_backward_n_dst_dispatch<Move>)
      (last, unreachable_sentinel_t(), min_count, d_last, typename dst_traits::is_segmented_iterator());
   return segtrio<InIter, OutIter, std::size_t>(r.first, r.second, count - min_count);
}
#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//Generic leaf: not used for random-access iterators when the random-access leaf is enabled
template <bool Move, class InIter, class OutIter>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !(BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS && seg_is_ra_iterator<InIter>::value)
   , segtrio<InIter, OutIter, std::size_t> >::type
copy_backward_n_scan
   (InIter first, InIter last, std::size_t count, OutIter d_last, non_segmented_iterator_tag)
{
   typedef segmented_iterator_traits<OutIter> dst_traits;
   return (segmented_copy_backward_n_dst_dispatch<Move>)
      (last, first, count, d_last, typename dst_traits::is_segmented_iterator());
}

template <bool Move, class SegIt, class OutIter>
segtrio<SegIt, OutIter, std::size_t> copy_backward_n_scan
   (SegIt first, SegIt last, std::size_t count, OutIter d_last, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegIt>                                            traits;
   typedef typename traits::local_iterator                                             local_iterator;
   typedef typename traits::segment_iterator                                           segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator   is_local_seg_t;
   typedef segtrio<local_iterator, OutIter, std::size_t>                               local_result_t;
   typedef segtrio<SegIt, OutIter, std::size_t>                                        result_t;

   segment_iterator       scur   = traits::segment(last);
   const segment_iterator sfirst = traits::segment(first);
   local_iterator         lcur   = traits::local(last);

   for(;;) {
      //Partial segments (last and first) share this call site
      const bool first_seg = scur == sfirst;
      const local_iterator lb = first_seg ? traits::local(first) : traits::begin(scur);
      {
         const local_result_t r = (copy_backward_n_scan<Move>)(lb, lcur, count, d_last, is_local_seg_t());
         d_last = r.second;
         count  = r.third;
         if (first_seg || BOOST_UNLIKELY(!count))
            return result_t(traits::compose(scur, r.first), d_last, count);
      }

      //Middle segments keep their own call site: begin/end both come from
      //scur, so the leaf can be specialised for full segments
      for (--scur; scur != sfirst; --scur) {
         const local_result_t r = (copy_backward_n_scan<Move>)(traits::begin(scur), traits::end(scur), count, d_last, is_local_seg_t());
         d_last = r.second;
         count  = r.third;
         if (BOOST_UNLIKELY(!count))
            return result_t(traits::compose(scur, r.first), d_last, count);
      }

      lcur = traits::end(scur);
   }
}

//////////////////////////////////////////////////////////////////////////////
// Source dispatch: walks the source segments from the one of last and
// returns the beginning of the source range and of the destination range
//////////////////////////////////////////////////////////////////////////////

template <bool Move, class SegIter, class OutIter>
segduo<SegIter, OutIter> segmented_copy_backward_n_dispatch
   (SegIter last, std::size_t count, OutIter d_last, const segmented_iterator_tag &)
{
   typedef segmented_iterator_traits<SegIter> traits;
   typedef typename traits::local_iterator   local_iterator;
   typedef typename traits::segment_iterator segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;

   if(BOOST_UNLIKELY(!count)) return segduo<SegIter, OutIter>(last, d_last);

   segment_iterator scur = traits::segment(last);
   local_iterator   lcur = traits::local(last);

   while(1) {
      const segtrio<local_iterator, OutIter, std::size_t> r = (copy_backward_n_scan<Move>)(traits::begin(scur), lcur, count, d_last, is_local_seg_t());
      d_last = r.second;
      count  = r.third;

      if(BOOST_UNLIKELY(count == 0))
         return segduo<SegIter, OutIter>(traits::compose(scur, r.first), d_last);
      --scur;
      lcur = traits::end(scur);
   }
}

template <bool Move, class InIter, class OutIter>
BOOST_CONTAINER_FORCEINLINE segduo<InIter, OutIter> segmented_copy_backward_n_dispatch
   (InIter last, std::size_t count, OutIter d_last, const non_segmented_iterator_tag &)
{
   typedef segmented_iterator_traits<OutIter> dst_traits;
   const segtrio<InIter, OutIter, std::size_t> r = (segmented_copy_backward_n_dst_dispatch<Move>)
      (last, unreachable_sentinel_t(), count, d_last, typename dst_traits::is_segmented_iterator());
   return segduo<InIter, OutIter>(r.first, r.second);
}

} // namespace detail_algo

//! Copies the \c count elements that end at \c last to the range that ends at
//! \c d_last, from the last element to the first one, and returns the
//! beginning of the destination range. If \c count is not positive, does
//! nothing and returns \c d_last. The ranges can overlap when \c d_last is
//! not in <code>(last - count, last]</code>. Exploits segmentation on both
//! input and output. Trivially copyable elements are copied with memmove when
//! the iterators of both ranges (or of their segments) are contiguous.
template <class BidirIter, class Size, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
BidirOutIter segmented_copy_backward_n(BidirIter last, Size count, BidirOutIter d_last)
{
   typedef segmented_iterator_traits<BidirIter> traits;
   if (BOOST_UNLIKELY(!(count > 0)))
      return d_last;
   //A valid count is not bigger than the range, so it fits in std::size_t. The internal
   //functions use only std::size_t: a segment length converted to a narrower Size is truncated.
   return detail_algo::segmented_copy_backward_n_dispatch<false>(last, static_cast<std::size_t>(count), d_last,
      typename traits::is_segmented_iterator()).second;
}

//! Copies the \c count elements that end at \c last to the range that ends at
//! \c d_last, as segmented_copy_backward_n does, and returns the beginning of
//! the source range. If \c count is not positive, does nothing and returns
//! \c last.
template <class BidirIter, class Size, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
BidirIter segmented_copy_backward_n_source(BidirIter last, Size count, BidirOutIter d_last)
{
   typedef segmented_iterator_traits<BidirIter> traits;
   if (BOOST_UNLIKELY(!(count > 0)))
      return last;
   //See segmented_copy_backward_n for the conversion to std::size_t
   return detail_algo::segmented_copy_backward_n_dispatch<false>(last, static_cast<std::size_t>(count), d_last,
      typename traits::is_segmented_iterator()).first;
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_BACKWARD_N_HPP
