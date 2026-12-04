//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_LEXICOGRAPHICAL_COMPARE_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_LEXICOGRAPHICAL_COMPARE_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/experimental/segmented_mismatch.hpp>
#include <boost/container/detail/iterators.hpp>
#include <boost/container/detail/memtransfer.hpp>
#include <boost/container/detail/mpl.hpp>

namespace boost {
namespace container {

template <class InpIter1, class Sent1, class InpIter2, class Sent2, class Compare>
bool segmented_lexicographical_compare(InpIter1 first1, Sent1 last1, InpIter2 first2, Sent2 last2, Compare comp);

template <class InpIter1, class Sent1, class InpIter2, class Sent2>
bool segmented_lexicographical_compare(InpIter1 first1, Sent1 last1, InpIter2 first2, Sent2 last2);

namespace detail_algo {

//Result of a leaf: an element of range 1 is less than its pair in range 2,
//an element of range 2 is less than its pair in range 1, or no difference.
static const int seg_lex_less    = -1;
static const int seg_lex_greater =  1;
static const int seg_lex_none    =  0;

//////////////////////////////////////////////////////////////////////////////
// Leaf for random-access ranges: compares n elements of each range.
// With the default operator< and contiguous elements of the same type that
// are ordered as their bytes, memcmp compares them.
//////////////////////////////////////////////////////////////////////////////

template <class It1, class It2, class Compare>
struct seg_lex_use_memcmp
{
   static const bool value = dtl::is_same<Compare, segmented_default_less>::value
      && dtl::is_memcmp_lexicographically_comparable<It1, It2>::value;
};

template <class RAIt1, class RAIt2, class Compare>
BOOST_CONTAINER_FORCEINLINE int segmented_lex_leaf_n
   (RAIt1 first1, RAIt2 first2, std::size_t n, Compare &comp, dtl::false_)
{
   for(; n; --n, ++first1, (void)++first2) {
      if(comp(*first1, *first2))
         return seg_lex_less;
      if(comp(*first2, *first1))
         return seg_lex_greater;
   }
   return seg_lex_none;
}

template <class RAIt1, class RAIt2, class Compare>
BOOST_CONTAINER_FORCEINLINE int segmented_lex_leaf_n
   (RAIt1 first1, RAIt2 first2, std::size_t n, Compare &, dtl::true_)
{
   const int r = dtl::memcmp_n(first1, first2, n);
   return r < 0 ? seg_lex_less : (r > 0 ? seg_lex_greater : seg_lex_none);
}

template <class RAIt1, class RAIt2, class Compare>
BOOST_CONTAINER_FORCEINLINE int segmented_lex_leaf_n
   (RAIt1 first1, RAIt2 first2, std::size_t n, Compare &comp)
{
   return (segmented_lex_leaf_n)
      (first1, first2, n, comp, dtl::bool_<seg_lex_use_memcmp<RAIt1, RAIt2, Compare>::value>());
}

//////////////////////////////////////////////////////////////////////////////
// Path selection:
//
//    seg_lex_path_double : both ranges segmented, with one level of
//                          random-access non-segmented local iterators
//    seg_lex_path_flat   : both ranges non-segmented and random-access
//    seg_lex_path_walk   : all other ranges, and ranges closed by sentinels
//////////////////////////////////////////////////////////////////////////////

static const int seg_lex_path_walk   = 0;
static const int seg_lex_path_flat   = 1;
static const int seg_lex_path_double = 2;

template <class It, bool IsSeg = segmented_iterator_traits<It>::is_segmented_iterator::value>
struct seg_lex_level
{
   //Non-segmented: 1 if random-access, else 0
   static const int value = seg_is_ra_iterator<It>::value ? 1 : 0;
};

template <class It>
struct seg_lex_level<It, true>
{
   typedef typename segmented_iterator_traits<It>::local_iterator local_t;
   //Segmented: 2 if the local iterator is non-segmented and random-access, else 0
   static const int value = seg_lex_level<local_t>::value == 1 ? 2 : 0;
};

template <class It1, class Sent1, class It2, class Sent2>
struct seg_lex_path
{
   static const int value = seg_lex_path_walk;
};

template <class It1, class It2>
struct seg_lex_path<It1, It1, It2, It2>
{
   static const int value = seg_lex_level<It1>::value == seg_lex_level<It2>::value
      ? seg_lex_level<It1>::value : seg_lex_path_walk;
};

//////////////////////////////////////////////////////////////////////////////
// Walk: segmented_mismatch with a predicate that is true for equivalent
// elements and records which element is less when they are not equivalent.
//////////////////////////////////////////////////////////////////////////////

template <class Compare>
struct segmented_lex_equiv
{
   Compare comp_;
   int    *state_;

   BOOST_CONTAINER_FORCEINLINE segmented_lex_equiv(Compare &comp, int &state)
      : comp_(comp), state_(&state)
   {}

   template <class T, class U>
   BOOST_CONTAINER_FORCEINLINE bool operator()(const T &a, const U &b)
   {
      if(comp_(a, b)) {
         *state_ = seg_lex_less;
         return false;
      }
      if(comp_(b, a)) {
         *state_ = seg_lex_greater;
         return false;
      }
      return true;
   }
};

template <class InpIter1, class Sent1, class InpIter2, class Sent2, class Compare>
BOOST_CONTAINER_FORCEINLINE bool segmented_lex_select
   (InpIter1 first1, Sent1 last1, InpIter2 first2, Sent2 last2, Compare &comp
   , dtl::integral_constant<int, seg_lex_path_walk>)
{
   typedef segmented_iterator_traits<InpIter1> traits;
   int state = seg_lex_none;
   const segduo<InpIter1, InpIter2> r = (segmented_mismatch_bounded_dispatch)
      ( first1, last1, first2, last2, segmented_lex_equiv<Compare>(comp, state)
      , typename traits::is_segmented_iterator()
      , typename iterator_traits<InpIter1>::iterator_category());
   //No difference in the common part: range 1 is less only if range 2 has
   //elements left.
   return state != seg_lex_none ? state == seg_lex_less : r.second != last2;
}

template <class RAIter1, class RAIter2, class Compare>
BOOST_CONTAINER_FORCEINLINE bool segmented_lex_select
   (RAIter1 first1, RAIter1 last1, RAIter2 first2, RAIter2 last2, Compare &comp
   , dtl::integral_constant<int, seg_lex_path_flat>)
{
   const std::size_t n = std::size_t((seg_ra_count)(first1, last1, first2, last2));
   const int r = (segmented_lex_leaf_n)(first1, first2, n, comp);
   return r != seg_lex_none ? r == seg_lex_less : n != std::size_t(last2 - first2);
}

//Double walk: one flat loop takes, in each step, the longest part that is
//contiguous in both ranges and compares it with the leaf. This is faster
//than the general walk, which nests the segment loop of range 2 in the
//segment loop of range 1.
template <class It1, class It2, class Compare>
bool segmented_lex_select
   (It1 first1, It1 last1, It2 first2, It2 last2, Compare &comp
   , dtl::integral_constant<int, seg_lex_path_double>)
{
   typedef segmented_iterator_traits<It1>       traits1;
   typedef segmented_iterator_traits<It2>       traits2;
   typedef seg_dst_bound<traits1, It1>          bound1;
   typedef seg_dst_bound<traits2, It2>          bound2;
   typedef typename traits1::segment_iterator   segment1_t;
   typedef typename traits2::segment_iterator   segment2_t;
   typedef typename traits1::local_iterator     local1_t;
   typedef typename traits2::local_iterator     local2_t;

   if(first1 == last1)
      return first2 != last2;
   if(first2 == last2)
      return false;

   segment1_t       s1  = traits1::segment(first1);
   const segment1_t ls1 = bound1::last_segment(last1);
   local1_t         p1  = traits1::local(first1);
   local1_t         e1  = bound1::local_end(s1, s1 == ls1, last1);

   segment2_t       s2  = traits2::segment(first2);
   const segment2_t ls2 = bound2::last_segment(last2);
   local2_t         p2  = traits2::local(first2);
   local2_t         e2  = bound2::local_end(s2, s2 == ls2, last2);

   for(;;) {
      const typename iterator_traits<local1_t>::difference_type n = (seg_ra_count)(p1, e1, p2, e2);
      const int r = (segmented_lex_leaf_n)(p1, p2, std::size_t(n), comp);
      if(r != seg_lex_none)
         return r == seg_lex_less;
      p1 += n;
      p2 += typename iterator_traits<local2_t>::difference_type(n);
      if(p1 == e1) {
         //Range 1 consumed: it is less only if range 2 has elements left
         if(s1 == ls1)
            return traits2::compose(s2, p2) != last2;
         ++s1;
         p1 = traits1::begin(s1);
         e1 = bound1::local_end(s1, s1 == ls1, last1);
      }
      if(p2 == e2) {
         //Range 2 consumed and range 1 not
         if(s2 == ls2)
            return false;
         ++s2;
         p2 = traits2::begin(s2);
         e2 = bound2::local_end(s2, s2 == ls2, last2);
      }
   }
}

} // namespace detail_algo

//! Returns true if [first1, last1) is lexicographically less than
//! [first2, last2) when the elements are compared with \c comp.
//! Calls \c comp at most 2 * min(last1 - first1, last2 - first2) times.
//! Exploits segmentation on both ranges.
template <class InpIter1, class Sent1, class InpIter2, class Sent2, class Compare>
BOOST_CONTAINER_FORCEINLINE
bool segmented_lexicographical_compare(InpIter1 first1, Sent1 last1, InpIter2 first2, Sent2 last2, Compare comp)
{
   return detail_algo::segmented_lex_select
      ( first1, last1, first2, last2, comp
      , dtl::integral_constant<int, detail_algo::seg_lex_path<InpIter1, Sent1, InpIter2, Sent2>::value>());
}

//! Returns true if [first1, last1) is lexicographically less than
//! [first2, last2) when the elements are compared with \c operator<.
//! Exploits segmentation on both ranges.
template <class InpIter1, class Sent1, class InpIter2, class Sent2>
BOOST_CONTAINER_FORCEINLINE
bool segmented_lexicographical_compare(InpIter1 first1, Sent1 last1, InpIter2 first2, Sent2 last2)
{
   return boost::container::segmented_lexicographical_compare
      (first1, last1, first2, last2, detail_algo::segmented_default_less());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_LEXICOGRAPHICAL_COMPARE_HPP
