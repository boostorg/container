//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_N_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_N_HPP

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

template <class InIter, class Size, class OutIter>
OutIter segmented_copy_n(InIter first, Size count, OutIter result);

namespace detail_algo {

//Loop of the leaves: copies at most count elements and stops when one of the
//ranges ends
template <bool Move, class SrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIt, DstIt, std::size_t>
segmented_copy_n_loop
   (SrcIt first, SrcSent last, std::size_t count, DstIt d_first, DstSent d_last)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(count) {
      if(BOOST_UNLIKELY(d_first == d_last || first == last))
         break;
      transfer_it_op<Move>::apply(d_first, first);
      ++d_first;
      ++first;
      --count;
   }
   return segtrio<SrcIt, DstIt, std::size_t>(first, d_first, count);
}

//Leaf: two non-segmented ranges, the source is not a random-access range
template <bool Move, class SrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !seg_is_ra_range<SrcIt, SrcSent>::value
   , segtrio<SrcIt, DstIt, std::size_t> >::type
segmented_copy_n_bounded
   ( SrcIt first, SrcSent last, std::size_t count, DstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   return (segmented_copy_n_loop<Move>)(first, last, count, d_first, d_last);
}

//Leaf: random-access source, other destination. count is limited to the
//source length, so the loop has no end test for the source.
template <bool Move, class RASrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_range<RASrcIt, SrcSent>::value && !is_random_access_or_better_iterator<DstIt>::value
   , segtrio<RASrcIt, DstIt, std::size_t> >::type
segmented_copy_n_bounded
   ( RASrcIt first, SrcSent last, std::size_t count, DstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const std::size_t n = (seg_ra_count_n)(count, first, last);
   const segtrio<RASrcIt, DstIt, std::size_t> r = (segmented_copy_n_loop<Move>)
      (first, unreachable_sentinel_t(), n, d_first, d_last);
   return segtrio<RASrcIt, DstIt, std::size_t>(r.first, r.second, count - (n - r.third));
}

//Leaf: contiguous ranges and trivially assignable elements, one memmove
template <bool Move, class SrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_memmove_src_dst<Move, SrcIt, SrcSent, DstIt>::value
   , segtrio<SrcIt, DstIt, std::size_t> >::type
segmented_copy_n_bounded
   ( SrcIt first, SrcSent last, std::size_t count, DstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const std::size_t n = (seg_ra_count_n)((seg_ra_count_n)(count, first, last), d_first, d_last);
   first = dtl::memmove_n_source_dest(first, n, d_first);
   return segtrio<SrcIt, DstIt, std::size_t>(first, d_first, count - n);
}

//Leaf: two random-access ranges. The number of elements is computed once,
//so the loop has no end tests.
template <bool Move, class RASrcIt, class SrcSent, class RADstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_src_dst<RASrcIt, SrcSent, RADstIt>::value
      && !seg_is_memmove_src_dst<Move, RASrcIt, SrcSent, RADstIt>::value
   , segtrio<RASrcIt, RADstIt, std::size_t> >::type
segmented_copy_n_bounded
   ( RASrcIt first, SrcSent last, std::size_t count, RADstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const std::size_t n = (seg_ra_count_n)((seg_ra_count_n)(count, first, last), d_first, d_last);
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(std::size_t i = n; i; --i) {
      transfer_it_op<Move>::apply(d_first, first);
      ++d_first;
      ++first;
   }
   return segtrio<RASrcIt, RADstIt, std::size_t>(first, d_first, count - n);
}

//Non-segmented source, segmented destination: walks the destination segments
template <bool Move, class SrcIt, class SrcSent, class SegDstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIt, SegDstIt, std::size_t> segmented_copy_n_bounded
   ( SrcIt first, SrcSent last, std::size_t count, SegDstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegDstIt>   traits_d;
   typedef typename traits_d::local_iterator     local_iterator_d;
   typedef typename traits_d::segment_iterator   segment_iterator_d;
   typedef typename segmented_iterator_traits<local_iterator_d>::is_segmented_iterator is_local_seg_d_t;
   typedef seg_dst_bound<traits_d, DstSent>      bound_d_t;
   typedef segtrio<SrcIt, local_iterator_d, std::size_t>  local_result_t;
   typedef segtrio<SrcIt, SegDstIt, std::size_t>          result_t;

   //With nothing to copy, the segment of d_first can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(!count || first == last || d_first == d_last))
      return result_t(first, d_first, count);

   segment_iterator_d sfirst = traits_d::segment(d_first);
   const typename bound_d_t::segment_type slast = bound_d_t::segment(d_last);
   local_iterator_d lb = traits_d::local(d_first);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_result_t r = (segmented_copy_n_bounded<Move>)
         ( first, last, count, lb, bound_d_t::local_end(sfirst, last_seg, d_last)
         , non_segmented_iterator_tag(), is_local_seg_d_t());
      first = r.first;
      count = r.third;
      if(last_seg || BOOST_UNLIKELY(!count || first == last))
         return result_t(first, traits_d::compose(sfirst, r.second), count);
      ++sfirst;
      lb = traits_d::begin(sfirst);
   }
}

//Segmented source: each local range is copied to the destination, segmented
//or not, until count is zero or the destination ends. last is an iterator of
//the range or unreachable_sentinel_t (then each local range ends at the end
//of its segment).
template <bool Move, class SegIt, class SrcSent, class DstIt, class DstSent, class SegD>
segtrio<SegIt, DstIt, std::size_t> segmented_copy_n_bounded
   ( SegIt first, SrcSent last, std::size_t count, DstIt d_first, DstSent d_last
   , segmented_iterator_tag, SegD)
{
   typedef segmented_iterator_traits<SegIt>      traits;
   typedef typename traits::local_iterator       local_iterator;
   typedef typename traits::segment_iterator     segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef seg_dst_bound<traits, SrcSent>        bound_t;
   typedef segtrio<local_iterator, DstIt, std::size_t>  local_result_t;
   typedef segtrio<SegIt, DstIt, std::size_t>           result_t;

   //With nothing to copy, the segment of first can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(!count || first == last || d_first == d_last))
      return result_t(first, d_first, count);

   segment_iterator sfirst = traits::segment(first);
   const typename bound_t::segment_type slast = bound_t::segment(last);
   local_iterator lb = traits::local(first);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_result_t r = (segmented_copy_n_bounded<Move>)
         ( lb, bound_t::local_end(sfirst, last_seg, last), count, d_first, d_last
         , is_local_seg_t(), SegD());
      d_first = r.second;
      count   = r.third;
      if(last_seg || BOOST_UNLIKELY(!count || d_first == d_last))
         return result_t(traits::compose(sfirst, r.first), d_first, count);
      ++sfirst;
      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo

//! Copies \c count elements from the range beginning at \c first to
//! the range beginning at \c result. If \c count is not positive, does
//! nothing and returns \c result. Exploits segmentation on both
//! input and output. Trivially copyable elements are copied with memmove
//! when the iterators of both ranges (or of their segments) are contiguous.
template <class InIter, class Size, class OutIter>
BOOST_CONTAINER_FORCEINLINE
OutIter segmented_copy_n(InIter first, Size count, OutIter result)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return result;
   //A valid count is not bigger than the range, so it fits in std::size_t. The internal
   //functions use only std::size_t: a segment length converted to a narrower Size is truncated.
   return detail_algo::segmented_copy_n_bounded<false>
      ( first, unreachable_sentinel_t(), static_cast<std::size_t>(count), result, unreachable_sentinel_t()
      , typename segmented_iterator_traits<InIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator()).second;
}

//! Copies \c count elements from the range beginning at \c first to the
//! range beginning at \c result, as segmented_copy_n does, and returns the
//! end of the source range. If \c count is not positive, does nothing and
//! returns \c first.
template <class InIter, class Size, class OutIter>
BOOST_CONTAINER_FORCEINLINE
InIter segmented_copy_n_source(InIter first, Size count, OutIter result)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return first;
   //See segmented_copy_n for the conversion to std::size_t
   return detail_algo::segmented_copy_n_bounded<false>
      ( first, unreachable_sentinel_t(), static_cast<std::size_t>(count), result, unreachable_sentinel_t()
      , typename segmented_iterator_traits<InIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator()).first;
}

//! Copies elements from the range beginning at \c first to [dst_first, dst_last)
//! until \c count elements are copied or the destination ends:
//! min(count, distance(dst_first, dst_last)) elements are copied. Returns the
//! positions after the last copied element in both ranges. If \c count is not
//! positive, does nothing and returns \c first and \c dst_first.
//! Segmentation is exploited on both ranges, and contiguous ranges use the
//! same memmove as the overload with no bound.
//!
//! Note: \c dst_last must have the type of \c dst_first: the end of a
//! segmented destination gives the last segment.
template <class InIter, class Size, class OutIter>
BOOST_CONTAINER_FORCEINLINE
std::pair<InIter, OutIter> segmented_copy_n(InIter first, Size count, OutIter dst_first, OutIter dst_last)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return std::pair<InIter, OutIter>(first, dst_first);
   //See segmented_copy_n for the conversion to std::size_t
   const segtrio<InIter, OutIter, std::size_t> r = detail_algo::segmented_copy_n_bounded<false>
      ( first, unreachable_sentinel_t(), static_cast<std::size_t>(count), dst_first, dst_last
      , typename segmented_iterator_traits<InIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator());
   return std::pair<InIter, OutIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_COPY_N_HPP
