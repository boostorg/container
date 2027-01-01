//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_BACKWARD_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_BACKWARD_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/segmented_copy_backward.hpp>
#include <cstddef>

namespace boost {
namespace container {

//! Moves the elements of [first, last) to the range that ends at \c d_last,
//! from the last element to the first one, and returns the beginning of the
//! destination range. The ranges can overlap when \c d_last is not in
//! <code>(first, last]</code>. Exploits segmentation on both input and output.
//! Trivially movable elements are moved with memmove when the iterators of
//! both ranges (or of their segments) are contiguous.
template <class BidirIter, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
BidirOutIter segmented_move_backward(BidirIter first, BidirIter last, BidirOutIter d_last)
{
   return detail_algo::segmented_copy_backward_bounded<true>
      ( first, last, d_last, unreachable_sentinel_t()
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<BidirOutIter>::is_segmented_iterator()).second;
}

//! Moves the elements of [first, last) to [d_first, d_last), from the last
//! element to the first one, until the source or the destination reaches its
//! beginning. Returns the position of the first moved element in the source
//! and in the destination. A call with the returned source position as the
//! end of the source and a new destination continues the move.
//!
//! Note: \c d_first must have the type of \c d_last.
template <class BidirIter, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
std::pair<BidirIter, BidirOutIter> segmented_move_backward
   (BidirIter first, BidirIter last, BidirOutIter d_first, BidirOutIter d_last)
{
   const segduo<BidirIter, BidirOutIter> r = detail_algo::segmented_copy_backward_bounded<true>
      ( first, last, d_last, d_first
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<BidirOutIter>::is_segmented_iterator());
   return std::pair<BidirIter, BidirOutIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_BACKWARD_HPP
