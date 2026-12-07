//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REVERSE_COPY_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REVERSE_COPY_HPP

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

template <class BidirIter, class OutIter>
OutIter segmented_reverse_copy(BidirIter first, BidirIter last, OutIter result);

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// segmented_reverse_copy_bounded copies [first, last) in reverse order to
// [d_first, d_last) until one of the ranges ends. The source is read from the
// back. Returns the start of the copied part of the source ([.first, last)
// was copied) and the end position in the destination. d_last is
// unreachable_sentinel_t when the destination has no end.
// Seg and SegD tell if the ranges are segmented:
// - Segmented source: walks its segments from the last to the first.
// - Non-segmented source, segmented destination: walks the destination
//   segments.
// - Two non-segmented ranges: the leaves.
//////////////////////////////////////////////////////////////////////////////

//True when the two ranges use a random-access leaf
template <class SrcIt, class DstIt>
struct seg_is_ra_reverse_copy
{
   static const bool value = BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
      && seg_is_ra_iterator<SrcIt>::value && seg_is_ra_iterator<DstIt>::value;
};

//Leaf: two non-segmented ranges
template <class BidirIt, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !seg_is_ra_reverse_copy<BidirIt, DstIt>::value
   , segduo<BidirIt, DstIt> >::type
segmented_reverse_copy_bounded
   ( BidirIt first, BidirIt last, DstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(first != last) {
      if(BOOST_UNLIKELY(d_first == d_last))
         break;
      --last;
      *d_first = *last;
      ++d_first;
   }
   return segduo<BidirIt, DstIt>(last, d_first);
}

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//Copies (Move=false) or moves (Move=true) [s, s + n) to [d, d + n) in reverse
//order. The ranges do not overlap, so the parameters are restrict and compilers
//can vectorize the loop.
template <bool Move, class S, class T>
BOOST_CONTAINER_FORCEINLINE void seg_restrict_reverse_copy_n
   (S *BOOST_RESTRICT s, T *BOOST_RESTRICT d, std::size_t n)
{
   s += n;
   for(std::size_t i = 0; i != n; ++i)
      transfer_op<Move>::apply(d[i], *--s);
}

//True when the random-access leaf can transfer the elements with a loop on
//raw pointers: contiguous ranges of the same trivially assignable type.
template <class RASrcIt, class RADstIt>
struct seg_is_restrict_reverse_copyable
{
   static const bool value = seg_is_ra_iterator<RADstIt>::value
      && seg_is_memtransfer_assignable<dtl::is_move_iterator<RASrcIt>::value, RASrcIt, RADstIt>::value;
};

//Leaf: two random-access ranges, when seg_is_restrict_reverse_copyable is true
template <class RASrcIt, class RADstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_reverse_copy<RASrcIt, RADstIt>::value
      && seg_is_restrict_reverse_copyable<RASrcIt, RADstIt>::value
   , segduo<RASrcIt, RADstIt> >::type
segmented_reverse_copy_bounded
   ( RASrcIt first, RASrcIt last, RADstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   typedef typename iterator_traits<RASrcIt>::difference_type difference_type;
   typedef typename iterator_traits<RADstIt>::difference_type dst_difference_type;
   const difference_type n = (seg_ra_count)(first, last, d_first, d_last);
   last -= n;
   //Avoid converting past-the-end iterators (debug checks might assert in operator->)
   if(BOOST_LIKELY(n != 0)) {
      (seg_restrict_reverse_copy_n<dtl::is_move_iterator<RASrcIt>::value>)
         ( boost::movelib::iterator_to_raw_pointer(last)
         , boost::movelib::iterator_to_raw_pointer(d_first), std::size_t(n));
   }
   return segduo<RASrcIt, RADstIt>(last, d_first + dst_difference_type(n));
}

//Leaf: two random-access ranges, when seg_is_restrict_reverse_copyable is
//false. The number of elements is computed once, so the loop has no end test
//for the destination.
template <class RASrcIt, class RADstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_reverse_copy<RASrcIt, RADstIt>::value
      && !seg_is_restrict_reverse_copyable<RASrcIt, RADstIt>::value
   , segduo<RASrcIt, RADstIt> >::type
segmented_reverse_copy_bounded
   ( RASrcIt first, RASrcIt last, RADstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const RASrcIt l = last - (seg_ra_count)(first, last, d_first, d_last);
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(last != l) {
      --last;
      *d_first = *last;
      ++d_first;
   }
   return segduo<RASrcIt, RADstIt>(last, d_first);
}

#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//Non-segmented source, segmented destination: walks the destination segments
template <class BidirIt, class SegDstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE segduo<BidirIt, SegDstIt> segmented_reverse_copy_bounded
   ( BidirIt first, BidirIt last, SegDstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegDstIt>   traits_d;
   typedef typename traits_d::local_iterator     local_iterator_d;
   typedef typename traits_d::segment_iterator   segment_iterator_d;
   typedef typename segmented_iterator_traits<local_iterator_d>::is_segmented_iterator is_local_seg_d_t;
   typedef seg_dst_bound<traits_d, DstSent>      bound_d_t;
   typedef segduo<BidirIt, local_iterator_d>     local_result_t;

   //With nothing to copy, the segment of d_first can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(first == last || d_first == d_last))
      return segduo<BidirIt, SegDstIt>(last, d_first);

   segment_iterator_d sfirst = traits_d::segment(d_first);
   const typename bound_d_t::segment_type slast = bound_d_t::segment(d_last);
   local_iterator_d lb = traits_d::local(d_first);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_result_t r = (segmented_reverse_copy_bounded)
         ( first, last, lb, bound_d_t::local_end(sfirst, last_seg, d_last)
         , non_segmented_iterator_tag(), is_local_seg_d_t());
      last = r.first;
      if(last_seg || BOOST_UNLIKELY(first == last))
         return segduo<BidirIt, SegDstIt>(last, traits_d::compose(sfirst, r.second));
      ++sfirst;
      lb = traits_d::begin(sfirst);
   }
}

//Segmented source: each local range is copied, from the last segment to the
//first, to the destination, segmented or not, unless the destination ends
template <class SegIt, class DstIt, class DstSent, class SegD>
segduo<SegIt, DstIt> segmented_reverse_copy_bounded
   ( SegIt first, SegIt last, DstIt d_first, DstSent d_last
   , segmented_iterator_tag, SegD)
{
   typedef segmented_iterator_traits<SegIt>      traits;
   typedef typename traits::local_iterator       local_iterator;
   typedef typename traits::segment_iterator     segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef segduo<local_iterator, DstIt>         local_result_t;

   const segment_iterator sfirst = traits::segment(first);
   segment_iterator       slast  = traits::segment(last);
   local_iterator         le     = traits::local(last);

   while(true) {
      //The walk runs backwards, so the partial segments share the bound
      //on the begin of the local range
      const bool first_seg = sfirst == slast;
      const local_iterator lb = first_seg ? traits::local(first) : traits::begin(slast);
      {
         const local_result_t r = (segmented_reverse_copy_bounded)
            (lb, le, d_first, d_last, is_local_seg_t(), SegD());
         d_first = r.second;
         if(first_seg || d_first == d_last)
            return segduo<SegIt, DstIt>(traits::compose(slast, r.first), d_first);
      }

      for(--slast; slast != sfirst; --slast) {
         const local_result_t r = (segmented_reverse_copy_bounded)
            (traits::begin(slast), traits::end(slast), d_first, d_last, is_local_seg_t(), SegD());
         d_first = r.second;
         if(d_first == d_last)
            return segduo<SegIt, DstIt>(traits::compose(slast, r.first), d_first);
      }

      le = traits::end(sfirst);
   }
}

} // namespace detail_algo

//! Copies elements from [first, last) to the range beginning at \c result
//! in reverse order. When the source range uses segmented iterators,
//! exploits segmentation by walking segments in reverse order, processing
//! each local range without per-element segment-boundary overhead.
//! When the output range also uses segmented iterators, walks output
//! segments as well (dual-segmented / multi-segmented dispatch).
//! Returns the output iterator past the last element written.
template <class BidirIter, class OutIter>
BOOST_CONTAINER_FORCEINLINE OutIter segmented_reverse_copy(BidirIter first, BidirIter last, OutIter result)
{
   return detail_algo::segmented_reverse_copy_bounded
      ( first, last, result, unreachable_sentinel_t()
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator()).second;
}

//! Copies the elements of [first, last) in reverse order to [dst_first, dst_last)
//! until one of the ranges ends: min(distance(first, last), distance(dst_first, dst_last))
//! elements are copied. The source is read from the back, so the copied part is
//! [r.first, last). Returns r.first and the position after the last written
//! element in the destination.
//! Segmentation is exploited on both ranges.
//!
//! Note: \c dst_last must have the type of \c dst_first: the end of a
//! segmented destination gives the last segment.
template <class BidirIter, class OutIter>
BOOST_CONTAINER_FORCEINLINE
std::pair<BidirIter, OutIter> segmented_reverse_copy
   (BidirIter first, BidirIter last, OutIter dst_first, OutIter dst_last)
{
   const segduo<BidirIter, OutIter> r = detail_algo::segmented_reverse_copy_bounded
      ( first, last, dst_first, dst_last
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator());
   return std::pair<BidirIter, OutIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REVERSE_COPY_HPP
