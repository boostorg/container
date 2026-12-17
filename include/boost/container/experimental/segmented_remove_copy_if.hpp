//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_COPY_IF_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_COPY_IF_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/experimental/detail/segmented_filter_copy.hpp>
#include <boost/intrusive/detail/minimal_pair_header.hpp>   //pair

namespace boost {
namespace container {

//! Copies elements from [first, last) to the range beginning at \c result,
//! skipping elements satisfying \c pred. Returns the output iterator past
//! the last element written.
template <class InIter, class Sent, class OutIter, class Pred>
BOOST_CONTAINER_FORCEINLINE
OutIter segmented_remove_copy_if(InIter first, Sent last, OutIter result, Pred pred)
{
   typedef typename detail_algo::sent_filter<InIter, Sent>::seg_t seg_t;
   typedef typename segmented_iterator_traits<OutIter>::is_segmented_iterator seg_d_t;
   return detail_algo::segmented_filter_copy_bounded<false>
      (first, last, result, unreachable_sentinel_t()
      , detail_algo::seg_keep_if_not<Pred>(pred), false, seg_t(), seg_d_t()).second;
}

//! Copies the elements of [first, last) that do not satisfy \c pred to
//! [dst_first, dst_last) until the source ends or the destination is full.
//! Returns the position in the source of the first element that is not
//! processed (last if all are processed) and the position after the last
//! written element. When the destination is full, the returned source
//! position is the first element that must still be written, so a call
//! with the returned positions and a new destination continues the copy.
//!
//! Note: \c dst_last must have the type of \c dst_first.
template <class InIter, class Sent, class OutIter, class Pred>
BOOST_CONTAINER_FORCEINLINE
std::pair<InIter, OutIter> segmented_remove_copy_if
   (InIter first, Sent last, OutIter dst_first, OutIter dst_last, Pred pred)
{
   typedef typename detail_algo::sent_filter<InIter, Sent>::seg_t seg_t;
   typedef typename segmented_iterator_traits<OutIter>::is_segmented_iterator seg_d_t;
   const segtrio<InIter, OutIter, bool> r = detail_algo::segmented_filter_copy_bounded<false>
      (first, last, dst_first, dst_last
      , detail_algo::seg_keep_if_not<Pred>(pred), false, seg_t(), seg_d_t());
   return std::pair<InIter, OutIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REMOVE_COPY_IF_HPP
