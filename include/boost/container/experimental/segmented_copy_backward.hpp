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
#include <boost/intrusive/detail/minimal_pair_header.hpp>   //pair

namespace boost {
namespace container {

template <class BidirIter, class BidirOutIter>
BidirOutIter segmented_copy_backward(BidirIter first, BidirIter last, BidirOutIter d_last);

template <class BidirIter, class BidirOutIter>
std::pair<BidirIter, BidirOutIter> segmented_copy_backward
   (BidirIter first, BidirIter last, BidirOutIter d_first, BidirOutIter d_last);

namespace detail_algo {

//Leaf: two non-segmented ranges
template <bool Move, class SrcIt, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !seg_is_ra_src_dst<SrcIt, SrcIt, DstIt>::value
      && !seg_is_memmove_src_dst<Move, SrcIt, SrcIt, DstIt>::value
   , segduo<SrcIt, DstIt> >::type
segmented_copy_backward_bounded
   ( SrcIt first, SrcIt last, DstIt d_last, DstSent d_first
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(last != first) {
      if(BOOST_UNLIKELY(d_last == d_first))
         break;
      --d_last;
      --last;
      transfer_it_op<Move>::apply(d_last, last);
   }
   return segduo<SrcIt, DstIt>(last, d_last);
}

//Leaf: contiguous ranges and trivially assignable elements, one memmove
//(the ranges can overlap)
template <bool Move, class SrcIt, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_memmove_src_dst<Move, SrcIt, SrcIt, DstIt>::value
   , segduo<SrcIt, DstIt> >::type
segmented_copy_backward_bounded
   ( SrcIt first, SrcIt last, DstIt d_last, DstSent d_first
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   typedef typename iterator_traits<SrcIt>::difference_type difference_type;
   typedef typename iterator_traits<DstIt>::difference_type dst_difference_type;
   const difference_type n = (seg_ra_count)(first, last, d_first, d_last);
   last -= n;
   d_last -= dst_difference_type(n);
   (void)dtl::memmove_n(last, std::size_t(n), d_last);
   return segduo<SrcIt, DstIt>(last, d_last);
}

//Leaf: two random-access ranges. The number of elements is computed once,
//so the loop has no end test for the destination.
template <bool Move, class RASrcIt, class RADstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_src_dst<RASrcIt, RASrcIt, RADstIt>::value
      && !seg_is_memmove_src_dst<Move, RASrcIt, RASrcIt, RADstIt>::value
   , segduo<RASrcIt, RADstIt> >::type
segmented_copy_backward_bounded
   ( RASrcIt first, RASrcIt last, RADstIt d_last, DstSent d_first
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const RASrcIt l = last - (seg_ra_count)(first, last, d_first, d_last);
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(last != l) {
      --d_last;
      --last;
      transfer_it_op<Move>::apply(d_last, last);
   }
   return segduo<RASrcIt, RADstIt>(last, d_last);
}

//Non-segmented source, segmented destination: walks the destination
//segments from the last one
template <bool Move, class SrcIt, class SegDstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE segduo<SrcIt, SegDstIt> segmented_copy_backward_bounded
   ( SrcIt first, SrcIt last, SegDstIt d_last, DstSent d_first
   , non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegDstIt>      traits_d;
   typedef typename traits_d::local_iterator        local_iterator_d;
   typedef typename traits_d::segment_iterator      segment_iterator_d;
   typedef typename segmented_iterator_traits<local_iterator_d>::is_segmented_iterator is_local_seg_d_t;
   typedef seg_dst_bound<traits_d, DstSent>          bound_d_t;
   typedef segduo<SrcIt, local_iterator_d>          local_result_t;

   //With nothing to copy, the segment of d_last can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(first == last || d_last == d_first))
      return segduo<SrcIt, SegDstIt>(last, d_last);

   segment_iterator_d slast = traits_d::segment(d_last);
   const typename bound_d_t::segment_type sfirst = bound_d_t::segment(d_first);
   local_iterator_d le = traits_d::local(d_last);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool first_seg = slast == sfirst;
      const local_result_t r = (segmented_copy_backward_bounded<Move>)
         ( first, last, le, bound_d_t::local_begin(slast, first_seg, d_first)
         , non_segmented_iterator_tag(), is_local_seg_d_t());
      last = r.first;
      if(first_seg || BOOST_UNLIKELY(first == last))
         return segduo<SrcIt, SegDstIt>(last, traits_d::compose(slast, r.second));
      --slast;
      le = traits_d::end(slast);
   }
}

//Segmented source: each local range, from the last one, is transferred to
//the destination, segmented or not, unless the destination ends
template <bool Move, class SegIt, class DstIt, class DstSent, class SegD>
segduo<SegIt, DstIt> segmented_copy_backward_bounded
   ( SegIt first, SegIt last, DstIt d_last, DstSent d_first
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
      //Partial segments (last and first) share this call site
      const bool first_seg = slast == sfirst;
      const local_iterator lb = first_seg ? traits::local(first) : traits::begin(slast);
      {
         const local_result_t r = (segmented_copy_backward_bounded<Move>)
            (lb, le, d_last, d_first, is_local_seg_t(), SegD());
         d_last = r.second;
         if(first_seg || d_last == d_first)
            return segduo<SegIt, DstIt>(traits::compose(slast, r.first), d_last);
      }

      //Middle segments keep their own call site: begin/end both come from
      //slast, so the leaf can be specialised for full segments
      for(--slast; slast != sfirst; --slast) {
         const local_result_t r = (segmented_copy_backward_bounded<Move>)
            (traits::begin(slast), traits::end(slast), d_last, d_first, is_local_seg_t(), SegD());
         d_last = r.second;
         if(d_last == d_first)
            return segduo<SegIt, DstIt>(traits::compose(slast, r.first), d_last);
      }

      le = traits::end(slast);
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
   return detail_algo::segmented_copy_backward_bounded<false>
      ( first, last, d_last, unreachable_sentinel_t()
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<BidirOutIter>::is_segmented_iterator()).second;
}

//! Copies the elements of [first, last) to [d_first, d_last), from the last
//! element to the first one, until the source or the destination reaches its
//! beginning. Returns the position of the first copied element in the source
//! and in the destination. A call with the returned source position as the
//! end of the source and a new destination continues the copy.
//!
//! Note: \c d_first must have the type of \c d_last.
template <class BidirIter, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
std::pair<BidirIter, BidirOutIter> segmented_copy_backward
   (BidirIter first, BidirIter last, BidirOutIter d_first, BidirOutIter d_last)
{
   const segduo<BidirIter, BidirOutIter> r = detail_algo::segmented_copy_backward_bounded<false>
      ( first, last, d_last, d_first
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<BidirOutIter>::is_segmented_iterator());
   return std::pair<BidirIter, BidirOutIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_BACKWARD_HPP
