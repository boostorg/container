//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MERGE_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MERGE_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/experimental/segmented_copy.hpp>
#include <boost/container/detail/iterator.hpp>
#include <cstddef>

namespace boost {
namespace container {

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter, class Comp>
OutIter segmented_merge
   (InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2, OutIter result, Comp comp);

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter>
OutIter segmented_merge
   (InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2, OutIter result);

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter, class Comp>
segtrio<InIter1, InIter2, OutIter> segmented_merge
   ( InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2
   , OutIter dst_first, OutIter dst_last, Comp comp);

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter>
segtrio<InIter1, InIter2, OutIter> segmented_merge
   ( InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2
   , OutIter dst_first, OutIter dst_last);

namespace detail_algo {

//Loop of the non-segmented destination. The random-access overload also
//calls it for the elements that remain after the blocks.
template <class Iter1, class Sent1, class Iter2, class Sent2, class DstIter, class DstSent,
          class Comp>
BOOST_CONTAINER_FORCEINLINE segquartet<Iter1, Iter2, DstIter, bool>
merge_dst_bounded_loop
   (Iter1 first1, Sent1 last1, Iter2 first2, Sent2 last2,
    DstIter dst_first, DstSent dst_last, Comp comp)
{
   bool src_done = true;
   if(first1 != last1 && first2 != last2) {
      if(dst_first != dst_last) {
         while(true) {
            if(comp(*first2, *first1)) {
               *dst_first = *first2;
               ++first2;
               ++dst_first;
               if(first2 == last2)
                  break;
               if(dst_first == dst_last) {
                  src_done = false;
                  break;
               }
            }
            else {
               *dst_first = *first1;
               ++first1;
               ++dst_first;
               if(first1 == last1)
                  break;
               if(dst_first == dst_last) {
                  src_done = false;
                  break;
               }
            }
         }
      }
      else {
         src_done = false;
      }
   }
   return segquartet<Iter1, Iter2, DstIter, bool>(first1, first2, dst_first, src_done);
}

template <std::size_t BlockSize, class RAIter1, class RAIter2, class DstIter,
          class DstSent, class Comp>
BOOST_CONTAINER_FORCEINLINE segtrio<RAIter1, RAIter2, DstIter>
merge_blocks
   (RAIter1 first1, RAIter1 last1, RAIter2 first2, RAIter2 last2,
    DstIter dst_first, DstSent dst_last, Comp comp)
{
   typedef typename iterator_traits<RAIter1>::difference_type difference_type;
   const difference_type block_size = static_cast<difference_type>(BlockSize);
   while( (seg_srcs_dst_room_at_least)
            (first1, last1, first2, last2, dst_first, dst_last, block_size)) {
      BOOST_CONTAINER_SEGMENTED_AUTO_UNROLL
      for(difference_type chunk = block_size; chunk; ) {
         --chunk;
         if(comp(*first2, *first1)) { *dst_first = *first2; ++first2; }
         else                       { *dst_first = *first1; ++first1; }
         ++dst_first;
      }
   }
   return segtrio<RAIter1, RAIter2, DstIter>(first1, first2, dst_first);
}

//Leaf: three non-segmented ranges
template <class Iter1, class Sent1, class Iter2, class Sent2, class DstIter, class DstSent,
          class Comp>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !seg_is_ra_iter_srcs_dst<Iter1, Sent1, Iter2, Sent2, DstIter>::value
   , segquartet<Iter1, Iter2, DstIter, bool> >::type
merge_bounded
   ( Iter1 first1, Sent1 last1, Iter2 first2, Sent2 last2
   , DstIter d_first, DstSent d_last, Comp comp
   , non_segmented_iterator_tag, non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   return (merge_dst_bounded_loop)
      (first1, last1, first2, last2, d_first, d_last, comp);
}

//Leaf: three random-access ranges. Blocks of elements are written with no end
//tests, then the loop writes the elements that remain.
template <class RAIter1, class RAIter2, class DstIter, class DstSent, class Comp>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_iter_srcs_dst<RAIter1, RAIter1, RAIter2, RAIter2, DstIter>::value
   , segquartet<RAIter1, RAIter2, DstIter, bool> >::type
merge_bounded
   ( RAIter1 first1, RAIter1 last1, RAIter2 first2, RAIter2 last2
   , DstIter d_first, DstSent d_last, Comp comp
   , non_segmented_iterator_tag, non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const segtrio<RAIter1, RAIter2, DstIter> r = (merge_blocks<32>)
      (first1, last1, first2, last2, d_first, d_last, comp);
   return (merge_dst_bounded_loop)
      (r.first, last1, r.second, last2, r.third, d_last, comp);
}

//Non-segmented input ranges, segmented output: walks the output segments
template <class Iter1, class Sent1, class Iter2, class Sent2, class SegDstIter,
          class DstSent, class Comp>
segquartet<Iter1, Iter2, SegDstIter, bool> merge_bounded
   ( Iter1 first1, Sent1 last1, Iter2 first2, Sent2 last2
   , SegDstIter d_first, DstSent d_last, Comp comp
   , non_segmented_iterator_tag, non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegDstIter>  traits_d;
   typedef typename traits_d::local_iterator      local_iterator_d;
   typedef typename traits_d::segment_iterator    segment_iterator_d;
   typedef typename segmented_iterator_traits<local_iterator_d>::is_segmented_iterator is_local_seg_d_t;
   typedef seg_dst_bound<traits_d, DstSent>       bound_d_t;
   typedef segquartet<Iter1, Iter2, local_iterator_d, bool>  local_result_t;
   typedef segquartet<Iter1, Iter2, SegDstIter, bool>        result_t;

   //With nothing to write, the segment of d_first can be singular (e.g. end() of an empty deque)
   {
      const bool src_done = first1 == last1 || first2 == last2;
      if(BOOST_UNLIKELY(src_done || d_first == d_last))
         return result_t(first1, first2, d_first, src_done);
   }

   segment_iterator_d sfirst = traits_d::segment(d_first);
   const typename bound_d_t::segment_type slast = bound_d_t::segment(d_last);
   local_iterator_d lb = traits_d::local(d_first);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_result_t r = (merge_bounded)
         ( first1, last1, first2, last2, lb, bound_d_t::local_end(sfirst, last_seg, d_last), comp
         , non_segmented_iterator_tag(), non_segmented_iterator_tag(), is_local_seg_d_t());
      first1 = r.first;
      first2 = r.second;
      //Stop on source exhaustion (fourth), not on "the segment did not fill":
      //when the output ends exactly on a segment boundary both hold at once,
      //and stepping sfirst would walk past the output. compose() handles a
      //local iterator on the segment end.
      if(last_seg || BOOST_UNLIKELY(r.fourth))
         return result_t(first1, first2, traits_d::compose(sfirst, r.third), r.fourth);
      ++sfirst;
      lb = traits_d::begin(sfirst);
   }
}

//Non-segmented first range, segmented second range: walks the segments of
//the second range until the first range or the output ends
template <class Iter1, class Sent1, class SegIter2, class DstIter, class DstSent,
          class Comp, class SegD>
segquartet<Iter1, SegIter2, DstIter, bool> merge_bounded
   ( Iter1 first1, Sent1 last1, SegIter2 first2, SegIter2 last2
   , DstIter d_first, DstSent d_last, Comp comp
   , non_segmented_iterator_tag, segmented_iterator_tag, SegD)
{
   typedef segmented_iterator_traits<SegIter2>    traits2;
   typedef typename traits2::local_iterator       local_iterator2;
   typedef typename traits2::segment_iterator     segment_iterator2;
   typedef typename segmented_iterator_traits<local_iterator2>::is_segmented_iterator is_local_seg2_t;
   typedef segquartet<Iter1, local_iterator2, DstIter, bool>  local_result_t;
   typedef segquartet<Iter1, SegIter2, DstIter, bool>         result_t;

   //With nothing to read, the segment of first2 can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(first1 == last1 || first2 == last2))
      return result_t(first1, first2, d_first, true);

   segment_iterator2       sfirst = traits2::segment(first2);
   const segment_iterator2 slast  = traits2::segment(last2);
   local_iterator2         lb     = traits2::local(first2);

   //A local range is consumed unless the first range or the output ends
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_iterator2 le = last_seg ? traits2::local(last2) : traits2::end(sfirst);
      {
         const local_result_t r = (merge_bounded)
            ( first1, last1, lb, le, d_first, d_last, comp
            , non_segmented_iterator_tag(), is_local_seg2_t(), SegD());
         first1  = r.first;
         d_first = r.third;
         if(last_seg || !r.fourth || first1 == last1)
            return result_t(first1, traits2::compose(sfirst, r.second), d_first, r.fourth);
      }

      for(++sfirst; sfirst != slast; ++sfirst) {
         const local_result_t r = (merge_bounded)
            ( first1, last1, traits2::begin(sfirst), traits2::end(sfirst), d_first, d_last, comp
            , non_segmented_iterator_tag(), is_local_seg2_t(), SegD());
         first1  = r.first;
         d_first = r.third;
         if(!r.fourth || first1 == last1)
            return result_t(first1, traits2::compose(sfirst, r.second), d_first, r.fourth);
      }

      lb = traits2::begin(sfirst);
   }
}

//Segmented first range: each local range is processed with the second range
//and the output, segmented or not, until the second range or the output ends
template <class SegIter1, class Iter2, class Sent2, class DstIter, class DstSent,
          class Comp, class Seg2, class SegD>
segquartet<SegIter1, Iter2, DstIter, bool> merge_bounded
   ( SegIter1 first1, SegIter1 last1, Iter2 first2, Sent2 last2
   , DstIter d_first, DstSent d_last, Comp comp
   , segmented_iterator_tag, Seg2, SegD)
{
   typedef segmented_iterator_traits<SegIter1>    traits;
   typedef typename traits::local_iterator        local_iterator;
   typedef typename traits::segment_iterator      segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef segquartet<local_iterator, Iter2, DstIter, bool>  local_result_t;
   typedef segquartet<SegIter1, Iter2, DstIter, bool>        result_t;

   if(BOOST_UNLIKELY(first1 == last1 || first2 == last2))
      return result_t(first1, first2, d_first, true);

   segment_iterator       sfirst = traits::segment(first1);
   const segment_iterator slast  = traits::segment(last1);
   local_iterator         lb     = traits::local(first1);

   //A local range is consumed unless the second range or the output ends
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last1) : traits::end(sfirst);
      {
         const local_result_t r = (merge_bounded)
            (lb, le, first2, last2, d_first, d_last, comp, is_local_seg_t(), Seg2(), SegD());
         first2  = r.second;
         d_first = r.third;
         if(last_seg || !r.fourth || first2 == last2)
            return result_t(traits::compose(sfirst, r.first), first2, d_first, r.fourth);
      }

      for(++sfirst; sfirst != slast; ++sfirst) {
         const local_result_t r = (merge_bounded)
            ( traits::begin(sfirst), traits::end(sfirst), first2, last2, d_first, d_last, comp
            , is_local_seg_t(), Seg2(), SegD());
         first2  = r.second;
         d_first = r.third;
         if(!r.fourth || first2 == last2)
            return result_t(traits::compose(sfirst, r.first), first2, d_first, r.fourth);
      }

      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter, class Comp>
inline OutIter segmented_merge
   (InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2, OutIter result, Comp comp)
{
   typedef detail_algo::sent_filter<InIter1, Sent1> sf1;
   typedef detail_algo::sent_filter<InIter2, Sent2> sf2;
   const segquartet<InIter1, InIter2, OutIter, bool> r = detail_algo::merge_bounded
      ( first1, last1, first2, last2, result, unreachable_sentinel_t(), comp
      , typename sf1::seg_t(), typename sf2::seg_t()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator());
   // Drain both source residues; at most one of these is non-empty.
   result = r.third;
   if(r.first != last1)
      result = (segmented_copy)(r.first, last1, result);
   return (r.second == last2) ? result : (segmented_copy)(r.second, last2, result);
}

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter>
inline OutIter segmented_merge
   (InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2, OutIter result)
{
   return boost::container::segmented_merge
      (first1, last1, first2, last2, result, detail_algo::segmented_default_less());
}

//! Merges [first1, last1) and [first2, last2) into
//! [dst_first, dst_last) until both sources end or the destination is full.
//! Returns the positions after the last processed element of both sources
//! and after the last written element. A call with the returned positions
//! and a new destination continues the merge.
//!
//! Note: \c dst_last must have the type of \c dst_first.
template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter, class Comp>
inline segtrio<InIter1, InIter2, OutIter> segmented_merge
   ( InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2
   , OutIter dst_first, OutIter dst_last, Comp comp)
{
   typedef detail_algo::sent_filter<InIter1, Sent1> sf1;
   typedef detail_algo::sent_filter<InIter2, Sent2> sf2;
   const segquartet<InIter1, InIter2, OutIter, bool> r = detail_algo::merge_bounded
      ( first1, last1, first2, last2, dst_first, dst_last, comp
      , typename sf1::seg_t(), typename sf2::seg_t()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator());
   //At most one source has elements left when the destination is not full.
   //When it is full, the copy writes no element.
   if(r.first != last1) {
      const std::pair<InIter1, OutIter> p = (segmented_copy)(r.first, last1, r.third, dst_last);
      return segtrio<InIter1, InIter2, OutIter>(p.first, r.second, p.second);
   }
   const std::pair<InIter2, OutIter> p = (segmented_copy)(r.second, last2, r.third, dst_last);
   return segtrio<InIter1, InIter2, OutIter>(r.first, p.first, p.second);
}

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter>
inline segtrio<InIter1, InIter2, OutIter> segmented_merge
   ( InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2
   , OutIter dst_first, OutIter dst_last)
{
   return boost::container::segmented_merge
      (first1, last1, first2, last2, dst_first, dst_last, detail_algo::segmented_default_less());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MERGE_HPP
