//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/segmented_copy.hpp>
#include <boost/intrusive/detail/minimal_pair_header.hpp>   //pair
#include <cstddef>

namespace boost {
namespace container {

//! Moves the elements of [first, last) to the range beginning at \c result
//! and returns the end of the destination range. Exploits segmentation on
//! both input and output. Trivially movable elements are moved with memmove
//! when the iterators of both ranges (or of their segments) are contiguous.
template <class InIter, class Sent, class OutIter>
BOOST_CONTAINER_FORCEINLINE
OutIter segmented_move(InIter first, Sent last, OutIter result)
{
   typedef detail_algo::sent_filter<InIter, Sent> filter_t;
   return detail_algo::segmented_copy_bounded<true>
      ( first, last, result, unreachable_sentinel_t(), typename filter_t::seg_t()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator()).second;
}

//! Moves the elements of [first, last) to [dst_first, dst_last) until one
//! of the ranges ends: min(distance(first, last), distance(dst_first, dst_last))
//! elements are moved. Returns the positions after the last moved element
//! in both ranges.
//! Segmentation is exploited on both ranges, and contiguous ranges use the
//! same memmove as the overload with no bound.
//!
//! Note: \c dst_last must have the type of \c dst_first: the end of a
//! segmented destination gives the last segment.
template <class InIter, class Sent, class OutIter>
BOOST_CONTAINER_FORCEINLINE
std::pair<InIter, OutIter> segmented_move(InIter first, Sent last, OutIter dst_first, OutIter dst_last)
{
   typedef detail_algo::sent_filter<InIter, Sent> filter_t;
   const segduo<InIter, OutIter> r = detail_algo::segmented_copy_bounded<true>
      ( first, last, dst_first, dst_last, typename filter_t::seg_t()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator());
   return std::pair<InIter, OutIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MOVE_HPP
