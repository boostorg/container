//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REPLACE_IF_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REPLACE_IF_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/detail/iterator.hpp>

namespace boost {
namespace container {

namespace detail_algo {

template <class FwdIt, class Sent, class Test, class T, class Tag>
typename dtl::enable_if_c<
   !Tag::value || is_sentinel<Sent, FwdIt>::value, void>::type
BOOST_CONTAINER_FORCEINLINE
segmented_replace_if_dispatch(FwdIt first, Sent last, typename Test::arg_type arg, Test, const T& new_val, Tag)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(; first != last; ++first)
      if(Test::test(arg, first))
         *first = new_val;
}

template <class SegIter, class Test, class T>
void segmented_replace_if_dispatch
   (SegIter first, SegIter last, typename Test::arg_type arg, Test, const T& new_val, segmented_iterator_tag)
{

   typedef segmented_iterator_traits<SegIter>  traits;
   typedef typename traits::local_iterator   local_iterator;
   typedef typename traits::segment_iterator segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;

   segment_iterator sfirst = traits::segment(first);
   segment_iterator slast  = traits::segment(last);

   local_iterator lb = traits::local(first);

   for(;;) {
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last) : traits::end(sfirst);
      (segmented_replace_if_dispatch)(lb, le, arg, Test(), new_val, is_local_seg_t());
      if(BOOST_UNLIKELY(last_seg))
         break;

      for(++sfirst; sfirst != slast; ++sfirst)
         (segmented_replace_if_dispatch)(traits::begin(sfirst), traits::end(sfirst), arg, Test(), new_val, is_local_seg_t());

      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo

//! Replaces every element satisfying \c pred with \c new_val in [first, last).
template <class FwdIt, class Sent, class Pred, class T>
BOOST_CONTAINER_FORCEINLINE
void segmented_replace_if(FwdIt first, Sent last, Pred pred, const T& new_val)
{
   typedef segmented_iterator_traits<FwdIt> traits;
   const typename detail_algo::seg_local_value<T>::type n = new_val;
   detail_algo::segmented_replace_if_dispatch
      (first, last, pred, detail_algo::seg_test_pred<Pred>(), n, typename traits::is_segmented_iterator());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REPLACE_IF_HPP
