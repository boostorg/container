//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REPLACE_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REPLACE_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/experimental/segmented_replace_if.hpp>

namespace boost {
namespace container {

//! Replaces every occurrence of \c old_val with \c new_val in [first, last).
//!
//! Note: \c old_val must not refer to an element of [first, last), because that
//! element is overwritten: it is unspecified if the later elements are compared
//! with the original value or with the new one. \c new_val can refer to an element.
template <class FwdIt, class Sent, class T>
BOOST_CONTAINER_FORCEINLINE
void segmented_replace(FwdIt first, Sent last, const T& old_val, const T& new_val)
{
   const typename detail_algo::seg_local_value<T>::type n = new_val;
   detail_algo::segmented_replace_if_dispatch
      (first, last, old_val, detail_algo::seg_test_equal<T>(), n, typename detail_algo::sent_filter<FwdIt, Sent>::seg_t());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REPLACE_HPP
