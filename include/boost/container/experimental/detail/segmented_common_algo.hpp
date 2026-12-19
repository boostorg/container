//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_COMMON_ALGO_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_COMMON_ALGO_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/detail/iterator.hpp>
#include <boost/container/detail/memtransfer.hpp>
#include <boost/container/detail/type_traits.hpp>
#include <boost/container/experimental/segmented_iterator_traits.hpp>

#include <boost/move/utility_core.hpp>
#include <boost/move/detail/iterator_traits.hpp>

// When defined, segmented algorithms that count elements (e.g. segmented_count,
// segmented_count_if) will use a branchless counting strategy in their
// innermost loops, incrementing the count by the boolean result of the
// predicate rather than testing the predicate result in a branch and conditionally
// incrementing.  This can improve performance on some platforms by avoiding branch mispredictions,
// at the cost of potentially increased instruction count and/or reduced vectorization opportunities.
// 
// However, the optimal strategy is highly platform- and algorithm-specific, so this is disabled by default.
// There are regressions on some algorithms and platforms when this is enabled, and the performance impact
// varies widely across different scenarios.
//
//#define BOOST_CONTAINER_SEGMENTED_COUNT_BRANCHLESS

#define BOOST_CONTAINER_SEGMENTED_DISABLE_PRAGMA_UNROLL
//#define BOOST_CONTAINER_SEGMENTED_ENABLE_PRAGMA_UNROLL

#if defined(BOOST_CONTAINER_SEGMENTED_DISABLE_PRAGMA_UNROLL) && defined (BOOST_CONTAINER_SEGMENTED_ENABLE_PRAGMA_UNROLL)
#error "Cannot define both BOOST_CONTAINER_SEGMENTED_DISABLE_PRAGMA_UNROLL and BOOST_CONTAINER_SEGMENTED_ENABLE_PRAGMA_UNROLL"
#endif

#if !defined(BOOST_CONTAINER_SEGMENTED_DISABLE_PRAGMA_UNROLL) && !defined (BOOST_CONTAINER_SEGMENTED_ENABLE_PRAGMA_UNROLL)
   #if defined(BOOST_CLANG)
      //Let clang decide when to unroll loops, as it can auto-vectorize more aggressively when unrolling is disabled.
      #define BOOST_CONTAINER_SEGMENTED_DISABLE_PRAGMA_UNROLL
   #else
      #define BOOST_CONTAINER_SEGMENTED_ENABLE_PRAGMA_UNROLL
   #endif
#endif

#if defined(BOOST_CONTAINER_SEGMENTED_ENABLE_PRAGMA_UNROLL) && defined(BOOST_CONTAINER_SEGMENTED_DISABLE_PRAGMA_UNROLL)
#error "Can't define both BOOST_CONTAINER_SEGMENTED_ENABLE_PRAGMA_UNROLL and BOOST_CONTAINER_SEGMENTED_DISABLE_PRAGMA_UNROLL"
#elif defined(BOOST_CONTAINER_SEGMENTED_ENABLE_PRAGMA_UNROLL)
   #define BOOST_CONTAINER_SEGMENTED_UNROLL(N) BOOST_CONTAINER_UNROLL(N)
   #define BOOST_CONTAINER_SEGMENTED_AUTO_UNROLL BOOST_CONTAINER_AUTO_UNROLL
#elif defined(BOOST_CONTAINER_SEGMENTED_DISABLE_PRAGMA_UNROLL)
   #define BOOST_CONTAINER_SEGMENTED_UNROLL(N)
   #define BOOST_CONTAINER_SEGMENTED_AUTO_UNROLL
#else
#error "Must define either BOOST_CONTAINER_SEGMENTED_ENABLE_PRAGMA_UNROLL or BOOST_CONTAINER_SEGMENTED_DISABLE_PRAGMA_UNROLL"
#endif

namespace boost {
namespace container {

//! Sentinel whose comparison with any iterator always yields false (not equal).
//! Passes through segmented_remove_if_result_bounded to express an unbounded
//! destination, letting the compiler eliminate the dead destination-full branch.
template<class T1, class T2>
struct segduo
{
   T1 first;
   T2 second;

   template<class U1, class U2>
   BOOST_CONTAINER_FORCEINLINE segduo(const U1 &f, const U2 &s) : first(f), second(s) {}

   template<class U1, class U2>
   BOOST_CONTAINER_FORCEINLINE segduo(const segduo<U1, U2> &sd) : first(sd.first), second(sd.second) {}
};

template<class T1, class T2, class T3>
struct segtrio
{
   T1 first;
   T2 second;
   T3 third;

   template<class U1, class U2, class U3>
   BOOST_CONTAINER_FORCEINLINE segtrio(const U1 &f, const U2 &s, const U3 &t)
      : first(f), second(s), third(t) {}

   template<class U1, class U2, class U3>
   BOOST_CONTAINER_FORCEINLINE segtrio(const segtrio<U1, U2, U3> &sd)
      : first(sd.first), second(sd.second), third(sd.third) {}
};

template<class T1, class T2, class T3, class T4>
struct segquartet
{
   T1 first;
   T2 second;
   T3 third;
   T4 fourth;

   template<class U1, class U2, class U3, class U4>
   BOOST_CONTAINER_FORCEINLINE segquartet(const U1 &f, const U2 &s, const U3 &t, const U4 &q)
      : first(f), second(s), third(t), fourth(q) {}

   template<class U1, class U2, class U3, class U4>
   BOOST_CONTAINER_FORCEINLINE segquartet(const segquartet<U1, U2, U3, U4> &sq)
      : first(sq.first), second(sq.second), third(sq.third), fourth(sq.fourth) {}
};

struct unreachable_sentinel_t
{
   template <class It>
   BOOST_CONTAINER_FORCEINLINE friend bool operator==(const It&, unreachable_sentinel_t) { return false; }
   
   template <class It>
   BOOST_CONTAINER_FORCEINLINE friend bool operator==(unreachable_sentinel_t, const It&) { return false; }
   
   template <class It>
   BOOST_CONTAINER_FORCEINLINE friend bool operator!=(const It&, unreachable_sentinel_t) { return true; }
   
   template <class It>
   BOOST_CONTAINER_FORCEINLINE friend bool operator!=(unreachable_sentinel_t, const It&) { return true; }
};

//Second range of an algorithm that has a form with one input range and a
//form with two input ranges (e.g. the unary and binary transform). The form
//with one range calls the implementation of the form with two ranges with
//[null_iterator(), unreachable_sentinel_t) as the second range, and the
//leaves overload their element operation on this type. It is an iterator with
//no state and the traits of a random-access iterator, so the random-access
//leaves can be used. It is not segmented, and ++ and + do nothing.
//Its pointer is a null void*, so the leaves that convert iterators to raw
//pointers get a void* and overload their element operation on void*.
struct null_iterator
{
   typedef std::random_access_iterator_tag   iterator_category;
   typedef null_iterator                     value_type;
   typedef std::ptrdiff_t                    difference_type;
   typedef void*                             pointer;
   typedef const null_iterator&              reference;

   BOOST_CONTAINER_FORCEINLINE pointer operator->() const { return pointer(); }
   BOOST_CONTAINER_FORCEINLINE null_iterator& operator++() { return *this; }
   template <class Int>
   BOOST_CONTAINER_FORCEINLINE null_iterator operator+(Int) const { return *this; }
};

namespace detail_algo {

//! Default less-than function object used by segmented algorithms when the
//! user does not provide an explicit comparator.  Centralised here to avoid
//! duplicating the same struct across every algorithm header.  The two
//! operands can have different types.
struct segmented_default_less
{
   template <class T, class U>
   BOOST_CONTAINER_FORCEINLINE
   bool operator()(const T& a, const U& b) const { return a < b; }
};

//! Default equality function object used by segmented algorithms when the
//! user does not provide an explicit binary predicate.  Centralised here to
//! avoid duplicating the same struct across every algorithm header.
struct segmented_default_equal_to
{
   template <class T, class U>
   BOOST_CONTAINER_FORCEINLINE bool operator()(const T& a, const U& b) const { return a == b; }
};

//! Type of the local copy of a value parameter that a loop reads after stores
//! through an iterator. A scalar value is copied: the stores cannot change a local
//! so the compiler keeps it in a register. Other types are used through the reference.
template <class T, bool = dtl::is_scalar<T>::value>
struct seg_local_value
{
   typedef const T& type;
};

template <class T>
struct seg_local_value<T, true>
{
   typedef T type;
};

//////////////////////////////////////////////////////////////////////////////
// Element tests. An algorithm that takes a predicate and the version that takes
// a value use the same loops. The loops receive an argument and a stateless test:
//
//    Test::arg_type        Type of the argument: the predicate or the value
//    Test::test(arg, it)   Tests the element that "it" points to
//
// The value is a function parameter and not a member of a predicate: the compiler
// can then assume that a reference to the value can always be read, so it moves
// the reads out of the loop.
//
// The test takes the iterator, so the predicate of the user gets exactly the
// type that operator* returns.
//////////////////////////////////////////////////////////////////////////////

//! The predicate is true for the element
template <class Pred>
struct seg_test_pred
{
   typedef Pred arg_type;

   template <class It>
   BOOST_CONTAINER_FORCEINLINE static bool test(Pred &pred, It &it)
   {  return pred(*it) ? true : false;  }
};

//! The element is equal to the value
template <class T>
struct seg_test_equal
{
   typedef typename seg_local_value<T>::type arg_type;

   template <class It>
   BOOST_CONTAINER_FORCEINLINE static bool test(const T &value, It &it)
   {  return *it == value ? true : false;  }
};

//! The opposite of Test
template <class Test>
struct seg_test_not
{
   typedef typename Test::arg_type arg_type;

   //Arg is deduced: arg_type can be a reference, and C++03 has no reference collapsing
   template <class Arg, class It>
   BOOST_CONTAINER_FORCEINLINE static bool test(Arg &arg, It &it)
   {  return !Test::test(arg, it);  }
};

//! Default equality of segmented_equal. It only needs to know if the ranges are equal
struct segmented_memcmp_equal_to
   : segmented_default_equal_to
{};

//! Proxy-safe "equal to *it" predicate.  Holds the iterator by value and
//! re-dereferences on every invocation, so a prvalue proxy returned by
//! operator*() only lives for the full expression of the comparison and
//! never outlives it.  This avoids the lifetime hazard of caching *it in
//! a const-reference member (as equal_to_value would).
template <class Iter>
struct equal_to_deref
{
   Iter it_;

   BOOST_CONTAINER_FORCEINLINE explicit equal_to_deref(Iter it)
      : it_(it)
   {}

   template <class U>
   BOOST_CONTAINER_FORCEINLINE bool operator()(const U &u) const
   {  return u == *it_; }
};

template <bool B> struct void_if_true;
template <> struct void_if_true<true> { typedef void type; };

template <bool, class T = void> struct algo_enable_if_c {};
template <class T> struct algo_enable_if_c<true, T> { typedef T type; };

template <class T>
struct constref_generator
{
    const T& value;
    BOOST_CONTAINER_FORCEINLINE explicit constref_generator(const T& v)
       : value(v)
    {}

    BOOST_CONTAINER_FORCEINLINE const T& operator()() const { return value; }
};

//////////////////////////////////////////////////////////////////////////////
// Transfer helper: copy (Move=false) or move (Move=true) a single element.
//////////////////////////////////////////////////////////////////////////////

template <bool> struct transfer_op;
template <> struct transfer_op<false>
{
   template <class D, class S>
   BOOST_CONTAINER_FORCEINLINE static void apply(D& d, S& s) { d = s; }
};
template <> struct transfer_op<true>
{
   template <class D, class S>
   BOOST_CONTAINER_FORCEINLINE static void apply(D& d, S& s) { d = boost::move(s); }
};

//////////////////////////////////////////////////////////////////////////////
// Transfer helper through iterators: assigns *s to *d, as a copy (Move=false)
// or a move (Move=true). Unlike transfer_op, *s can be a prvalue in a copy.
//////////////////////////////////////////////////////////////////////////////

template <bool> struct transfer_it_op;
template <> struct transfer_it_op<false>
{
   template <class DstIt, class SrcIt>
   BOOST_CONTAINER_FORCEINLINE static void apply(DstIt& d, SrcIt& s) { *d = *s; }
};
template <> struct transfer_it_op<true>
{
   template <class DstIt, class SrcIt>
   BOOST_CONTAINER_FORCEINLINE static void apply(DstIt& d, SrcIt& s) { *d = boost::move(*s); }
};

//////////////////////////////////////////////////////////////////////////////
// True when the elements of SrcIt can be copied (Move=false) or moved
// (Move=true) to the elements of DstIt with memmove: both iterators are
// contiguous and the value type is the same and trivially copy or move
// assignable.
//////////////////////////////////////////////////////////////////////////////

template <bool Move, class SrcIt, class DstIt>
struct seg_is_memtransfer_assignable
{
   static const bool value = Move
      ? dtl::is_memtransfer_move_assignable<SrcIt, DstIt>::value
      : dtl::is_memtransfer_copy_assignable<SrcIt, DstIt>::value;
};

//////////////////////////////////////////////////////////////////////////////
// Tag passed through the layers:
// 
// - seg_adl_swap_t (e.g. segmented_swap_ranges): each pair is swapped as
//   boost::adl_move_swap does, so a type with a swap function found by ADL
//   is excluded. For the other types adl_move_swap does the same three moves.
//
// - seg_move_swap_t (e.g. segmented_rotate): the algorithm needs only moves.
//////////////////////////////////////////////////////////////////////////////

struct seg_adl_swap_t {};
struct seg_move_swap_t {};

//True when a leaf can swap the elements of contiguous ranges [It1, It1 + n)
//and [It2, It2 + n) with moves on restrict raw pointers
template <class It1, class It2, class SwapTag>
struct seg_is_restrict_swappable
{
   typedef typename iterator_traits<It1>::value_type value_type;
   static const bool value = dtl::are_contiguous_and_same<It1, It2>::value
      && dtl::is_trivially_move_constructible<value_type>::value
      && dtl::is_trivially_move_assignable<value_type>::value
      && dtl::is_trivially_destructible<value_type>::value
      && (dtl::is_same<SwapTag, seg_move_swap_t>::value || !dtl::is_adl_swappable<value_type>::value);
};

//////////////////////////////////////////////////////////////////////////////
// True when the random-access range [first, last) holds at least n elements.
// The unreachable_sentinel_t overload always returns true: an unbounded
// output always has room.
//////////////////////////////////////////////////////////////////////////////

template <class RAIter, class Diff>
BOOST_CONTAINER_FORCEINLINE bool seg_room_at_least(RAIter first, RAIter last, Diff n)
{  return static_cast<Diff>(last - first) >= n;  }

template <class Iter, class Diff>
BOOST_CONTAINER_FORCEINLINE bool seg_room_at_least(Iter, unreachable_sentinel_t, Diff)
{  return true;  }

//Combined check used by dual-RA fixed-block kernels: both source ranges
//hold at least n elements and the destination has at least n free slots.
template <class RAIter1, class RAIter2, class DstIter, class DstSent, class Diff>
BOOST_CONTAINER_FORCEINLINE bool seg_srcs_dst_room_at_least
   (RAIter1 first1, RAIter1 last1, RAIter2 first2, RAIter2 last2,
    DstIter dst_first, DstSent dst_last, Diff n)
{
   return (seg_room_at_least)(first1, last1, n)
       && (seg_room_at_least)(first2, last2, n)
       && (seg_room_at_least)(dst_first, dst_last, n);
}

//[first, last) is a random-access range: last is an iterator of the same type
//or unreachable_sentinel_t (a range with no end)
template <class It, class Sent>
struct seg_is_ra_range
{
   static const bool value = is_random_access_or_better_iterator<It>::value
      && (dtl::is_same<It, Sent>::value || dtl::is_same<unreachable_sentinel_t, Sent>::value);
};

//[first, last) can be walked backwards: last is an iterator of the same type
template <class It, class Sent>
struct seg_is_bidir_range
{
   static const bool value = dtl::is_same<It, Sent>::value && is_bidirectional_or_better_iterator<It>::value;
};

//[first, last) is a random-access range and DstIt is a random-access iterator
template <class SrcIt, class SrcSent, class DstIt>
struct seg_is_ra_src_dst
{
   static const bool value = seg_is_ra_range<SrcIt, SrcSent>::value
      && is_random_access_or_better_iterator<DstIt>::value;
};

//Two random-access input ranges (ended by an iterator or by
//unreachable_sentinel_t) and a random-access output
template <class It1, class Sent1, class It2, class Sent2, class OutIt>
struct seg_is_ra_srcs_dst
{
   static const bool value = seg_is_ra_range<It1, Sent1>::value
      && seg_is_ra_src_dst<It2, Sent2, OutIt>::value;
};

//Two random-access input ranges, each ended by an iterator of its own type,
//and a random-access output
template <class It1, class Sent1, class It2, class Sent2, class OutIt>
struct seg_is_ra_iter_srcs_dst
{
   static const bool value = dtl::is_same<It1, Sent1>::value && dtl::is_same<It2, Sent2>::value
      && seg_is_ra_srcs_dst<It1, Sent1, It2, Sent2, OutIt>::value;
};

//The elements of [first, last) are copied (Move=false) or moved (Move=true)
//to DstIt with memmove: last is an iterator or unreachable_sentinel_t and
//seg_is_memtransfer_assignable is true
template <bool Move, class SrcIt, class SrcSent, class DstIt>
struct seg_is_memmove_src_dst
{
   static const bool value = seg_is_ra_range<SrcIt, SrcSent>::value
      && seg_is_memtransfer_assignable<Move, SrcIt, DstIt>::value;
};

//Bound of a segmented destination range: an iterator of the range, or
//unreachable_sentinel_t (no bound).
template <class Traits, class DstSent>
struct seg_dst_bound
{
   typedef typename Traits::segment_iterator segment_type;

   BOOST_CONTAINER_FORCEINLINE static segment_type segment(DstSent bound)
   {  return Traits::segment(bound);  }

   BOOST_CONTAINER_FORCEINLINE static typename Traits::local_iterator local_end
      (typename Traits::segment_iterator s, bool bound_seg, DstSent bound)
   {  return bound_seg ? Traits::local(bound) : Traits::end(s);  }

   BOOST_CONTAINER_FORCEINLINE static typename Traits::local_iterator local_begin
      (typename Traits::segment_iterator s, bool bound_seg, DstSent bound)
   {  return bound_seg ? Traits::local(bound) : Traits::begin(s);  }
};

template <class Traits>
struct seg_dst_bound<Traits, unreachable_sentinel_t>
{
   typedef unreachable_sentinel_t segment_type;

   BOOST_CONTAINER_FORCEINLINE static segment_type segment(unreachable_sentinel_t)
   {  return segment_type();  }

   BOOST_CONTAINER_FORCEINLINE static typename Traits::local_iterator local_end
      (typename Traits::segment_iterator s, bool, unreachable_sentinel_t)
   {  return Traits::end(s);  }

   BOOST_CONTAINER_FORCEINLINE static typename Traits::local_iterator local_begin
      (typename Traits::segment_iterator s, bool, unreachable_sentinel_t)
   {  return Traits::begin(s);  }
};

//Number of elements that a random-access leaf processes: the length of the
//shorter range, or of the source when the destination has no bound.
template <class RASrcIter, class RADstIter>
BOOST_CONTAINER_FORCEINLINE typename iterator_traits<RASrcIter>::difference_type seg_ra_count
   (RASrcIter first, RASrcIter last, RADstIter dst_first, RADstIter dst_last)
{
   typedef typename iterator_traits<RASrcIter>::difference_type difference_type;
   const difference_type src_n = last - first;
   const difference_type dst_n = difference_type(dst_last - dst_first);
   return src_n < dst_n ? src_n : dst_n;
}

template <class RASrcIter, class RADstIter>
BOOST_CONTAINER_FORCEINLINE typename iterator_traits<RASrcIter>::difference_type seg_ra_count
   (RASrcIter first, RASrcIter last, RADstIter, unreachable_sentinel_t)
{  return last - first;  }

template <class RASrcIter, class RADstIter>
BOOST_CONTAINER_FORCEINLINE typename iterator_traits<RASrcIter>::difference_type seg_ra_count
   (RASrcIter first, RASrcIter last, unreachable_sentinel_t, RADstIter)
{  return last - first;  }

//Number of elements of count that a random-access leaf processes in
//[first, last): min(count, last - first), or count when the range has no
//bound (unreachable_sentinel_t replaces first or last)
template <class RAIter>
BOOST_CONTAINER_FORCEINLINE std::size_t seg_ra_count_n(std::size_t count, RAIter first, RAIter last)
{
   const std::size_t n = static_cast<std::size_t>(last - first);
   return count < n ? count : n;
}

template <class RAIter>
BOOST_CONTAINER_FORCEINLINE std::size_t seg_ra_count_n(std::size_t count, RAIter, unreachable_sentinel_t)
{  return count;  }

template <class RAIter>
BOOST_CONTAINER_FORCEINLINE std::size_t seg_ra_count_n(std::size_t count, unreachable_sentinel_t, RAIter)
{  return count;  }

} // namespace detail_algo

//! True when \c Sent is not \c Iter: [first, last) is closed by a sentinel.
//! An iterator of another type (e.g. \c const_iterator for an \c iterator)
//! is also a sentinel: the segment walkers need the type of \c first for
//! \c last, so such a range takes the path of the non-segmented ranges.
template <class Sent, class Iter>
struct is_sentinel
{
   static const bool value = true;
};

template <class Iter>
struct is_sentinel<Iter, Iter>
{
   static const bool value = false;
};

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// sent_filter: when [first, last) is closed by a true sentinel
// (Sent != Iter), segment walkers cannot decompose Sent; in that case the
// segmentation tag is downgraded to non_segmented_iterator_tag so that
// algorithms route through the flat path.  When Sent == Iter, the iterator's
// natural segmentation is preserved. (The category questions
// seg_is_ra_range and seg_is_bidir_range give the same downgrade for the
// iterator category.)
//
// Used by bidirectional/segmented algorithms (e.g. segmented_partition,
// segmented_find_last_if) that need a single dispatch point covering both
// the (Iter, Iter) and (Iter, Sentinel) call signatures.
//////////////////////////////////////////////////////////////////////////////

template <class Iter, class Sent, bool = is_sentinel<Sent, Iter>::value>
struct sent_filter
{
   typedef non_segmented_iterator_tag                         seg_t;
};

template <class Iter>
struct sent_filter<Iter, Iter, false>
{
   typedef typename segmented_iterator_traits<Iter>
      ::is_segmented_iterator                                 seg_t;
};

// Compile-time metafunction that unwraps a (possibly recursively) segmented
// iterator to its deepest non-segmented `local_iterator` type.
//
//   deepest_local_iterator<It>::type == It                         (non-segmented)
//   deepest_local_iterator<It>::type ==
//      deepest_local_iterator<segmented_iterator_traits<It>::local_iterator>::type
//                                                                   (segmented)
//
// Used by segmented algorithms that need to hold cross-segment state of
// iterator type rather than element type (e.g. a "previous element" pointer
// that survives the boundary between sub-ranges), by reducing that state to a
// single unified type across all levels of recursion.
template <bool IsSeg, class It>
struct deepest_local_iterator_impl;

template <class It>
struct deepest_local_iterator_impl<false, It>
{
   typedef It type;
   BOOST_CONTAINER_FORCEINLINE static type get(It it) { return it; }
};

template <class It>
struct deepest_local_iterator_impl<true, It>
{
   private:

   typedef typename segmented_iterator_traits<It>::local_iterator local_t;
   typedef deepest_local_iterator_impl
      < segmented_iterator_traits<local_t>::is_segmented_iterator::value
      , local_t> next_layer_t;

   public:

   typedef typename next_layer_t::type type;

   BOOST_CONTAINER_FORCEINLINE static typename next_layer_t::type get(It it)
   {  return next_layer_t::get(segmented_iterator_traits<It>::local(it)); }
};

template <class It>
struct deepest_local_iterator
{
   typedef deepest_local_iterator_impl
      < segmented_iterator_traits<It>::is_segmented_iterator::value
      , It> next_layer_t;

   public:

   typedef typename next_layer_t::type type;

   BOOST_CONTAINER_FORCEINLINE static typename next_layer_t::type get(It it)
   {  return next_layer_t::get(it);  }
};

} // namespace detail_algo

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_DETAIL_SEGMENTED_COMMON_ALGO_HPP
