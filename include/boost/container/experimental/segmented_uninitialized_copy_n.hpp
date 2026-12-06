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

//////////////////////////////////////////////////////////////////////////////
// Bounded destination helper: constructs from source count elements into
// [dst_first, dst_last), stopping when count reaches zero or destination
// is full.  Returns segtrio<SrcIter, DstIter, std::size_t> with the final
// positions of both iterators and the count of elements not constructed.
// Recursively walks destination segments when dst is segmented.
//
// When dst_last is unreachable_sentinel_t the destination-full check
// is optimised away, giving the same code as an unbounded loop.
//////////////////////////////////////////////////////////////////////////////

template <class AllocTraits, bool Move, class SrcIter, class SrcSent, class DstIter, class DstSent>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIter, DstIter, std::size_t>
segmented_uninitialized_copy_n_src_dst_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SrcIter first, SrcSent last, std::size_t n, DstIter dst_first, DstSent dst_last)
{
   segmented_destroy_flat_guard<AllocTraits, DstIter> guard(ctx.a, dst_first);
   while(n) {
      if(BOOST_UNLIKELY(dst_first == dst_last || first == last))
         break;
      construct_it_op<Move>::template apply<AllocTraits>(ctx.a, dst_first, first);
      ++guard.n_;
      ++dst_first;
      ++first;
      --n;
   }
   ctx.done += guard.n_;
   guard.n_ = 0u;
   return segtrio<SrcIter, DstIter, std::size_t>(first, dst_first, n);
}

//Neither range is bounded, so all n elements are constructed: when both
//iterators are contiguous, the elements are trivially copy (or move)
//constructible and the allocator constructs them with placement new,
//a single memmove copies them.
template <class AllocTraits, bool Move, class SrcIter, class DstIter>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < seg_is_memtransfer_constructible<AllocTraits, Move, SrcIter, DstIter>::value
   , segtrio<SrcIter, DstIter, std::size_t> >::type
segmented_uninitialized_copy_n_src_dst_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SrcIter first, unreachable_sentinel_t, std::size_t n, DstIter dst_first, unreachable_sentinel_t)
{
   first = dtl::memmove_n_source_dest(first, n, dst_first);
   ctx.done += n;
   return segtrio<SrcIter, DstIter, std::size_t>(first, dst_first, std::size_t(0));
}

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
template <class AllocTraits, bool Move, class SrcIter, class SrcSent, class DstIter, class DstSent>
BOOST_CONTAINER_FORCEINLINE
   typename iterator_disable_if_tag
      <DstIter, std::random_access_iterator_tag, segtrio<SrcIter, DstIter, std::size_t> >::type
segmented_uninitialized_copy_n_dst_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SrcIter first, SrcSent last, std::size_t count, DstIter dst_first, DstSent dst_last, const non_segmented_iterator_tag &)
{
   return (segmented_uninitialized_copy_n_src_dst_bounded<AllocTraits, Move>)(ctx, first, last, count, dst_first, dst_last);
}

template <class AllocTraits, bool Move, class RASrcIter, class SrcSent, class RADstIter>
BOOST_CONTAINER_FORCEINLINE
typename iterator_enable_if_tag
   <RADstIter, std::random_access_iterator_tag, segtrio<RASrcIter, RADstIter, std::size_t> >::type
segmented_uninitialized_copy_n_dst_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , RASrcIter first, SrcSent last, std::size_t count, RADstIter dst_first, RADstIter dst_last, const non_segmented_iterator_tag &)
{
   //count and the segment length are std::size_t (see segmented_uninitialized_copy_n): no truncation
   const std::size_t dst_n = static_cast<std::size_t>(dst_last - dst_first);
   const std::size_t n = count < dst_n ? count : dst_n;
   //The inner helper may exit early if first == last (bounded src), so
   //count is adjusted by the number of elements actually constructed.
   const segtrio<RASrcIter, RADstIter, std::size_t> r = (segmented_uninitialized_copy_n_src_dst_bounded<AllocTraits, Move>)
      (ctx, first, last, n, dst_first, unreachable_sentinel_t());
   return segtrio<RASrcIter, RADstIter, std::size_t>(r.first, r.second, count - (n - r.third));
}
#else
template <class AllocTraits, bool Move, class SrcIter, class SrcSent, class DstIter, class DstSent>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIter, DstIter, std::size_t>
segmented_uninitialized_copy_n_dst_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SrcIter first, SrcSent last, std::size_t count, DstIter dst_first, DstSent dst_last, const non_segmented_iterator_tag &)
{
   return (segmented_uninitialized_copy_n_src_dst_bounded<AllocTraits, Move>)(ctx, first, last, count, dst_first, dst_last);
}
#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

template <class AllocTraits, bool Move, class SrcIter, class SrcSent, class SegDstIter>
segtrio<SrcIter, SegDstIter, std::size_t> segmented_uninitialized_copy_n_dst_bounded
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SrcIter first, SrcSent last, std::size_t count, SegDstIter dst_first, SegDstIter dst_last, const segmented_iterator_tag &)
{
   typedef segmented_iterator_traits<SegDstIter>  dst_traits;
   typedef typename dst_traits::local_iterator    dst_local_iterator;
   typedef typename dst_traits::segment_iterator  dst_segment_iterator;
   typedef typename segmented_iterator_traits<dst_local_iterator>::is_segmented_iterator dst_is_local_seg_t;
   typedef segtrio<SrcIter, dst_local_iterator, std::size_t> local_result_t;
   typedef segtrio<SrcIter, SegDstIter, std::size_t>         result_t;

   dst_segment_iterator       sdfirst = dst_traits::segment(dst_first);
   const dst_segment_iterator sdlast  = dst_traits::segment(dst_last);

   dst_local_iterator db = dst_traits::local(dst_first);

   for(;;) {
      const bool last_seg = sdfirst == sdlast;
      const dst_local_iterator de = last_seg ? dst_traits::local(dst_last) : dst_traits::end(sdfirst);
      {
         const local_result_t r = (segmented_uninitialized_copy_n_dst_bounded<AllocTraits, Move>)
            (ctx, first, last, count, db, de, dst_is_local_seg_t());
         first = r.first;
         count = r.third;
         if (last_seg || BOOST_UNLIKELY(count == 0 || first == last))
            return result_t(first, dst_traits::compose(sdfirst, r.second), count);
      }

      for (++sdfirst; sdfirst != sdlast; ++sdfirst) {
         const local_result_t r = (segmented_uninitialized_copy_n_dst_bounded<AllocTraits, Move>)
            (ctx, first, last, count, dst_traits::begin(sdfirst), dst_traits::end(sdfirst), dst_is_local_seg_t());
         first = r.first;
         count = r.third;
         if (BOOST_UNLIKELY(count == 0 || first == last))
            return result_t(first, dst_traits::compose(sdfirst, r.second), count);
      }

      db = dst_traits::begin(sdfirst);
   }
}

//////////////////////////////////////////////////////////////////////////////
// Destination dispatch: routes to bounded helper and returns the source and
// destination positions and the count of elements not constructed.
// Non-segmented destination: single unbounded call (unreachable_sentinel_t).
// Segmented destination: loop over destination segments, bounded per segment.
//////////////////////////////////////////////////////////////////////////////

template <class AllocTraits, bool Move, class SrcIter, class SrcSent, class DstIter>
BOOST_CONTAINER_FORCEINLINE segtrio<SrcIter, DstIter, std::size_t> segmented_uninitialized_copy_n_dst_dispatch
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SrcIter first, SrcSent last, std::size_t count, DstIter result, const non_segmented_iterator_tag &)
{
   return (segmented_uninitialized_copy_n_src_dst_bounded<AllocTraits, Move>)
      (ctx, first, last, count, result, unreachable_sentinel_t());
}

template <class AllocTraits, bool Move, class SrcIter, class SrcSent, class SegDstIter>
segtrio<SrcIter, SegDstIter, std::size_t> segmented_uninitialized_copy_n_dst_dispatch
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SrcIter first, SrcSent last, std::size_t count, SegDstIter result, const segmented_iterator_tag &)
{
   typedef segmented_iterator_traits<SegDstIter>  dst_traits;
   typedef typename dst_traits::local_iterator    dst_local_iterator;
   typedef typename dst_traits::segment_iterator  dst_segment_iterator;
   typedef typename segmented_iterator_traits<dst_local_iterator>::is_segmented_iterator dst_is_local_seg_t;

   if(BOOST_UNLIKELY(!count))
      return segtrio<SrcIter, SegDstIter, std::size_t>(first, result, count);

   dst_segment_iterator dst_seg   = dst_traits::segment(result);
   dst_local_iterator   dst_local = dst_traits::local(result);

   while(1) {
      const segtrio<SrcIter, dst_local_iterator, std::size_t> r = (segmented_uninitialized_copy_n_dst_bounded<AllocTraits, Move>)
         (ctx, first, last, count, dst_local, dst_traits::end(dst_seg), dst_is_local_seg_t());
      first = r.first;
      count = r.third;
      //Exit when count is satisfied or the source range is exhausted
      //(see segmented_copy_n_dst_dispatch).
      if(BOOST_UNLIKELY(count == 0 || first == last))
         return segtrio<SrcIter, SegDstIter, std::size_t>(first, dst_traits::compose(dst_seg, r.second), count);
      ++dst_seg;
      dst_local = dst_traits::begin(dst_seg);
   }
}

//////////////////////////////////////////////////////////////////////////////
// uninitialized_copy_n_scan: scans through source segments, clipping to both
// segment boundaries and count, then delegates to the destination dispatch
// layer.  Returns the source and destination positions and the count of
// elements not constructed.
//////////////////////////////////////////////////////////////////////////////

#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
template <class AllocTraits, bool Move, class InIter, class OutIter>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c<seg_is_ra_iterator<InIter>::value, segtrio<InIter, OutIter, std::size_t> >::type
uninitialized_copy_n_scan
   ( segmented_uninitialized_ctx<AllocTraits> &ctx, InIter first, InIter last, std::size_t count
   , OutIter result, non_segmented_iterator_tag)
{
   //count and the segment length are std::size_t (see segmented_uninitialized_copy_n): no truncation
   const std::size_t range_sz = static_cast<std::size_t>(last - first);
   const std::size_t min_count = count <= range_sz ? count : range_sz;
   typedef segmented_iterator_traits<OutIter> dst_traits;
   //The source is not bounded, so all min_count elements are constructed
   const segtrio<InIter, OutIter, std::size_t> r = (segmented_uninitialized_copy_n_dst_dispatch<AllocTraits, Move>)
      (ctx, first, unreachable_sentinel_t(), min_count, result, typename dst_traits::is_segmented_iterator());
   return segtrio<InIter, OutIter, std::size_t>(r.first, r.second, count - min_count);
}
#endif   // BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS

//Generic leaf: not used for random-access iterators when the random-access leaf is enabled
template <class AllocTraits, bool Move, class InIter, class OutIter>
BOOST_CONTAINER_FORCEINLINE
typename algo_enable_if_c
   < !(BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS && seg_is_ra_iterator<InIter>::value)
   , segtrio<InIter, OutIter, std::size_t> >::type
uninitialized_copy_n_scan
   ( segmented_uninitialized_ctx<AllocTraits> &ctx, InIter first, InIter last, std::size_t count
   , OutIter result, non_segmented_iterator_tag)
{
   typedef segmented_iterator_traits<OutIter> dst_traits;
   return (segmented_uninitialized_copy_n_dst_dispatch<AllocTraits, Move>)
      (ctx, first, last, count, result, typename dst_traits::is_segmented_iterator());
}

template <class AllocTraits, bool Move, class SegIt, class OutIter>
segtrio<SegIt, OutIter, std::size_t> uninitialized_copy_n_scan
   ( segmented_uninitialized_ctx<AllocTraits> &ctx, SegIt first, SegIt last, std::size_t count
   , OutIter result, segmented_iterator_tag)
{
   typedef segmented_iterator_traits<SegIt>                                            traits;
   typedef typename traits::local_iterator                                             local_iterator;
   typedef typename traits::segment_iterator                                           segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator   is_local_seg_t;
   typedef segtrio<local_iterator, OutIter, std::size_t>                               local_result_t;
   typedef segtrio<SegIt, OutIter, std::size_t>                                        result_t;

   segment_iterator scur  = traits::segment(first);
   segment_iterator slast = traits::segment(last);
   local_iterator   lcur  = traits::local(first);

   for(;;) {
      //Partial segments (first and last) share this call site
      const bool last_seg = scur == slast;
      const local_iterator le = last_seg ? traits::local(last) : traits::end(scur);
      {
         const local_result_t r = (uninitialized_copy_n_scan<AllocTraits, Move>)
            (ctx, lcur, le, count, result, is_local_seg_t());
         result = r.second;
         count  = r.third;
         if (last_seg || BOOST_UNLIKELY(!count))
            return result_t(traits::compose(scur, r.first), result, count);
      }

      //Middle segments keep their own call site: begin/end both come from
      //scur, so the leaf can be specialised for full segments
      for (++scur; scur != slast; ++scur) {
         const local_result_t r = (uninitialized_copy_n_scan<AllocTraits, Move>)
            (ctx, traits::begin(scur), traits::end(scur), count, result, is_local_seg_t());
         result = r.second;
         count  = r.third;
         if (BOOST_UNLIKELY(!count))
            return result_t(traits::compose(scur, r.first), result, count);
      }

      lcur = traits::begin(scur);
   }
}

//////////////////////////////////////////////////////////////////////////////
// Source dispatch: walks the source (read pointer) segments and returns the
// end of the source range and the end of the destination range
//////////////////////////////////////////////////////////////////////////////

template <class AllocTraits, bool Move, class SegIter, class OutIter>
segduo<SegIter, OutIter> segmented_uninitialized_copy_n_dispatch
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , SegIter first, std::size_t count, OutIter result, const segmented_iterator_tag &)
{
   typedef segmented_iterator_traits<SegIter> traits;
   typedef typename traits::local_iterator   local_iterator;
   typedef typename traits::segment_iterator segment_iterator;
   typedef typename segmented_iterator_traits<local_iterator>::is_segmented_iterator is_local_seg_t;

   segment_iterator scur = traits::segment(first);
   local_iterator   lcur = traits::local(first);

   while(1) {
      const segtrio<local_iterator, OutIter, std::size_t> r = (uninitialized_copy_n_scan<AllocTraits, Move>)
         (ctx, lcur, traits::end(scur), count, result, is_local_seg_t());
      result = r.second;
      count  = r.third;

      if(BOOST_UNLIKELY(count == 0))
         return segduo<SegIter, OutIter>(traits::compose(scur, r.first), result);
      ++scur;
      lcur = traits::begin(scur);
   }
}

template <class AllocTraits, bool Move, class InIter, class OutIter>
BOOST_CONTAINER_FORCEINLINE segduo<InIter, OutIter> segmented_uninitialized_copy_n_dispatch
   ( segmented_uninitialized_ctx<AllocTraits> &ctx
   , InIter first, std::size_t count, OutIter result, const non_segmented_iterator_tag &)
{
   typedef segmented_iterator_traits<OutIter> dst_traits;
   const segtrio<InIter, OutIter, std::size_t> r = (segmented_uninitialized_copy_n_dst_dispatch<AllocTraits, Move>)
      (ctx, first, unreachable_sentinel_t(), count, result, typename dst_traits::is_segmented_iterator());
   return segduo<InIter, OutIter>(r.first, r.second);
}

//Entry point: count is not zero. Returns the end of the source range and the
//end of the destination range. If a construction throws, the elements
//constructed by the leaf calls that returned are destroyed.
template <class AllocTraits, bool Move, class InIter, class FwdIter>
segduo<InIter, FwdIter> segmented_uninitialized_copy_n_impl
   (typename AllocTraits::allocator_type &a, InIter first, std::size_t count, FwdIter result)
{
   typedef segmented_iterator_traits<InIter> traits;
   segmented_uninitialized_ctx<AllocTraits> ctx(a);
   segmented_destroy_n_guard<AllocTraits, FwdIter> guard(a, result, ctx.done);
   const segduo<InIter, FwdIter> r = (segmented_uninitialized_copy_n_dispatch<AllocTraits, Move>)
      (ctx, first, count, result, typename traits::is_segmented_iterator());
   guard.release();
   return r;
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
      (a, first, static_cast<std::size_t>(count), result).second;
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
      (a, first, static_cast<std::size_t>(count), result).first;
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_UNINITIALIZED_COPY_N_HPP
