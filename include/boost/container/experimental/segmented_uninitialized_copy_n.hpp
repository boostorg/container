//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_UNINITIALIZED_COPY_N_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_UNINITIALIZED_COPY_N_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/detail/segmented_common_algo.hpp>
#include <boost/container/experimental/segmented_destroy_n.hpp>
#include <boost/container/allocator_traits.hpp>
#include <boost/move/detail/iterator_to_raw_pointer.hpp>
#include <cstddef>
#include <boost/container/detail/std_fwd.hpp>
#include <boost/container/detail/iterator.hpp>
#include <boost/intrusive/detail/minimal_pair_header.hpp>   //pair

namespace boost {
namespace container {

//! True when <code>AllocTraits::construct(a, p, x)</code> for a T object only
//! constructs the object with placement new, so trivially copyable objects can
//! be copied with memmove. The default is true when the allocator has no
//! construct member, or is std::allocator. Allocator traits whose construct
//! only does placement new for trivially copyable types can specialize it.
template <class AllocTraits, class T>
struct segmented_construct_is_placement_new
{
   typedef typename AllocTraits::allocator_type allocator_type;
   static const bool value =
      !dtl::is_not_std_allocator<allocator_type>::value ||
      !dtl::has_member_function_callable_with_construct<allocator_type, T*, const T&>::value;
};

//! Boost.Container's allocator_traits: the containers copy trivially copyable
//! types with memmove for all allocators, and the segmented algorithms do the same.
template <class Allocator, class T>
struct segmented_construct_is_placement_new< ::boost::container::allocator_traits<Allocator>, T>
{
   static const bool value = true;
};

template <class AllocTraits, class InIter, class Size, class FwdIter>
FwdIter segmented_uninitialized_copy_n
   (typename AllocTraits::allocator_type &a, InIter first, Size count, FwdIter result);

template <class AllocTraits, class InIter, class Size, class FwdIter>
std::pair<InIter, FwdIter> segmented_uninitialized_copy_n
   (typename AllocTraits::allocator_type &a, InIter first, Size count, FwdIter d_first, FwdIter d_last);

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// The functions below copy (Move=false) or move (Move=true) construct the
// elements: segmented_uninitialized_copy_n and segmented_uninitialized_move_n
// share them.
//
// All of them receive a segmented_uninitialized_ctx: the allocator and the
// number of elements constructed by the leaf calls that returned. If a
// construction throws, the leaf destroys the elements it constructed, and
// the entry point destroys the elements counted in the context.
//////////////////////////////////////////////////////////////////////////////

template <class AllocTraits>
struct segmented_uninitialized_ctx
{
   typedef typename AllocTraits::allocator_type allocator_type;

   allocator_type &a;
   std::size_t done;

   BOOST_CONTAINER_FORCEINLINE explicit segmented_uninitialized_ctx(allocator_type &al)
      : a(al), done(0u)
   {}
};

template <bool> struct construct_it_op;
template <> struct construct_it_op<false>
{
   template <class AllocTraits, class DstIt, class SrcIt>
   BOOST_CONTAINER_FORCEINLINE static void apply(typename AllocTraits::allocator_type &a, DstIt& d, SrcIt& s)
   {  AllocTraits::construct(a, boost::movelib::iterator_to_raw_pointer(d), *s);  }
};
template <> struct construct_it_op<true>
{
   template <class AllocTraits, class DstIt, class SrcIt>
   BOOST_CONTAINER_FORCEINLINE static void apply(typename AllocTraits::allocator_type &a, DstIt& d, SrcIt& s)
   {  AllocTraits::construct(a, boost::movelib::iterator_to_raw_pointer(d), boost::move(*s));  }
};

//True when the elements of SrcIt can be copied (Move=false) or moved
//(Move=true) to the uninitialized elements of DstIt with memmove
template <class AllocTraits, bool Move, class SrcIt, class DstIt>
struct seg_is_memtransfer_constructible
{
   typedef typename iterator_traits<DstIt>::value_type value_type;
   static const bool value =
      segmented_construct_is_placement_new<AllocTraits, value_type>::value &&
      (Move ? dtl::is_memtransfer_move_constructible<SrcIt, DstIt>::value
            : dtl::is_memtransfer_copy_constructible<SrcIt, DstIt>::value);
};

//Destroys at the end of the scope the n_ elements beginning at first_, a
//non-segmented range. The owner increases n_ after each construction.
template <class AllocTraits, class FwdIter>
class segmented_destroy_flat_guard
{
   typedef typename AllocTraits::allocator_type allocator_type;

   segmented_destroy_flat_guard(const segmented_destroy_flat_guard &);
   segmented_destroy_flat_guard &operator=(const segmented_destroy_flat_guard &);

   allocator_type &a_;
   FwdIter first_;

   public:
   std::size_t n_;

   BOOST_CONTAINER_FORCEINLINE segmented_destroy_flat_guard(allocator_type &a, FwdIter first)
      : a_(a), first_(first), n_(0u)
   {}

   BOOST_CONTAINER_FORCEINLINE ~segmented_destroy_flat_guard()
   {
      (segmented_destroy_n_impl<AllocTraits>)(a_, first_, n_);
   }
};

//True when the elements are constructed with memmove
template <class AllocTraits, bool Move, class SrcIt, class SrcSent, class DstIt>
struct seg_is_memmove_uninitialized_copy_n
{
   static const bool value = seg_is_ra_range<SrcIt, SrcSent>::value
      && seg_is_memtransfer_constructible<AllocTraits, Move, SrcIt, DstIt>::value;
};

//Loop of the leaves: constructs at most count elements and stops when one of
//the ranges ends. If a construction throws, the elements constructed by this
//call are destroyed. Adds to ctx.done the number of elements constructed.
template <class AllocTraits, bool Move, class SrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIt, DstIt, std::size_t>
segmented_uninitialized_copy_n_loop
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SrcIt first, SrcSent last, std::size_t count, DstIt d_first, DstSent d_last)
{
   segmented_destroy_flat_guard<AllocTraits, DstIt> guard(ctx.a, d_first);
   while(count) {
      if(BOOST_UNLIKELY(d_first == d_last || first == last))
         break;
      construct_it_op<Move>::template apply<AllocTraits>(ctx.a, d_first, first);
      ++guard.n_;
      ++d_first;
      ++first;
      --count;
   }
   ctx.done += guard.n_;
   guard.n_ = 0u;
   return segtrio<SrcIt, DstIt, std::size_t>(first, d_first, count);
}

//Leaf: two non-segmented ranges, the source is not a random-access range
template <class AllocTraits, bool Move, class SrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !seg_is_ra_range<SrcIt, SrcSent>::value
   , segtrio<SrcIt, DstIt, std::size_t> >::type
segmented_uninitialized_copy_n_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SrcIt first, SrcSent last, std::size_t count, DstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   return (segmented_uninitialized_copy_n_loop<AllocTraits, Move>)(ctx, first, last, count, d_first, d_last);
}

//Leaf: random-access source, other destination. count is limited to the
//source length, so the loop has no end test for the source.
template <class AllocTraits, bool Move, class RASrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_range<RASrcIt, SrcSent>::value && !is_random_access_or_better_iterator<DstIt>::value
   , segtrio<RASrcIt, DstIt, std::size_t> >::type
segmented_uninitialized_copy_n_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , RASrcIt first, SrcSent last, std::size_t count, DstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const std::size_t n = (seg_ra_count_n)(count, first, last);
   const segtrio<RASrcIt, DstIt, std::size_t> r = (segmented_uninitialized_copy_n_loop<AllocTraits, Move>)
      (ctx, first, unreachable_sentinel_t(), n, d_first, d_last);
   return segtrio<RASrcIt, DstIt, std::size_t>(r.first, r.second, count - (n - r.third));
}

//Leaf: contiguous ranges, trivially copy (or move) constructible elements and
//an allocator that constructs them with placement new: one memmove
template <class AllocTraits, bool Move, class SrcIt, class SrcSent, class DstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_memmove_uninitialized_copy_n<AllocTraits, Move, SrcIt, SrcSent, DstIt>::value
   , segtrio<SrcIt, DstIt, std::size_t> >::type
segmented_uninitialized_copy_n_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SrcIt first, SrcSent last, std::size_t count, DstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const std::size_t n = (seg_ra_count_n)((seg_ra_count_n)(count, first, last), d_first, d_last);
   first = dtl::memmove_n_source_dest(first, n, d_first);
   ctx.done += n;
   return segtrio<SrcIt, DstIt, std::size_t>(first, d_first, count - n);
}

//Leaf: two random-access ranges. The number of elements is computed once,
//so the loop has no end tests.
template <class AllocTraits, bool Move, class RASrcIt, class SrcSent, class RADstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_ra_src_dst<RASrcIt, SrcSent, RADstIt>::value
      && !seg_is_memmove_uninitialized_copy_n<AllocTraits, Move, RASrcIt, SrcSent, RADstIt>::value
   , segtrio<RASrcIt, RADstIt, std::size_t> >::type
segmented_uninitialized_copy_n_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , RASrcIt first, SrcSent last, std::size_t count, RADstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, non_segmented_iterator_tag)
{
   const std::size_t n = (seg_ra_count_n)((seg_ra_count_n)(count, first, last), d_first, d_last);
   //The loop compares two iterators, so no counter is kept in a register
   const RASrcIt src_end = first + static_cast<typename iterator_traits<RASrcIt>::difference_type>(n);
   segmented_destroy_flat_guard<AllocTraits, RADstIt> guard(ctx.a, d_first);
   while(first != src_end) {
      construct_it_op<Move>::template apply<AllocTraits>(ctx.a, d_first, first);
      ++guard.n_;
      ++d_first;
      ++first;
   }
   ctx.done += n;
   guard.n_ = 0u;
   return segtrio<RASrcIt, RADstIt, std::size_t>(first, d_first, count - n);
}

//Non-segmented source, segmented destination: walks the destination segments
template <class AllocTraits, bool Move, class SrcIt, class SrcSent, class SegDstIt, class DstSent>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIt, SegDstIt, std::size_t> segmented_uninitialized_copy_n_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SrcIt first, SrcSent last, std::size_t count, SegDstIt d_first, DstSent d_last
   , non_segmented_iterator_tag, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegDstIt>   traits_d;
   typedef typename traits_d::local_iterator     local_iterator_d;
   typedef typename traits_d::segment_iterator   segment_iterator_d;
   typedef typename segmented_iterator_traits<local_iterator_d>::is_segmented_iterator is_local_seg_d_t;
   typedef seg_dst_bound<traits_d, DstSent>      bound_d_t;
   typedef segtrio<SrcIt, local_iterator_d, std::size_t>  local_result_t;
   typedef segtrio<SrcIt, SegDstIt, std::size_t>          result_t;

   //With nothing to construct, the segment of d_first can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(!count || first == last || d_first == d_last))
      return result_t(first, d_first, count);

   segment_iterator_d sfirst = traits_d::segment(d_first);
   const typename bound_d_t::segment_type slast = bound_d_t::segment(d_last);
   local_iterator_d lb = traits_d::local(d_first);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_result_t r = (segmented_uninitialized_copy_n_bounded<AllocTraits, Move>)
         ( ctx, first, last, count, lb, bound_d_t::local_end(sfirst, last_seg, d_last)
         , non_segmented_iterator_tag(), is_local_seg_d_t());
      first = r.first;
      count = r.third;
      if(last_seg || BOOST_UNLIKELY(!count || first == last))
         return result_t(first, traits_d::compose(sfirst, r.second), count);
      ++sfirst;
      lb = traits_d::begin(sfirst);
   }
}

//Segmented source: each local range is constructed in the destination,
//segmented or not, until count is zero or the destination ends. last is an
//iterator of the range or unreachable_sentinel_t (then each local range ends
//at the end of its segment).
template <class AllocTraits, bool Move, class SegIt, class SrcSent, class DstIt, class DstSent, class SegD>
segtrio<SegIt, DstIt, std::size_t> segmented_uninitialized_copy_n_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SegIt first, SrcSent last, std::size_t count, DstIt d_first, DstSent d_last
   , segmented_iterator_tag, SegD)
{
   typedef segmented_iterator_traits<SegIt>      traits;
   typedef typename traits::local_iterator       local_iterator;
   typedef typename traits::segment_iterator     segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;
   typedef seg_dst_bound<traits, SrcSent>        bound_t;
   typedef segtrio<local_iterator, DstIt, std::size_t>  local_result_t;
   typedef segtrio<SegIt, DstIt, std::size_t>           result_t;

   //With nothing to construct, the segment of first can be singular (e.g. end() of an empty deque)
   if(BOOST_UNLIKELY(!count || first == last || d_first == d_last))
      return result_t(first, d_first, count);

   segment_iterator sfirst = traits::segment(first);
   const typename bound_t::segment_type slast = bound_t::segment(last);
   local_iterator lb = traits::local(first);

   //One loop for both cases, so the leaf is inlined only once
   while(true) {
      const bool last_seg = sfirst == slast;
      const local_result_t r = (segmented_uninitialized_copy_n_bounded<AllocTraits, Move>)
         ( ctx, lb, bound_t::local_end(sfirst, last_seg, last), count, d_first, d_last
         , is_local_seg_t(), SegD());
      d_first = r.second;
      count   = r.third;
      if(last_seg || BOOST_UNLIKELY(!count || d_first == d_last))
         return result_t(traits::compose(sfirst, r.first), d_first, count);
      ++sfirst;
      lb = traits::begin(sfirst);
   }
}

//Entry point: count is not zero. d_last is the end of the destination or
//unreachable_sentinel_t. Returns the positions after the last used element in
//both ranges. If a construction throws, the elements constructed by the leaf
//calls that returned are destroyed.
template <class AllocTraits, bool Move, class InIter, class FwdIter, class DstSent>
segduo<InIter, FwdIter> segmented_uninitialized_copy_n_impl
   (typename AllocTraits::allocator_type &a, InIter first, std::size_t count, FwdIter result, DstSent d_last)
{
   segmented_uninitialized_ctx<AllocTraits> ctx(a);
   segmented_destroy_n_guard<AllocTraits, FwdIter> guard(a, result, ctx.done);
   const segtrio<InIter, FwdIter, std::size_t> r = (segmented_uninitialized_copy_n_bounded<AllocTraits, Move>)
      ( ctx, first, unreachable_sentinel_t(), count, result, d_last
      , typename segmented_iterator_traits<InIter>::is_segmented_iterator()
      , typename segmented_iterator_traits<FwdIter>::is_segmented_iterator());
   guard.release();
   return segduo<InIter, FwdIter>(r.first, r.second);
}

} // namespace detail_algo

//! Constructs in the uninitialized range beginning at \c result copies of the
//! \c count elements beginning at \c first, with
//! <code>AllocTraits::construct(a, p, *it)</code>, and returns the end of the
//! destination range. If \c count is not positive, does nothing and returns
//! \c result. If a construction throws, the elements already constructed are
//! destroyed with <code>AllocTraits::destroy</code>.
//!
//! AllocTraits is not deduced: pass std::allocator_traits<A>,
//! boost::container::allocator_traits<A> or any type with the same
//! allocator_type, construct and destroy members. Trivially copyable elements
//! are copied with memmove when the iterators of both ranges (or of their
//! segments) are contiguous and segmented_construct_is_placement_new<AllocTraits, T>
//! is true. Exploits segmentation on both input and output.
template <class AllocTraits, class InIter, class Size, class FwdIter>
BOOST_CONTAINER_FORCEINLINE
FwdIter segmented_uninitialized_copy_n
   (typename AllocTraits::allocator_type &a, InIter first, Size count, FwdIter result)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return result;
   //A valid count is not bigger than the range, so it fits in std::size_t. The internal
   //functions use only std::size_t: a segment length converted to a narrower Size is truncated.
   return detail_algo::segmented_uninitialized_copy_n_impl<AllocTraits, false>
      (a, first, static_cast<std::size_t>(count), result, unreachable_sentinel_t()).second;
}

//! Constructs in the uninitialized range beginning at \c result copies of the
//! \c count elements beginning at \c first, as segmented_uninitialized_copy_n
//! does, and returns the end of the source range. If \c count is not
//! positive, does nothing and returns \c first.
template <class AllocTraits, class InIter, class Size, class FwdIter>
BOOST_CONTAINER_FORCEINLINE
InIter segmented_uninitialized_copy_n_source
   (typename AllocTraits::allocator_type &a, InIter first, Size count, FwdIter result)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return first;
   //See segmented_uninitialized_copy_n for the conversion to std::size_t
   return detail_algo::segmented_uninitialized_copy_n_impl<AllocTraits, false>
      (a, first, static_cast<std::size_t>(count), result, unreachable_sentinel_t()).first;
}

//! Constructs in the uninitialized range [d_first, d_last) copies of the
//! elements beginning at \c first until \c count elements are constructed
//! or the destination ends:
//! min(count, distance(d_first, d_last)) elements are constructed. Returns the
//! positions after the last used element in both ranges. If \c count is not
//! positive, does nothing and returns \c first and \c d_first. If a
//! construction throws, the elements already constructed are destroyed.
//!
//! Note: \c d_last must have the type of \c d_first.
template <class AllocTraits, class InIter, class Size, class FwdIter>
BOOST_CONTAINER_FORCEINLINE
std::pair<InIter, FwdIter> segmented_uninitialized_copy_n
   (typename AllocTraits::allocator_type &a, InIter first, Size count, FwdIter d_first, FwdIter d_last)
{
   if (BOOST_UNLIKELY(!(count > 0)))
      return std::pair<InIter, FwdIter>(first, d_first);
   //See segmented_uninitialized_copy_n for the conversion to std::size_t
   const segduo<InIter, FwdIter> r = detail_algo::segmented_uninitialized_copy_n_impl<AllocTraits, false>
      (a, first, static_cast<std::size_t>(count), d_first, d_last);
   return std::pair<InIter, FwdIter>(r.first, r.second);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_UNINITIALIZED_COPY_N_HPP
