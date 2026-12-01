//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_SWAP_RANGES_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_SWAP_RANGES_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/detail/iterator.hpp>
#include <boost/move/adl_move_swap.hpp>

namespace boost {
namespace container {

template <class FwdIt1, class Sent, class FwdIt2>
FwdIt2 segmented_swap_ranges(FwdIt1 first1, Sent last1, FwdIt2 first2);

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// Second-range layer: swaps [first, last) with the range at dst_first until
// one of the ranges ends. dst_last is unreachable_sentinel_t when the second
// range has no bound (segmented_swap_ranges). Returns the end positions in
// both ranges. Walks the segments of the second range when it is segmented.
//////////////////////////////////////////////////////////////////////////////

template <class SrcIter, class Sent, class DstIter, class DstSent, class DstTag, class SrcCat>
BOOST_CONTAINER_FORCEINLINE typename algo_enable_if_c<!DstTag::value, segduo<SrcIter, DstIter> >::type
segmented_swap_ranges_dst_bounded
   (SrcIter first, Sent last, DstIter dst_first, DstSent dst_last, DstTag, SrcCat)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(; first != last; ++first) {
      if(BOOST_UNLIKELY(dst_first == dst_last))
         goto out_path;
      boost::adl_move_swap(*first, *dst_first);
      ++dst_first;
   }
   out_path:
   return segduo<SrcIter, DstIter>(first, dst_first);
}

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
template <class RASrcIter, class RADstIter>
BOOST_CONTAINER_FORCEINLINE
typename iterator_enable_if_tag
   <RADstIter, std::random_access_iterator_tag, segduo<RASrcIter, RADstIter> >::type
segmented_swap_ranges_dst_bounded
   (RASrcIter first, RASrcIter last, RADstIter dst_first, RADstIter dst_last,
    const non_segmented_iterator_tag &, const std::random_access_iterator_tag &src_tag)
{
   typedef typename iterator_traits<RASrcIter>::difference_type difference_type;
   const difference_type src_n = last - first;
   const difference_type dst_n = difference_type(dst_last - dst_first);
   const difference_type n = src_n < dst_n ? src_n : dst_n;
   return (segmented_swap_ranges_dst_bounded)(first, first + n, dst_first, unreachable_sentinel_t(),
      non_segmented_iterator_tag(), src_tag);
}
#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

template <class SrcIter, class Sent, class SegDstIter, class SrcCat>
segduo<SrcIter, SegDstIter> segmented_swap_ranges_dst_bounded
   (SrcIter first, Sent last, SegDstIter dst_first, SegDstIter dst_last,
    segmented_iterator_tag, SrcCat)
{
   typedef segmented_iterator_traits<SegDstIter>  dst_traits;
   typedef typename dst_traits::local_iterator    dst_local_iterator;
   typedef typename dst_traits::segment_iterator  dst_segment_iterator;
   typedef typename segmented_iterator_traits<dst_local_iterator>::is_segmented_iterator dst_is_local_seg_t;

   dst_segment_iterator       sfirst = dst_traits::segment(dst_first);
   const dst_segment_iterator slast  = dst_traits::segment(dst_last);

   dst_local_iterator db = dst_traits::local(dst_first);

   for(;;) {
      const bool last_seg = sfirst == slast;
      const dst_local_iterator de = last_seg ? dst_traits::local(dst_last) : dst_traits::end(sfirst);
      {
         const segduo<SrcIter, dst_local_iterator> r = (segmented_swap_ranges_dst_bounded)
            (first, last, db, de, dst_is_local_seg_t(), SrcCat());
         first = r.first;
         if(last_seg || BOOST_UNLIKELY(first == last))
            return segduo<SrcIter, SegDstIter>(first, dst_traits::compose(sfirst, r.second));
      }

      for(++sfirst; sfirst != slast; ++sfirst) {
         const segduo<SrcIter, dst_local_iterator> r = (segmented_swap_ranges_dst_bounded)
            (first, last, dst_traits::begin(sfirst), dst_traits::end(sfirst), dst_is_local_seg_t(), SrcCat());
         first = r.first;
         if(BOOST_UNLIKELY(first == last))
            return segduo<SrcIter, SegDstIter>(first, dst_traits::compose(sfirst, r.second));
      }

      db = dst_traits::begin(sfirst);
   }
}

//Segmented second range without bound: the end of each segment is the bound
template <class SrcIter, class Sent, class SegDstIter, class SrcCat>
BOOST_CONTAINER_FORCEINLINE segduo<SrcIter, SegDstIter> segmented_swap_ranges_dst_bounded
   (SrcIter first, Sent last, SegDstIter dst_first, unreachable_sentinel_t,
    segmented_iterator_tag, SrcCat)
{
   typedef segmented_iterator_traits<SegDstIter>  dst_traits;
   typedef typename dst_traits::local_iterator    dst_local_iterator;
   typedef typename dst_traits::segment_iterator  dst_segment_iterator;
   typedef typename segmented_iterator_traits<dst_local_iterator>::is_segmented_iterator dst_is_local_seg_t;

   if(BOOST_UNLIKELY(first == last))
      return segduo<SrcIter, SegDstIter>(first, dst_first);

   dst_segment_iterator dst_seg   = dst_traits::segment(dst_first);
   dst_local_iterator   dst_local = dst_traits::local(dst_first);

   for(;;) {
      const segduo<SrcIter, dst_local_iterator> r = (segmented_swap_ranges_dst_bounded)
         (first, last, dst_local, dst_traits::end(dst_seg), dst_is_local_seg_t(), SrcCat());
      first = r.first;
      if(BOOST_UNLIKELY(first == last))
         return segduo<SrcIter, SegDstIter>(first, dst_traits::compose(dst_seg, r.second));
      ++dst_seg;
      dst_local = dst_traits::begin(dst_seg);
   }
}

//////////////////////////////////////////////////////////////////////////////
// First-range layer: swaps [first1, last1) with [first2, last2) until one of
// the ranges ends and returns the end positions in both ranges. last2 is
// unreachable_sentinel_t when the second range has no bound. Walks the
// segments of the first range when it is segmented and passes each local
// range to the second-range layer.
//////////////////////////////////////////////////////////////////////////////

template <class It1, class Sent1, class It2, class Sent2, class Tag, class Cat1>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c<!Tag::value || is_sentinel<Sent1, It1>::value, segduo<It1, It2> >::type
segmented_swap_ranges_bounded(It1 first1, Sent1 last1, It2 first2, Sent2 last2, Tag, Cat1)
{
   typedef typename segmented_iterator_traits<It2>::is_segmented_iterator is_seg2_t;
   return (segmented_swap_ranges_dst_bounded)(first1, last1, first2, last2, is_seg2_t(), Cat1());
}

template <class SegIt1, class It2, class Sent2, class Cat1>
segduo<SegIt1, It2> segmented_swap_ranges_bounded
   (SegIt1 first1, SegIt1 last1, It2 first2, Sent2 last2, segmented_iterator_tag, Cat1)
{
   typedef segmented_iterator_traits<SegIt1>     traits;
   typedef typename traits::local_iterator       local_iterator;
   typedef typename traits::segment_iterator     segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef typename iterator_traits<local_iterator>::iterator_category local_cat_t;

   segment_iterator       sfirst = traits::segment(first1);
   const segment_iterator slast  = traits::segment(last1);
   local_iterator         lb     = traits::local(first1);

   //A local range is consumed unless the second range ends. The tests of
   //the second range are removed when last2 is unreachable_sentinel_t.
   for(;;) {
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last1) : traits::end(sfirst);
      {
         const segduo<local_iterator, It2> r = (segmented_swap_ranges_bounded)
            (lb, le, first2, last2, is_local_seg_t(), local_cat_t());
         first2 = r.second;
         if(last_seg || first2 == last2)
            return segduo<SegIt1, It2>(traits::compose(sfirst, r.first), first2);
      }

      for(++sfirst; sfirst != slast; ++sfirst) {
         const segduo<local_iterator, It2> r = (segmented_swap_ranges_bounded)
            (traits::begin(sfirst), traits::end(sfirst), first2, last2, is_local_seg_t(), local_cat_t());
         first2 = r.second;
         if(first2 == last2)
            return segduo<SegIt1, It2>(traits::compose(sfirst, r.first), first2);
      }

      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo

//! Swaps elements in [first1, last1) with the range starting at \c first2.
//! Returns an iterator past the last swapped element in the second range.
//! Segmentation is exploited on both ranges.
template <class FwdIt1, class Sent, class FwdIt2>
BOOST_CONTAINER_FORCEINLINE
FwdIt2 segmented_swap_ranges(FwdIt1 first1, Sent last1, FwdIt2 first2)
{
   typedef segmented_iterator_traits<FwdIt1> traits;
   return detail_algo::segmented_swap_ranges_bounded
      (first1, last1, first2, unreachable_sentinel_t(), typename traits::is_segmented_iterator()
      , typename iterator_traits<FwdIt1>::iterator_category()).second;
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_SWAP_RANGES_HPP
