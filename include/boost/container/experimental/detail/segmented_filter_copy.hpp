//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_FILTER_COPY_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_FILTER_COPY_HPP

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
#include <cstddef>

namespace boost {
namespace container {

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// Core of copy_if, remove_copy, remove_copy_if, remove and remove_if: copies
// (Move=false) or moves (Move=true) the elements of the source for which
// Keep::test(arg, it) is true.
//////////////////////////////////////////////////////////////////////////////

//Leaf: generic iterators
template <bool Move, class SrcIter, class Sent, class DstIter, class DstSent, class Keep>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIter, DstIter, bool> segmented_filter_copy_bounded
   ( SrcIter first, Sent last, DstIter dst_first, DstSent dst_last, typename Keep::arg_type arg, Keep, bool carry
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   if(carry) {
      if(BOOST_UNLIKELY(dst_first == dst_last))
         return segtrio<SrcIter, DstIter, bool>(first, dst_first, true);
      transfer_it_op<Move>::apply(dst_first, first);
      ++dst_first;
      ++first;
      carry = false;
   }
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(first != last) {
      if(Keep::test(arg, first)) {
         if(BOOST_UNLIKELY(dst_first == dst_last)) {
            carry = true;
            break;
         }
         transfer_it_op<Move>::apply(dst_first, first);
         ++dst_first;
      }
      ++first;
   }
   return segtrio<SrcIter, DstIter, bool>(first, dst_first, carry);
}

//Leaf: two random-access ranges.  Blocks that fit in both ranges have no
//test for the destination end.
template <bool Move, class RASrcIter, class RADstIter, class Keep>
BOOST_CONTAINER_FORCEINLINE typename algo_enable_if_c
   < is_random_access_or_better_iterator<RASrcIter>::value && is_random_access_or_better_iterator<RADstIter>::value
   , segtrio<RASrcIter, RADstIter, bool> >::type
segmented_filter_copy_bounded
   ( RASrcIter first, RASrcIter last, RADstIter dst_first, RADstIter dst_last, typename Keep::arg_type arg, Keep, bool carry
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   typedef typename iterator_traits<RASrcIter>::difference_type difference_type;
   typedef segtrio<RASrcIter, RADstIter, bool> result_t;
   const difference_type block_size = 16;

   if(carry) {
      if(BOOST_UNLIKELY(dst_first == dst_last))
         return result_t(first, dst_first, true);
      transfer_it_op<Move>::apply(dst_first, first);
      ++dst_first;
      ++first;
      carry = false;
   }
   difference_type n = last - first;

   //Avoid destination check if both input and output ranges are big enough
   while(n >= block_size &&
         static_cast<difference_type>(dst_last - dst_first) >= block_size) {
      n -= block_size;
      BOOST_CONTAINER_SEGMENTED_AUTO_UNROLL
      for(difference_type chunk = block_size; chunk; ) {
         --chunk;
         if(Keep::test(arg, first)) {
            transfer_it_op<Move>::apply(dst_first, first);
            ++dst_first;
         }
         ++first;
      }
   }

   //Remaining elements
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(n) {
      if(Keep::test(arg, first)) {
         if(BOOST_UNLIKELY(dst_first == dst_last)) {
            carry = true;
            break;
         }
         transfer_it_op<Move>::apply(dst_first, first);
         ++dst_first;
      }
      ++first;
      --n;
   }
   return result_t(first, dst_first, carry);
}

//Non-segmented source, segmented destination: walks the destination segments.
//The first local range is empty: the end of the first segment is computed
//only when an element must be written.  If nothing is written, the segment
//can be singular (e.g. begin() of an empty deque).
template <bool Move, class SrcIter, class Sent, class SegDstIter, class DstSent, class Keep>
segtrio<SrcIter, SegDstIter, bool> segmented_filter_copy_bounded
   ( SrcIter first, Sent last, SegDstIter dst_first, DstSent dst_last, typename Keep::arg_type arg, Keep, bool carry
   , non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegDstIter>  traits_d;
   typedef typename traits_d::local_iterator      local_iterator_d;
   typedef typename traits_d::segment_iterator    segment_iterator_d;
   typedef typename segmented_iterator_traits<local_iterator_d>::is_segmented_iterator is_local_seg_d_t;
   typedef seg_dst_bound<traits_d, DstSent>       bound_d_t;
   typedef segtrio<SrcIter, local_iterator_d, bool> local_result_t;
   typedef segtrio<SrcIter, SegDstIter, bool>     result_t;

   segment_iterator_d sfirst = traits_d::segment(dst_first);
   const typename bound_d_t::segment_type slast = bound_d_t::segment(dst_last);
   local_iterator_d lb = traits_d::local(dst_first);
   local_iterator_d le = lb;
   bool has_end = false;

   //One loop for all the ranges, so the leaf is inlined only once
   while(true) {
      const local_result_t r = (segmented_filter_copy_bounded<Move>)
         (first, last, lb, le, arg, Keep(), carry, non_segmented_iterator_tag(), is_local_seg_d_t());
      first = r.first;
      carry = r.third;
      if(BOOST_LIKELY(!carry))
         return result_t(first, traits_d::compose(sfirst, r.second), false);
      //An element must be written: use the rest of the first segment, then the next ones
      if(has_end) {
         if(sfirst == slast)
            return result_t(first, traits_d::compose(sfirst, r.second), true);
         ++sfirst;
         lb = traits_d::begin(sfirst);
      }
      has_end = true;
      le = bound_d_t::local_end(sfirst, sfirst == slast, dst_last);
   }
}

//Segmented source: walks the source segments.  Each local range is written
//to the destination, segmented or not, until the destination is full.
//The callers never pass a carry with a segmented source.
template <bool Move, class SegIter, class DstIter, class DstSent, class Keep, class SegD>
segtrio<SegIter, DstIter, bool> segmented_filter_copy_bounded
   ( SegIter first, SegIter last, DstIter dst_first, DstSent dst_last, typename Keep::arg_type arg, Keep, bool
   , segmented_iterator_tag, SegD)
{
   typedef segmented_iterator_traits<SegIter>     traits;
   typedef typename traits::local_iterator        local_iterator;
   typedef typename traits::segment_iterator      segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef segtrio<local_iterator, DstIter, bool> local_result_t;
   typedef segtrio<SegIter, DstIter, bool>        result_t;

   segment_iterator       sfirst = traits::segment(first);
   const segment_iterator slast  = traits::segment(last);
   local_iterator         lb     = traits::local(first);

   while(true) {
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last) : traits::end(sfirst);
      {
         const local_result_t r = (segmented_filter_copy_bounded<Move>)
            (lb, le, dst_first, dst_last, arg, Keep(), false, is_local_seg_t(), SegD());
         dst_first = r.second;
         if(last_seg || r.third)
            return result_t(traits::compose(sfirst, r.first), dst_first, r.third);
      }

      for(++sfirst; sfirst != slast; ++sfirst) {
         const local_result_t r = (segmented_filter_copy_bounded<Move>)
            (traits::begin(sfirst), traits::end(sfirst), dst_first, dst_last, arg, Keep(), false, is_local_seg_t(), SegD());
         dst_first = r.second;
         if(r.third)
            return result_t(traits::compose(sfirst, r.first), dst_first, true);
      }

      lb = traits::begin(sfirst);
   }
}

//Copies the elements that pass the test to an unbounded destination
template <class Keep, class InIter, class Sent, class OutIter>
BOOST_CONTAINER_FORCEINLINE
OutIter segmented_filter_copy(InIter first, Sent last, OutIter result, typename Keep::arg_type arg)
{
   typedef typename sent_filter<InIter, Sent>::seg_t seg_t;
   typedef typename segmented_iterator_traits<OutIter>::is_segmented_iterator seg_d_t;
   return (segmented_filter_copy_bounded<false>)
      (first, last, result, unreachable_sentinel_t(), arg, Keep(), false, seg_t(), seg_d_t()).second;
}

//Copies the elements that pass the test until the destination is full
template <class Keep, class InIter, class Sent, class OutIter>
BOOST_CONTAINER_FORCEINLINE
std::pair<InIter, OutIter> segmented_filter_copy
   (InIter first, Sent last, OutIter dst_first, OutIter dst_last, typename Keep::arg_type arg)
{
   typedef typename sent_filter<InIter, Sent>::seg_t seg_t;
   typedef typename segmented_iterator_traits<OutIter>::is_segmented_iterator seg_d_t;
   const segtrio<InIter, OutIter, bool> r = (segmented_filter_copy_bounded<false>)
      (first, last, dst_first, dst_last, arg, Keep(), false, seg_t(), seg_d_t());
   return std::pair<InIter, OutIter>(r.first, r.second);
}

} // namespace detail_algo

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_FILTER_COPY_HPP
