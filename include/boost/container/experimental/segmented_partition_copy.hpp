//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_PARTITION_COPY_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_PARTITION_COPY_HPP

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
#include <boost/container/detail/type_traits.hpp>
#include <cstddef>
#include <boost/intrusive/detail/minimal_pair_header.hpp>   //pair

namespace boost {
namespace container {

template <class InIter, class Sent, class OutIter1, class OutIter2, class Pred>
std::pair<OutIter1, OutIter2>
segmented_partition_copy(InIter first, Sent last, OutIter1 out_true, OutIter2 out_false, Pred pred);

template <class InIter, class Sent, class OutIter1, class OutIter2, class Pred>
segtrio<InIter, OutIter1, OutIter2> segmented_partition_copy
   ( InIter first, Sent last, OutIter1 t_first, OutIter1 t_last
   , OutIter2 f_first, OutIter2 f_last, Pred pred);

namespace detail_algo {

template <std::size_t BlockSize, class TIter, class FIter, class Diff>
BOOST_CONTAINER_FORCEINLINE bool partition_copy_room_enough
   (TIter t_first, TIter t_last, FIter f_first, FIter f_last, Diff avail)
{
   const Diff block_size = static_cast<Diff>(BlockSize);
   return avail >= block_size &&
      static_cast<Diff>(t_last - t_first) >= block_size &&
      static_cast<Diff>(f_last - f_first) >= block_size;
}

template <std::size_t BlockSize, class TIter, class FIter, class Diff>
BOOST_CONTAINER_FORCEINLINE bool partition_copy_room_enough
   (TIter, unreachable_sentinel_t, FIter f_first, FIter f_last, Diff avail)
{
   const Diff block_size = static_cast<Diff>(BlockSize);
   return avail >= block_size &&
      static_cast<Diff>(f_last - f_first) >= block_size;
}

template <std::size_t BlockSize, class TIter, class FIter, class Diff>
BOOST_CONTAINER_FORCEINLINE bool partition_copy_room_enough
   (TIter t_first, TIter t_last, FIter, unreachable_sentinel_t, Diff avail)
{
   const Diff block_size = static_cast<Diff>(BlockSize);
   return avail >= block_size &&
      static_cast<Diff>(t_last - t_first) >= block_size;
}

template <std::size_t BlockSize, class TIter, class FIter, class Diff>
BOOST_CONTAINER_FORCEINLINE bool partition_copy_room_enough
   (TIter, unreachable_sentinel_t, FIter, unreachable_sentinel_t, Diff avail)
{ return avail >= static_cast<Diff>(BlockSize); }

//Carry of the partition_copy workers: an element that was tested and could not
//be written because its output was full (*first, not yet incremented).
//0: no carry, 1: *first goes to out_true, 2: *first goes to out_false.

template <class SrcIter, class Sent, class TIter, class TSent, class FIter, class FSent,
          class Pred>
BOOST_CONTAINER_FORCEINLINE
segquartet<SrcIter, TIter, FIter, unsigned>
partition_copy_leaf
   (SrcIter first, Sent last, TIter t_first, TSent t_last, FIter f_first, FSent f_last,
    Pred pred, unsigned carry)
{
   // pred is applied exactly last - first times.  An element is tested first and
   // then the room of its output is checked: if that output is full, the leaf stops
   // and returns the element as a carry (fourth member).  The walker of that output
   // passes the carry back with its next range, and the element is written without
   // testing it again.  With unreachable_sentinel_t outputs the room tests fold
   // away, so the flat path is unchanged.
   typedef segquartet<SrcIter, TIter, FIter, unsigned> result_t;

   //With a carry and no room in its output, return at once: the walkers of a
   //segmented output start with an empty range
   if(carry == 1u) {
      if(BOOST_UNLIKELY(t_first == t_last))
         return result_t(first, t_first, f_first, carry);
      *t_first = *first;
      ++t_first;
      ++first;
      carry = 0u;
   }
   else if(carry == 2u) {
      if(BOOST_UNLIKELY(f_first == f_last))
         return result_t(first, t_first, f_first, carry);
      *f_first = *first;
      ++f_first;
      ++first;
      carry = 0u;
   }

   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(first != last) {
      if(pred(*first)) {
         if(BOOST_UNLIKELY(t_first == t_last)) {
            carry = 1u;
            break;
         }
         *t_first = *first;
         ++t_first;
      }
      else {
         if(BOOST_UNLIKELY(f_first == f_last)) {
            carry = 2u;
            break;
         }
         *f_first = *first;
         ++f_first;
      }
      ++first;
   }
   return result_t(first, t_first, f_first, carry);
}

// Random-access-source fast path (needs random-access outputs too).
// Two loops: both outputs have room for a full block; residual with
// per-write checks.  An unbounded output folds its capacity tests away via
// unreachable_sentinel_t.
template <class RASrcIter, class TIter, class TSent, class FIter, class FSent, class Pred>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < is_random_access_or_better_iterator<RASrcIter>::value
      && is_random_access_or_better_iterator<TIter>::value && is_random_access_or_better_iterator<FIter>::value
   , segquartet<RASrcIter, TIter, FIter, unsigned> >::type
partition_copy_leaf
   (RASrcIter first, RASrcIter last, TIter t_first, TSent t_last, FIter f_first, FSent f_last,
    Pred pred, unsigned carry)
{
   //Same carry contract as the generic leaf
   typedef typename iterator_traits<RASrcIter>::difference_type difference_type;
   typedef segquartet<RASrcIter, TIter, FIter, unsigned> result_t;
   const difference_type block_size = 16;

   //With a carry and no room in its output, return at once: the walkers of a
   //segmented output start with an empty range
   if(carry == 1u) {
      if(BOOST_UNLIKELY(t_first == t_last))
         return result_t(first, t_first, f_first, carry);
      *t_first = *first;
      ++t_first;
      ++first;
      carry = 0u;
   }
   else if(carry == 2u) {
      if(BOOST_UNLIKELY(f_first == f_last))
         return result_t(first, t_first, f_first, carry);
      *f_first = *first;
      ++f_first;
      ++first;
      carry = 0u;
   }
   difference_type n = last - first;

   //Avoid output checks if source and both outputs are big enough
   while((partition_copy_room_enough<16>)
            (t_first, t_last, f_first, f_last, n)) {
      n -= block_size;
      BOOST_CONTAINER_SEGMENTED_AUTO_UNROLL
      for(difference_type chunk = block_size; chunk; ) {
         --chunk;
         if(pred(*first)) {
            *t_first = *first;
            ++t_first;
         }
         else {
            *f_first = *first;
            ++f_first;
         }
         ++first;
      }
   }

   //n >= 0 here. An unsigned counter avoids a false GCC
   //-Waggressive-loop-optimizations warning
   std::size_t rem = static_cast<std::size_t>(n);
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(rem) {
      if(pred(*first)) {
         if(BOOST_UNLIKELY(t_first == t_last)) {
            carry = 1u;
            break;
         }
         *t_first = *first;
         ++t_first;
      }
      else {
         if(BOOST_UNLIKELY(f_first == f_last)) {
            carry = 2u;
            break;
         }
         *f_first = *first;
         ++f_first;
      }
      ++first;
      --rem;
   }
   return result_t(first, t_first, f_first, carry);
}

//////////////////////////////////////////////////////////////////////////////
// partition_copy_bounded: copies the elements of [first, last) to
// [t_first, t_last) or [f_first, f_last) until the source ends or the output
// of an element is full.  The three tags select the walker of the source, of
// out_true and of out_false.  The leaf takes three non-segmented ranges.  When
// t_last or f_last is unreachable_sentinel_t the room tests of that output are
// removed.  The fourth member of the result is the carry: it is not zero only
// if the output of *first is full.
//////////////////////////////////////////////////////////////////////////////

//Leaf: three non-segmented ranges
template <class SrcIter, class Sent, class TIter, class TSent, class FIter, class FSent,
          class Pred>
BOOST_CONTAINER_FORCEINLINE
segquartet<SrcIter, TIter, FIter, unsigned>
partition_copy_bounded
   ( SrcIter first, Sent last, TIter t_first, TSent t_last, FIter f_first, FSent f_last
   , Pred pred, unsigned carry
   , non_segmented_iterator_tag, non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   return (partition_copy_leaf)(first, last, t_first, t_last, f_first, f_last, pred, carry);
}

//Non-segmented source and out_true, segmented out_false: walks the out_false
//segments.  A false carry continues in the rest of the first segment, then in
//the next ones.  Any other stop (source ended, true carry) is returned to the
//caller.  The first local range is empty: the end of the first segment is
//computed only when an element must be written.  If nothing is written, the
//segment can be singular (e.g. begin() of an empty deque).
template <class SrcIter, class Sent, class TIter, class TSent, class SegFIter, class FSent,
          class Pred>
segquartet<SrcIter, TIter, SegFIter, unsigned>
partition_copy_bounded
   ( SrcIter first, Sent last, TIter t_first, TSent t_last, SegFIter f_first, FSent f_last
   , Pred pred, unsigned carry
   , non_segmented_iterator_tag, non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegFIter> ftr;
   typedef typename ftr::local_iterator        floc_t;
   typedef typename ftr::segment_iterator      fseg_t;
   typedef typename segmented_iterator_traits<floc_t>::is_segmented_iterator floc_seg_t;
   typedef seg_dst_bound<ftr, FSent>           fbound_t;
   typedef segquartet<SrcIter, TIter, SegFIter, unsigned> result_t;

   fseg_t fs = ftr::segment(f_first);
   const typename fbound_t::segment_type fslast = fbound_t::segment(f_last);
   floc_t fb = ftr::local(f_first);
   floc_t fe = fb;
   bool has_end = false;

   //One loop for all the ranges, so the leaf is inlined only once
   for(;;) {
      const segquartet<SrcIter, TIter, floc_t, unsigned> r = (partition_copy_bounded)
         ( first, last, t_first, t_last, fb, fe, pred, carry
         , non_segmented_iterator_tag(), non_segmented_iterator_tag(), floc_seg_t());
      first   = r.first;
      t_first = r.second;
      carry   = r.fourth;
      if(BOOST_LIKELY(carry != 2u))
         return result_t(first, t_first, ftr::compose(fs, r.third), carry);
      if(has_end) {
         if(fs == fslast)
            return result_t(first, t_first, ftr::compose(fs, r.third), carry);
         ++fs;
         fb = ftr::begin(fs);
      }
      has_end = true;
      fe = fbound_t::local_end(fs, fs == fslast, f_last);
   }
}

//Non-segmented source, segmented out_true: walks the out_true segments.
//out_false, segmented or not, goes to the next level.  A true carry continues
//in the rest of the first segment, then in the next ones.  Any other stop
//(source ended, false carry) is returned to the caller.  The first local range
//is empty, as in the out_false walker.
template <class SrcIter, class Sent, class SegTIter, class TSent, class FIter, class FSent,
          class Pred, class FTag>
segquartet<SrcIter, SegTIter, FIter, unsigned>
partition_copy_bounded
   ( SrcIter first, Sent last, SegTIter t_first, TSent t_last, FIter f_first, FSent f_last
   , Pred pred, unsigned carry
   , non_segmented_iterator_tag, segmented_iterator_tag, FTag)
{
   typedef segmented_iterator_traits<SegTIter> ttr;
   typedef typename ttr::local_iterator        tloc_t;
   typedef typename ttr::segment_iterator      tseg_t;
   typedef typename segmented_iterator_traits<tloc_t>::is_segmented_iterator tloc_seg_t;
   typedef seg_dst_bound<ttr, TSent>           tbound_t;
   typedef segquartet<SrcIter, SegTIter, FIter, unsigned> result_t;

   tseg_t ts = ttr::segment(t_first);
   const typename tbound_t::segment_type tslast = tbound_t::segment(t_last);
   tloc_t tb = ttr::local(t_first);
   tloc_t te = tb;
   bool has_end = false;

   //One loop for all the ranges, so the next level is inlined only once
   for(;;) {
      const segquartet<SrcIter, tloc_t, FIter, unsigned> r = (partition_copy_bounded)
         ( first, last, tb, te, f_first, f_last, pred, carry
         , non_segmented_iterator_tag(), tloc_seg_t(), FTag());
      first   = r.first;
      f_first = r.third;
      carry   = r.fourth;
      if(BOOST_LIKELY(carry != 1u))
         return result_t(first, ttr::compose(ts, r.second), f_first, carry);
      if(has_end) {
         if(ts == tslast)
            return result_t(first, ttr::compose(ts, r.second), f_first, carry);
         ++ts;
         tb = ttr::begin(ts);
      }
      has_end = true;
      te = tbound_t::local_end(ts, ts == tslast, t_last);
   }
}

//Segmented source: walks the source segments.  Each local range is copied to
//the outputs, segmented or not, until the output of an element is full.
//The callers never pass a carry with a segmented source.
template <class SegIter, class TIter, class TSent, class FIter, class FSent,
          class Pred, class TTag, class FTag>
segquartet<SegIter, TIter, FIter, unsigned>
partition_copy_bounded
   ( SegIter first, SegIter last, TIter t_first, TSent t_last, FIter f_first, FSent f_last
   , Pred pred, unsigned
   , segmented_iterator_tag, TTag, FTag)
{
   typedef segmented_iterator_traits<SegIter>  traits;
   typedef typename traits::local_iterator     local_iterator;
   typedef typename traits::segment_iterator   segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef segquartet<local_iterator, TIter, FIter, unsigned> local_result_t;
   typedef segquartet<SegIter, TIter, FIter, unsigned>        result_t;

   segment_iterator       sfirst = traits::segment(first);
   const segment_iterator slast  = traits::segment(last);
   local_iterator         lb     = traits::local(first);

   for(;;) {
      //Partial segments (first and last) share this call site
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last) : traits::end(sfirst);
      {
         const local_result_t r = (partition_copy_bounded)
            ( lb, le, t_first, t_last, f_first, f_last, pred, 0u
            , is_local_seg_t(), TTag(), FTag());
         t_first = r.second;
         f_first = r.third;
         if(last_seg || BOOST_UNLIKELY(r.fourth != 0u))
            return result_t(traits::compose(sfirst, r.first), t_first, f_first, r.fourth);
      }

      //Middle segments keep their own call site: begin/end both come from
      //sfirst, so the leaf can be specialised for full segments
      for(++sfirst; sfirst != slast; ++sfirst) {
         const local_result_t r = (partition_copy_bounded)
            ( traits::begin(sfirst), traits::end(sfirst), t_first, t_last, f_first, f_last, pred, 0u
            , is_local_seg_t(), TTag(), FTag());
         t_first = r.second;
         f_first = r.third;
         if(BOOST_UNLIKELY(r.fourth != 0u))
            return result_t(traits::compose(sfirst, r.first), t_first, f_first, r.fourth);
      }

      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo

//! Copies elements from [first, last) to one of two output ranges
//! depending on whether \c pred returns true or false.
//! Returns a pair of output iterators past the last elements written.
template <class InIter, class Sent, class OutIter1, class OutIter2, class Pred>
BOOST_CONTAINER_FORCEINLINE
std::pair<OutIter1, OutIter2>
segmented_partition_copy(InIter first, Sent last, OutIter1 out_true, OutIter2 out_false, Pred pred)
{
   typedef typename detail_algo::sent_filter<InIter, Sent>::seg_t seg_t;
   typedef typename segmented_iterator_traits<OutIter1>::is_segmented_iterator t_seg_t;
   typedef typename segmented_iterator_traits<OutIter2>::is_segmented_iterator f_seg_t;
   const segquartet<InIter, OutIter1, OutIter2, unsigned> r = detail_algo::partition_copy_bounded
      ( first, last, out_true, unreachable_sentinel_t(), out_false, unreachable_sentinel_t()
      , pred, 0u, seg_t(), t_seg_t(), f_seg_t());
   return std::pair<OutIter1, OutIter2>(r.second, r.third);
}

//! Copies the elements of [first, last) for which \c pred returns true to
//! [t_first, t_last) and the other elements to [f_first, f_last), until the
//! source ends or the output of an element is full. Returns the position in
//! the source of the first element that is not copied (last if all are
//! copied) and the positions after the last written element of both outputs.
//! When an output is full, the returned source position is the element that
//! must still be written, so a call with the returned positions and new
//! outputs continues the copy.
//!
//! Note: \c t_last must have the type of \c t_first and \c f_last the type of
//! \c f_first.
template <class InIter, class Sent, class OutIter1, class OutIter2, class Pred>
BOOST_CONTAINER_FORCEINLINE
segtrio<InIter, OutIter1, OutIter2> segmented_partition_copy
   ( InIter first, Sent last, OutIter1 t_first, OutIter1 t_last
   , OutIter2 f_first, OutIter2 f_last, Pred pred)
{
   typedef typename detail_algo::sent_filter<InIter, Sent>::seg_t seg_t;
   typedef typename segmented_iterator_traits<OutIter1>::is_segmented_iterator t_seg_t;
   typedef typename segmented_iterator_traits<OutIter2>::is_segmented_iterator f_seg_t;
   const segquartet<InIter, OutIter1, OutIter2, unsigned> r = detail_algo::partition_copy_bounded
      ( first, last, t_first, t_last, f_first, f_last, pred, 0u, seg_t(), t_seg_t(), f_seg_t());
   return segtrio<InIter, OutIter1, OutIter2>(r.first, r.second, r.third);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_PARTITION_COPY_HPP
