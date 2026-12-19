//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_APPLY_N_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_APPLY_N_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <cstddef>

namespace boost {
namespace container {
namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// Core of fill_n, generate_n and destroy_n: calls Op::apply(arg, it) for the
// first count elements. Op is stateless:
//
//    Op::arg_type        Type of the argument: the value, the generator or the allocator
//    Op::apply(arg, it)  Processes the element that "it" points to
//
// The algorithms use std::size_t for count. A valid count is not bigger than the
// range, so it fits in std::size_t, and a segment length converted to a narrower
// type would be truncated.
//////////////////////////////////////////////////////////////////////////////

//Generic leaf: not used for random-access iterators
template <class FwdIter, class Op>
BOOST_CONTAINER_FORCEINLINE
typename dtl::enable_if_c
   < !is_random_access_or_better_iterator<FwdIter>::value
   , segduo<FwdIter, std::size_t> >::type
segmented_apply_n_scan
   (FwdIter first, FwdIter last, std::size_t count, typename Op::arg_type arg, Op, non_segmented_iterator_tag)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for (; count > 0 && first != last; ++first, --count)
      Op::apply(arg, first);

   return segduo<FwdIter, std::size_t>(first, count);
}

template <class RAIter, class Op>
BOOST_CONTAINER_FORCEINLINE
typename dtl::enable_if_c<is_random_access_or_better_iterator<RAIter>::value, segduo<RAIter, std::size_t> >::type
segmented_apply_n_scan
   (RAIter first, RAIter last, std::size_t count, typename Op::arg_type arg, Op, non_segmented_iterator_tag)
{
   const std::size_t len = static_cast<std::size_t>(last - first);
   //Two loops: for a full segment of a fixed size (e.g. deque) the segment length is a
   //compile-time constant, which compilers vectorize better than a loop over
   //min(count, segment length): GCC -O2 does not vectorize that loop at all.
   if (count >= len) {
      count -= len;
      BOOST_CONTAINER_SEGMENTED_UNROLL(4)
      for (std::size_t i = 0; i != len; ++first, ++i)
         Op::apply(arg, first);
      return segduo<RAIter, std::size_t>(first, count);
   }
   else {
      BOOST_CONTAINER_SEGMENTED_UNROLL(4)
      for (std::size_t i = 0; i != count; ++first, ++i)
         Op::apply(arg, first);
      return segduo<RAIter, std::size_t>(first, std::size_t(0));
   }
}

//Segmented range bounded by last: used for the local ranges of nested segmented iterators
template <class SegIt, class Op>
segduo<SegIt, std::size_t> segmented_apply_n_scan
   (SegIt first, SegIt last, std::size_t count, typename Op::arg_type arg, Op, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegIt>                                            traits;
   typedef typename traits::local_iterator                                             local_iterator;
   typedef typename traits::segment_iterator                                           segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator   is_local_seg_t;

   segment_iterator       scur  = traits::segment(first);
   segment_iterator const slast = traits::segment(last);

   local_iterator lb = traits::local(first);

   for(;;) {
      //Partial segments (first and last) share this call site
      const bool last_seg = scur == slast;
      const local_iterator le = last_seg ? traits::local(last) : traits::end(scur);
      {
         const segduo<local_iterator, std::size_t> r = (segmented_apply_n_scan)
            (lb, le, count, arg, Op(), is_local_seg_t());
         count = r.second;
         if (BOOST_UNLIKELY(!count))
            return segduo<SegIt, std::size_t>(traits::compose(scur, r.first), count);
         if (BOOST_UNLIKELY(last_seg))
            return segduo<SegIt, std::size_t>(last, count);
      }

      //Middle segments keep their own call site: begin/end both come from
      //scur, so the leaf can be specialised for full segments
      for (++scur; scur != slast; ++scur) {
         const segduo<local_iterator, std::size_t> r = (segmented_apply_n_scan)
            (traits::begin(scur), traits::end(scur), count, arg, Op(), is_local_seg_t());
         count = r.second;
         if (BOOST_UNLIKELY(!count))
            return segduo<SegIt, std::size_t>(traits::compose(scur, r.first), count);
      }

      lb = traits::begin(scur);
   }
}

//Entry for segmented iterators: count is not zero and the range has count elements
template <class SegIter, class Op>
SegIter segmented_apply_n
   (SegIter first, std::size_t count, typename Op::arg_type arg, Op, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegIter> traits;
   typedef typename traits::local_iterator    local_iterator;
   typedef typename traits::segment_iterator  segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;

   segment_iterator scur = traits::segment(first);
   local_iterator   lcur;

   {
      const segduo<local_iterator, std::size_t> r = (segmented_apply_n_scan)
         (traits::local(first), traits::end(scur), count, arg, Op(), is_local_seg_t());
      lcur  = r.first;
      count = r.second;
   }

   if (count) {
      ++scur;
      while (1) {
         const segduo<local_iterator, std::size_t> r = (segmented_apply_n_scan)
            (traits::begin(scur), traits::end(scur), count, arg, Op(), is_local_seg_t());
         lcur  = r.first;
         count = r.second;
         if (BOOST_UNLIKELY(count == 0))
            break;
         ++scur;
      }
   }

   return traits::compose(scur, lcur);
}

template <class FwdIter, class Op>
FwdIter segmented_apply_n
   (FwdIter first, std::size_t count, typename Op::arg_type arg, Op, non_segmented_iterator_tag)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(; count > 0; ++first, --count)
      Op::apply(arg, first);
   return first;
}

} // namespace detail_algo
} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_APPLY_N_HPP
