//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_APPLY_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_APPLY_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>

namespace boost {
namespace container {
namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// Core of fill, generate and for_each: calls Op::apply(arg, it) for each element
// of [first, last). Op is stateless:
//
//    Op::arg_type        Type of the argument: the value, the function object, ...
//    Op::apply(arg, it)  Processes the element that "it" points to
//
// The argument is a function parameter and not a member of Op: the compiler can
// then assume that a reference to it can always be read, so it moves the reads
// out of the loop.
//////////////////////////////////////////////////////////////////////////////

template <class FwdIt, class Sent, class Op, class Tag>
BOOST_CONTAINER_FORCEINLINE typename dtl::enable_if_c<
   !Tag::value || is_sentinel<Sent, FwdIt>::value, void>::type
segmented_apply_range(FwdIt first, Sent last, typename Op::arg_type arg, Op, Tag)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(; first != last; ++first)
      Op::apply(arg, first);
}

template <class SegIter, class Op>
void segmented_apply_range
   (SegIter first, SegIter last, typename Op::arg_type arg, Op, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegIter>   traits;
   typedef typename traits::local_iterator      local_iterator;
   typedef typename traits::segment_iterator    segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;

   segment_iterator       sfirst = traits::segment(first);
   const segment_iterator slast  = traits::segment(last);

   local_iterator lb = traits::local(first);

   for(;;) {
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last) : traits::end(sfirst);
      (segmented_apply_range)(lb, le, arg, Op(), is_local_seg_t());
      if(BOOST_UNLIKELY(last_seg))
         break;

      for(++sfirst; sfirst != slast; ++sfirst)
         (segmented_apply_range)(traits::begin(sfirst), traits::end(sfirst), arg, Op(), is_local_seg_t());

      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo
} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_APPLY_HPP
