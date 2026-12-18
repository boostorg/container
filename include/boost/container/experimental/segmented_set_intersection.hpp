//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_SET_INTERSECTION_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_SET_INTERSECTION_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_set_op.hpp>

namespace boost {
namespace container {

namespace detail_algo {

//Op of set_op_bounded (see detail/segmented_set_op.hpp): writes the
//elements of the first source that are also in the second source. The carry
//tells that *first1 and *first2 are equivalent.
struct seg_set_intersection_op
{
   typedef bool carry_type;

   template <class Iter1, class Iter2, class DstIter, class DstSent, class Comp>
   BOOST_CONTAINER_FORCEINLINE static bool step
      (Iter1 &first1, Iter2 &first2, DstIter &dst_first, DstSent dst_last, Comp &comp)
   {
      if      (comp(*first1, *first2)) { ++first1;  }
      else if (comp(*first2, *first1)) { ++first2; }
      else {
         if(BOOST_UNLIKELY(dst_first == dst_last))
            return true;
         *dst_first = *first1; ++first1; ++first2; ++dst_first;
      }
      return false;
   }

   template <class Iter1, class Iter2, class DstIter>
   BOOST_CONTAINER_FORCEINLINE static void write_carry(Iter1 &first1, Iter2 &first2, DstIter &dst_first, bool)
   {  *dst_first = *first1; ++first1; ++first2; ++dst_first;  }
};

} // namespace detail_algo

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter, class Comp>
inline OutIter segmented_set_intersection
   (InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2, OutIter result, Comp comp)
{
   const segquartet<InIter1, InIter2, OutIter, bool> r =
      detail_algo::set_op_impl<detail_algo::seg_set_intersection_op>
         (first1, last1, first2, last2, result, unreachable_sentinel_t(), comp);
   return r.third;
}

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter>
inline OutIter segmented_set_intersection
   (InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2, OutIter result)
{
   return boost::container::segmented_set_intersection
      (first1, last1, first2, last2, result, detail_algo::segmented_default_less());
}

//! Writes the elements of [first1, last1) that are also in [first2, last2) into [dst_first, dst_last) until the result ends or the
//! destination is full. Returns the positions after the last processed
//! element of both sources and after the last written element. A call with
//! the returned positions and a new destination continues the result.
//!
//! Note: \c dst_last must have the type of \c dst_first.
template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter, class Comp>
inline segtrio<InIter1, InIter2, OutIter> segmented_set_intersection
   ( InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2
   , OutIter dst_first, OutIter dst_last, Comp comp)
{
   const segquartet<InIter1, InIter2, OutIter, bool> r =
      detail_algo::set_op_impl<detail_algo::seg_set_intersection_op>
         (first1, last1, first2, last2, dst_first, dst_last, comp);
   return segtrio<InIter1, InIter2, OutIter>(r.first, r.second, r.third);
}

template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter>
inline segtrio<InIter1, InIter2, OutIter> segmented_set_intersection
   ( InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2
   , OutIter dst_first, OutIter dst_last)
{
   return boost::container::segmented_set_intersection
      (first1, last1, first2, last2, dst_first, dst_last, detail_algo::segmented_default_less());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_SET_INTERSECTION_HPP
