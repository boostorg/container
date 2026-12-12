//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MISMATCH_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MISMATCH_HPP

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
#include <boost/intrusive/detail/minimal_pair_header.hpp>   //pair

namespace boost {
namespace container {

template <class InpIter1, class Sent, class InpIter2, class BinaryPred>
std::pair<InpIter1, InpIter2> segmented_mismatch(InpIter1 first1, Sent last1, InpIter2 first2, BinaryPred pred);

template <class InpIter1, class Sent, class InpIter2>
std::pair<InpIter1, InpIter2> segmented_mismatch(InpIter1 first1, Sent last1, InpIter2 first2);

template <class InpIter1, class Sent1, class InpIter2, class Sent2, class BinaryPred>
std::pair<InpIter1, InpIter2> segmented_mismatch(InpIter1 first1, Sent1 last1, InpIter2 first2, Sent2 last2, BinaryPred pred);

template <class InpIter1, class Sent1, class InpIter2>
std::pair<InpIter1, InpIter2> segmented_mismatch(InpIter1 first1, Sent1 last1, InpIter2 first2, InpIter2 last2);

namespace detail_algo {

template <class SrcIter, class Sent, class Iter2, class Iter2Sent, class BinaryPred, class Tag1, class Tag2>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c<!Tag1::value && !Tag2::value, segtrio<SrcIter, Iter2, bool> >::type
segmented_mismatch_bounded
   (SrcIter first1, Sent last1, Iter2 first2, Iter2Sent last2, BinaryPred pred, Tag1, Tag2)
{
   typedef segtrio<SrcIter, Iter2, bool> result_t;

   bool stop = true;

   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   for(; first1 != last1; ++first1) {
      if(first2 == last2) {
         stop = false;
         break;
      }

      if(!pred(*first1, *first2))
         break;
      ++first2;
   }

   return result_t(first1, first2, stop);
}

//True when the random-access leaf can compare with memcmp
template <class It1, class It2, class BinaryPred>
struct seg_use_memcmp_equal
{
   static const bool value = dtl::is_same<BinaryPred, segmented_memcmp_equal_to>::value
      && dtl::is_memcmp_equality_comparable<It1, It2>::value;
};

//Random-access leaf, memcmp version (segmented_equal only). The ranges are
//compared with one memcmp call. When they differ, the returned positions are
//first1 and first2: the caller only tests that first1 is not last1.
//last2 is an iterator or unreachable_sentinel_t.
template <class RASrcIter, class RAIter2, class Iter2Sent, class BinaryPred>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < is_random_access_or_better_iterator<RASrcIter>::value && seg_use_memcmp_equal<RASrcIter, RAIter2, BinaryPred>::value
   , segtrio<RASrcIter, RAIter2, bool> >::type
segmented_mismatch_bounded
   (RASrcIter first1, RASrcIter last1, RAIter2 first2, Iter2Sent last2, BinaryPred,
    const non_segmented_iterator_tag &, const non_segmented_iterator_tag &)
{
   typedef segtrio<RASrcIter, RAIter2, bool> result_t;
   typedef typename iterator_traits<RASrcIter>::difference_type difference_type;
   typedef typename iterator_traits<RAIter2>::difference_type difference_type2;

   const difference_type n = (seg_ra_count)(first1, last1, first2, last2);
   if(dtl::memcmp_n(first1, first2, std::size_t(n)) != 0)
      return result_t(first1, first2, true);
   first1 += n;
   first2 += difference_type2(n);
   return result_t(first1, first2, first1 == last1);
}

template <class RASrcIter, class RAIter2, class BinaryPred>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < is_random_access_or_better_iterator<RASrcIter>::value && is_random_access_or_better_iterator<RAIter2>::value
      && !seg_use_memcmp_equal<RASrcIter, RAIter2, BinaryPred>::value
   , segtrio<RASrcIter, RAIter2, bool> >::type
segmented_mismatch_bounded
   (RASrcIter first1, RASrcIter last1, RAIter2 first2, RAIter2 last2, BinaryPred pred,
    const non_segmented_iterator_tag &, const non_segmented_iterator_tag &)
{
   typedef segtrio<RASrcIter, RAIter2, bool> result_t;
   typedef typename iterator_traits<RASrcIter>::difference_type difference_type;
   const difference_type src_n  = last1 - first1;
   const difference_type iter2_n = difference_type(last2 - first2);
   difference_type n = src_n < iter2_n ? src_n : iter2_n;

   bool stop;

   BOOST_CONTAINER_SEGMENTED_UNROLL(4)
   while(n) {
      --n;
      if (!pred(*first1, *first2)) {
         stop = true;
         goto out_path;
      }
      ++first1;
      ++first2;
   }
   //Derived from first1/last1 and not from src_n/iter2_n: comparing the two
   //lengths again would force the min above to be materialised as a value and
   //costs the cmov.
   stop = first1 == last1;

   out_path:
   return result_t(first1, first2, stop);
}

//Non-segmented first range, segmented second range. The bound of the second
//range is an iterator or unreachable_sentinel_t: seg_dst_bound gives the end
//of each local range.
template <class SrcIter, class Sent, class SegIter2, class Iter2Sent, class BinaryPred>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIter, SegIter2, bool> segmented_mismatch_bounded
   (SrcIter first1, Sent last1, SegIter2 first2, Iter2Sent last2, BinaryPred pred,
    non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegIter2>       traits2;
   typedef typename traits2::local_iterator          local_iterator2;
   typedef typename traits2::segment_iterator        segment_iterator2;
   typedef typename segmented_iterator_traits<local_iterator2>::is_segmented_iterator is_local_seg2_t;
   typedef seg_dst_bound<traits2, Iter2Sent>         bound2_t;

   typedef segtrio<SrcIter, SegIter2, bool>          result_t;
   typedef segtrio<SrcIter, local_iterator2, bool>   local_result_t;

   if(BOOST_UNLIKELY(first1 == last1))
      return result_t(first1, first2, true);

   segment_iterator2 sfirst = traits2::segment(first2);
   const typename bound2_t::segment_type slast = bound2_t::segment(last2);

   local_iterator2 lb2 = traits2::local(first2);

   //One loop for both cases, so the leaf is inlined only once
   for(;;) {
      const bool last_seg = sfirst == slast;
      const local_result_t r = (segmented_mismatch_bounded)
         ( first1, last1, lb2, bound2_t::local_end(sfirst, last_seg, last2), pred
         , non_segmented_iterator_tag(), is_local_seg2_t());
      first1 = r.first;
      //A false flag says that only the local range of the second range ended
      if(last_seg || BOOST_UNLIKELY(r.third))
         return result_t(first1, traits2::compose(sfirst, r.second), r.third);
      ++sfirst;
      lb2 = traits2::begin(sfirst);
   }
}

//Segmented first range: each local range is compared with the second range,
//segmented or not
template <class SegIter, class Iter2, class Iter2Sent, class BinaryPred, class Tag2>
segtrio<SegIter, Iter2, bool> segmented_mismatch_bounded
   (SegIter first1, SegIter last1, Iter2 first2, Iter2Sent last2, BinaryPred pred,
    segmented_iterator_tag, Tag2)
{
   typedef segmented_iterator_traits<SegIter>  traits;
   typedef typename traits::local_iterator     local_iterator;
   typedef typename traits::segment_iterator   segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;

   typedef segtrio<SegIter, Iter2, bool>         result_t;
   typedef segtrio<local_iterator, Iter2, bool>  local_result_t;

   segment_iterator       sfirst = traits::segment(first1);
   segment_iterator const slast  = traits::segment(last1);

   local_iterator lb = traits::local(first1);

   //A local range is consumed unless a mismatch is found or the second range
   //ends
   for(;;) {
      //Partial segments (first and last) share this call site
      const bool last_seg = sfirst == slast;
      const local_iterator le = last_seg ? traits::local(last1) : traits::end(sfirst);
      {
         const local_result_t r = (segmented_mismatch_bounded)
            (lb, le, first2, last2, pred, is_local_seg_t(), Tag2());
         first2 = r.second;
         if(last_seg || BOOST_UNLIKELY(!r.third || r.first != le))
            return result_t(traits::compose(sfirst, r.first), first2, r.third);
      }

      //Middle segments keep their own call site: begin/end both come from
      //sfirst, so the leaf can be specialised for full segments
      for(++sfirst; sfirst != slast; ++sfirst) {
         const local_iterator me = traits::end(sfirst);
         const local_result_t r = (segmented_mismatch_bounded)
            (traits::begin(sfirst), me, first2, last2, pred, is_local_seg_t(), Tag2());
         first2 = r.second;
         if(BOOST_UNLIKELY(!r.third || r.first != me))
            return result_t(traits::compose(sfirst, r.first), first2, r.third);
      }

      lb = traits::begin(sfirst);
   }
}

} // namespace detail_algo

//! Returns a pair of iterators to the first elements where
//! \c pred(*it1, *it2) is false in [first1, last1) and the range
//! starting at \c first2, or {last1, first2 + N} if all match.
//! Exploits segmentation on both ranges.
template <class InpIter1, class Sent, class InpIter2, class BinaryPred>
BOOST_CONTAINER_FORCEINLINE std::pair<InpIter1, InpIter2>
segmented_mismatch(InpIter1 first1, Sent last1, InpIter2 first2, BinaryPred pred)
{
   typedef segmented_iterator_traits<InpIter2> traits2;
   const segtrio<InpIter1, InpIter2, bool> r = detail_algo::segmented_mismatch_bounded
      ( first1, last1, first2, unreachable_sentinel_t(), pred
      , typename detail_algo::sent_filter<InpIter1, Sent>::seg_t()
      , typename traits2::is_segmented_iterator());
   return std::pair<InpIter1, InpIter2>(r.first, r.second);
}

//! Returns a pair of iterators to the first mismatching elements
//! in [first1, last1) and the range starting at \c first2, or
//! {last1, first2 + N} if all elements match.
//! Exploits segmentation on both ranges.
template <class InpIter1, class Sent, class InpIter2>
BOOST_CONTAINER_FORCEINLINE std::pair<InpIter1, InpIter2>
segmented_mismatch(InpIter1 first1, Sent last1, InpIter2 first2)
{
   return boost::container::segmented_mismatch(first1, last1, first2, detail_algo::segmented_default_equal_to());
}

//! Returns a pair of iterators to the first elements where
//! \c pred(*it1, *it2) is false in [first1, last1) and [first2, last2),
//! or {last1, last2} if all elements in the common prefix match.
//! When the two ranges have different lengths, iteration stops at the end
//! of the shorter range; the returned pair then points to the end of the
//! shorter range and the corresponding position in the other range.
//! Exploits segmentation on both ranges.
template <class InpIter1, class Sent1, class InpIter2, class Sent2, class BinaryPred>
BOOST_CONTAINER_FORCEINLINE std::pair<InpIter1, InpIter2>
segmented_mismatch(InpIter1 first1, Sent1 last1, InpIter2 first2, Sent2 last2, BinaryPred pred)
{
   const segtrio<InpIter1, InpIter2, bool> r = detail_algo::segmented_mismatch_bounded
      ( first1, last1, first2, last2, pred
      , typename detail_algo::sent_filter<InpIter1, Sent1>::seg_t()
      , typename detail_algo::sent_filter<InpIter2, Sent2>::seg_t());
   return std::pair<InpIter1, InpIter2>(r.first, r.second);
}

//! Returns a pair of iterators to the first mismatching elements in
//! [first1, last1) and [first2, last2), or {last1, last2} if all elements
//! in the common prefix match. When the two ranges have different lengths,
//! iteration stops at the end of the shorter range.
//! Exploits segmentation on both ranges.
//!
//! Note: \c last2 must have the same type as \c first2. To pass a sentinel
//! type for the end of the second range, use the overload with an explicit
//! predicate.
template <class InpIter1, class Sent1, class InpIter2>
BOOST_CONTAINER_FORCEINLINE std::pair<InpIter1, InpIter2>
segmented_mismatch(InpIter1 first1, Sent1 last1, InpIter2 first2, InpIter2 last2)
{
   return boost::container::segmented_mismatch
      (first1, last1, first2, last2, detail_algo::segmented_default_equal_to());
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_MISMATCH_HPP
