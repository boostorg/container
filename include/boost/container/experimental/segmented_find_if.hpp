//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_FIND_IF_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_FIND_IF_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/detail/iterators.hpp>
#include <boost/container/detail/memtransfer.hpp>
#include <boost/container/detail/type_traits.hpp>
#include <boost/move/detail/iterator_to_raw_pointer.hpp>
#include <cstddef>
#include <cstring>

namespace boost {
namespace container {

namespace detail_algo {

//True when the leaf can search [first, last) with memchr: a contiguous range
//of a one-byte integral type and an integral value
template <class It, class Sent, class Test>
struct seg_use_memchr_find
{
   static const bool value = false;
};

template <class It, class T>
struct seg_use_memchr_find<It, It, seg_test_equal<T> >
{
   typedef typename dtl::remove_const<typename iterator_traits<It>::value_type>::type elem_t;
   static const bool value = dtl::are_elements_contiguous<It>::value
      && dtl::is_integral<elem_t>::value && sizeof(elem_t) == 1u
      && dtl::is_integral<T>::value;
};

template <class InpIter, class Sent, class Test, class Tag>
BOOST_CONTAINER_FORCEINLINE
typename dtl::enable_if_c<
   (!Tag::value || is_sentinel<Sent, InpIter>::value) && !seg_use_memchr_find<InpIter, Sent, Test>::value, InpIter>::type
segmented_find_if_dispatch(InpIter first, Sent last, typename Test::arg_type arg, Test, Tag)
{
   BOOST_CONTAINER_UNROLL(4)
   for(; first != last; ++first)
      if(Test::test(arg, first))
         break;
   return first;
}

//Leaf to search a value in a range of one-byte integral elements: memchr
template <class It, class Test, class Tag>
BOOST_CONTAINER_FORCEINLINE
typename dtl::enable_if_c<!Tag::value && seg_use_memchr_find<It, It, Test>::value, It>::type
segmented_find_if_dispatch(It first, It last, typename Test::arg_type value, Test, Tag)
{
   typedef typename seg_use_memchr_find<It, It, Test>::elem_t elem_t;
   //An element is equal to value only if value has an elem_t representation
   const elem_t elem = static_cast<elem_t>(value);
   //Avoid converting past-the-end iterators (debug checks might assert in operator->)
   if(!(elem == value) || first == last)
      return last;
   const elem_t *const p = boost::movelib::iterator_to_raw_pointer(first);
   const void *const r = std::memchr(p, static_cast<unsigned char>(elem), std::size_t(last - first));
   return r ? first + (static_cast<const elem_t*>(r) - p) : last;
}

template <class SegIter, class Test>
SegIter segmented_find_if_dispatch
   (SegIter first, SegIter last, typename Test::arg_type arg, Test, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegIter> traits;
   typedef typename traits::local_iterator    local_iterator;
   typedef typename traits::segment_iterator  segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;

   segment_iterator       sfirst = traits::segment(first);
   const segment_iterator slast  = traits::segment(last);

   local_iterator lb = traits::local(first);

   for(;;) {
      //Partial segments (first and last) share this call site
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last) : traits::end(sfirst);
      const local_iterator r = (segmented_find_if_dispatch)(lb, le, arg, Test(), is_local_seg_t());
      if (r != le)
         return traits::compose(sfirst, r);
      if(BOOST_UNLIKELY(last_seg))
         return last;

      //Middle segments keep their own call site: begin/end both come from
      //sfirst, so the leaf can be specialised for full segments
      for (++sfirst; sfirst != slast; ++sfirst) {
         const local_iterator me = traits::end(sfirst);
         const local_iterator mr = (segmented_find_if_dispatch)(traits::begin(sfirst), me, arg, Test(), is_local_seg_t());
         if (mr != me)
            return traits::compose(sfirst, mr);
      }
      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo

//! Returns an iterator to the first element satisfying \c pred
//! in [first, last), or \c last if not found.
template <class InpIter, class Sent, class Pred>
BOOST_CONTAINER_FORCEINLINE
InpIter segmented_find_if(InpIter first, Sent last, Pred pred)
{
   typedef segmented_iterator_traits<InpIter> traits;
   return detail_algo::segmented_find_if_dispatch
      (first, last, pred, detail_algo::seg_test_pred<Pred>(), typename traits::is_segmented_iterator());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_FIND_IF_HPP
