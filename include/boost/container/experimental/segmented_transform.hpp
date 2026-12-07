//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_TRANSFORM_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_TRANSFORM_HPP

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
#include <boost/intrusive/detail/minimal_pair_header.hpp>   //pair

namespace boost {
namespace container {

template <class InIter, class Sent, class OutIter, class UnaryOp>
OutIter segmented_transform(InIter first, Sent last, OutIter result, UnaryOp op);

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// segmented_transform_bounded writes op(*first1, *first2) to the output until
// one of the three ranges ends, and returns the positions in the three
// ranges. d_last is unreachable_sentinel_t when the output has no end.
// Seg1, Seg2 and SegD tell if the ranges are segmented (Seg1 and Seg2 are
// non_segmented_iterator_tag when last1 or last2 is a sentinel):
// - Segmented first range: walks its segments.
// - Non-segmented first range, segmented second range: walks the segments of
//   the second range.
// - Non-segmented input ranges, segmented output: walks the output segments.
// - Three non-segmented ranges: the leaves.
//
// The unary transform uses the same functions: the second range is
// [null_iterator(), unreachable_sentinel_t) and op(*first1) is written.
//////////////////////////////////////////////////////////////////////////////

//Writes op(*first1, *first2) to *d_first
template <class OutIt, class It1, class It2, class Op>
BOOST_CONTAINER_FORCEINLINE void seg_transform_apply
   (const OutIt &d_first, const It1 &first1, const It2 &first2, Op &op)
{  *d_first = op(*first1, *first2);  }

//Unary transform: writes op(*first1) to *d_first
template <class OutIt, class It1, class Op>
BOOST_CONTAINER_FORCEINLINE void seg_transform_apply
   (const OutIt &d_first, const It1 &first1, const null_iterator &, Op &op)
{  *d_first = op(*first1);  }

//True when the three ranges use a random-access leaf
template <class It1, class Sent1, class It2, class Sent2, class OutIt>
struct seg_is_ra_transform
{
   static const bool value = BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
      && dtl::is_same<It1, Sent1>::value && seg_is_ra_iterator<It1>::value
      && (dtl::is_same<It2, Sent2>::value || dtl::is_same<unreachable_sentinel_t, Sent2>::value)
      && seg_is_ra_iterator<It2>::value && seg_is_ra_iterator<OutIt>::value;
};

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//True when an input range and the output start at the same address
template <class S, class D>
BOOST_CONTAINER_FORCEINLINE bool seg_transform_same_address(S *s, D *d)
{  return static_cast<const volatile void *>(s) == static_cast<const volatile void *>(d);  }

//The pointer of null_iterator is never the output
template <class D>
BOOST_CONTAINER_FORCEINLINE bool seg_transform_same_address(void *, D *)
{  return false;  }

//Writes op(s1[i], s2[i]) to d[i] for i in [0, n). The output does not overlap
//the input ranges, so the parameters are restrict and compilers can vectorize
//the loop. The input ranges are only read, so they can overlap.
template <class S1, class S2, class D, class Op>
BOOST_CONTAINER_FORCEINLINE void seg_restrict_transform_n
   (S1 *BOOST_RESTRICT s1, S2 *BOOST_RESTRICT s2, D *BOOST_RESTRICT d, std::size_t n, Op &op)
{
   for(std::size_t i = 0; i != n; ++i)
      d[i] = op(s1[i], s2[i]);
}

//Unary transform (the pointer of null_iterator): writes op(s1[i]) to d[i]
template <class S1, class D, class Op>
BOOST_CONTAINER_FORCEINLINE void seg_restrict_transform_n
   (S1 *BOOST_RESTRICT s1, void *, D *BOOST_RESTRICT d, std::size_t n, Op &op)
{
   for(std::size_t i = 0; i != n; ++i)
      d[i] = op(s1[i]);
}

//In-place call (the output is an input range): a loop without restrict
template <class S1, class S2, class D, class Op>
BOOST_CONTAINER_FORCEINLINE void seg_inplace_transform_n
   (S1 *s1, S2 *s2, D *d, std::size_t n, Op &op)
{
   for(std::size_t i = 0; i != n; ++i)
      d[i] = op(s1[i], s2[i]);
}

//Unary transform (the pointer of null_iterator): writes op(s1[i]) to d[i]
template <class S1, class D, class Op>
BOOST_CONTAINER_FORCEINLINE void seg_inplace_transform_n
   (S1 *s1, void *, D *d, std::size_t n, Op &op)
{
   for(std::size_t i = 0; i != n; ++i)
      d[i] = op(s1[i]);
}

//True when the random-access leaf can apply op with a loop on raw pointers:
//contiguous ranges (the second range can be null_iterator), input ranges
//that are not move iterators and an output type with trivial assignments.
template <class RAIt1, class RAIt2, class RAOutIt>
struct seg_is_restrict_transform
{
   typedef typename iterator_traits<RAOutIt>::value_type out_value_type;
   static const bool value =
      !dtl::is_move_iterator<RAIt1>::value && !dtl::is_move_iterator<RAIt2>::value
      && dtl::are_elements_contiguous<RAIt1>::value
      && (dtl::is_same<RAIt2, null_iterator>::value || dtl::are_elements_contiguous<RAIt2>::value)
      && dtl::are_elements_contiguous<RAOutIt>::value
      && dtl::is_trivially_copy_assignable<out_value_type>::value
      && dtl::is_trivially_move_assignable<out_value_type>::value;
};

//Leaf: three random-access ranges, when seg_is_restrict_transform is true
template <class RAIt1, class RAIt2, class Sent2, class RAOutIt, class OutSent, class Op>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_transform<RAIt1, RAIt1, RAIt2, Sent2, RAOutIt>::value
      && seg_is_restrict_transform<RAIt1, RAIt2, RAOutIt>::value
   , segtrio<RAIt1, RAIt2, RAOutIt> >::type
segmented_transform_bounded
   ( RAIt1 first1, RAIt1 last1, RAIt2 first2, Sent2 last2, RAOutIt d_first, OutSent d_last, Op op
   , non_segmented_iterator_tag, non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   typedef typename iterator_traits<RAIt1>::difference_type    difference_type;
   typedef typename iterator_traits<RAIt2>::difference_type    difference_type2;
   typedef typename iterator_traits<RAOutIt>::difference_type  out_difference_type;
   //The element types keep their constness, so op gets the source element
   //as the other leaves give it
   typedef typename boost::movelib::detail::iterator_to_element_ptr<RAIt1>::type    ptr1_t;
   typedef typename boost::movelib::detail::iterator_to_element_ptr<RAIt2>::type    ptr2_t;
   typedef typename boost::movelib::detail::iterator_to_element_ptr<RAOutIt>::type  ptrd_t;

   difference_type n = (seg_ra_count)(first1, last1, first2, last2);
   n = (seg_ra_count)(first1, first1 + n, d_first, d_last);
   //Avoid converting past-the-end iterators (debug checks might assert in operator->)
   if(BOOST_LIKELY(n != 0)) {
      const ptr1_t s1 = boost::movelib::iterator_to_raw_pointer(first1);
      const ptr2_t s2 = boost::movelib::iterator_to_raw_pointer(first2);
      const ptrd_t d  = boost::movelib::iterator_to_raw_pointer(d_first);
      const std::size_t sz = std::size_t(n);
      //The algorithm allows an in-place call (the output is an input range),
      //so restrict is used only when the output starts at another address
      if((seg_transform_same_address)(s1, d) || (seg_transform_same_address)(s2, d))
         (seg_inplace_transform_n)(s1, s2, d, sz, op);
      else
         (seg_restrict_transform_n)(s1, s2, d, sz, op);
   }
   return segtrio<RAIt1, RAIt2, RAOutIt>
      (first1 + n, first2 + difference_type2(n), d_first + out_difference_type(n));
}

#else    // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

template <class RAIt1, class RAIt2, class RAOutIt>
struct seg_is_restrict_transform
{
   static const bool value = false;
};

#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//Leaf: three non-segmented ranges
template <class It1, class Sent1, class It2, class Sent2, class OutIt, class OutSent, class Op>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !seg_is_ra_transform<It1, Sent1, It2, Sent2, OutIt>::value
   , segtrio<It1, It2, OutIt> >::type
segmented_transform_bounded
   ( It1 first1, Sent1 last1, It2 first2, Sent2 last2, OutIt d_first, OutSent d_last, Op op
   , non_segmented_iterator_tag, non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(; first1 != last1; ++first1) {
      if(BOOST_UNLIKELY(first2 == last2 || d_first == d_last))
         break;
      (seg_transform_apply)(d_first, first1, first2, op);
      ++first2;
      ++d_first;
   }
   return segtrio<It1, It2, OutIt>(first1, first2, d_first);
}

//Leaf: three random-access ranges. The number of elements is computed once,
//so the loop has no end tests for the second range and the output.
template <class RAIt1, class RAIt2, class Sent2, class RAOutIt, class OutSent, class Op>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_transform<RAIt1, RAIt1, RAIt2, Sent2, RAOutIt>::value
      && !seg_is_restrict_transform<RAIt1, RAIt2, RAOutIt>::value
   , segtrio<RAIt1, RAIt2, RAOutIt> >::type
segmented_transform_bounded
   ( RAIt1 first1, RAIt1 last1, RAIt2 first2, Sent2 last2, RAOutIt d_first, OutSent d_last, Op op
   , non_segmented_iterator_tag, non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   typedef typename iterator_traits<RAIt1>::difference_type difference_type;
   difference_type n = (seg_ra_count)(first1, last1, first2, last2);
   n = (seg_ra_count)(first1, first1 + n, d_first, d_last);
   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(; n; --n) {
      (seg_transform_apply)(d_first, first1, first2, op);
      ++first1;
      ++first2;
      ++d_first;
   }
   return segtrio<RAIt1, RAIt2, RAOutIt>(first1, first2, d_first);
}

//Non-segmented input ranges, segmented output: walks the output segments
template <class It1, class Sent1, class It2, class Sent2, class SegOutIt, class OutSent, class Op>
BOOST_CONTAINER_FORCEINLINE segtrio<It1, It2, SegOutIt> segmented_transform_bounded
   ( It1 first1, Sent1 last1, It2 first2, Sent2 last2, SegOutIt d_first, OutSent d_last, Op op
   , non_segmented_iterator_tag, non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegOutIt>   traits_d;
   typedef typename traits_d::local_iterator     local_iterator_d;
   typedef typename traits_d::segment_iterator   segment_iterator_d;
   typedef typename segmented_iterator_traits<local_iterator_d>::is_segmented_iterator is_local_seg_d_t;
   typedef seg_dst_bound<traits_d, OutSent>      bound_d_t;
   typedef segtrio<It1, It2, local_iterator_d>   local_result_t;

   //With nothing to write, the segment of d_first can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(first1 == last1 || first2 == last2 || d_first == d_last))
      return segtrio<It1, It2, SegOutIt>(first1, first2, d_first);

   segment_iterator_d sfirst = traits_d::segment(d_first);
   const typename bound_d_t::segment_type slast = bound_d_t::last_segment(d_last);
   local_iterator_d lb = traits_d::local(d_first);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_result_t r = (segmented_transform_bounded)
         ( first1, last1, first2, last2, lb, bound_d_t::local_end(sfirst, last_seg, d_last), op
         , non_segmented_iterator_tag(), non_segmented_iterator_tag(), is_local_seg_d_t());
      first1 = r.first;
      first2 = r.second;
      if(last_seg || BOOST_UNLIKELY(first1 == last1 || first2 == last2))
         return segtrio<It1, It2, SegOutIt>(first1, first2, traits_d::compose(sfirst, r.third));
      ++sfirst;
      lb = traits_d::begin(sfirst);
   }
}

//Non-segmented first range, segmented second range: walks the segments of
//the second range
template <class It1, class Sent1, class SegIt2, class Sent2, class OutIt, class OutSent, class Op, class SegD>
segtrio<It1, SegIt2, OutIt> segmented_transform_bounded
   ( It1 first1, Sent1 last1, SegIt2 first2, Sent2 last2, OutIt d_first, OutSent d_last, Op op
   , non_segmented_iterator_tag, segmented_iterator_tag, SegD)
{
   typedef segmented_iterator_traits<SegIt2>     traits2;
   typedef typename traits2::local_iterator      local_iterator2;
   typedef typename traits2::segment_iterator    segment_iterator2;
   typedef typename segmented_iterator_traits<local_iterator2>::is_segmented_iterator is_local_seg2_t;
   typedef seg_dst_bound<traits2, Sent2>         bound2_t;
   typedef segtrio<It1, local_iterator2, OutIt>  local_result_t;

   //With nothing to read, the segment of first2 can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(first1 == last1 || first2 == last2 || d_first == d_last))
      return segtrio<It1, SegIt2, OutIt>(first1, first2, d_first);

   segment_iterator2 sfirst = traits2::segment(first2);
   const typename bound2_t::segment_type slast = bound2_t::last_segment(last2);
   local_iterator2 lb = traits2::local(first2);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_result_t r = (segmented_transform_bounded)
         ( first1, last1, lb, bound2_t::local_end(sfirst, last_seg, last2), d_first, d_last, op
         , non_segmented_iterator_tag(), is_local_seg2_t(), SegD());
      first1  = r.first;
      d_first = r.third;
      if(last_seg || BOOST_UNLIKELY(first1 == last1 || d_first == d_last))
         return segtrio<It1, SegIt2, OutIt>(first1, traits2::compose(sfirst, r.second), d_first);
      ++sfirst;
      lb = traits2::begin(sfirst);
   }
}

//Segmented first range: each local range is processed with the second range
//and the output, segmented or not
template <class SegIt1, class It2, class Sent2, class OutIt, class OutSent, class Op, class Seg2, class SegD>
segtrio<SegIt1, It2, OutIt> segmented_transform_bounded
   ( SegIt1 first1, SegIt1 last1, It2 first2, Sent2 last2, OutIt d_first, OutSent d_last, Op op
   , segmented_iterator_tag, Seg2, SegD)
{
   typedef segmented_iterator_traits<SegIt1>     traits;
   typedef typename traits::local_iterator       local_iterator;
   typedef typename traits::segment_iterator     segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef segtrio<local_iterator, It2, OutIt>   local_result_t;

   segment_iterator       sfirst = traits::segment(first1);
   const segment_iterator slast  = traits::segment(last1);
   local_iterator         lb     = traits::local(first1);

   //A local range is consumed unless the second range or the output ends
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last1) : traits::end(sfirst);
      {
         const local_result_t r = (segmented_transform_bounded)
            (lb, le, first2, last2, d_first, d_last, op, is_local_seg_t(), Seg2(), SegD());
         first2  = r.second;
         d_first = r.third;
         if(last_seg || first2 == last2 || d_first == d_last)
            return segtrio<SegIt1, It2, OutIt>(traits::compose(sfirst, r.first), first2, d_first);
      }

      for(++sfirst; sfirst != slast; ++sfirst) {
         const local_result_t r = (segmented_transform_bounded)
            (traits::begin(sfirst), traits::end(sfirst), first2, last2, d_first, d_last, op, is_local_seg_t(), Seg2(), SegD());
         first2  = r.second;
         d_first = r.third;
         if(first2 == last2 || d_first == d_last)
            return segtrio<SegIt1, It2, OutIt>(traits::compose(sfirst, r.first), first2, d_first);
      }

      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo

//! Applies \c op to each element in [first, last) and writes the result
//! to the range beginning at \c result.
//! Segmentation is exploited on both input and output ranges.
template <class InIter, class Sent, class OutIter, class UnaryOp>
BOOST_CONTAINER_FORCEINLINE
OutIter segmented_transform (InIter first, Sent last, OutIter result, UnaryOp op)
{
   typedef detail_algo::sent_filter<InIter, Sent> filter_t;
   return detail_algo::segmented_transform_bounded
      ( first, last, null_iterator(), unreachable_sentinel_t()
      , result, unreachable_sentinel_t(), op
      , typename filter_t::seg_t(), non_segmented_iterator_tag()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator()).third;
}

//! Applies \c op to the elements of [first, last) and writes the results to
//! [d_first, d_last) until one of the ranges ends:
//! min(distance(first, last), distance(d_first, d_last)) elements are written.
//! Returns the positions after the last element read and written.
//! The output range can be the same as the input range.
//! Segmentation is exploited on both ranges.
//!
//! Note: \c d_last must have the type of \c d_first: the end of a
//! segmented output gives the last segment.
template <class InIter, class Sent, class OutIter, class UnaryOp>
BOOST_CONTAINER_FORCEINLINE
std::pair<InIter, OutIter> segmented_transform
   (InIter first, Sent last, OutIter d_first, OutIter d_last, UnaryOp op)
{
   typedef detail_algo::sent_filter<InIter, Sent> filter_t;
   const segtrio<InIter, null_iterator, OutIter> r = detail_algo::segmented_transform_bounded
      ( first, last, null_iterator(), unreachable_sentinel_t()
      , d_first, d_last, op
      , typename filter_t::seg_t(), non_segmented_iterator_tag()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator());
   return std::pair<InIter, OutIter>(r.first, r.third);
}

//! Applies \c op to the pairs of elements of [first1, last1) and
//! [first2, last2) and writes the results to the range beginning at
//! \c d_first until one of the input ranges ends. Returns the positions after
//! the last element read in both input ranges and after the last element
//! written.
//! The output range can be the same as one of the input ranges.
//! Segmentation is exploited on the three ranges.
template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter, class Op>
BOOST_CONTAINER_FORCEINLINE
segtrio<InIter1, InIter2, OutIter> segmented_transform
   (InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2, OutIter d_first, Op op)
{
   typedef detail_algo::sent_filter<InIter1, Sent1> filter1_t;
   typedef detail_algo::sent_filter<InIter2, Sent2> filter2_t;
   return detail_algo::segmented_transform_bounded
      ( first1, last1, first2, last2, d_first, unreachable_sentinel_t(), op
      , typename filter1_t::seg_t()
      , typename filter2_t::seg_t()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator());
}

//! Applies \c op to the pairs of elements of [first1, last1) and
//! [first2, last2) and writes the results to [d_first, d_last) until one of
//! the three ranges ends. Returns the positions after the last element read
//! in both input ranges and after the last element written.
//! The output range can be the same as one of the input ranges.
//! Segmentation is exploited on the three ranges.
//!
//! Note: \c d_last must have the type of \c d_first: the end of a
//! segmented output gives the last segment.
template <class InIter1, class Sent1, class InIter2, class Sent2, class OutIter, class Op>
BOOST_CONTAINER_FORCEINLINE
segtrio<InIter1, InIter2, OutIter> segmented_transform
   ( InIter1 first1, Sent1 last1, InIter2 first2, Sent2 last2
   , OutIter d_first, OutIter d_last, Op op)
{
   typedef detail_algo::sent_filter<InIter1, Sent1> filter1_t;
   typedef detail_algo::sent_filter<InIter2, Sent2> filter2_t;
   return detail_algo::segmented_transform_bounded
      ( first1, last1, first2, last2, d_first, d_last, op
      , typename filter1_t::seg_t()
      , typename filter2_t::seg_t()
      , typename segmented_iterator_traits<OutIter>::is_segmented_iterator());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_TRANSFORM_HPP
