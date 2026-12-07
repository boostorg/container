//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_HPP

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
#include <boost/intrusive/detail/minimal_pair_header.hpp>   //pair

namespace boost {
namespace container {

template <class InIter, class Sent, class OutIter>
OutIter segmented_copy(InIter first, Sent last, OutIter result);

template <class InIter, class Sent, class OutIter>
std::pair<InIter, OutIter> segmented_copy(InIter first, Sent last, OutIter dst_first, OutIter dst_last);

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// segmented_copy_bounded copies (Move=false) or moves (Move=true) the
// elements of [first, last) to [d_first, d_last) until one of the ranges
// ends, and returns the positions in both ranges. segmented_copy and
// segmented_move share it. d_last is unreachable_sentinel_t when the
// destination has no end.
// Seg and SegD tell if the ranges are segmented (Seg is
// non_segmented_iterator_tag when last is a sentinel):
// - Segmented source: walks its segments.
// - Non-segmented source, segmented destination: walks the destination
//   segments.
// - Two non-segmented ranges: the leaves.
//////////////////////////////////////////////////////////////////////////////

//True when the two ranges use a random-access leaf
template <class SrcIt, class Sent, class DstIt>
struct seg_is_ra_copy
{
   static const bool value = BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
      && dtl::is_same<SrcIt, Sent>::value
      && seg_is_ra_iterator<SrcIt>::value && seg_is_ra_iterator<DstIt>::value;
};

//True when the elements are transferred with memmove: contiguous ranges and
//a trivially copy (or move) assignable type
template <bool Move, class SrcIt, class Sent, class DstIt>
struct seg_is_memmove_copy
{
   static const bool value = dtl::is_same<SrcIt, Sent>::value
      && seg_is_memtransfer_assignable<Move, SrcIt, DstIt>::value;
};

//Leaf: two non-segmented ranges
template <bool Move, class SrcIt, class Sent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !seg_is_ra_copy<SrcIt, Sent, DstIt>::value && !seg_is_memmove_copy<Move, SrcIt, Sent, DstIt>::value
   , segduo<SrcIt, DstIt> >::type
segmented_copy_bounded
   ( SrcIt first, Sent last, DstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(; first != last; ++first) {
      if(BOOST_UNLIKELY(d_first == d_last))
         break;
      transfer_it_op<Move>::apply(d_first, first);
      ++d_first;
   }
   return segduo<SrcIt, DstIt>(first, d_first);
}

//Leaf: contiguous ranges and trivially assignable elements, one memmove
template <bool Move, class SrcIt, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_memmove_copy<Move, SrcIt, SrcIt, DstIt>::value
   , segduo<SrcIt, DstIt> >::type
segmented_copy_bounded
   ( SrcIt first, SrcIt last, DstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   typedef typename iterator_traits<SrcIt>::difference_type difference_type;
   const difference_type n = (seg_ra_count)(first, last, d_first, d_last);
   d_first = dtl::memmove_n(first, std::size_t(n), d_first);
   return segduo<SrcIt, DstIt>(first + n, d_first);
}

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
//Leaf: two random-access ranges. The number of elements is computed once,
//so the loop has no end test for the destination.
template <bool Move, class RASrcIt, class RADstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_copy<RASrcIt, RASrcIt, RADstIt>::value
      && !seg_is_memmove_copy<Move, RASrcIt, RASrcIt, RADstIt>::value
   , segduo<RASrcIt, RADstIt> >::type
segmented_copy_bounded
   ( RASrcIt first, RASrcIt last, RADstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const RASrcIt l = first + (seg_ra_count)(first, last, d_first, d_last);
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(; first != l; ++first) {
      transfer_it_op<Move>::apply(d_first, first);
      ++d_first;
   }
   return segduo<RASrcIt, RADstIt>(first, d_first);
}
#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//Non-segmented source, segmented destination: walks the destination segments
template <bool Move, class SrcIt, class Sent, class SegDstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE segduo<SrcIt, SegDstIt> segmented_copy_bounded
   ( SrcIt first, Sent last, SegDstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegDstIt>   traits_d;
   typedef typename traits_d::local_iterator     local_iterator_d;
   typedef typename traits_d::segment_iterator   segment_iterator_d;
   typedef typename segmented_iterator_traits<local_iterator_d>::is_segmented_iterator is_local_seg_d_t;
   typedef seg_dst_bound<traits_d, DstSent>      bound_d_t;
   typedef segduo<SrcIt, local_iterator_d>       local_result_t;

   //With nothing to copy, the segment of d_first can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(first == last || d_first == d_last))
      return segduo<SrcIt, SegDstIt>(first, d_first);

   segment_iterator_d sfirst = traits_d::segment(d_first);
   const typename bound_d_t::segment_type slast = bound_d_t::last_segment(d_last);
   local_iterator_d lb = traits_d::local(d_first);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_result_t r = (segmented_copy_bounded<Move>)
         ( first, last, lb, bound_d_t::local_end(sfirst, last_seg, d_last)
         , non_segmented_iterator_tag(), is_local_seg_d_t());
      first = r.first;
      if(last_seg || BOOST_UNLIKELY(first == last))
         return segduo<SrcIt, SegDstIt>(first, traits_d::compose(sfirst, r.second));
      ++sfirst;
      lb = traits_d::begin(sfirst);
   }
}

//Segmented source: each local range is copied to the destination, segmented
//or not, unless the destination ends
template <bool Move, class SegIt, class DstIt, class DstSent, class SegD>
segduo<SegIt, DstIt> segmented_copy_bounded
   ( SegIt first, SegIt last, DstIt d_first, DstSent d_last
   , segmented_iterator_tag, SegD)
{
   typedef segmented_iterator_traits<SegIt>      traits;
   typedef typename traits::local_iterator       local_iterator;
   typedef typename traits::segment_iterator     segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef segduo<local_iterator, DstIt>         local_result_t;

   segment_iterator       sfirst = traits::segment(first);
   const segment_iterator slast  = traits::segment(last);
   local_iterator         lb     = traits::local(first);

   while(true) {
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last) : traits::end(sfirst);
      {
         const local_result_t r = (segmented_copy_bounded<Move>)
            (lb, le, d_first, d_last, is_local_seg_t(), SegD());
         d_first = r.second;
         if(last_seg || d_first == d_last)
            return segduo<SegIt, DstIt>(traits::compose(sfirst, r.first), d_first);
      }

      for(++sfirst; sfirst != slast; ++sfirst) {
         const local_result_t r = (segmented_copy_bounded<Move>)
            (traits::begin(sfirst), traits::end(sfirst), d_first, d_last, is_local_seg_t(), SegD());
         d_first = r.second;
         if(d_first == d_last)
            return segduo<SegIt, DstIt>(traits::compose(sfirst, r.first), d_first);
      }

      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo

//! Copies elements from [first, last) to the range beginning at \c result.
//! Segmentation is exploited on both input and output ranges. Trivially
//! copyable elements are copied with memmove when the iterators of both
//! ranges (or of their segments) are contiguous.
template <class InIter, class Sent, class OutIter>
BOOST_CONTAINER_FORCEINLINE
OutIter segmented_copy(InIter first, Sent last, OutIter result)
{
   typedef detail_algo::sent_filter<InIter, Sent> filter_t;
   return detail_algo::segmented_copy_bounded<false>
      ( first, last, result, unreachable_sentinel_t(), typename filter_t::seg_t()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator()).second;
}

//! Copies the elements of [first, last) to [dst_first, dst_last) until one
//! of the ranges ends: min(distance(first, last), distance(dst_first, dst_last))
//! elements are copied. Returns the positions after the last copied element
//! in both ranges.
//! Segmentation is exploited on both ranges, and contiguous ranges use the
//! same memmove as the overload with no bound.
//!
//! Note: \c dst_last must have the type of \c dst_first: the end of a
//! segmented destination gives the last segment.
template <class InIter, class Sent, class OutIter>
BOOST_CONTAINER_FORCEINLINE
std::pair<InIter, OutIter> segmented_copy(InIter first, Sent last, OutIter dst_first, OutIter dst_last)
{
   typedef detail_algo::sent_filter<InIter, Sent> filter_t;
   const segduo<InIter, OutIter> r = detail_algo::segmented_copy_bounded<false>
      ( first, last, dst_first, dst_last, typename filter_t::seg_t()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator());
   return std::pair<InIter, OutIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_HPP
