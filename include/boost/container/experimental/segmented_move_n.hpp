//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_N_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_N_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/segmented_copy_n.hpp>
#include <cstddef>

namespace boost {
namespace container {

//! Moves \c count elements from the range beginning at \c first to
//! the range beginning at \c result. If \c count is not positive, does
//! nothing and returns \c result. Exploits segmentation on both
//! input and output. Trivially movable elements are moved with memmove
//! when the iterators of both ranges (or of their segments) are contiguous.
template <class InIter, class Size, class OutIter>
BOOST_CONTAINER_FORCEINLINE
OutIter segmented_move_n(InIter first, Size count, OutIter result)
{
   typedef segmented_iterator_traits<InIter> traits;
   if (BOOST_UNLIKELY(!(count > 0)))
      return result;
   //See segmented_copy_n for the conversion to std::size_t
   return detail_algo::segmented_copy_n_dispatch<true>(first, static_cast<std::size_t>(count), result,
      typename traits::is_segmented_iterator()).second;
}

//! Moves \c count elements from the range beginning at \c first to the
//! range beginning at \c result, as segmented_move_n does, and returns the
//! end of the source range. If \c count is not positive, does nothing and
//! returns \c first.
template <class InIter, class Size, class OutIter>
BOOST_CONTAINER_FORCEINLINE
InIter segmented_move_n_source(InIter first, Size count, OutIter result)
{
   typedef segmented_iterator_traits<InIter> traits;
   if (BOOST_UNLIKELY(!(count > 0)))
      return first;
   //See segmented_copy_n for the conversion to std::size_t
   return detail_algo::segmented_copy_n_dispatch<true>(first, static_cast<std::size_t>(count), result,
      typename traits::is_segmented_iterator()).first;
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_N_HPP
