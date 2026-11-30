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

template <class AllocTraits, class FwdIter, class Size>
void segmented_destroy_n(typename AllocTraits::allocator_type &a, FwdIter first, Size count);

namespace detail_algo {

//The allocator of the destroy_n functions. AllocTraits is deduced from it, so
//that partial ordering can choose between the overloads.
template <class AllocTraits>
struct segmented_alloc_ref
{
   typedef typename AllocTraits::allocator_type allocator_type;

   allocator_type &a;

   BOOST_CONTAINER_FORCEINLINE explicit segmented_alloc_ref(allocator_type &al)
      : a(al)
   {}
};

template <class AllocTraits, class FwdIter, class Cat>
BOOST_CONTAINER_FORCEINLINE
segduo<FwdIter, std::size_t> destroy_n_scan
   ( segmented_alloc_ref<AllocTraits> ar, FwdIter first, FwdIter last, std::size_t count
   , non_segmented_iterator_tag, const Cat &)
{
   for (; count > 0 && first != last; ++first, --count)
      AllocTraits::destroy(ar.a, boost::movelib::iterator_to_raw_pointer(first));

   return segduo<FwdIter, std::size_t>(first, count);
}

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
template <class AllocTraits, class FwdIter>
BOOST_CONTAINER_FORCEINLINE
segduo<FwdIter, std::size_t> destroy_n_scan
   ( segmented_alloc_ref<AllocTraits> ar, FwdIter first, FwdIter last, std::size_t count
   , non_segmented_iterator_tag, const std::random_access_iterator_tag &)
{
   //count and the segment length are std::size_t (see segmented_destroy_n): no truncation
   const std::size_t len = static_cast<std::size_t>(last - first);
   const std::size_t n = count < len ? count : len;
   for (std::size_t i = 0; i != n; ++first, ++i)
      AllocTraits::destroy(ar.a, boost::movelib::iterator_to_raw_pointer(first));
   return segduo<FwdIter, std::size_t>(first, count - n);
}
#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

template <class AllocTraits, class SegIt, class Cat>
segduo<SegIt, std::size_t> destroy_n_scan
   ( segmented_alloc_ref<AllocTraits> ar, SegIt first, SegIt last, std::size_t count
   , segmented_iterator_tag, const Cat &)
{
   typedef segmented_iterator_traits<SegIt>                                            traits;
   typedef typename traits::local_iterator                                             local_iterator;
   typedef typename traits::segment_iterator                                           segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator   is_local_seg_t;
   typedef typename iterator_traits<local_iterator>::iterator_category                 local_cat_t;

   segment_iterator       scur  = traits::segment(first);
   segment_iterator const slast = traits::segment(last);

   local_iterator lb = traits::local(first);

   for(;;) {
      //Partial segments (first and last) share this call site
      const bool last_seg = scur == slast;
      const local_iterator le = last_seg ? traits::local(last) : traits::end(scur);
      {
         const segduo<local_iterator, std::size_t> r = (destroy_n_scan)
            (ar, lb, le, count, is_local_seg_t(), local_cat_t());
         count = r.second;
         if (BOOST_UNLIKELY(!count))
            return segduo<SegIt, std::size_t>(traits::compose(scur, r.first), count);
         if (BOOST_UNLIKELY(last_seg))
            return segduo<SegIt, std::size_t>(last, count);
      }

      //Middle segments keep their own call site: begin/end both come from
      //scur, so the leaf can be specialised for full segments
      for (++scur; scur != slast; ++scur) {
         const segduo<local_iterator, std::size_t> r = (destroy_n_scan)
            (ar, traits::begin(scur), traits::end(scur), count, is_local_seg_t(), local_cat_t());
         count = r.second;
         if (BOOST_UNLIKELY(!count))
            return segduo<SegIt, std::size_t>(traits::compose(scur, r.first), count);
      }

      lb = traits::begin(scur);
   }
}

template <class AllocTraits, class SegIter>
void segmented_destroy_n_ref
   (typename AllocTraits::allocator_type &a, SegIter first, std::size_t count, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegIter> traits;
   typedef typename traits::local_iterator    local_iterator;
   typedef typename traits::segment_iterator  segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef typename iterator_traits<local_iterator>::iterator_category local_cat_t;

   const segmented_alloc_ref<AllocTraits> ar(a);
   segment_iterator scur = traits::segment(first);
   count = (destroy_n_scan)
      (ar, traits::local(first), traits::end(scur), count, is_local_seg_t(), local_cat_t()).second;

   while (count) {
      ++scur;
      count = (destroy_n_scan)
         (ar, traits::begin(scur), traits::end(scur), count, is_local_seg_t(), local_cat_t()).second;
   }
}

template <class AllocTraits, class FwdIter>
void segmented_destroy_n_ref
   (typename AllocTraits::allocator_type &a, FwdIter first, std::size_t count, non_segmented_iterator_tag)
{
   for(; count > 0; ++first, --count)
      AllocTraits::destroy(a, boost::movelib::iterator_to_raw_pointer(first));
}

//Entry point for the other segmented algorithms: count can be zero
template <class AllocTraits, class FwdIter>
BOOST_CONTAINER_FORCEINLINE void segmented_destroy_n_impl
   (typename AllocTraits::allocator_type &a, FwdIter first, std::size_t count)
{
   typedef typename iterator_traits<FwdIter>::value_type value_type;
   if (!segmented_destroy_is_trivial<AllocTraits, value_type>::value && count)
      (segmented_destroy_n_ref<AllocTraits>)
         (a, first, count, typename segmented_iterator_traits<FwdIter>::is_segmented_iterator());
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
