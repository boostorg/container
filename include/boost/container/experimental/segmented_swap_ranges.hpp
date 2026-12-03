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
#include <boost/container/detail/memtransfer.hpp>
#include <boost/container/detail/type_traits.hpp>
#include <boost/move/adl_move_swap.hpp>
#include <boost/move/utility_core.hpp>
#include <boost/move/detail/iterator_to_raw_pointer.hpp>
#include <cstddef>
#include <utility>

namespace boost {
namespace container {

template <class FwdIt1, class Sent, class FwdIt2>
FwdIt2 segmented_swap_ranges(FwdIt1 first1, Sent last1, FwdIt2 first2);

template <class FwdIt1, class Sent, class FwdIt2>
std::pair<FwdIt1, FwdIt2> segmented_swap_ranges(FwdIt1 first1, Sent last1, FwdIt2 first2, FwdIt2 last2);

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// Tag passed through the layers:
// 
// - seg_adl_swap_t (e.g. segmented_swap_ranges): each pair is swapped as
//   boost::adl_move_swap does, so a type with a swap function found by ADL
//   is excluded. For the other types adl_move_swap does the same three moves.
//
// - seg_move_swap_t (e.g. segmented_rotate): the algorithm needs only moves.
//////////////////////////////////////////////////////////////////////////////

struct seg_adl_swap_t {};
struct seg_move_swap_t {};

//True when the leaf can swap [It1, It1 + n) and [It2, It2 + n) efficiently
//with seg_restrict_swap_n
template <class It1, class It2, class SwapTag>
struct seg_is_restrict_swappable
{
   typedef typename iterator_traits<It1>::value_type value_type;
   static const bool value = dtl::are_contiguous_and_same<It1, It2>::value
      && dtl::is_trivially_move_constructible<value_type>::value
      && dtl::is_trivially_move_assignable<value_type>::value
      && dtl::is_trivially_destructible<value_type>::value
      && (dtl::is_same<SwapTag, seg_move_swap_t>::value || !dtl::is_adl_swappable<value_type>::value);
};

//Swaps [a, a + n) and [b, b + n), which do not overlap. The parameters are
//restrict (ranges that do not overlap), so compilers can vectorize the loop.
//Some compilers ignore restrict on local variables, so they must be function parameters.
template <class T>
BOOST_CONTAINER_FORCEINLINE void seg_restrict_swap_n
   (T *BOOST_RESTRICT a, T *BOOST_RESTRICT b, std::size_t n)
{
   for(std::size_t i = 0; i != n; ++i) {
      T tmp(boost::move(a[i]));
      a[i] = boost::move(b[i]);
      b[i] = boost::move(tmp);
   }
}

//////////////////////////////////////////////////////////////////////////////
// segmented_swap_ranges_bounded swaps [first1, last1) with [first2, last2)
// until one of the ranges ends and returns the end positions in both ranges.
// last2 is unreachable_sentinel_t when the second range has no bound. Seg1
// and Seg2 tell if the ranges are segmented (Seg1 is non_segmented_iterator_tag
// when last1 is a sentinel) and Cat1 is the category of the first range:
// - Segmented first range: walks its segments.
// - Non-segmented first range, segmented second range: walks the segments of
//   the second range.
// - Two non-segmented ranges: the leaves.
//////////////////////////////////////////////////////////////////////////////

//Leaf: non-segmented ranges
template <class It1, class Sent1, class It2, class Sent2, class Cat1, class SwapTag>
BOOST_CONTAINER_FORCEINLINE segduo<It1, It2> segmented_swap_ranges_bounded
   ( It1 first1, Sent1 last1, It2 first2, Sent2 last2
   , non_segmented_iterator_tag, non_segmented_iterator_tag, Cat1, SwapTag)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(; first1 != last1; ++first1) {
      if(BOOST_UNLIKELY(first2 == last2))
         goto out_path;
      boost::adl_move_swap(*first1, *first2);
      ++first2;
   }
   out_path:
   return segduo<It1, It2>(first1, first2);
}

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//Leaf: random-access ranges, when seg_is_restrict_swappable is true (memcpy-able types)
template <class RAIt1, class RAIt2, class Sent2, class SwapTag>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_restrict_swappable<RAIt1, RAIt2, SwapTag>::value
   , segduo<RAIt1, RAIt2> >::type
segmented_swap_ranges_bounded
   ( RAIt1 first1, RAIt1 last1, RAIt2 first2, Sent2 last2
   , const non_segmented_iterator_tag &, const non_segmented_iterator_tag &
   , const std::random_access_iterator_tag &, SwapTag)
{
   typedef typename iterator_traits<RAIt1>::difference_type difference_type1;
   typedef typename iterator_traits<RAIt2>::difference_type difference_type2;
   const std::size_t n = std::size_t((seg_ra_count)(first1, last1, first2, last2));
   //Avoid converting past-the-end iterators (debug checks might assert in operator->)
   if(BOOST_LIKELY(n != 0u)) {
      (seg_restrict_swap_n)( boost::movelib::iterator_to_raw_pointer(first1)
                           , boost::movelib::iterator_to_raw_pointer(first2), n);
   }
   return segduo<RAIt1, RAIt2>(first1 + difference_type1(n), first2 + difference_type2(n));
}

//Leaf: random-access ranges, when seg_is_restrict_swappable is false
template <class RAIt1, class RAIt2, class Sent2, class SwapTag>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_iterator<RAIt2>::value &&
     !seg_is_restrict_swappable<RAIt1, RAIt2, SwapTag>::value
   , segduo<RAIt1, RAIt2> >::type
segmented_swap_ranges_bounded
   ( RAIt1 first1, RAIt1 last1, RAIt2 first2, Sent2 last2
   , const non_segmented_iterator_tag &, const non_segmented_iterator_tag &
   , const std::random_access_iterator_tag &, SwapTag)
{
   return (segmented_swap_ranges_bounded)
      ( first1, first1 + (seg_ra_count)(first1, last1, first2, last2), first2, unreachable_sentinel_t()
      , non_segmented_iterator_tag(), non_segmented_iterator_tag(), std::forward_iterator_tag(), SwapTag());
}

#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//Non-segmented first range, segmented second range
template <class It1, class Sent1, class SegIt2, class Sent2, class Cat1, class SwapTag>
BOOST_CONTAINER_FORCEINLINE segduo<It1, SegIt2> segmented_swap_ranges_bounded
   ( It1 first1, Sent1 last1, SegIt2 first2, Sent2 last2
   , non_segmented_iterator_tag, segmented_iterator_tag, Cat1, SwapTag)
{
   typedef segmented_iterator_traits<SegIt2>     traits2;
   typedef typename traits2::local_iterator      local_iterator2;
   typedef typename traits2::segment_iterator    segment_iterator2;
   typedef typename segmented_iterator_traits<local_iterator2>::is_segmented_iterator is_local_seg2_t;

   if(BOOST_UNLIKELY(first1 == last1))
      return segduo<It1, SegIt2>(first1, first2);

   segment_iterator2 sfirst = traits2::segment(first2);
   typedef seg_dst_bound<traits2, Sent2>         bound2_t;
   const typename bound2_t::segment_type slast = bound2_t::last_segment(last2);

   local_iterator2 lb = traits2::local(first2);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool last_seg = sfirst == slast;
      const segduo<It1, local_iterator2> r = (segmented_swap_ranges_bounded)
         ( first1, last1, lb, bound2_t::local_end(sfirst, last_seg, last2)
         , non_segmented_iterator_tag(), is_local_seg2_t(), Cat1(), SwapTag());
      first1 = r.first;
      if(last_seg || BOOST_UNLIKELY(first1 == last1))
         return segduo<It1, SegIt2>(first1, traits2::compose(sfirst, r.second));
      ++sfirst;
      lb = traits2::begin(sfirst);
   }
}

//Segmented first range: each local range is swapped with the second range,
//segmented or not
template <class SegIt1, class It2, class Sent2, class Seg2, class Cat1, class SwapTag>
segduo<SegIt1, It2> segmented_swap_ranges_bounded
   ( SegIt1 first1, SegIt1 last1, It2 first2, Sent2 last2
   , segmented_iterator_tag, Seg2, Cat1, SwapTag)
{
   typedef segmented_iterator_traits<SegIt1>     traits;
   typedef typename traits::local_iterator       local_iterator;
   typedef typename traits::segment_iterator     segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef typename iterator_traits<local_iterator>::iterator_category local_cat_t;

   segment_iterator       sfirst = traits::segment(first1);
   const segment_iterator slast  = traits::segment(last1);
   local_iterator         lb     = traits::local(first1);

   //A local range is consumed unless the second range ends
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last1) : traits::end(sfirst);
      {
         const segduo<local_iterator, It2> r = (segmented_swap_ranges_bounded)
            (lb, le, first2, last2, is_local_seg_t(), Seg2(), local_cat_t(), SwapTag());
         first2 = r.second;
         if(last_seg || first2 == last2)
            return segduo<SegIt1, It2>(traits::compose(sfirst, r.first), first2);
      }

      for(++sfirst; sfirst != slast; ++sfirst) {
         const segduo<local_iterator, It2> r = (segmented_swap_ranges_bounded)
            (traits::begin(sfirst), traits::end(sfirst), first2, last2, is_local_seg_t(), Seg2(), local_cat_t(), SwapTag());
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
   typedef detail_algo::sent_filter<FwdIt1, Sent> filter1_t;
   typedef typename segmented_iterator_traits<FwdIt2>::is_segmented_iterator is_seg2_t;
   return detail_algo::segmented_swap_ranges_bounded
      ( first1, last1, first2, unreachable_sentinel_t(), typename filter1_t::seg_t(), is_seg2_t()
      , typename filter1_t::cat_t(), detail_algo::seg_adl_swap_t()).second;
}

//! Swaps the elements of [first1, last1) with the elements of
//! [first2, last2) until one of the ranges ends:
//! min(distance(first1, last1), distance(first2, last2)) pairs are swapped.
//! Returns the positions after the last swapped element in both ranges. The
//! ranges must not overlap.
//! Segmentation is exploited on both ranges, and contiguous ranges use the
//! same loop on raw pointers as the overload with no bound.
//!
//! Note: \c last2 must have the type of \c first2: the end of a segmented
//! second range gives the last segment.
template <class FwdIt1, class Sent, class FwdIt2>
BOOST_CONTAINER_FORCEINLINE
std::pair<FwdIt1, FwdIt2> segmented_swap_ranges(FwdIt1 first1, Sent last1, FwdIt2 first2, FwdIt2 last2)
{
   typedef detail_algo::sent_filter<FwdIt1, Sent> filter1_t;
   typedef typename segmented_iterator_traits<FwdIt2>::is_segmented_iterator is_seg2_t;
   const segduo<FwdIt1, FwdIt2> r = detail_algo::segmented_swap_ranges_bounded
      ( first1, last1, first2, last2, typename filter1_t::seg_t(), is_seg2_t()
      , typename filter1_t::cat_t(), detail_algo::seg_adl_swap_t());
   return std::pair<FwdIt1, FwdIt2>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_SWAP_RANGES_HPP
