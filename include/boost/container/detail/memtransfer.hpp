//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2005-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_DETAIL_MEMTRANSFER_HPP
#define BOOST_CONTAINER_DETAIL_MEMTRANSFER_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

// Traits that tell if a range of elements can be copied or moved with
// memmove, and the memmove helpers. They do not depend on allocators.

// container/detail
#include <boost/container/detail/iterator.hpp>
#include <boost/container/detail/mpl.hpp>
#include <boost/container/detail/type_traits.hpp>
// move
#include <boost/move/detail/iterator_to_raw_pointer.hpp>
#include <boost/move/detail/iterator_traits.hpp>
// other
#include <boost/assert.hpp>
// std
#include <cstddef>
#include <cstring> //for memmove

#if defined(BOOST_GCC) && (BOOST_GCC >= 40600)
#pragma GCC diagnostic push
//pair memcpy optimizations rightfully detected by GCC
#  if defined(BOOST_GCC) && (BOOST_GCC >= 80000)
#     pragma GCC diagnostic ignored "-Wclass-memaccess"
#  endif
//GCC 8 seems a bit confused about array access error with static_vector
//when out of bound exceptions are being thrown.
#  if defined(BOOST_GCC) && ((BOOST_GCC >= 80000) && (BOOST_GCC < 80200))
#     pragma GCC diagnostic ignored "-Wstringop-overflow"
#  endif
//GCC 12 seems a bit confused about array access error with small_vector
#  if defined(BOOST_GCC) && (BOOST_GCC >= 110000)
#     pragma GCC diagnostic ignored "-Wstringop-overread"
#  endif
//GCC 10 reports a spurious -Wstringop-overflow on vector reallocation: once
//uninitialized_move_and_insert_alloc is inlined it cannot prove that the tail
//range [pos, last) is empty for a push_back, so the one-past-the-end 'pos' of
//the old buffer is diagnosed as a source region of size 0. Cf. GCC PR100366.
#  if defined(BOOST_GCC) && (BOOST_GCC >= 100000)
#     pragma GCC diagnostic ignored "-Wstringop-overflow"
#  endif
#  pragma GCC diagnostic ignored "-Warray-bounds"
//GCC reports a spurious -Wnonnull on memmove/memset once empty-container
//insert paths are inlined: the call is on a dead branch, but the compiler
//still sees a null buffer pointer.
#  pragma GCC diagnostic ignored "-Wnonnull"
//GCC 14 -O3 for 32-bit targets reports a spurious -Wrestrict on memmove once
//the bounded segmented algorithms are inlined: it cannot prove that the
//element count is not negative, so it assumes a size of 2^31 bytes or more
//(more than PTRDIFF_MAX). Only a 32-bit size_t gives this warning.
#  if defined(BOOST_GCC) && (BOOST_GCC >= 70000) && defined(__SIZEOF_SIZE_T__) && (__SIZEOF_SIZE_T__ == 4)
#     pragma GCC diagnostic ignored "-Wrestrict"
#  endif
#endif

namespace boost {

//Only the specializations below use move_iterator: a forward declaration
//avoids the include of boost/move/iterator.hpp.
template <class It>
class move_iterator;

namespace container {
namespace dtl {

//Raw pointers and iterators that use boost::movelib::contiguous_iterator_tag
//(e.g. vec_iterator) or std::contiguous_iterator_tag as iterator_concept
template<class I>
struct are_elements_contiguous
{
   BOOST_STATIC_CONSTEXPR bool value = is_contiguous_iterator<I>::value;
};

/////////////////////////
//    move iterators
/////////////////////////

template<class It>
struct are_elements_contiguous< ::boost::move_iterator<It> >
   : are_elements_contiguous<It>
{};

}  //namespace dtl {
}  //namespace container {

namespace interprocess {

template <class PointedType, class DifferenceType, class OffsetType, std::size_t OffsetAlignment>
class offset_ptr;

}  //namespace interprocess {

namespace container {

namespace dtl {

/////////////////////////
//    offset_ptr
/////////////////////////

template <class PointedType, class DifferenceType, class OffsetType, std::size_t OffsetAlignment>
struct are_elements_contiguous< ::boost::interprocess::offset_ptr<PointedType, DifferenceType, OffsetType, OffsetAlignment> >
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

/////////////////////////
//    volatile elements
/////////////////////////

template<class T>
struct is_volatile_reference
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

template<class T>
struct is_volatile_reference<volatile T&>
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

//True if the elements are volatile (e.g. volatile int*). Each volatile element must
//be accessed one time and in order, so memmove, memcmp and memchr can't be used.
template<class I>
struct has_volatile_elements
   : is_volatile_reference<typename ::boost::container::iterator_traits<I>::reference>
{};

template<class It>
struct has_volatile_elements< ::boost::move_iterator<It> >
   : has_volatile_elements<It>
{};

//True if [I, I + n) and [O, O + n) can be accessed with memmove and memcmp:
//contiguous elements of the same type that are not volatile
template <typename I, typename O>
struct are_contiguous_nonvolatile_and_same
   : and_
      < are_elements_contiguous<I>
      , are_elements_contiguous<O>
      , not_< or_< has_volatile_elements<I>, has_volatile_elements<O> > >
      , is_same< typename remove_const< typename ::boost::container::iter_value<I>::type >::type
               , typename ::boost::container::iterator_traits<O>::value_type
               >
      >
{};

//A move_iterator gives rvalues, so the elements are moved, not copied
template<class I>
struct is_move_iterator
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

template<class It>
struct is_move_iterator< ::boost::move_iterator<It> >
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

//The move operations of the elements decide if the moves can be done with
//memmove: a type with trivial copy operations can have a user move constructor
//or move assignment.
template <typename I, typename O>
struct is_memtransfer_move_assignable
   : and_
      < are_contiguous_nonvolatile_and_same<I, O>
      , dtl::is_trivially_move_assignable< typename ::boost::container::iter_value<I>::type >
      >
{};

template <typename I, typename O>
struct is_memtransfer_move_constructible
   : and_
      < are_contiguous_nonvolatile_and_same<I, O>
      , dtl::is_trivially_move_constructible< typename ::boost::container::iter_value<I>::type >
      >
{};

//A swap is done with a move construction and two move assignments
template <typename I, typename O>
struct is_memtransfer_swappable
   : and_
      < is_memtransfer_move_assignable<I, O>
      , is_memtransfer_move_constructible<I, O>
      >
{};

template <typename I, typename O>
struct is_memtransfer_copy_assignable
   : if_c< is_move_iterator<I>::value
         , is_memtransfer_move_assignable<I, O>
         , and_
            < are_contiguous_nonvolatile_and_same<I, O>
            , dtl::is_trivially_copy_assignable< typename ::boost::container::iter_value<I>::type >
            >
         >::type
{};

template <typename I, typename O>
struct is_memtransfer_copy_constructible
   : if_c< is_move_iterator<I>::value
         , is_memtransfer_move_constructible<I, O>
         , and_
            < are_contiguous_nonvolatile_and_same<I, O>
            , dtl::is_trivially_copy_constructible< typename ::boost::container::iter_value<I>::type >
            >
         >::type
{};

//True when the values of T have the same order as their bytes compared with
//memcmp (as unsigned char): one-byte unsigned integral types and bool. Wider
//integral types are excluded (e.g. they can be little-endian which breaks the order).
template <class T, bool = dtl::is_integral<T>::value>
struct is_memcmp_ordered
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

template <class T>
struct is_memcmp_ordered<T, true>
{
   BOOST_STATIC_CONSTEXPR bool value = sizeof(T) == 1u && (static_cast<T>(-1) > static_cast<T>(0));
};

//True when [I, I + n) and [O, O + n) can be compared lexicographically with
//memcmp and the default operator<: both iterators are contiguous, the value
//type is the same and it is ordered as its bytes.
template <typename I, typename O>
struct is_memcmp_lexicographically_comparable
   : and_
      < are_contiguous_nonvolatile_and_same<I, O>
      , is_memcmp_ordered< typename remove_const< typename ::boost::container::iter_value<I>::type >::type >
      >
{};

//True when two values of T are equal with operator== only if their bytes are equal
template <class T>
struct is_memcmp_equal
{
   BOOST_STATIC_CONSTEXPR bool value = dtl::is_integral<T>::value || dtl::is_pointer<T>::value;
};

//True when [I, I + n) and [O, O + n) can be compared for equality with memcmp
template <typename I, typename O>
struct is_memcmp_equality_comparable
   : and_
      < are_contiguous_nonvolatile_and_same<I, O>
      , is_memcmp_equal< typename remove_const< typename ::boost::container::iter_value<I>::type >::type >
      >
{};

template <typename I, typename O, typename R>
struct enable_if_memtransfer_copy_constructible
   : enable_if<dtl::is_memtransfer_copy_constructible<I, O>, R>
{};

template <typename I, typename O, typename R>
struct disable_if_memtransfer_copy_constructible
   : disable_if<dtl::is_memtransfer_copy_constructible<I, O>, R>
{};

template <typename I, typename O, typename R>
struct enable_if_memtransfer_copy_assignable
   : enable_if<dtl::is_memtransfer_copy_assignable<I, O>, R>
{};

template <typename I, typename O, typename R>
struct disable_if_memtransfer_copy_assignable
   : disable_if<dtl::is_memtransfer_copy_assignable<I, O>, R>
{};

template <typename I, typename O, typename R>
struct enable_if_memtransfer_move_constructible
   : enable_if<dtl::is_memtransfer_move_constructible<I, O>, R>
{};

template <typename I, typename O, typename R>
struct disable_if_memtransfer_move_constructible
   : disable_if<dtl::is_memtransfer_move_constructible<I, O>, R>
{};

template <typename I, typename O, typename R>
struct enable_if_memtransfer_move_assignable
   : enable_if<dtl::is_memtransfer_move_assignable<I, O>, R>
{};

template <typename I, typename O, typename R>
struct disable_if_memtransfer_move_assignable
   : disable_if<dtl::is_memtransfer_move_assignable<I, O>, R>
{};

//Compares [f1, f1 + n) and [f2, f2 + n) with memcmp. Returns a negative
//value, zero or a positive value, as memcmp.
template <typename I1, typename I2>
inline int memcmp_n(I1 f1, I2 f2, std::size_t n) BOOST_NOEXCEPT_OR_NOTHROW
{
   typedef typename boost::container::iter_value<I1>::type value_type;
   //Don't convert past-the-end iterators to raw pointers: iterators with
   //debug checks (e.g. std::vector's) assert in operator->
   if(BOOST_LIKELY(n != 0)){
      const void *const p1 = boost::movelib::iterator_to_raw_pointer(f1);
      const void *const p2 = boost::movelib::iterator_to_raw_pointer(f2);
      BOOST_ASSERT(p1 && p2);
      return std::memcmp(p1, p2, sizeof(value_type)*n);
   }
   return 0;
}

template
   <typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline F memmove(I f, I l, F r) BOOST_NOEXCEPT_OR_NOTHROW
{
   typedef typename boost::container::iter_value<I>::type      value_type;
   typedef typename boost::container::iterator_traits<F>::difference_type r_difference_type;
   //Don't convert past-the-end iterators to raw pointers: iterators with
   //debug checks (e.g. std::vector's) assert in operator->
   if(BOOST_LIKELY(f != l)){
      value_type *const dest_raw = boost::movelib::iterator_to_raw_pointer(r);
      const value_type *const beg_raw = boost::movelib::iterator_to_raw_pointer(f);
      BOOST_ASSERT(dest_raw && beg_raw);
      const std::size_t n = boost::container::iterator_udistance(f, l);
      std::memmove(reinterpret_cast<void *>(dest_raw), beg_raw, sizeof(value_type)*n);
      r += static_cast<r_difference_type>(n);
   }
   return r;
}

template
   <typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline F memmove_n(I f, std::size_t n, F r) BOOST_NOEXCEPT_OR_NOTHROW
{
   typedef typename boost::container::iter_value<I>::type value_type;
   typedef typename boost::container::iterator_traits<F>::difference_type r_difference_type;
   if(BOOST_LIKELY(n != 0)){
      void *const dst = boost::movelib::iterator_to_raw_pointer(r);
      const void *const src = boost::movelib::iterator_to_raw_pointer(f);
      BOOST_ASSERT(dst && src);
      std::memmove(dst, src, sizeof(value_type)*n);
      r += static_cast<r_difference_type>(n);
   }

   return r;
}

template
   <typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline I memmove_n_source(I f, std::size_t n, F r) BOOST_NOEXCEPT_OR_NOTHROW
{
   if(BOOST_LIKELY(n != 0)){
      typedef typename boost::container::iter_value<I>::type value_type;
      typedef typename boost::container::iterator_traits<I>::difference_type i_difference_type;
      void *const dst = boost::movelib::iterator_to_raw_pointer(r);
      const void *const src = boost::movelib::iterator_to_raw_pointer(f);
      BOOST_ASSERT(dst && src);
      std::memmove(dst, src, sizeof(value_type)*n);
      f += static_cast<i_difference_type>(n);
   }
   return f;
}

template
   <typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline I memmove_n_source_dest(I f, std::size_t n, F &r) BOOST_NOEXCEPT_OR_NOTHROW
{
   typedef typename boost::container::iter_value<I>::type value_type;
   typedef typename boost::container::iterator_traits<I>::difference_type i_difference_type;
   typedef typename boost::container::iterator_traits<F>::difference_type f_difference_type;

   if(BOOST_LIKELY(n != 0)){
      void *const dst = boost::movelib::iterator_to_raw_pointer(r);
      const void *const src = boost::movelib::iterator_to_raw_pointer(f);
      BOOST_ASSERT(dst && src);
      std::memmove(dst, src, sizeof(value_type)*n);
      f += i_difference_type(n);
      r += f_difference_type(n);
   }
   return f;
}

//Moves [l - n, l) to [r - n, r). The ranges can overlap. l and r are decremented by n
//before they are converted to raw pointers, as they can be past-the-end iterators.
template
   <typename I, // I models BidirectionalIterator
    typename F> // F models BidirectionalIterator
inline void memmove_backward_n(I &l, std::size_t n, F &r) BOOST_NOEXCEPT_OR_NOTHROW
{
   typedef typename boost::container::iter_value<I>::type value_type;
   typedef typename boost::container::iterator_traits<I>::difference_type i_difference_type;
   typedef typename boost::container::iterator_traits<F>::difference_type f_difference_type;

   if(BOOST_LIKELY(n != 0)){
      l -= i_difference_type(n);
      r -= f_difference_type(n);
      void *const dst = boost::movelib::iterator_to_raw_pointer(r);
      const void *const src = boost::movelib::iterator_to_raw_pointer(l);
      BOOST_ASSERT(dst && src);
      std::memmove(dst, src, sizeof(value_type)*n);
   }
}

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#if defined(BOOST_GCC) && (BOOST_GCC >= 40600)
#pragma GCC diagnostic pop
#endif

#endif   //#ifndef BOOST_CONTAINER_DETAIL_MEMTRANSFER_HPP
