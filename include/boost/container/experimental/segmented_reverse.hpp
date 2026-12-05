//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REVERSE_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REVERSE_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/move/adl_move_swap.hpp>
#include <boost/move/utility_core.hpp>
#include <boost/move/detail/iterator_to_raw_pointer.hpp>
#include <boost/container/detail/iterator.hpp>
#include <cstddef>

namespace boost {
namespace container {

namespace detail_algo {

//Same-segment reverse: simply a reverse loop with move-swaps. No segmentation.
//Random-access iterators use the overload below, if it is enabled.
template <class BidirIt>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !(BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS && seg_is_ra_iterator<BidirIt>::value) >::type
   segmented_reverse_dispatch(BidirIt first, BidirIt last, non_segmented_iterator_tag)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(first != last && first != --last) {
      boost::adl_move_swap(*first, *last);
      ++first;
   }
}

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//Swaps a[i] with b[n - 1 - i] for each i in [0, n). [a, a + n) and [b, b + n)
//do not overlap, so the parameters are restrict and compilers can vectorize
//the loop. Some compilers ignore restrict on local variables, so they must be
//function parameters.
template <class T>
BOOST_CONTAINER_FORCEINLINE void seg_restrict_reverse_swap_n
   (T *BOOST_RESTRICT a, T *BOOST_RESTRICT b, std::size_t n)
{
   b += n;
   for(std::size_t i = 0; i != n; ++i) {
      --b;
      T tmp(boost::move(a[i]));
      a[i] = boost::move(*b);
      *b = boost::move(tmp);
   }
}

//Swaps a[i] with b[n - 1 - i] for each i in [0, n), when seg_is_restrict_swappable
//is true
template <class RAIter>
BOOST_CONTAINER_FORCEINLINE void seg_reverse_swap_n
   (RAIter a, RAIter b, typename iterator_traits<RAIter>::difference_type n, dtl::true_)
{
   //Avoid converting past-the-end iterators (debug checks might assert in operator->)
   if(BOOST_LIKELY(n != 0)) {
      (seg_restrict_reverse_swap_n)( boost::movelib::iterator_to_raw_pointer(a)
                                   , boost::movelib::iterator_to_raw_pointer(b), std::size_t(n));
   }
}

//Swaps a[i] with b[n - 1 - i] for each i in [0, n), when seg_is_restrict_swappable
//is false
template <class RAIter>
BOOST_CONTAINER_FORCEINLINE void seg_reverse_swap_n
   (RAIter a, RAIter b, typename iterator_traits<RAIter>::difference_type n, dtl::false_)
{
   b += n;
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(; n; --n) {
      --b;
      boost::adl_move_swap(*a, *b);
      ++a;
   }
}

template <class RAIter>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c<seg_is_ra_iterator<RAIter>::value>::type
   segmented_reverse_dispatch(RAIter first, RAIter last, non_segmented_iterator_tag)
{
   typedef typename iterator_traits<RAIter>::difference_type difference_type;
   const difference_type pairs = (last - first) / difference_type(2);
   (seg_reverse_swap_n)( first, last - pairs, pairs
                       , dtl::bool_<seg_is_restrict_swappable<RAIter, RAIter, seg_adl_swap_t>::value>());
}
#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//////////////////////////////////////////////
// segmented_reverse_disjoint_ranges: swaps elements between
// [f, f_end) (forward) and [l_beg, l) (backward).
// Returns segduo with the final positions of f and l.
// At least one side is fully consumed on return.
//////////////////////////////////////////////

//Random-access iterators use the overload below, if it is enabled
template <class It>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !(BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS && seg_is_ra_iterator<It>::value)
   , segduo<It, It> >::type
   segmented_reverse_disjoint_ranges
   (It f, It const f_end, It const l_beg, It l, non_segmented_iterator_tag)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while (f != f_end && l != l_beg) {
      --l;
      boost::adl_move_swap(*f, *l);
      ++f;
   }
   return segduo<It, It>(f, l);
}

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
template <class It>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c<seg_is_ra_iterator<It>::value, segduo<It, It> >::type
   segmented_reverse_disjoint_ranges
   (It f, It const f_end, It const l_beg, It l, non_segmented_iterator_tag)
{
   typedef typename iterator_traits<It>::difference_type difference_type;

   const difference_type n_f = f_end - f;
   const difference_type n_l = l - l_beg;
   const difference_type n = n_f < n_l ? n_f : n_l;
   l -= n;
   (seg_reverse_swap_n)(f, l, n, dtl::bool_<seg_is_restrict_swappable<It, It, seg_adl_swap_t>::value>());
   return segduo<It, It>(f + n, l);
}
#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

template <class It>
segduo<It, It> segmented_reverse_disjoint_ranges(It f, It f_end, It l_beg, It l, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<It>        traits;
   typedef typename traits::segment_iterator    segment_iterator;
   typedef typename traits::local_iterator      local_iterator;
   typedef typename segmented_iterator_traits
      <local_iterator>::is_segmented_iterator   is_local_seg_t;

   //Nothing to swap here if a range is empty
   if (BOOST_UNLIKELY(f == f_end || l == l_beg))
      return segduo<It, It>(f, l);

   segment_iterator       fs     = traits::segment(f);
   const segment_iterator fs_end = traits::segment(f_end);
   local_iterator         fi     = traits::local(f);

   segment_iterator       ls     = traits::segment(l);
   const segment_iterator ls_beg = traits::segment(l_beg);
   local_iterator         li     = traits::local(l);

   while (true) {
      const local_iterator fi_end = (fs == fs_end) ? traits::local(f_end) : traits::end(fs);
      const local_iterator li_beg = (ls == ls_beg) ? traits::local(l_beg) : traits::begin(ls);
      {
         const segduo<local_iterator, local_iterator> r =
            segmented_reverse_disjoint_ranges(fi, fi_end, li_beg, li, is_local_seg_t());
         fi = r.first;
         li = r.second;
      }

      if (fi == fi_end) {
         if (fs == fs_end)
            break;
         ++fs;
         fi = traits::begin(fs);
      }
      if (li == li_beg) {
         if (ls == ls_beg)
            break;
         --ls;
         li = traits::end(ls);
      }
   }

   return segduo<It, It>(traits::compose(fs, fi), traits::compose(ls, li));
}

template <class SegIt>
void segmented_reverse_dispatch(SegIt first, SegIt last, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegIt>     traits;
   typedef typename traits::segment_iterator    segment_iterator;
   typedef typename traits::local_iterator      local_iterator;
   typedef typename segmented_iterator_traits
      <local_iterator>::is_segmented_iterator   is_local_seg_t;

   segment_iterator sf = traits::segment(first);
   segment_iterator sl = traits::segment(last);
   local_iterator f_loc = traits::local(first);
   local_iterator l_loc = traits::local(last);

   while (sf != sl) {
      const local_iterator f_end = traits::end(sf);
      const local_iterator l_beg = traits::begin(sl);

      const segduo<local_iterator, local_iterator> r =
         segmented_reverse_disjoint_ranges(f_loc, f_end, l_beg, l_loc, is_local_seg_t());
      f_loc = r.first;
      l_loc = r.second;

      if (f_loc == f_end) {
         ++sf;
         f_loc = traits::begin(sf);
         if (sf == sl)
            break;
      }
      if (l_loc == l_beg) {
         --sl;
         l_loc = traits::end(sl);
      }
   }

   segmented_reverse_dispatch(f_loc, l_loc, is_local_seg_t());
}

} // namespace detail_algo

//! Reverses the order of elements in [first, last).
//! When the iterator is segmented, exploits segmentation on both
//! the forward and backward sides to reduce per-element overhead.
template <class BidirIter>
BOOST_CONTAINER_FORCEINLINE
void segmented_reverse(BidirIter first, BidirIter last)
{
   typedef segmented_iterator_traits<BidirIter> traits;
   detail_algo::segmented_reverse_dispatch
      ( first, last
      , typename traits::is_segmented_iterator());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_REVERSE_HPP
