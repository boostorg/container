//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_SET_SYMMETRIC_DIFFERENCE_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_SET_SYMMETRIC_DIFFERENCE_HPP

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
OutIter segmented_set_symmetric_difference
   (InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2, OutIter result, Comp comp);

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter>
OutIter segmented_set_symmetric_difference
   (InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2, OutIter result);

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter, class Comp>
segtrio<InIter1, InIter2, OutIter> segmented_set_symmetric_difference
   ( InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2
   , OutIter dst_first, OutIter dst_last, Comp comp);

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter>
segtrio<InIter1, InIter2, OutIter> segmented_set_symmetric_difference
   ( InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2
   , OutIter dst_first, OutIter dst_last);

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// set_symmetric_difference_bounded: writes the elements that are in only one of the two
// sources into [dst_first, dst_last) until a source ends or
// the destination is full.  The three tags select the walker of the first
// source, of the second source and of the destination.  The leaves take three
// non-segmented ranges.  When dst_last is unreachable_sentinel_t the tests of
// a full destination are removed.  The elements left in the sources are not
// copied: the caller does that.
//
// carry: 1 if *first1 is less than *first2, 2 if *first2 is less than
// *first1, and that element must be written (compared by a previous call,
// which stopped because its destination was full).
// The fourth member of the result is the carry: it is not zero only if the
// destination is full.
//////////////////////////////////////////////////////////////////////////////

//Loop of the non-segmented destination. The random-access leaf also
//calls it for the elements that remain after the blocks.
template <class Iter1, class Sent1, class Iter2, class Sent2, class DstIter, class DstSent,
          class Comp>
BOOST_CONTAINER_FORCEINLINE segquartet<Iter1, Iter2, DstIter, unsigned>
set_symmetric_difference_bounded_loop
   (Iter1 first1, Sent1 last1, Iter2 first2, Sent2 last2,
    DstIter dst_first, DstSent dst_last, Comp comp, unsigned carry)
{
   //With a carry and no room, return at once: the walker of a segmented
   //destination starts with an empty range
   if(carry && BOOST_UNLIKELY(dst_first == dst_last))
      return segquartet<Iter1, Iter2, DstIter, unsigned>(first1, first2, dst_first, carry);
   if(carry == 1u) {
      *dst_first = *first1; ++first1; ++dst_first;
      carry = 0u;
   }
   else if(carry == 2u) {
      *dst_first = *first2; ++first2; ++dst_first;
      carry = 0u;
   }
   while(first1 != last1 && first2 != last2) {
      if (comp(*first1, *first2)) {
         if(BOOST_UNLIKELY(dst_first == dst_last)) {
            carry = 1u;
            break;
         }
         *dst_first = *first1;
         ++first1;
         ++dst_first;
      }
      else {
         if (comp(*first2, *first1)) {
            if(BOOST_UNLIKELY(dst_first == dst_last)) {
               carry = 2u;
               break;
            }
            *dst_first = *first2;
            ++dst_first;
         }
         else {
            ++first1;
         }
         ++first2;
      }
   }
   return segquartet<Iter1, Iter2, DstIter, unsigned>(first1, first2, dst_first, carry);
}

template <std::size_t BlockSize, class RAIter1, class RAIter2, class DstIter,
          class DstSent, class Comp>
BOOST_CONTAINER_FORCEINLINE segtrio<RAIter1, RAIter2, DstIter>
set_symmetric_difference_blocks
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
         if (comp(*first1, *first2)) {
            *dst_first = *first1;
            ++first1;
            ++dst_first;
         }
         else {
            if (comp(*first2, *first1)) {
               *dst_first = *first2;
               ++dst_first;
            }
            else {
               ++first1;
            }
            ++first2;
         }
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
   , segquartet<Iter1, Iter2, DstIter, unsigned> >::type
set_symmetric_difference_bounded
   ( Iter1 first1, Sent1 last1, Iter2 first2, Sent2 last2
   , DstIter dst_first, DstSent dst_last, Comp comp, unsigned carry
   , non_segmented_iterator_tag, non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   return (set_symmetric_difference_bounded_loop)
      (first1, last1, first2, last2, dst_first, dst_last, comp, carry);
}

//Leaf: three random-access ranges. Blocks of elements are processed with no
//end tests, then the loop processes the elements that remain.
template <class RAIter1, class RAIter2, class DstIter, class DstSent, class Comp>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_iter_srcs_dst<RAIter1, RAIter1, RAIter2, RAIter2, DstIter>::value
   , segquartet<RAIter1, RAIter2, DstIter, unsigned> >::type
set_symmetric_difference_bounded
   ( RAIter1 first1, RAIter1 last1, RAIter2 first2, RAIter2 last2
   , DstIter dst_first, DstSent dst_last, Comp comp, unsigned carry
   , non_segmented_iterator_tag, non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   //With a carry and no room, return at once: the walker of a segmented
   //destination starts with an empty range
   if(carry && BOOST_UNLIKELY(dst_first == dst_last))
      return segquartet<RAIter1, RAIter2, DstIter, unsigned>(first1, first2, dst_first, carry);
   if(carry == 1u) {
      *dst_first = *first1; ++first1; ++dst_first;
      carry = 0u;
   }
   else if(carry == 2u) {
      *dst_first = *first2; ++first2; ++dst_first;
      carry = 0u;
   }
   const segtrio<RAIter1, RAIter2, DstIter> r = (set_symmetric_difference_blocks<32>)
      (first1, last1, first2, last2, dst_first, dst_last, comp);
   return (set_symmetric_difference_bounded_loop)
      (r.first, last1, r.second, last2, r.third, dst_last, comp, 0u);
}

//Non-segmented sources, segmented destination: walks the destination
//segments.  The first local range is empty: the end of the first segment is
//computed only when an element must be written.  If nothing is written, the
//segment can be singular (e.g. begin() of an empty deque).
template <class Iter1, class Sent1, class Iter2, class Sent2, class SegDstIter,
          class DstSent, class Comp>
segquartet<Iter1, Iter2, SegDstIter, unsigned> set_symmetric_difference_bounded
   ( Iter1 first1, Sent1 last1, Iter2 first2, Sent2 last2
   , SegDstIter dst_first, DstSent dst_last, Comp comp, unsigned carry
   , non_segmented_iterator_tag, non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegDstIter>  dst_traits;
   typedef typename dst_traits::local_iterator    dst_local_iterator;
   typedef typename dst_traits::segment_iterator  dst_segment_iterator;
   typedef typename segmented_iterator_traits<dst_local_iterator>::is_segmented_iterator dst_is_local_seg_t;
   typedef seg_dst_bound<dst_traits, DstSent>     bound_t;
   typedef segquartet<Iter1, Iter2, dst_local_iterator, unsigned>  local_result_t;
   typedef segquartet<Iter1, Iter2, SegDstIter, unsigned>          result_t;

   dst_segment_iterator sfirst = dst_traits::segment(dst_first);
   const typename bound_t::segment_type slast = bound_t::segment(dst_last);
   dst_local_iterator db = dst_traits::local(dst_first);
   dst_local_iterator de = db;
   bool has_end = false;

   //One loop for all the ranges, so the leaf is inlined only once
   for(;;) {
      const local_result_t r = (set_symmetric_difference_bounded)
         ( first1, last1, first2, last2, db, de, comp, carry
         , non_segmented_iterator_tag(), non_segmented_iterator_tag(), dst_is_local_seg_t());
      first1 = r.first;
      first2 = r.second;
      carry  = r.fourth;
      //Without a carry the leaf stopped because a source is exhausted
      if(BOOST_LIKELY(!carry))
         return result_t(first1, first2, dst_traits::compose(sfirst, r.third), carry);
      //An element must be written: use the rest of the first segment, then the next ones
      if(has_end) {
         if(sfirst == slast)
            return result_t(first1, first2, dst_traits::compose(sfirst, r.third), carry);
         ++sfirst;
         db = dst_traits::begin(sfirst);
      }
      has_end = true;
      de = bound_t::local_end(sfirst, sfirst == slast, dst_last);
   }
}

//Non-segmented first source, segmented second source: walks the segments of
//the second source until the first source ends or the destination is full.
//The callers never pass a carry with a segmented source.
template <class Iter1, class Sent1, class SegIter2, class DstIter, class DstSent,
          class Comp, class SegD>
segquartet<Iter1, SegIter2, DstIter, unsigned> set_symmetric_difference_bounded
   ( Iter1 first1, Sent1 last1, SegIter2 first2, SegIter2 last2
   , DstIter dst_first, DstSent dst_last, Comp comp, unsigned
   , non_segmented_iterator_tag, segmented_iterator_tag, SegD)
{
   typedef segmented_iterator_traits<SegIter2>    traits2;
   typedef typename traits2::local_iterator       local_iterator2;
   typedef typename traits2::segment_iterator     segment_iterator2;
   typedef typename segmented_iterator_traits<local_iterator2>::is_segmented_iterator is_local_seg2_t;
   typedef segquartet<Iter1, local_iterator2, DstIter, unsigned>  local_result_t;
   typedef segquartet<Iter1, SegIter2, DstIter, unsigned>         result_t;

   //With nothing to read, the segment of first2 can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(first1 == last1 || first2 == last2))
      return result_t(first1, first2, dst_first, 0u);

   segment_iterator2       sfirst = traits2::segment(first2);
   const segment_iterator2 slast  = traits2::segment(last2);
   local_iterator2         lb     = traits2::local(first2);

   for(;;) {
      //Partial segments (first and last) share this call site
      const bool last_seg = sfirst == slast;
      const local_iterator2 le = last_seg ? traits2::local(last2) : traits2::end(sfirst);
      {
         const local_result_t r = (set_symmetric_difference_bounded)
            ( first1, last1, lb, le, dst_first, dst_last, comp, 0u
            , non_segmented_iterator_tag(), is_local_seg2_t(), SegD());
         first1    = r.first;
         dst_first = r.third;
         //Stop when the first source ends or the destination is full
         if(last_seg || BOOST_UNLIKELY(first1 == last1 || r.fourth))
            return result_t(first1, traits2::compose(sfirst, r.second), dst_first, r.fourth);
      }

      //Middle segments keep their own call site: begin/end both come from
      //sfirst, so the leaf can be specialised for full segments
      for(++sfirst; sfirst != slast; ++sfirst) {
         const local_result_t r = (set_symmetric_difference_bounded)
            ( first1, last1, traits2::begin(sfirst), traits2::end(sfirst), dst_first, dst_last, comp, 0u
            , non_segmented_iterator_tag(), is_local_seg2_t(), SegD());
         first1    = r.first;
         dst_first = r.third;
         if(BOOST_UNLIKELY(first1 == last1 || r.fourth))
            return result_t(first1, traits2::compose(sfirst, r.second), dst_first, r.fourth);
      }

      lb = traits2::begin(sfirst);
   }
}

//Segmented first source: walks its segments.  Each local range is processed
//with the second source and the destination, segmented or not, until the
//second source ends or the destination is full.
//The callers never pass a carry with a segmented source.
template <class SegIter1, class Iter2, class Sent2, class DstIter, class DstSent,
          class Comp, class Seg2, class SegD>
segquartet<SegIter1, Iter2, DstIter, unsigned> set_symmetric_difference_bounded
   ( SegIter1 first1, SegIter1 last1, Iter2 first2, Sent2 last2
   , DstIter dst_first, DstSent dst_last, Comp comp, unsigned
   , segmented_iterator_tag, Seg2, SegD)
{
   typedef segmented_iterator_traits<SegIter1>    traits;
   typedef typename traits::local_iterator        local_iterator;
   typedef typename traits::segment_iterator      segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef segquartet<local_iterator, Iter2, DstIter, unsigned>  local_result_t;
   typedef segquartet<SegIter1, Iter2, DstIter, unsigned>        result_t;

   //With nothing to read, the segment of first1 can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(first1 == last1 || first2 == last2))
      return result_t(first1, first2, dst_first, 0u);

   segment_iterator       sfirst = traits::segment(first1);
   const segment_iterator slast  = traits::segment(last1);
   local_iterator         lb     = traits::local(first1);

   for(;;) {
      //Partial segments (first and last) share this call site
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last1) : traits::end(sfirst);
      {
         const local_result_t r = (set_symmetric_difference_bounded)
            ( lb, le, first2, last2, dst_first, dst_last, comp, 0u
            , is_local_seg_t(), Seg2(), SegD());
         first2    = r.second;
         dst_first = r.third;
         //Stop when the second source ends or the destination is full
         if(last_seg || BOOST_UNLIKELY(first2 == last2 || r.fourth))
            return result_t(traits::compose(sfirst, r.first), first2, dst_first, r.fourth);
      }

      //Middle segments keep their own call site: begin/end both come from
      //sfirst, so the leaf can be specialised for full segments
      for(++sfirst; sfirst != slast; ++sfirst) {
         const local_result_t r = (set_symmetric_difference_bounded)
            ( traits::begin(sfirst), traits::end(sfirst), first2, last2, dst_first, dst_last, comp, 0u
            , is_local_seg_t(), Seg2(), SegD());
         first2    = r.second;
         dst_first = r.third;
         if(BOOST_UNLIKELY(first2 == last2 || r.fourth))
            return result_t(traits::compose(sfirst, r.first), first2, dst_first, r.fourth);
      }

      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter, class Comp>
inline OutIter segmented_set_symmetric_difference
   (InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2, OutIter result, Comp comp)
{
   typedef detail_algo::sent_filter<InIter1, Sent1> sf1;
   typedef detail_algo::sent_filter<InIter2, Sent2> sf2;
   const segquartet<InIter1, InIter2, OutIter, unsigned> r = detail_algo::set_symmetric_difference_bounded
      ( first1, last1, first2, last2, result, unreachable_sentinel_t(), comp, 0u
      , typename sf1::seg_t(), typename sf2::seg_t()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator());
   // Drain both source residues; at most one of these is non-empty.
   result = r.third;
   if(r.first != last1)
      result = (segmented_copy)(r.first, last1, result);
   return (r.second == last2) ? result : (segmented_copy)(r.second, last2, result);
}

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter>
inline OutIter segmented_set_symmetric_difference
   (InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2, OutIter result)
{
   return boost::container::segmented_set_symmetric_difference
      (first1, last1, first2, last2, result, detail_algo::segmented_default_less());
}

//! Writes the elements that are in only one of [first1, last1) and
//! [first2, last2) into [dst_first, dst_last) until the result ends or the
//! destination is full. Returns the positions after the last processed
//! element of both sources and after the last written element. A call with
//! the returned positions and a new destination continues the result.
//!
//! Note: \c dst_last must have the type of \c dst_first.
template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter, class Comp>
inline segtrio<InIter1, InIter2, OutIter> segmented_set_symmetric_difference
   ( InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2
   , OutIter dst_first, OutIter dst_last, Comp comp)
{
   typedef detail_algo::sent_filter<InIter1, Sent1> sf1;
   typedef detail_algo::sent_filter<InIter2, Sent2> sf2;
   const segquartet<InIter1, InIter2, OutIter, unsigned> r = detail_algo::set_symmetric_difference_bounded
      ( first1, last1, first2, last2, dst_first, dst_last, comp, 0u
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
inline segtrio<InIter1, InIter2, OutIter> segmented_set_symmetric_difference
   ( InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2
   , OutIter dst_first, OutIter dst_last)
{
   return boost::container::segmented_set_symmetric_difference
      (first1, last1, first2, last2, dst_first, dst_last, detail_algo::segmented_default_less());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_SET_SYMMETRIC_DIFFERENCE_HPP
