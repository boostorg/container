//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2005-2013. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_DETAIL_COPY_MOVE_ALGO_HPP
#define BOOST_CONTAINER_DETAIL_COPY_MOVE_ALGO_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

// container
#include <boost/container/allocator_traits.hpp>
// container/detail
#include <boost/container/detail/iterator.hpp>
#include <boost/move/detail/iterator_to_raw_pointer.hpp>
#include <boost/container/detail/mpl.hpp>
#include <boost/container/detail/type_traits.hpp>
#include <boost/container/detail/construct_in_place.hpp>
#include <boost/container/detail/rollback_utils.hpp>
#include <boost/container/detail/memtransfer.hpp>

// move
#include <boost/move/adl_move_swap.hpp>
#include <boost/move/iterator.hpp>
#include <boost/move/utility_core.hpp>
#include <boost/move/traits.hpp>
// other
#include <boost/assert.hpp>
// std
#include <cstring> //for memmove/memcpy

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
#endif

namespace boost {
namespace container {
namespace dtl {

//Destroys the objects in [b, e) with allocator_traits<Allocator>::destroy at the end of the scope,
//unless it is released. e is a reference: the guard follows the end of a range under construction.
//If is_trivially_alloc_destructible, it does nothing, so no exception handling code is generated.
template< class Allocator, class F
        , bool = is_trivially_alloc_destructible
            <Allocator, typename iterator_traits<F>::value_type>::value >
class scoped_alloc_range_destructor
{
   Allocator &ma;
   F mb;
   const F &me;
   scoped_alloc_range_destructor(const scoped_alloc_range_destructor &);
   scoped_alloc_range_destructor &operator=(const scoped_alloc_range_destructor &);

   public:
   BOOST_CONTAINER_FORCEINLINE scoped_alloc_range_destructor(Allocator &a, F b, const F &e)
      : ma(a), mb(b), me(e)
   {}

   BOOST_CONTAINER_FORCEINLINE ~scoped_alloc_range_destructor()
   {
      for (; mb != me; ++mb){
         allocator_traits<Allocator>::destroy(ma, boost::movelib::iterator_to_raw_pointer(mb));
      }
   }

   BOOST_CONTAINER_FORCEINLINE void release()
   {  mb = me;  }
};

template<class Allocator, class F>
class scoped_alloc_range_destructor<Allocator, F, true>
{
   public:
   BOOST_CONTAINER_FORCEINLINE scoped_alloc_range_destructor(Allocator &, F, const F &)
   {}

   BOOST_CONTAINER_FORCEINLINE void release()
   {}
};

template <class T>
struct has_single_value
{
private:
   struct two { char array_[2]; };
   template<bool Arg> struct wrapper;
   template <class U> static two test(int, ...);
   template <class U> static char test(int, const wrapper<U::single_value>*);
public:
   BOOST_STATIC_CONSTEXPR bool value = sizeof(test<T>(0, 0)) == 1;
   void dummy() {}
};

template<class InsertionProxy, bool = has_single_value<InsertionProxy>::value>
struct is_single_value_proxy_impl
{
   BOOST_STATIC_CONSTEXPR bool value = InsertionProxy::single_value;
};

template<class InsertionProxy>
struct is_single_value_proxy_impl<InsertionProxy, false>
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

template<class InsertionProxy>
struct is_single_value_proxy
   : is_single_value_proxy_impl<InsertionProxy>
{};

template <typename P, typename R = void>
struct enable_if_single_value_proxy
   : enable_if<is_single_value_proxy<P>, R>
{};

template <typename P, typename R = void>
struct disable_if_single_value_proxy
   : disable_if<is_single_value_proxy<P>, R>
{};

template <typename O>
struct is_memzero_initializable
{
   typedef typename ::boost::container::iterator_traits<O>::value_type value_type;
   BOOST_STATIC_CONSTEXPR bool value = are_elements_contiguous<O>::value &&
      (  dtl::is_integral<value_type>::value || dtl::is_enum<value_type>::value
      #if defined(BOOST_CONTAINER_MEMZEROED_POINTER_IS_NULL)
      || dtl::is_pointer<value_type>::value
      #endif
      #if defined(BOOST_CONTAINER_MEMZEROED_FLOATING_POINT_IS_ZERO)
      || dtl::is_floating_point<value_type>::value
      #endif
      );
};

template <typename O, typename R>
struct enable_if_memzero_initializable
   : enable_if_c<dtl::is_memzero_initializable<O>::value, R>
{};

template <typename O, typename R>
struct disable_if_memzero_initializable
   : enable_if_c<!dtl::is_memzero_initializable<O>::value, R>
{};

template <typename I, typename R>
struct enable_if_trivially_destructible
   : enable_if_c < dtl::is_trivially_destructible
                  <typename boost::container::iter_value<I>::type>::value
               , R>
{};

template <typename I, typename R>
struct disable_if_trivially_destructible
   : enable_if_c <!dtl::is_trivially_destructible
                  <typename boost::container::iter_value<I>::type>::value
               , R>
{};

}  //namespace dtl {

//////////////////////////////////////////////////////////////////////////////
//
//                               uninitialized_copy_alloc
//
//////////////////////////////////////////////////////////////////////////////

//! <b>Effects</b>:
//!   \code
//!   for (; f != l; ++r, ++f)
//!      allocator_traits::construct(a, &*r, *f);
//!   \endcode
//!
//! <b>Returns</b>: r
template
   <typename Allocator,
    typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline typename dtl::disable_if_memtransfer_copy_constructible<I, F, F>::type
   uninitialized_copy_alloc(Allocator &a, I f, I l, F r)
{
   //Destroys the constructed objects if a construction throws
   dtl::scoped_alloc_range_destructor<Allocator, F> rollback(a, r, r);
   while (f != l) {
      allocator_traits<Allocator>::construct(a, boost::movelib::iterator_to_raw_pointer(r), *f);
      ++f; ++r;
   }
   rollback.release();
   return r;
}

template
   <typename Allocator,
    typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline typename dtl::enable_if_memtransfer_copy_constructible<I, F, F>::type
   uninitialized_copy_alloc(Allocator &, I f, I l, F r) BOOST_NOEXCEPT_OR_NOTHROW
{  return dtl::memmove(f, l, r); }

//////////////////////////////////////////////////////////////////////////////
//
//                               uninitialized_copy_alloc_n
//
//////////////////////////////////////////////////////////////////////////////

//! <b>Effects</b>:
//!   \code
//!   for (; n--; ++r, ++f)
//!      allocator_traits::construct(a, &*r, *f);
//!   \endcode
//!
//! <b>Returns</b>: r
template
   <typename Allocator,
    typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline typename dtl::disable_if_memtransfer_copy_constructible<I, F, F>::type
   uninitialized_copy_alloc_n(Allocator &a, I f, std::size_t n, F r)
{
   //Destroys the constructed objects if a construction throws
   dtl::scoped_alloc_range_destructor<Allocator, F> rollback(a, r, r);
   //GCC's value-range analysis issues a spurious -Wmaybe-uninitialized here
   //when this copy-construct loop is inlined into a fixed-capacity container's
   //(e.g. static_vector) copy constructor after a near-end single-element
   //insert: it cannot prove the just-built trailing slot is initialized.
#if defined(BOOST_GCC) && (BOOST_GCC >= 40700)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
#endif
   while (n) {
      --n;
      allocator_traits<Allocator>::construct(a, boost::movelib::iterator_to_raw_pointer(r), *f);
      ++f; ++r;
   }
#if defined(BOOST_GCC) && (BOOST_GCC >= 40700)
#pragma GCC diagnostic pop
#endif
   rollback.release();
   return r;
}

template
   <typename Allocator,
    typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline typename dtl::enable_if_memtransfer_copy_constructible<I, F, F>::type
   uninitialized_copy_alloc_n(Allocator &, I f, std::size_t n, F r) BOOST_NOEXCEPT_OR_NOTHROW
{  return dtl::memmove_n(f, n, r); }

//////////////////////////////////////////////////////////////////////////////
//
//                               uninitialized_copy_alloc_n_source
//
//////////////////////////////////////////////////////////////////////////////

//! <b>Effects</b>:
//!   \code
//!   for (; n--; ++r, ++f)
//!      allocator_traits::construct(a, &*r, *f);
//!   \endcode
//!
//! <b>Returns</b>: f (after incremented)
template
   <typename Allocator,
    typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline typename dtl::disable_if_memtransfer_copy_constructible<I, F, I>::type
   uninitialized_copy_alloc_n_source(Allocator &a, I f, std::size_t n, F r)
{
   //Destroys the constructed objects if a construction throws
   dtl::scoped_alloc_range_destructor<Allocator, F> rollback(a, r, r);
   while (n) {
      boost::container::construct_in_place(a, boost::movelib::iterator_to_raw_pointer(r), f);
      ++f; ++r; --n;
   }
   rollback.release();
   return f;
}

template
   <typename Allocator,
    typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline typename dtl::enable_if_memtransfer_copy_constructible<I, F, I>::type
   uninitialized_copy_alloc_n_source(Allocator &, I f, std::size_t n, F r) BOOST_NOEXCEPT_OR_NOTHROW
{  return dtl::memmove_n_source(f, n, r); }

//////////////////////////////////////////////////////////////////////////////
//
//                         uninitialized_move_alloc[_n][_source]
//
//////////////////////////////////////////////////////////////////////////////

//The move versions call the copy versions with move iterators. The memtransfer
//traits see through move_iterator and use the trivial move operations of the type.

//! <b>Effects</b>:
//!   \code
//!   for (; f != l; ++r, ++f)
//!      allocator_traits::construct(a, &*r, boost::move(*f));
//!   \endcode
//!
//! <b>Returns</b>: r
template
   <typename Allocator,
    typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline F uninitialized_move_alloc(Allocator &a, I f, I l, F r)
{
   return boost::container::uninitialized_copy_alloc
      (a, boost::make_move_iterator(f), boost::make_move_iterator(l), r);
}

//! <b>Effects</b>:
//!   \code
//!   for (; n--; ++r, ++f)
//!      allocator_traits::construct(a, &*r, boost::move(*f));
//!   \endcode
//!
//! <b>Returns</b>: r
template
   <typename Allocator,
    typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline F uninitialized_move_alloc_n(Allocator &a, I f, std::size_t n, F r)
{  return boost::container::uninitialized_copy_alloc_n(a, boost::make_move_iterator(f), n, r);  }

//! <b>Effects</b>:
//!   \code
//!   for (; n--; ++r, ++f)
//!      allocator_traits::construct(a, &*r, boost::move(*f));
//!   \endcode
//!
//! <b>Returns</b>: f (after incremented)
template
   <typename Allocator,
    typename I, // I models InputIterator
    typename F> // F models ForwardIterator
inline I uninitialized_move_alloc_n_source(Allocator &a, I f, std::size_t n, F r)
{  return boost::container::uninitialized_copy_alloc_n_source(a, boost::make_move_iterator(f), n, r).base();  }

//////////////////////////////////////////////////////////////////////////////
//
//                               uninitialized_value_init_alloc_n
//
//////////////////////////////////////////////////////////////////////////////

//! <b>Effects</b>:
//!   \code
//!   for (; n--; ++r, ++f)
//!      allocator_traits::construct(a, &*r);
//!   \endcode
//!
//! <b>Returns</b>: r
template
   <typename Allocator,
    typename F> // F models ForwardIterator
inline typename dtl::disable_if_memzero_initializable<F, F>::type
   uninitialized_value_init_alloc_n(Allocator &a, std::size_t n, F r)
{
   //Destroys the constructed objects if a construction throws
   dtl::scoped_alloc_range_destructor<Allocator, F> rollback(a, r, r);
   while (n) {
      --n;
      allocator_traits<Allocator>::construct(a, boost::movelib::iterator_to_raw_pointer(r));
      ++r;
   }
   rollback.release();
   return r;
}

template
   <typename Allocator,
    typename F> // F models ForwardIterator
inline typename dtl::enable_if_memzero_initializable<F, F>::type
   uninitialized_value_init_alloc_n(Allocator &, std::size_t n, F r)
{
   typedef typename boost::container::iterator_traits<F>::value_type value_type;
   typedef typename boost::container::iterator_traits<F>::difference_type r_difference_type;

   if (BOOST_LIKELY(n != 0)){
      void *const dst = (void*)boost::movelib::iterator_to_raw_pointer(r);
      BOOST_ASSERT(dst);
      std::memset(dst, 0, sizeof(value_type)*n);
      r += static_cast<r_difference_type>(n);
   }
   return r;
}

//////////////////////////////////////////////////////////////////////////////
//
//                               uninitialized_default_init_alloc_n
//
//////////////////////////////////////////////////////////////////////////////

//! <b>Effects</b>:
//!   \code
//!   for (; n--; ++r, ++f)
//!      allocator_traits::construct(a, &*r);
//!   \endcode
//!
//! <b>Returns</b>: r
template
   <typename Allocator,
    typename F> // F models ForwardIterator
inline F uninitialized_default_init_alloc_n(Allocator &a, std::size_t n, F r)
{
   //Destroys the constructed objects if a construction throws
   dtl::scoped_alloc_range_destructor<Allocator, F> rollback(a, r, r);
   while (n) {
      --n;
      allocator_traits<Allocator>::construct(a, boost::movelib::iterator_to_raw_pointer(r), default_init);
      ++r;
   }
   rollback.release();
   return r;
}

//////////////////////////////////////////////////////////////////////////////
//
//                               uninitialized_fill_alloc
//
//////////////////////////////////////////////////////////////////////////////

//! <b>Effects</b>:
//!   \code
//!   for (; f != l; ++r, ++f)
//!      allocator_traits::construct(a, &*r, *f);
//!   \endcode
//!
//! <b>Returns</b>: r
template
   <typename Allocator,
    typename F, // F models ForwardIterator
    typename T>
inline void uninitialized_fill_alloc(Allocator &a, F f, F l, const T &t)
{
   //Destroys the constructed objects if a construction throws
   dtl::scoped_alloc_range_destructor<Allocator, F> rollback(a, f, f);
   while (f != l) {
      allocator_traits<Allocator>::construct(a, boost::movelib::iterator_to_raw_pointer(f), t);
      ++f;
   }
   rollback.release();
}


//////////////////////////////////////////////////////////////////////////////
//
//                               uninitialized_fill_alloc_n
//
//////////////////////////////////////////////////////////////////////////////

//! <b>Effects</b>:
//!   \code
//!   for (; n--; ++r, ++f)
//!      allocator_traits::construct(a, &*r, v);
//!   \endcode
//!
//! <b>Returns</b>: r
template
   <typename Allocator,
    typename T,
    typename F> // F models ForwardIterator
inline F uninitialized_fill_alloc_n(Allocator &a, const T &v, std::size_t n, F r)
{
   //Destroys the constructed objects if a construction throws
   dtl::scoped_alloc_range_destructor<Allocator, F> rollback(a, r, r);
   while (n) {
      --n;
      allocator_traits<Allocator>::construct(a, boost::movelib::iterator_to_raw_pointer(r), v);
      ++r;
   }
   rollback.release();
   return r;
}

//////////////////////////////////////////////////////////////////////////////
//
//                               copy
//
//////////////////////////////////////////////////////////////////////////////

template
<typename I,   // I models InputIterator
typename F>    // F models ForwardIterator
inline typename dtl::disable_if_memtransfer_copy_assignable<I, F, F>::type
   copy(I f, I l, F r)
{
   while (f != l) {
      *r = *f;
      ++f; ++r;
   }
   return r;
}

template
<typename I,   // I models InputIterator
typename F>    // F models ForwardIterator
inline typename dtl::enable_if_memtransfer_copy_assignable<I, F, F>::type
   copy(I f, I l, F r) BOOST_NOEXCEPT_OR_NOTHROW
{  return dtl::memmove(f, l, r); }

//////////////////////////////////////////////////////////////////////////////
//
//                               copy_n
//
//////////////////////////////////////////////////////////////////////////////

template
<typename I,   // I models InputIterator
typename F>   // F models ForwardIterator
inline typename dtl::disable_if_memtransfer_copy_assignable<I, F, F>::type
   copy_n(I f, std::size_t n, F r)
{
   while (n) {
      --n;
      *r = *f;
      ++f; ++r;
   }
   return r;
}

template
<typename I,   // I models InputIterator
typename F>   // F models ForwardIterator
inline typename dtl::enable_if_memtransfer_copy_assignable<I, F, F>::type
   copy_n(I f, std::size_t n, F r) BOOST_NOEXCEPT_OR_NOTHROW
{  return dtl::memmove_n(f, n, r); }

//////////////////////////////////////////////////////////////////////////////
//
//                            copy_n_source
//
//////////////////////////////////////////////////////////////////////////////

template
<typename I,   // I models InputIterator
typename F>   // F models ForwardIterator
inline typename dtl::disable_if_memtransfer_copy_assignable<I, F, I>::type
   copy_n_source(I f, std::size_t n, F r)
{
   while (n) {
      --n;
      boost::container::assign_in_place(r, f);
      ++f; ++r;
   }
   return f;
}

template
<typename I,   // I models InputIterator
typename F>   // F models ForwardIterator
inline typename dtl::enable_if_memtransfer_copy_assignable<I, F, I>::type
   copy_n_source(I f, std::size_t n, F r) BOOST_NOEXCEPT_OR_NOTHROW
{  return dtl::memmove_n_source(f, n, r); }

//////////////////////////////////////////////////////////////////////////////
//
//                            copy_n_source_dest
//
//////////////////////////////////////////////////////////////////////////////

template
<typename I,   // I models InputIterator
typename F>   // F models ForwardIterator
inline typename dtl::disable_if_memtransfer_copy_assignable<I, F, I>::type
   copy_n_source_dest(I f, std::size_t n, F &r)
{
   while (n) {
      --n;
      *r = *f;
      ++f; ++r;
   }
   return f;
}

template
<typename I,   // I models InputIterator
typename F>   // F models ForwardIterator
inline typename dtl::enable_if_memtransfer_copy_assignable<I, F, I>::type
   copy_n_source_dest(I f, std::size_t n, F &r) BOOST_NOEXCEPT_OR_NOTHROW
{  return dtl::memmove_n_source_dest(f, n, r);  }

//////////////////////////////////////////////////////////////////////////////
//
//                         move
//
//////////////////////////////////////////////////////////////////////////////

template
<typename I,   // I models InputIterator
typename F>   // F models ForwardIterator
inline F move(I f, I l, F r)
{  return (copy)(boost::make_move_iterator(f), boost::make_move_iterator(l), r);  }

//////////////////////////////////////////////////////////////////////////////
//
//                         move_n
//
//////////////////////////////////////////////////////////////////////////////

template
<typename I,   // I models InputIterator
typename F>   // F models ForwardIterator
inline F move_n(I f, std::size_t n, F r)
{  return (copy_n)(boost::make_move_iterator(f), n, r);  }

//////////////////////////////////////////////////////////////////////////////
//
//                         move_backward
//
//////////////////////////////////////////////////////////////////////////////

template
<typename I,   // I models BidirectionalIterator
typename F>    // F models ForwardIterator
inline typename dtl::disable_if_memtransfer_move_assignable<I, F, F>::type
   move_backward(I f, I l, F r)
{
   while (f != l) {
      --l; --r;
      *r = ::boost::move(*l);
   }
   return r;
}

template
<typename I,   // I models InputIterator
typename F>   // F models ForwardIterator
inline typename dtl::enable_if_memtransfer_move_assignable<I, F, F>::type
   move_backward(I f, I l, F r) BOOST_NOEXCEPT_OR_NOTHROW
{
   dtl::memmove_backward_n(l, boost::container::iterator_udistance(f, l), r);
   return r;
}

//////////////////////////////////////////////////////////////////////////////
//
//                         move_backward_n
//
//////////////////////////////////////////////////////////////////////////////

template
<typename I,   // I models BidirectionalIterator
typename F>    // F models ForwardIterator
inline typename dtl::disable_if_memtransfer_move_assignable<I, F, F>::type
   move_backward_n(I l, std::size_t n, F r)
{
   while (n) {
      --n;
      --l; --r;
      *r = ::boost::move(*l);
   }
   return r;
}

template
<typename I,   // I models InputIterator
typename F>   // F models ForwardIterator
inline typename dtl::enable_if_memtransfer_move_assignable<I, F, F>::type
   move_backward_n(I l, std::size_t n, F r) BOOST_NOEXCEPT_OR_NOTHROW
{
   dtl::memmove_backward_n(l, n, r);
   return r;
}

//////////////////////////////////////////////////////////////////////////////
//
//                         move_backward_n_source
//
//////////////////////////////////////////////////////////////////////////////

template
<typename I,   // I models BidirectionalIterator
typename F>    // F models ForwardIterator
inline typename dtl::disable_if_memtransfer_move_assignable<I, F, I>::type
   move_backward_n_source(I l, std::size_t n, F r)
{
   while (n) {
      --n;
      --l; --r;
      *r = ::boost::move(*l);
   }
   return l;
}

template
<typename I,   // I models InputIterator
typename F>   // F models ForwardIterator
inline typename dtl::enable_if_memtransfer_move_assignable<I, F, I>::type
   move_backward_n_source(I l, std::size_t n, F r) BOOST_NOEXCEPT_OR_NOTHROW
{
   dtl::memmove_backward_n(l, n, r);
   return l;
}


//////////////////////////////////////////////////////////////////////////////
//
//                         move_n_source_dest
//
//////////////////////////////////////////////////////////////////////////////

template
<typename I    // I models InputIterator
,typename F>   // F models ForwardIterator
inline I move_n_source_dest(I f, std::size_t n, F &r)
{  return (copy_n_source_dest)(boost::make_move_iterator(f), n, r).base();  }

//////////////////////////////////////////////////////////////////////////////
//
//                         move_n_source
//
//////////////////////////////////////////////////////////////////////////////

template
<typename I    // I models InputIterator
,typename F>   // F models ForwardIterator
inline I move_n_source(I f, std::size_t n, F r)
{  return (copy_n_source)(boost::make_move_iterator(f), n, r).base();  }

//////////////////////////////////////////////////////////////////////////////
//
//                               destroy_alloc_n
//
//////////////////////////////////////////////////////////////////////////////

template
   <typename Allocator
   ,typename I>  // I models InputIterator
inline typename dtl::disable_if_trivially_destructible<I, void>::type
   destroy_alloc_n(Allocator &a, I f, std::size_t n)
{
   while(n){
      --n;
      allocator_traits<Allocator>::destroy(a, boost::movelib::iterator_to_raw_pointer(f));
      ++f;
   }
}

template
   <typename Allocator
   ,typename I>   // I models InputIterator
inline typename dtl::enable_if_trivially_destructible<I, void>::type
   destroy_alloc_n(Allocator &, I, std::size_t)
{}

//////////////////////////////////////////////////////////////////////////////
//
//                               destroy_alloc
//
//////////////////////////////////////////////////////////////////////////////

template
   <typename Allocator
   ,typename I>   // I models InputIterator
inline typename dtl::disable_if_trivially_destructible<I, void>::type
   destroy_alloc(Allocator &a, I f, I l)
{
   while(f != l){
      allocator_traits<Allocator>::destroy(a, boost::movelib::iterator_to_raw_pointer(f));
      ++f;
   }
}

template
   <typename Allocator
   ,typename I >  // I models InputIterator
inline typename dtl::enable_if_trivially_destructible<I, void>::type
   destroy_alloc(Allocator &, I, I)
{}

//////////////////////////////////////////////////////////////////////////////
//
//                         deep_swap_alloc_n
//
//////////////////////////////////////////////////////////////////////////////

template
   <std::size_t MaxTmpBytes
   ,typename Allocator
   ,typename F // F models ForwardIterator
   ,typename G // G models ForwardIterator
   >
inline typename dtl::disable_if_c<dtl::is_memtransfer_swappable<F, G>::value, void>::type
   deep_swap_alloc_n( Allocator &a, F short_range_f, std::size_t  n_i, G large_range_f, std::size_t n_j)
{
   std::size_t n = 0;
   for (; n != n_i ; ++short_range_f, ++large_range_f, ++n){
      boost::adl_move_swap(*short_range_f, *large_range_f);
   }
   boost::container::uninitialized_move_alloc_n(a, large_range_f, std::size_t(n_j - n_i), short_range_f);  // may throw
   boost::container::destroy_alloc_n(a, large_range_f, std::size_t(n_j - n_i));
}

BOOST_CONTAINER_CONSTANT_VAR std::size_t DeepSwapAllocNMaxStorage = std::size_t(1) << std::size_t(11); //2K bytes

template
   <std::size_t MaxTmpBytes
   ,typename Allocator
   ,typename F // F models ForwardIterator
   ,typename G // G models ForwardIterator
   >
inline typename dtl::enable_if_c
   < dtl::is_memtransfer_swappable<F, G>::value
   , void>::type
   deep_swap_alloc_n( Allocator &a, F short_range_f, std::size_t n_i, G large_range_f, std::size_t n_j)
{
   typedef typename allocator_traits<Allocator>::value_type value_type;
   typedef typename dtl::aligned_storage
      <DeepSwapAllocNMaxStorage, dtl::alignment_of<value_type>::value>::type storage_type;
   storage_type storage;
   const std::size_t sizeof_storage = sizeof(storage);

   std::size_t n_i_bytes = sizeof(value_type)*n_i;
   char *large_ptr = static_cast<char*>(static_cast<void*>(boost::movelib::iterator_to_raw_pointer(large_range_f)));
   char *short_ptr = static_cast<char*>(static_cast<void*>(boost::movelib::iterator_to_raw_pointer(short_range_f)));
   char *const stora_ptr = static_cast<char*>(static_cast<void*>(storage.data));

   std::size_t szt_times = n_i_bytes/sizeof_storage;
   const std::size_t szt_rem = n_i_bytes%sizeof_storage;

   //Loop unrolling using Duff's device, as it seems it helps on some architectures
   const std::size_t Unroll = 4;
   std::size_t n = (szt_times + (Unroll-1))/Unroll;
   const std::size_t branch_number = (szt_times == 0)*Unroll + (szt_times % Unroll);
   switch(branch_number){
      case 4:
         break;
      case 0: do{
         std::memcpy(stora_ptr, large_ptr, sizeof_storage);
         std::memcpy(large_ptr, short_ptr, sizeof_storage);
         std::memcpy(short_ptr, stora_ptr, sizeof_storage);
         large_ptr += sizeof_storage;
         short_ptr += sizeof_storage;
         BOOST_FALLTHROUGH;
      case 3:
         std::memcpy(stora_ptr, large_ptr, sizeof_storage);
         std::memcpy(large_ptr, short_ptr, sizeof_storage);
         std::memcpy(short_ptr, stora_ptr, sizeof_storage);
         large_ptr += sizeof_storage;
         short_ptr += sizeof_storage;
         BOOST_FALLTHROUGH;
      case 2:
         std::memcpy(stora_ptr, large_ptr, sizeof_storage);
         std::memcpy(large_ptr, short_ptr, sizeof_storage);
         std::memcpy(short_ptr, stora_ptr, sizeof_storage);
         large_ptr += sizeof_storage;
         short_ptr += sizeof_storage;
         BOOST_FALLTHROUGH;
      case 1:
         std::memcpy(stora_ptr, large_ptr, sizeof_storage);
         std::memcpy(large_ptr, short_ptr, sizeof_storage);
         std::memcpy(short_ptr, stora_ptr, sizeof_storage);
         large_ptr += sizeof_storage;
         short_ptr += sizeof_storage;
         } while(--n);
   }
   std::memcpy(stora_ptr, large_ptr, szt_rem);
   std::memcpy(large_ptr, short_ptr, szt_rem);
   std::memcpy(short_ptr, stora_ptr, szt_rem);
   boost::container::iterator_uadvance(large_range_f, n_i);
   boost::container::iterator_uadvance(short_range_f, n_i);
   boost::container::uninitialized_move_alloc_n(a, large_range_f, std::size_t(n_j - n_i), short_range_f);  // may throw
   boost::container::destroy_alloc_n(a, large_range_f, std::size_t(n_j - n_i));
}


//////////////////////////////////////////////////////////////////////////////
//
//                         copy_assign_range_alloc_n
//
//////////////////////////////////////////////////////////////////////////////

template
   <typename Allocator
   ,typename I // F models InputIterator
   ,typename O // G models OutputIterator
   >
void copy_assign_range_alloc_n( Allocator &a, I inp_start, std::size_t n_i, O out_start, std::size_t n_o )
{
   if (n_o < n_i){
      inp_start = boost::container::copy_n_source_dest(inp_start, n_o, out_start);     // may throw
      boost::container::uninitialized_copy_alloc_n(a, inp_start, std::size_t(n_i - n_o), out_start);// may throw
   }
   else{
      out_start = boost::container::copy_n(inp_start, n_i, out_start);  // may throw
      boost::container::destroy_alloc_n(a, out_start, std::size_t(n_o - n_i));
   }
}

//////////////////////////////////////////////////////////////////////////////
//
//                         move_assign_range_alloc_n
//
//////////////////////////////////////////////////////////////////////////////

template
   <typename Allocator
   ,typename I // F models InputIterator
   ,typename O // G models OutputIterator
   >
inline void move_assign_range_alloc_n( Allocator &a, I inp_start, std::size_t n_i, O out_start, std::size_t n_o )
{  boost::container::copy_assign_range_alloc_n(a, boost::make_move_iterator(inp_start), n_i, out_start, n_o);  }

template
   <typename Allocator
   ,typename F // F models ForwardIterator
   ,typename O // G models OutputIterator
   ,typename InsertionProxy
   >
void uninitialized_move_and_insert_alloc
   ( Allocator &a
   , F first
   , F pos
   , F last
   , O d_first
   , std::size_t n
   , InsertionProxy insertion_proxy)
{
   typedef dtl::scoped_destructor_range<Allocator> array_destructor_t;

   //Construct the new objects first: if this throws, the old buffer is not changed.
   //The new objects can also refer to old elements that are not yet moved.
   O const d_new = d_first + iterator_udistance(first, pos);
   array_destructor_t new_values_destroyer(d_new, d_new, a);
   insertion_proxy.uninitialized_copy_n_and_update(a, d_new, n);
   O const d_new_end = d_new + n;
   new_values_destroyer.set_end(d_new_end);
   //Move [first, pos) of the old buffer before the new objects
   (void) ::boost::container::uninitialized_move_alloc(a, first, pos, d_first);
   new_values_destroyer.set_begin(d_first);
   //Move [pos, last) of the old buffer after the new objects
   (void) ::boost::container::uninitialized_move_alloc(a, pos, last, d_new_end);
   //All construction successful, disable rollbacks
   new_values_destroyer.release();
}




namespace dtl {

//True if the elements can be moved to other position of the same buffer (see
//relocate_backward_and_insert) and no exception can be thrown. Otherwise, an
//exception would leave elements in both positions, so all of them would be lost.
template<class Allocator>
struct is_nothrow_relocatable_in_buffer
{
   typedef typename allocator_traits<Allocator>::value_type value_type;
   typedef typename ::boost::move_detail::move_deduced_type<value_type>::type move_arg_type;
   BOOST_STATIC_CONSTEXPR bool value =
      //Move constructed in uninitialized memory
      is_nothrow_allocator_construct<Allocator, value_type, move_arg_type>::value &&
      //Move assigned to old elements
      is_nothrow_move_assignable<value_type>::value;
};

}  //namespace dtl {

//The functions relocate_xxx move [first, last) to other position of the same buffer, that can
//overlap. The objects of the source that are not part of the destination are destroyed, and they
//are destroyed at the end: if a move throws, [first, last) still has valid objects.
//The part of the destination outside of [first, last) must be uninitialized memory.

//Requires: d_first <= first
template<class Allocator, class T>
inline void relocate_backward(Allocator &a, T* const first, T* const last, T* const d_first)
{
   BOOST_ASSERT(d_first <= first);
   if(BOOST_LIKELY(d_first != first && first != last)){
      //The first elements are moved to raw memory, the others to old elements
      const std::size_t size  = std::size_t(last - first);
      const std::size_t shift = std::size_t(first - d_first);
      const std::size_t n_raw = shift < size ? shift : size;
      (void) ::boost::container::uninitialized_move_alloc_n(a, first, n_raw, d_first);
      dtl::scoped_destructor_range<Allocator> on_exception(d_first, d_first + n_raw, a);
      (void) ::boost::container::move(first + n_raw, last, first);
      on_exception.release();
      BOOST_IF_CONSTEXPR(!has_trivial_destructor_after_move<T>::value)
         boost::container::destroy_alloc(a, last - n_raw, last);
   }
}

//Requires: first <= d_first
template<class Allocator, class T>
inline void relocate_forward(Allocator &a, T* const first, T* const last, T* const d_first)
{
   BOOST_ASSERT(first <= d_first);
   if(BOOST_LIKELY(d_first != first && first != last)){
      //The last elements are moved to raw memory, the others to old elements
      const std::size_t size  = std::size_t(last - first);
      const std::size_t shift = std::size_t(d_first - first);
      const std::size_t n_raw = shift < size ? shift : size;
      T* const d_last = last + shift;
      (void) ::boost::container::uninitialized_move_alloc_n(a, last - n_raw, n_raw, d_last - n_raw);
      dtl::scoped_destructor_range<Allocator> on_exception(d_last - n_raw, d_last, a);
      (void) ::boost::container::move_backward(first, last - n_raw, last);
      on_exception.release();
      BOOST_IF_CONSTEXPR(!has_trivial_destructor_after_move<T>::value)
         boost::container::destroy_alloc(a, first, first + n_raw);
   }
}

namespace dtl {

//Closes the gap of a failed insertion: moves [first, last) to d_first, backward or forward
template<class Allocator, class T, bool Backward>
class scoped_gap_closer
{
   scoped_gap_closer(const scoped_gap_closer &);
   scoped_gap_closer &operator=(const scoped_gap_closer &);

   public:
   inline scoped_gap_closer(Allocator &a, T *first, T *last, T *d_first)
      : m_a(a), m_first(first), m_last(last), m_d_first(d_first)
   {}

   inline ~scoped_gap_closer()
   {
      if(BOOST_UNLIKELY(m_d_first != 0)){
         BOOST_IF_CONSTEXPR(Backward)
            ::boost::container::relocate_backward(m_a, m_first, m_last, m_d_first);
         else
            ::boost::container::relocate_forward(m_a, m_first, m_last, m_d_first);
      }
   }

   inline void release()
   {  m_d_first = 0;  }

   private:
   Allocator &m_a;
   T * const m_first;
   T * const m_last;
   T * m_d_first;
};

}  //namespace dtl {

//The functions relocate_xxx_and_insert also insert n new elements before the element of pos. Each
//element is moved only once, to its final position, and then the new elements are constructed in
//the gap. If this throws, the gap is closed, so the old elements are in
//[d_first, d_first + (last - first)). This is only possible if the moves can not throw.

//Requires: d_first <= first
template<class Allocator, class T, class InsertionProxy>
void relocate_backward_and_insert
   ( Allocator &a, T* const first, T* const pos, T* const last, T* const d_first
   , const std::size_t n, InsertionProxy insertion_proxy)
{
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_nothrow_relocatable_in_buffer<Allocator>::value));
   T* const d_pos  = d_first + (pos - first);
   T* const d_next = d_pos + n;
   ::boost::container::relocate_backward(a, first, pos, d_first);
   //The new elements can need more memory than the memory left by the first elements
   if(pos < d_next)
      ::boost::container::relocate_forward(a, pos, last, d_next);
   else
      ::boost::container::relocate_backward(a, pos, last, d_next);
   dtl::scoped_gap_closer<Allocator, T, true> on_exception(a, d_next, d_next + (last - pos), d_pos);
   insertion_proxy.uninitialized_copy_n_and_update(a, d_pos, n);
   on_exception.release();
}

//Requires: first <= d_first
template<class Allocator, class T, class InsertionProxy>
void relocate_forward_and_insert
   ( Allocator &a, T* const first, T* const pos, T* const last, T* const d_first
   , const std::size_t n, InsertionProxy insertion_proxy)
{
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_nothrow_relocatable_in_buffer<Allocator>::value));
   T* const d_pos  = d_first + (pos - first);
   T* const d_next = d_pos + n;
   ::boost::container::relocate_forward(a, pos, last, d_next);
   ::boost::container::relocate_forward(a, first, pos, d_first);
   dtl::scoped_gap_closer<Allocator, T, true> on_exception(a, d_next, d_next + (last - pos), d_pos);
   insertion_proxy.uninitialized_copy_n_and_update(a, d_pos, n);
   on_exception.release();
}

//The functions expand_xxx_and_insert_nonempty_middle_alloc insert n elements before the element of
//pos, in the free memory before first (backward) or after last (forward).
//
//If the moves can not throw, a failed insertion has no effects
template<class Allocator, class T, class InsertionProxy>
inline typename dtl::enable_if_c<dtl::is_nothrow_relocatable_in_buffer<Allocator>::value, void>::type
   expand_backward_and_insert_nonempty_middle_alloc
   (Allocator &a, T* const first, T* const pos, std::size_t const n, InsertionProxy insertion_proxy)
{
   BOOST_ASSERT(first != pos);
   const std::size_t shift = dtl::is_single_value_proxy<InsertionProxy>::value ? 1u : n;
   T* const d_first = first - shift;
   T* const d_pos   = pos - shift;
   ::boost::container::relocate_backward(a, first, pos, d_first);
   //The elements after pos are not moved, so the gap is closed with the elements before it
   dtl::scoped_gap_closer<Allocator, T, false> on_exception(a, d_first, d_pos, first);
   insertion_proxy.uninitialized_copy_n_and_update(a, d_pos, shift);
   on_exception.release();
}

template<class Allocator, class T, class InsertionProxy>
inline typename dtl::enable_if_c<dtl::is_nothrow_relocatable_in_buffer<Allocator>::value, void>::type
   expand_forward_and_insert_nonempty_middle_alloc
   (Allocator &a, T* const pos, T* const last, std::size_t const n, InsertionProxy insertion_proxy)
{
   BOOST_ASSERT(last != pos);
   const std::size_t shift = dtl::is_single_value_proxy<InsertionProxy>::value ? 1u : n;
   T* const d_next = pos + shift;
   ::boost::container::relocate_forward(a, pos, last, d_next);
   dtl::scoped_gap_closer<Allocator, T, true> on_exception(a, d_next, last + shift, pos);
   insertion_proxy.uninitialized_copy_n_and_update(a, pos, shift);
   on_exception.release();
}

//If the moves can throw, a gap could not be closed, so these overloads assign the new elements to
//the moved ones
template
   <typename Allocator
   ,typename F // F models ForwardIterator
   ,typename InsertionProxy
   >
typename dtl::enable_if_c
   <  dtl::is_single_value_proxy<InsertionProxy>::value &&
     !dtl::is_nothrow_relocatable_in_buffer<Allocator>::value, void>::type
   expand_backward_and_insert_nonempty_middle_alloc
   ( Allocator &a
   , F const first
   , F const pos
   , std::size_t const
   , InsertionProxy insertion_proxy)
{
   BOOST_ASSERT(first != pos);
 
   typedef typename allocator_traits<Allocator>::value_type value_type;
   F aux = first;   --aux;
   allocator_traits<Allocator>::construct(a, boost::movelib::iterator_to_raw_pointer(aux), boost::move(*first));
   dtl::scoped_alloc_object_destructor<Allocator, value_type> on_exception(a, boost::movelib::iterator_to_raw_pointer(aux));
   //Copy previous to last objects to the initialized end
   aux = first; ++aux;
   aux = boost::container::move(aux, pos, first);
   //Insert new objects in the pos
   insertion_proxy.copy_n_and_update(a, aux, 1u);
   on_exception.release();
}

template
   <typename Allocator
   ,typename F // F models ForwardIterator
   ,typename InsertionProxy
   >
typename dtl::enable_if_c
   < !dtl::is_single_value_proxy<InsertionProxy>::value &&
     !dtl::is_nothrow_relocatable_in_buffer<Allocator>::value, void>::type
   expand_backward_and_insert_nonempty_middle_alloc
   ( Allocator &a
   , F first
   , F pos
   , std::size_t const n
   , InsertionProxy insertion_proxy)
{
   BOOST_ASSERT(first != pos);
   BOOST_ASSERT(n != 0);

   typedef dtl::scoped_destructor_range<Allocator> array_destructor_t;
   const std::size_t elems_before = iterator_udistance(first, pos);
   if(elems_before >= n){
      //New elements can be just copied.
      //Move to uninitialized memory last objects
      F const first_less_n = first - n;
      F nxt = ::boost::container::uninitialized_move_alloc_n_source(a, first, n, first_less_n);
      array_destructor_t on_exception(first_less_n, first, a);
      //Copy previous to last objects to the initialized end
      nxt = boost::container::move(nxt, pos, first);
      //Insert new objects in the pos
      insertion_proxy.copy_n_and_update(a, nxt, n);
      on_exception.release();
   }
   else {
      //The new elements don't fit in the [pos, end()) range.
      //Copy old [pos, end()) elements to the uninitialized memory (a gap is created)
      F aux = ::boost::container::uninitialized_move_alloc(a, first, pos, first - n);
      array_destructor_t on_exception(first -n, aux, a);
      //Copy to the beginning of the unallocated zone the last new elements (the gap is closed).
      insertion_proxy.uninitialized_copy_n_and_update(a, aux, std::size_t(n - elems_before));
      on_exception.set_end(first);
      insertion_proxy.copy_n_and_update(a, first, elems_before);
      on_exception.release();
   }
}


template
   <typename Allocator
   ,typename F // F models ForwardIterator
   ,typename InsertionProxy
   >
typename dtl::enable_if_c
   <  dtl::is_single_value_proxy<InsertionProxy>::value &&
     !dtl::is_nothrow_relocatable_in_buffer<Allocator>::value, void>::type
   expand_forward_and_insert_nonempty_middle_alloc
   ( Allocator &a
   , F pos
   , F last
   , std::size_t const
   , InsertionProxy insertion_proxy)
{
   BOOST_ASSERT(last != pos);
 
   typedef typename allocator_traits<Allocator>::value_type value_type;
   F last_m_n = last;   --last_m_n;
   allocator_traits<Allocator>::construct(a, boost::movelib::iterator_to_raw_pointer(last), boost::move(*last_m_n));
   dtl::scoped_alloc_object_destructor<Allocator, value_type> on_exception(a, boost::movelib::iterator_to_raw_pointer(last));
   //Copy previous to last objects to the initialized end
   boost::container::move_backward(pos, last_m_n, last);
   //Insert new objects in the pos
   insertion_proxy.copy_n_and_update(a, pos, 1);
   on_exception.release();
}

template
   <typename Allocator
   ,typename F // F models ForwardIterator
   ,typename InsertionProxy
   >
typename dtl::enable_if_c
   < !dtl::is_single_value_proxy<InsertionProxy>::value &&
     !dtl::is_nothrow_relocatable_in_buffer<Allocator>::value, void>::type
   expand_forward_and_insert_nonempty_middle_alloc
   ( Allocator &a
   , F pos
   , F last
   , std::size_t const n
   , InsertionProxy insertion_proxy)
{
   BOOST_ASSERT(last != pos);
   BOOST_ASSERT(n != 0);

   typedef dtl::scoped_destructor_range<Allocator> array_destructor_t;
   const std::size_t elems_after = iterator_udistance(pos, last);
   if(elems_after >= n){
      //New elements can be just copied.
      //Move to uninitialized memory last objects
      F const last_m_n = last - n;
      F const nxt = ::boost::container::uninitialized_move_alloc_n(a, last_m_n, n, last);
      array_destructor_t on_exception(last, nxt, a);
      //Copy previous to last objects to the initialized end
      boost::container::move_backward(pos, last_m_n, last);
      //Insert new objects in the pos
      insertion_proxy.copy_n_and_update(a, pos, n);
      on_exception.release();
   }
   else {
      //The new elements don't fit in the [pos, end()) range.
      //Copy old [pos, end()) elements to the uninitialized memory (a gap is created)
      F new_last = ::boost::container::uninitialized_move_alloc(a, pos, last, pos + n);
      array_destructor_t on_exception(pos + n, new_last, a);
      //Copy first new elements in pos (gap is still there)
      insertion_proxy.copy_n_and_update(a, pos, elems_after);
      //Copy to the beginning of the unallocated zone the last new elements (the gap is closed).
      insertion_proxy.uninitialized_copy_n_and_update(a, last, std::size_t(n - elems_after));
      on_exception.release();
   }
}

template
<typename Allocator
   , typename F // F models ForwardIterator
   , typename InsertionProxy
>
inline void expand_forward_and_insert_alloc
   ( Allocator& a
   , F pos
   , F last
   , std::size_t const n
   , InsertionProxy insertion_proxy)
{
   if (last == pos) {
      insertion_proxy.uninitialized_copy_n_and_update(a, last, n);
   }
   else{
      const bool single_value = dtl::is_single_value_proxy<InsertionProxy>::value;
      BOOST_IF_CONSTEXPR(!single_value){
         if (BOOST_UNLIKELY(!n)) {
            return;
         }
      }
      expand_forward_and_insert_nonempty_middle_alloc(a, pos, last, n, insertion_proxy);
   }
}

}  //namespace container {
}  //namespace boost {

//#pragma GCC diagnostic ignored "-Wclass-memaccess"
#if defined(BOOST_GCC) && (BOOST_GCC >= 40600)
#pragma GCC diagnostic pop
#endif

#endif   //#ifndef BOOST_CONTAINER_DETAIL_COPY_MOVE_ALGO_HPP
