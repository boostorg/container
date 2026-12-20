//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_IF_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_IF_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_filter_copy.hpp>
#include <boost/container/experimental/segmented_find_if.hpp>

namespace boost {
namespace container {

namespace detail_algo {

//Removes the elements that pass the test
template <class Test, class FwdIt, class Sent>
FwdIt segmented_remove_dispatch(FwdIt first, Sent last, typename Test::arg_type arg)
{
   typedef segmented_iterator_traits<FwdIt> traits;
   first = (segmented_find_if_dispatch)
      (first, last, arg, Test(), typename sent_filter<FwdIt, Sent>::seg_t());

   if(first == last)
      return first;

   FwdIt next = first;
   ++next;

   return (segmented_filter_copy_bounded<true>)
      (next, last, first, unreachable_sentinel_t(), arg, seg_test_not<Test>(), false,
       typename sent_filter<FwdIt, Sent>::seg_t(),
       typename traits::is_segmented_iterator()).second;
}

} // namespace detail_algo

//! Removes all elements for which \c pred returns true from [first, last),
//! moving retained elements forward. Returns iterator to new end.
template <class FwdIt, class Sent, class Predicate>
BOOST_CONTAINER_FORCEINLINE
FwdIt segmented_remove_if(FwdIt first, Sent last, Predicate pred)
{
   return (detail_algo::segmented_remove_dispatch<detail_algo::seg_test_pred<Predicate> >)(first, last, pred);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_IF_HPP
