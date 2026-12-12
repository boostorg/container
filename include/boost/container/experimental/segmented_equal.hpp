//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_EQUAL_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_EQUAL_HPP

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
#include <boost/container/detail/mpl.hpp>
#include <boost/container/detail/type_traits.hpp>

namespace boost {
namespace container {

template <class InpIter1, class Sent, class InpIter2, class BinaryPred>
bool segmented_equal(InpIter1 first1, Sent last1, InpIter2 first2, BinaryPred pred);

template <class InpIter1, class Sent, class InpIter2>
bool segmented_equal(InpIter1 first1, Sent last1, InpIter2 first2);

template <class InpIter1, class Sent1, class InpIter2, class Sent2, class BinaryPred>
bool segmented_equal(InpIter1 first1, Sent1 last1, InpIter2 first2, Sent2 last2, BinaryPred pred);

template <class InpIter1, class Sent1, class InpIter2>
bool segmented_equal(InpIter1 first1, Sent1 last1, InpIter2 first2, InpIter2 last2);

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// Two-range entry point, selected at compile time on whether both ranges are
// sized.  "Sized" here means each range is closed by an iterator of its own
// type (not a sentinel) whose category is random access, so that last - first
// is a constant-time expression.
//
// Segmented random-access iterators qualify: bc::deque's operator- is block
// arithmetic, a handful of instructions, which is cheaper than the segment
// decomposition the walk itself would have to do before comparing anything.
//
// The sized form answers unequal lengths without applying the predicate once,
// which is the whole point of the four-argument overload; when the lengths do
// match it drops the iter2 bound entirely and reuses the unbounded walk, so
// the common equal-length case costs the same as the three-argument call.
//////////////////////////////////////////////////////////////////////////////

template <class Iter1, class Sent1, class Iter2, class Sent2>
struct segmented_equal_is_sized
{
   static const bool value =
      dtl::is_same<Iter1, Sent1>::value && dtl::is_same<Iter2, Sent2>::value
      && is_random_access_or_better_iterator<Iter1>::value && is_random_access_or_better_iterator<Iter2>::value;
   typedef dtl::bool_<value> type;
};

template <class RAIter1, class RAIter2, class BinaryPred>
BOOST_CONTAINER_FORCEINLINE bool segmented_equal_sized_dispatch
   (RAIter1 first1, RAIter1 last1, RAIter2 first2, RAIter2 last2, BinaryPred pred, dtl::true_)
{
   typedef typename iterator_traits<RAIter1>::difference_type difference_type;
   typedef segmented_iterator_traits<RAIter1>                 traits;

   typedef segmented_iterator_traits<RAIter2>                 traits2;

   if((last1 - first1) != difference_type(last2 - first2))
      return false;

   return (segmented_mismatch_bounded)
      ( first1, last1, first2, unreachable_sentinel_t(), pred
      , typename traits::is_segmented_iterator(), typename traits2::is_segmented_iterator()).first == last1;
}

template <class InpIter1, class Sent1, class InpIter2, class Sent2, class BinaryPred>
BOOST_CONTAINER_FORCEINLINE bool segmented_equal_sized_dispatch
   (InpIter1 first1, Sent1 last1, InpIter2 first2, Sent2 last2, BinaryPred pred, dtl::false_)
{
   const segtrio<InpIter1, InpIter2, bool> r = (segmented_mismatch_bounded)
      ( first1, last1, first2, last2, pred
      , typename sent_filter<InpIter1, Sent1>::seg_t(), typename sent_filter<InpIter2, Sent2>::seg_t());
   return r.first == last1 && r.second == last2;
}

} // namespace detail_algo

//! Returns \c true if elements in [first1, last1) are equal to the
//! range starting at \c first2 according to \c pred.
//! Exploits segmentation on both ranges.
template <class InpIter1, class Sent, class InpIter2, class BinaryPred>
BOOST_CONTAINER_FORCEINLINE
bool segmented_equal(InpIter1 first1, Sent last1, InpIter2 first2, BinaryPred pred)
{
   typedef segmented_iterator_traits<InpIter2> traits2;
   return detail_algo::segmented_mismatch_bounded
      ( first1, last1, first2, unreachable_sentinel_t(), pred
      , typename detail_algo::sent_filter<InpIter1, Sent>::seg_t()
      , typename traits2::is_segmented_iterator()).first == last1;
}

//! Returns \c true if elements in [first1, last1) are equal to the
//! range starting at \c first2. Exploits segmentation on both ranges.
template <class InpIter1, class Sent, class InpIter2>
BOOST_CONTAINER_FORCEINLINE
bool segmented_equal(InpIter1 first1, Sent last1, InpIter2 first2)
{
   return boost::container::segmented_equal
      (first1, last1, first2, detail_algo::segmented_memcmp_equal_to());
}

//! Returns \c true if [first1, last1) and [first2, last2) have the same
//! length and every pair of corresponding elements satisfies \c pred.
//! Ranges of different lengths compare unequal.
//! Exploits segmentation on both ranges.
//!
//! When both ranges are closed by a random-access iterator of their own type
//! the two lengths are compared first, so unequal lengths are reported
//! without applying \c pred at all.  Otherwise \c pred is applied at most
//! \c min(last1 - first1, last2 - first2) times.
template <class InpIter1, class Sent1, class InpIter2, class Sent2, class BinaryPred>
BOOST_CONTAINER_FORCEINLINE
bool segmented_equal(InpIter1 first1, Sent1 last1, InpIter2 first2, Sent2 last2, BinaryPred pred)
{
   typedef detail_algo::segmented_equal_is_sized<InpIter1, Sent1, InpIter2, Sent2> sized_t;
   return detail_algo::segmented_equal_sized_dispatch
      (first1, last1, first2, last2, pred, typename sized_t::type());
}

//! Returns \c true if [first1, last1) and [first2, last2) have the same
//! length and compare equal element by element.
//! Ranges of different lengths compare unequal.
//! Exploits segmentation on both ranges.
//!
//! Note: \c last2 must have the same type as \c first2. To pass a sentinel
//! type for the end of the second range, use the overload with an explicit
//! predicate.
template <class InpIter1, class Sent1, class InpIter2>
BOOST_CONTAINER_FORCEINLINE
bool segmented_equal(InpIter1 first1, Sent1 last1, InpIter2 first2, InpIter2 last2)
{
   return boost::container::segmented_equal
      (first1, last1, first2, last2, detail_algo::segmented_memcmp_equal_to());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_EQUAL_HPP
