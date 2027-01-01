//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_UNINITIALIZED_MOVE_N_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_UNINITIALIZED_MOVE_N_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/segmented_uninitialized_copy_n.hpp>
#include <cstddef>

namespace boost {
namespace container {

//! Constructs in the uninitialized range beginning at \c result the \c count
//! elements beginning at \c first, moved with
//! <code>AllocTraits::construct(a, p, boost::move(*it))</code>, and returns
//! the end of the destination range. If \c count is not positive, does
//! nothing and returns \c result. If a construction throws, the elements
//! already constructed are destroyed with <code>AllocTraits::destroy</code>.
//!
//! See segmented_uninitialized_copy_n for the requirements on AllocTraits.
//! Trivially movable elements are moved with memmove when the iterators of
//! both ranges (or of their segments) are contiguous and
//! segmented_construct_is_placement_new<AllocTraits, T> is true.
//! Exploits segmentation on both input and output.
template <class AllocTraits, class InIter, class Size, class FwdIter>
BOOST_CONTAINER_FORCEINLINE
FwdIter segmented_uninitialized_move_n
   (typename AllocTraits::allocator_type &a, InIter first, Size count, FwdIter result)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return result;
   //See segmented_uninitialized_copy_n for the conversion to std::size_t
   return detail_algo::segmented_uninitialized_copy_n_impl<AllocTraits, true>
      (a, first, static_cast<std::size_t>(count), result, unreachable_sentinel_t()).second;
}

//! Constructs in the uninitialized range beginning at \c result the \c count
//! elements beginning at \c first, moved as segmented_uninitialized_move_n
//! does, and returns the end of the source range. If \c count is not
//! positive, does nothing and returns \c first.
template <class AllocTraits, class InIter, class Size, class FwdIter>
BOOST_CONTAINER_FORCEINLINE
InIter segmented_uninitialized_move_n_source
   (typename AllocTraits::allocator_type &a, InIter first, Size count, FwdIter result)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return first;
   //See segmented_uninitialized_copy_n for the conversion to std::size_t
   return detail_algo::segmented_uninitialized_copy_n_impl<AllocTraits, true>
      (a, first, static_cast<std::size_t>(count), result, unreachable_sentinel_t()).first;
}

//! Constructs in the uninitialized range [d_first, d_last) objects moved from the
//! elements beginning at \c first until \c count elements are constructed
//! or the destination ends:
//! min(count, distance(d_first, d_last)) elements are constructed. Returns the
//! positions after the last used element in both ranges. If \c count is not
//! positive, does nothing and returns \c first and \c d_first. If a
//! construction throws, the elements already constructed are destroyed.
//!
//! Note: \c d_last must have the type of \c d_first.
template <class AllocTraits, class InIter, class Size, class FwdIter>
BOOST_CONTAINER_FORCEINLINE
std::pair<InIter, FwdIter> segmented_uninitialized_move_n
   (typename AllocTraits::allocator_type &a, InIter first, Size count, FwdIter d_first, FwdIter d_last)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return std::pair<InIter, FwdIter>(first, d_first);
   //See segmented_uninitialized_copy_n for the conversion to std::size_t
   const segduo<InIter, FwdIter> r = detail_algo::segmented_uninitialized_copy_n_impl<AllocTraits, true>
      (a, first, static_cast<std::size_t>(count), d_first, d_last);
   return std::pair<InIter, FwdIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_UNINITIALIZED_MOVE_N_HPP
