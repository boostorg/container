//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_BACKWARD_N_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_BACKWARD_N_HPP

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
#include <boost/container/detail/std_fwd.hpp>
#include <boost/container/detail/iterator.hpp>
#include <boost/intrusive/detail/minimal_pair_header.hpp>   //pair

namespace boost {
namespace container {

template <class BidirIter, class Size, class BidirOutIter>
BidirOutIter segmented_copy_backward_n(BidirIter last, Size count, BidirOutIter d_last);

template <class BidirIter, class Size, class BidirOutIter>
std::pair<BidirIter, BidirOutIter> segmented_copy_backward_n
   (BidirIter last, Size count, BidirOutIter d_first, BidirOutIter d_last);

namespace detail_algo {

//Loop of the leaves: copies at most count elements and stops when one of the
//ranges reaches its bound
template <bool Move, class SrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIt, DstIt, std::size_t>
segmented_copy_backward_n_loop
   (SrcIt last, SrcSent first, std::size_t count, DstIt d_last, DstSent d_first)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(count) {
      if(BOOST_UNLIKELY(d_last == d_first || last == first))
         break;
      --d_last;
      --last;
      transfer_it_op<Move>::apply(d_last, last);
      --count;
   }
   return segtrio<SrcIt, DstIt, std::size_t>(last, d_last, count);
}

//Leaf: two non-segmented ranges, the source is not a random-access range
template <bool Move, class SrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !seg_is_ra_range<SrcIt, SrcSent>::value
   , segtrio<SrcIt, DstIt, std::size_t> >::type
segmented_copy_backward_n_bounded
   ( SrcIt last, SrcSent first, std::size_t count, DstIt d_last, DstSent d_first
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   return (segmented_copy_backward_n_loop<Move>)(last, first, count, d_last, d_first);
}

//Leaf: random-access source, other destination. count is limited to the
//source length, so the loop has no bound test for the source.
template <bool Move, class RASrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_range<RASrcIt, SrcSent>::value && !is_random_access_or_better_iterator<DstIt>::value
   , segtrio<RASrcIt, DstIt, std::size_t> >::type
segmented_copy_backward_n_bounded
   ( RASrcIt last, SrcSent first, std::size_t count, DstIt d_last, DstSent d_first
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const std::size_t n = (seg_ra_count_n)(count, first, last);
   const segtrio<RASrcIt, DstIt, std::size_t> r = (segmented_copy_backward_n_loop<Move>)
      (last, unreachable_sentinel_t(), n, d_last, d_first);
   return segtrio<RASrcIt, DstIt, std::size_t>(r.first, r.second, count - (n - r.third));
}

//Leaf: contiguous ranges and trivially assignable elements, one memmove
//(the ranges can overlap)
template <bool Move, class SrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_memmove_src_dst<Move, SrcIt, SrcSent, DstIt>::value
   , segtrio<SrcIt, DstIt, std::size_t> >::type
segmented_copy_backward_n_bounded
   ( SrcIt last, SrcSent first, std::size_t count, DstIt d_last, DstSent d_first
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   typedef typename iterator_traits<SrcIt>::difference_type src_difference_type;
   typedef typename iterator_traits<DstIt>::difference_type dst_difference_type;
   const std::size_t n = (seg_ra_count_n)((seg_ra_count_n)(count, first, last), d_first, d_last);
   last   -= static_cast<src_difference_type>(n);
   d_last -= static_cast<dst_difference_type>(n);
   (void)dtl::memmove_n(last, n, d_last);
   return segtrio<SrcIt, DstIt, std::size_t>(last, d_last, count - n);
}

//Leaf: two random-access ranges. The number of elements is computed once,
//so the loop has no bound tests.
template <bool Move, class RASrcIt, class SrcSent, class RADstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_src_dst<RASrcIt, SrcSent, RADstIt>::value
      && !seg_is_memmove_src_dst<Move, RASrcIt, SrcSent, RADstIt>::value
   , segtrio<RASrcIt, RADstIt, std::size_t> >::type
segmented_copy_backward_n_bounded
   ( RASrcIt last, SrcSent first, std::size_t count, RADstIt d_last, DstSent d_first
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const std::size_t n = (seg_ra_count_n)((seg_ra_count_n)(count, first, last), d_first, d_last);
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(std::size_t i = n; i; --i) {
      --d_last;
      --last;
      transfer_it_op<Move>::apply(d_last, last);
   }
   return segtrio<RASrcIt, RADstIt, std::size_t>(last, d_last, count - n);
}

//Non-segmented source, segmented destination: walks the destination
//segments from the last one
template <bool Move, class SrcIt, class SrcSent, class SegDstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIt, SegDstIt, std::size_t> segmented_copy_backward_n_bounded
   ( SrcIt last, SrcSent first, std::size_t count, SegDstIt d_last, DstSent d_first
   , non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegDstIt>   traits_d;
   typedef typename traits_d::local_iterator     local_iterator_d;
   typedef typename traits_d::segment_iterator   segment_iterator_d;
   typedef typename segmented_iterator_traits<local_iterator_d>::is_segmented_iterator is_local_seg_d_t;
   typedef seg_dst_bound<traits_d, DstSent>      bound_d_t;
   typedef segtrio<SrcIt, local_iterator_d, std::size_t>  local_result_t;
   typedef segtrio<SrcIt, SegDstIt, std::size_t>          result_t;

   //With nothing to copy, the segment of d_last can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(!count || last == first || d_last == d_first))
      return result_t(last, d_last, count);

   segment_iterator_d slast = traits_d::segment(d_last);
   const typename bound_d_t::segment_type sfirst = bound_d_t::segment(d_first);
   local_iterator_d le = traits_d::local(d_last);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool first_seg = slast == sfirst;
      const local_result_t r = (segmented_copy_backward_n_bounded<Move>)
         ( last, first, count, le, bound_d_t::local_begin(slast, first_seg, d_first)
         , non_segmented_iterator_tag(), is_local_seg_d_t());
      last  = r.first;
      count = r.third;
      if(first_seg || BOOST_UNLIKELY(!count || last == first))
         return result_t(last, traits_d::compose(slast, r.second), count);
      --slast;
      le = traits_d::end(slast);
   }
}

//Segmented source: each local range, from the last one, is copied to the
//destination, segmented or not, until count is zero or the destination
//reaches its bound. first is an iterator of the range or
//unreachable_sentinel_t (then each local range starts at the begin of its
//segment).
template <bool Move, class SegIt, class SrcSent, class DstIt, class DstSent, class SegD>
segtrio<SegIt, DstIt, std::size_t> segmented_copy_backward_n_bounded
   ( SegIt last, SrcSent first, std::size_t count, DstIt d_last, DstSent d_first
   , segmented_iterator_tag, SegD)
{
   typedef segmented_iterator_traits<SegIt>      traits;
   typedef typename traits::local_iterator       local_iterator;
   typedef typename traits::segment_iterator     segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef seg_dst_bound<traits, SrcSent>        bound_t;
   typedef segtrio<local_iterator, DstIt, std::size_t>  local_result_t;
   typedef segtrio<SegIt, DstIt, std::size_t>           result_t;

   //With nothing to copy, the segment of last can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(!count || last == first || d_last == d_first))
      return result_t(last, d_last, count);

   segment_iterator slast = traits::segment(last);
   const typename bound_t::segment_type sfirst = bound_t::segment(first);
   local_iterator le = traits::local(last);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool first_seg = slast == sfirst;
      const local_result_t r = (segmented_copy_backward_n_bounded<Move>)
         ( le, bound_t::local_begin(slast, first_seg, first), count, d_last, d_first
         , is_local_seg_t(), SegD());
      d_last = r.second;
      count  = r.third;
      if(first_seg || BOOST_UNLIKELY(!count || d_last == d_first))
         return result_t(traits::compose(slast, r.first), d_last, count);
      --slast;
      le = traits::end(slast);
   }
}

} // namespace detail_algo

//! Copies the \c count elements that end at \c last to the range that ends at
//! \c d_last, from the last element to the first one, and returns the
//! beginning of the destination range. If \c count is not positive, does
//! nothing and returns \c d_last. The ranges can overlap when \c d_last is
//! not in <code>(last - count, last]</code>. Exploits segmentation on both
//! input and output. Trivially copyable elements are copied with memmove when
//! the iterators of both ranges (or of their segments) are contiguous.
template <class BidirIter, class Size, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
BidirOutIter segmented_copy_backward_n(BidirIter last, Size count, BidirOutIter d_last)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return d_last;
   //A valid count is not bigger than the range, so it fits in std::size_t. The internal
   //functions use only std::size_t: a segment length converted to a narrower Size is truncated.
   return detail_algo::segmented_copy_backward_n_bounded<false>
      ( last, unreachable_sentinel_t(), static_cast<std::size_t>(count), d_last, unreachable_sentinel_t()
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<BidirOutIter>::is_segmented_iterator()).second;
}

//! Copies the \c count elements that end at \c last to the range that ends at
//! \c d_last, as segmented_copy_backward_n does, and returns the beginning of
//! the source range. If \c count is not positive, does nothing and returns
//! \c last.
template <class BidirIter, class Size, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
BidirIter segmented_copy_backward_n_source(BidirIter last, Size count, BidirOutIter d_last)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return last;
   //See segmented_copy_backward_n for the conversion to std::size_t
   return detail_algo::segmented_copy_backward_n_bounded<false>
      ( last, unreachable_sentinel_t(), static_cast<std::size_t>(count), d_last, unreachable_sentinel_t()
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<BidirOutIter>::is_segmented_iterator()).first;
}

//! Copies the \c count elements that end at \c last to [d_first, d_last), from
//! the last element to the first one, until \c count elements are copied or
//! the destination reaches its beginning:
//! min(count, distance(d_first, d_last)) elements are copied. Returns the
//! position of the first copied element in the source and in the destination.
//! If \c count is not positive, does nothing and returns \c last and
//! \c d_last.
//!
//! Note: \c d_first must have the type of \c d_last.
template <class BidirIter, class Size, class BidirOutIter>
BOOST_CONTAINER_FORCEINLINE
std::pair<BidirIter, BidirOutIter> segmented_copy_backward_n
   (BidirIter last, Size count, BidirOutIter d_first, BidirOutIter d_last)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return std::pair<BidirIter, BidirOutIter>(last, d_last);
   //See segmented_copy_backward_n for the conversion to std::size_t
   const segtrio<BidirIter, BidirOutIter, std::size_t> r = detail_algo::segmented_copy_backward_n_bounded<false>
      ( last, unreachable_sentinel_t(), static_cast<std::size_t>(count), d_last, d_first
      , typename segmented_iterator_traits<BidirIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<BidirOutIter>::is_segmented_iterator());
   return std::pair<BidirIter, BidirOutIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_BACKWARD_N_HPP
