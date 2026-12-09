//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_BACKWARD_N_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_BACKWARD_N_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/segmented_copy_backward_n.hpp>
#include <cstddef>

namespace boost {
namespace container {

//! Moves the \c count elements that end at \c last to the range that ends at
//! \c d_last, from the last element to the first one, and returns the
//! beginning of the destination range. If \c count is not positive, does
//! nothing and returns \c d_last. The ranges can overlap when \c d_last is
//! not in <code>(last - count, last]</code>. Exploits segmentation on both
//! input and output. Trivially movable elements are moved with memmove when
//! the iterators of both ranges (or of their segments) are contiguous.
template <class BidirIter, class Size, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
BidirOutIter segmented_move_backward_n(BidirIter last, Size count, BidirOutIter d_last)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return d_last;
   //See segmented_copy_backward_n for the conversion to std::size_t
   return detail_algo::segmented_copy_backward_n_bounded<true>
      ( last, unreachable_sentinel_t(), static_cast<std::size_t>(count), d_last, unreachable_sentinel_t()
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<BidirOutIter>::is_segmented_iterator()).second;
}

//! Moves the \c count elements that end at \c last to the range that ends at
//! \c d_last, as segmented_move_backward_n does, and returns the beginning of
//! the source range. If \c count is not positive, does nothing and returns
//! \c last.
template <class BidirIter, class Size, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
BidirIter segmented_move_backward_n_source(BidirIter last, Size count, BidirOutIter d_last)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return last;
   //See segmented_copy_backward_n for the conversion to std::size_t
   return detail_algo::segmented_copy_backward_n_bounded<true>
      ( last, unreachable_sentinel_t(), static_cast<std::size_t>(count), d_last, unreachable_sentinel_t()
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<BidirOutIter>::is_segmented_iterator()).first;
}

//! Moves the \c count elements that end at \c last to [d_first, d_last), from
//! the last element to the first one, until \c count elements are moved or
//! the destination reaches its beginning:
//! min(count, distance(d_first, d_last)) elements are moved. Returns the
//! position of the first moved element in the source and in the destination.
//! If \c count is not positive, does nothing and returns \c last and
//! \c d_last.
//!
//! Note: \c d_first must have the type of \c d_last.
template <class BidirIter, class Size, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
std::pair<BidirIter, BidirOutIter> segmented_move_backward_n
   (BidirIter last, Size count, BidirOutIter d_first, BidirOutIter d_last)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return std::pair<BidirIter, BidirOutIter>(last, d_last);
   //See segmented_copy_backward_n for the conversion to std::size_t
   const segtrio<BidirIter, BidirOutIter, std::size_t> r = detail_algo::segmented_copy_backward_n_bounded<true>
      ( last, unreachable_sentinel_t(), static_cast<std::size_t>(count), d_last, d_first
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<BidirOutIter>::is_segmented_iterator());
   return std::pair<BidirIter, BidirOutIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_BACKWARD_N_HPP
