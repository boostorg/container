//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_FIND_LAST_IF_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_FIND_LAST_IF_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/detail/iterator.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>

namespace boost {
namespace container {

namespace detail_algo {

//////////////////////////////////////////////
// Non-segmented scans
//////////////////////////////////////////////

//Forward iterators, or a range closed by a sentinel
template <class FwdIt, class Sent, class Test>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c<!seg_is_bidir_range<FwdIt, Sent>::value, FwdIt>::type
   find_last_if_scan(FwdIt first, Sent last, typename Test::arg_type arg, Test, non_segmented_iterator_tag)
{
   //If there is no match, the result is the end of the range. "last" can be
   //a sentinel that does not convert to FwdIt, so return "first" when it
   //reaches the end.
   BOOST_CONTAINER_UNROLL(4)
   for (; first != last; ++first) {
      if (Test::test(arg, first)) {
         FwdIt result = first;
         BOOST_CONTAINER_UNROLL(4)
         for (++first; first != last; ++first)
            if (Test::test(arg, first))
               result = first;
         return result;
      }
   }
   return first;
}

template <class BidirIt, class Test>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c<is_bidirectional_or_better_iterator<BidirIt>::value, BidirIt>::type
   find_last_if_scan(BidirIt first, BidirIt last, typename Test::arg_type arg, Test, non_segmented_iterator_tag)
{
   BidirIt cur = last;
   BOOST_CONTAINER_UNROLL(4)
   while (cur != first) {
      --cur;
      if (Test::test(arg, cur))
         return cur;
   }
   return last;
}

//////////////////////////////////////////////
// Segmented forward scan
//////////////////////////////////////////////

template <class SegIt, class Test>
typename algo_enable_if_c<!is_bidirectional_or_better_iterator<SegIt>::value, SegIt>::type
   find_last_if_scan(SegIt first, SegIt last, typename Test::arg_type arg, Test, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegIt>  traits;
   typedef typename traits::local_iterator   local_iterator;
   typedef typename traits::segment_iterator segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;

   SegIt result = last;
   segment_iterator       sfirst = traits::segment(first);
   const segment_iterator slast  = traits::segment(last);

   local_iterator lb = traits::local(first);

   for (;;) {
      //Partial segments (first and last) share this call site.
      //A miss here must keep the match found in a previous segment, so it
      //updates the running result instead of returning the composed local
      //iterator directly.
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last) : traits::end(sfirst);
      {
         const local_iterator r = find_last_if_scan(lb, le, arg, Test(), is_local_seg_t());
         if (r != le)
            result = traits::compose(sfirst, r);
         if (BOOST_UNLIKELY(last_seg))
            return result;
      }

      //Middle segments keep their own call site: begin/end both come from
      //sfirst, so the leaf can be specialised for full segments
      for (++sfirst; sfirst != slast; ++sfirst) {
         const local_iterator me = traits::end(sfirst);
         const local_iterator r = find_last_if_scan(traits::begin(sfirst), me, arg, Test(), is_local_seg_t());
         if (r != me)
            result = traits::compose(sfirst, r);
      }

      lb = traits::begin(sfirst);
   }
}

//////////////////////////////////////////////
// Segmented bidirectional scan
//////////////////////////////////////////////

template <class SegIt, class Test>
typename algo_enable_if_c<is_bidirectional_or_better_iterator<SegIt>::value, SegIt>::type
   find_last_if_scan(SegIt first, SegIt last, typename Test::arg_type arg, Test, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegIt>  traits;
   typedef typename traits::local_iterator   local_iterator;
   typedef typename traits::segment_iterator segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;

   segment_iterator const sfirst = traits::segment(first);
   segment_iterator       slast  = traits::segment(last);

   local_iterator le = traits::local(last);

   for (;;) {
      //Partial segments (last and first) share this call site: the walk runs
      //backwards, so the fused bound is the *begin* of the scanned range.
      const bool first_seg = sfirst == slast;
      const local_iterator lb = first_seg ? traits::local(first) : traits::begin(slast);
      {
         const local_iterator r = find_last_if_scan(lb, le, arg, Test(), is_local_seg_t());
         if (r != le)
            return traits::compose(slast, r);
         if (BOOST_UNLIKELY(first_seg))
            return last;
      }

      //Middle segments (in reverse) keep their own call site: begin/end both
      //come from slast, so the leaf can be specialised for full segments
      for (--slast; slast != sfirst; --slast) {
         const local_iterator me = traits::end(slast);
         const local_iterator r = find_last_if_scan(traits::begin(slast), me, arg, Test(), is_local_seg_t());
         if (r != me)
            return traits::compose(slast, r);
      }

      le = traits::end(sfirst);
   }
}

//////////////////////////////////////////////
// Sentinel / generic fallback
//////////////////////////////////////////////

} // namespace detail_algo

//! Returns an iterator to the last element satisfying \c pred
//! in [first, last), or \c last if not found.
//! For bidirectional iterators, scans backward for early exit.
//! For forward iterators, scans the entire range and remembers
//! the last match.
template <class FwdIt, class Sent, class Pred>
BOOST_CONTAINER_FORCEINLINE
FwdIt segmented_find_last_if(FwdIt first, Sent last, Pred pred)
{
   typedef detail_algo::sent_filter<FwdIt, Sent> sf;
   return detail_algo::find_last_if_scan
      ( first, last, pred, detail_algo::seg_test_pred<Pred>(), typename sf::seg_t());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_FIND_LAST_IF_HPP
