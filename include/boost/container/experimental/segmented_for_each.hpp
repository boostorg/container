//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_FOR_EACH_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_FOR_EACH_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/experimental/detail/segmented_apply.hpp>
#include <boost/move/utility_core.hpp>

namespace boost {
namespace container {

namespace detail_algo {

template <class F>
struct seg_for_each_op
{
   //The function object is a local copy: the elements are not part of it
   typedef F & BOOST_RESTRICT arg_type;

   template <class It>
   BOOST_CONTAINER_FORCEINLINE static void apply(F &f, It &it)
   {  f(*it);  }
};

} // namespace detail_algo

//! Applies \c f to every element in [first, last).
//! Returns the (possibly modified) function object.
//! When \c Iter is a segmented iterator, exploits segmentation
//! to reduce per-element overhead.
template <class InpIter, class Sent, class F>
BOOST_CONTAINER_FORCEINLINE
F segmented_for_each(InpIter first, Sent last, F f)
{
   typedef segmented_iterator_traits<InpIter> traits;
   detail_algo::segmented_apply_range
      (first, last, f, detail_algo::seg_for_each_op<F>(), typename traits::is_segmented_iterator());
   return boost::move(f);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_FOR_EACH_HPP
