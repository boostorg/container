//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_COPY_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_COPY_HPP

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
#include <boost/move/utility_core.hpp>
#include <cstddef>

namespace boost {
namespace container {

template <class InIter, class Sent, class OutIter, class T>
OutIter segmented_remove_copy(InIter first, Sent last, OutIter result, const T& value);

template <class InIter, class Sent, class OutIter, class T>
std::pair<InIter, OutIter> segmented_remove_copy
   (InIter first, Sent last, OutIter dst_first, OutIter dst_last, const T& value);

namespace detail_algo {

//Leaf: generic iterators
template <bool Move, class SrcIter, class Sent, class DstIter, class DstSent, class T>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIter, DstIter, bool> segmented_remove_copy_bounded
   ( SrcIter first, Sent last, DstIter dst_first, DstSent dst_last, const T& value, bool carry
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
      if(!(*first == value)) {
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
template <bool Move, class RASrcIter, class RADstIter, class T>
BOOST_CONTAINER_FORCEINLINE typename algo_enable_if_c
   < is_random_access_or_better_iterator<RASrcIter>::value && is_random_access_or_better_iterator<RADstIter>::value
   , segtrio<RASrcIter, RADstIter, bool> >::type
segmented_remove_copy_bounded
   ( RASrcIter first, RASrcIter last, RADstIter dst_first, RADstIter dst_last, const T& value, bool carry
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
         if(!(*first == value)) {
            transfer_it_op<Move>::apply(dst_first, first);
            ++dst_first;
         }
         ++first;
      }
   }

   //Remaining elements
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(n) {
      if(!(*first == value)) {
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
template <bool Move, class SrcIter, class Sent, class SegDstIter, class DstSent, class T>
segtrio<SrcIter, SegDstIter, bool> segmented_remove_copy_bounded
   ( SrcIter first, Sent last, SegDstIter dst_first, DstSent dst_last, const T& value, bool carry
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
      const local_result_t r = (segmented_remove_copy_bounded<Move>)
         (first, last, lb, le, value, carry, non_segmented_iterator_tag(), is_local_seg_d_t());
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
template <bool Move, class SegIter, class DstIter, class DstSent, class T, class SegD>
segtrio<SegIter, DstIter, bool> segmented_remove_copy_bounded
   ( SegIter first, SegIter last, DstIter dst_first, DstSent dst_last, const T& value, bool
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
         const local_result_t r = (segmented_remove_copy_bounded<Move>)
            (lb, le, dst_first, dst_last, value, false, is_local_seg_t(), SegD());
         dst_first = r.second;
         if(last_seg || r.third)
            return result_t(traits::compose(sfirst, r.first), dst_first, r.third);
      }

      for(++sfirst; sfirst != slast; ++sfirst) {
         const local_result_t r = (segmented_remove_copy_bounded<Move>)
            (traits::begin(sfirst), traits::end(sfirst), dst_first, dst_last, value, false, is_local_seg_t(), SegD());
         dst_first = r.second;
         if(r.third)
            return result_t(traits::compose(sfirst, r.first), dst_first, true);
      }

      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo

//! Copies elements from [first, last) to the range beginning at \c result,
//! skipping elements equal to \c value. Returns the output iterator past
//! the last element written.
template <class InIter, class Sent, class OutIter, class T>
BOOST_CONTAINER_FORCEINLINE
OutIter segmented_remove_copy(InIter first, Sent last, OutIter result, const T& value)
{
   typedef typename detail_algo::sent_filter<InIter, Sent>::seg_t seg_t;
   typedef typename segmented_iterator_traits<OutIter>::is_segmented_iterator seg_d_t;
   const typename detail_algo::seg_local_value<T>::type v = value;
   return detail_algo::segmented_remove_copy_bounded<false>
      (first, last, result, unreachable_sentinel_t(), v, false, seg_t(), seg_d_t()).second;
}

//! Copies the elements of [first, last) that are not equal to \c value to
//! [dst_first, dst_last) until the source ends or the destination is full.
//! Returns the position in the source of the first element that is not
//! processed (last if all are processed) and the position after the last
//! written element. When the destination is full, the returned source
//! position is the first element that must still be written, so a call
//! with the returned positions and a new destination continues the copy.
//!
//! Note: \c dst_last must have the type of \c dst_first.
template <class InIter, class Sent, class OutIter, class T>
BOOST_CONTAINER_FORCEINLINE
std::pair<InIter, OutIter> segmented_remove_copy
   (InIter first, Sent last, OutIter dst_first, OutIter dst_last, const T& value)
{
   typedef typename detail_algo::sent_filter<InIter, Sent>::seg_t seg_t;
   typedef typename segmented_iterator_traits<OutIter>::is_segmented_iterator seg_d_t;
   const typename detail_algo::seg_local_value<T>::type v = value;
   const segtrio<InIter, OutIter, bool> r = detail_algo::segmented_remove_copy_bounded<false>
      (first, last, dst_first, dst_last, v, false, seg_t(), seg_d_t());
   return std::pair<InIter, OutIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_COPY_HPP
