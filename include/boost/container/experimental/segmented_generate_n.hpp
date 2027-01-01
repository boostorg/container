//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_GENERATE_N_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_GENERATE_N_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/experimental/detail/segmented_apply_n.hpp>
#include <cstddef>

namespace boost {
namespace container {

namespace detail_algo {

template <class Generator>
struct seg_generate_op
{
   //The stores to the elements do not change the generator
   typedef Generator & BOOST_RESTRICT arg_type;

   template <class It>
   BOOST_CONTAINER_FORCEINLINE static void apply(Generator &gen, It &it)
   {  *it = gen();  }
};

} // namespace detail_algo

//! Assigns the result of successive calls to \c gen to the first
//! \c count elements starting at \c first. Generator state is
//! preserved across segment boundaries.
//! Returns an iterator past the last generated element. If \c count is not
//! positive, does nothing and returns \c first.
template <class OutIt, class Size, class Generator>
BOOST_CONTAINER_FORCEINLINE
OutIt segmented_generate_n(OutIt first, Size count, Generator gen)
{
   typedef segmented_iterator_traits<OutIt> traits;
   if (BOOST_UNLIKELY(!(count > 0)))
      return first;
   return detail_algo::segmented_apply_n(first, static_cast<std::size_t>(count), gen,
      detail_algo::seg_generate_op<Generator>(), typename traits::is_segmented_iterator());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_GENERATE_N_HPP
