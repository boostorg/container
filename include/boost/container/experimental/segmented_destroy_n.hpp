//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_DESTROY_N_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_DESTROY_N_HPP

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
#include <boost/container/allocator_traits.hpp>
#include <boost/move/detail/iterator_to_raw_pointer.hpp>
#include <cstddef>
#include <boost/container/detail/std_fwd.hpp>

namespace boost {
namespace container {

//! True when <code>AllocTraits::destroy(a, p)</code> does nothing for a T object:
//! T is trivially destructible and the destroy member of the allocator, if any,
//! only calls the destructor.
template <class AllocTraits, class T>
struct segmented_destroy_is_trivial
{
   static const bool value =
      dtl::is_trivially_alloc_destructible<typename AllocTraits::allocator_type, T>::value;
};

namespace detail_algo {

template <class AllocTraits>
struct seg_destroy_op
{
   typedef typename AllocTraits::allocator_type &arg_type;

   template <class It>
   BOOST_CONTAINER_FORCEINLINE static void apply(typename AllocTraits::allocator_type &a, It &it)
   {  AllocTraits::destroy(a, boost::movelib::iterator_to_raw_pointer(it));  }
};

//Entry point for the other segmented algorithms: count can be zero
template <class AllocTraits, class FwdIter>
BOOST_CONTAINER_FORCEINLINE void segmented_destroy_n_impl
   (typename AllocTraits::allocator_type &a, FwdIter first, std::size_t count)
{
   typedef typename iterator_traits<FwdIter>::value_type value_type;
   if (!segmented_destroy_is_trivial<AllocTraits, value_type>::value && count)
      (segmented_apply_n)(first, count, a, seg_destroy_op<AllocTraits>()
         , typename segmented_iterator_traits<FwdIter>::is_segmented_iterator());
}

//Destroys at the end of the scope the elements counted in *pcount,
//beginning at first, unless released. *pcount is read in the destructor,
//so the owner can increase it while it constructs elements.
template <class AllocTraits, class FwdIter>
class segmented_destroy_n_guard
{
   typedef typename AllocTraits::allocator_type allocator_type;

   segmented_destroy_n_guard(const segmented_destroy_n_guard &);
   segmented_destroy_n_guard &operator=(const segmented_destroy_n_guard &);

   allocator_type &a_;
   FwdIter first_;
   const std::size_t *pcount_;

   public:
   BOOST_CONTAINER_FORCEINLINE segmented_destroy_n_guard(allocator_type &a, FwdIter first, const std::size_t &count)
      : a_(a), first_(first), pcount_(&count)
   {}

   BOOST_CONTAINER_FORCEINLINE ~segmented_destroy_n_guard()
   {
      if (pcount_)
         (segmented_destroy_n_impl<AllocTraits>)(a_, first_, *pcount_);
   }

   BOOST_CONTAINER_FORCEINLINE void release()
   {  pcount_ = 0;  }
};

} // namespace detail_algo

//! Destroys the \c count elements beginning at \c first with
//! <code>AllocTraits::destroy(a, p)</code>. Does nothing when \c count is not
//! positive or segmented_destroy_is_trivial<AllocTraits, T> is true.
//! Exploits segmentation when available.
//!
//! AllocTraits is not deduced: pass std::allocator_traits<A>,
//! boost::container::allocator_traits<A> or any type with the same
//! allocator_type and destroy members.
template <class AllocTraits, class FwdIter, class Size>
BOOST_CONTAINER_FORCEINLINE
void segmented_destroy_n(typename AllocTraits::allocator_type &a, FwdIter first, Size count)
{
   if (count > 0)
      //A valid count is not bigger than the range, so it fits in std::size_t
      detail_algo::segmented_destroy_n_impl<AllocTraits>(a, first, static_cast<std::size_t>(count));
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_DESTROY_N_HPP
