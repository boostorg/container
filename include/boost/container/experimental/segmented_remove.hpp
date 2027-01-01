//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/experimental/segmented_remove_if.hpp>

namespace boost {
namespace container {

//! Removes all elements equal to \c value from [first, last),
//! moving retained elements forward. Returns iterator to new end.
//!
//! Note: \c value must not refer to an element of [first, last), because that
//! element can be overwritten: it is unspecified if the later elements are
//! compared with the original value or with the new one.
template <class FwdIt, class Sent, class T>
BOOST_CONTAINER_FORCEINLINE
FwdIt segmented_remove(FwdIt first, Sent last, const T& value)
{
   return (detail_algo::segmented_remove_dispatch<detail_algo::seg_test_equal<T> >)(first, last, value);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_HPP
