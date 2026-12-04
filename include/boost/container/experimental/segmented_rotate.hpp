//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_ROTATE_HPP
#define BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_ROTATE_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/experimental/segmented_swap_ranges.hpp>
#include <boost/container/experimental/segmented_move_n.hpp>
#include <boost/container/experimental/segmented_move_backward_n.hpp>
#include <boost/container/experimental/segmented_uninitialized_move_n.hpp>
#include <boost/container/allocator_traits.hpp>
#include <boost/container/new_allocator.hpp>
#include <boost/container/detail/type_traits.hpp>
#include <boost/container/detail/std_fwd.hpp>
#include <boost/container/detail/iterator.hpp>
#include <cstddef>

namespace boost {
namespace container {

template <class FwdIt>
FwdIt segmented_rotate(FwdIt first, FwdIt middle, FwdIt last);

namespace detail_algo {

//////////////////////////////////////////////////////////////////////////////
// The functions below need first != middle and middle != last.
//////////////////////////////////////////////////////////////////////////////

//Number of elements of the stack buffer of the random-access rotate:
//128 pointers (512 bytes with 32-bit pointers, 1 KB with 64-bit pointers).
//Elements larger than the buffer use only block swaps.
template <class T>
struct segmented_rotate_buffer_size
{
   static const std::size_t value = std::size_t(sizeof(void*)*128u / sizeof(T));
};

//Destroys the elements constructed in the stack buffer
template <class T>
class segmented_rotate_buffer_destroyer
{
   T *p_;
   std::size_t n_;

   public:
   BOOST_CONTAINER_FORCEINLINE segmented_rotate_buffer_destroyer(T *p, std::size_t n)
      : p_(p), n_(n)
   {}

   BOOST_CONTAINER_FORCEINLINE ~segmented_rotate_buffer_destroyer()
   {
      for(std::size_t i = 0; i != n_; ++i)
         p_[i].~T();
   }
};

//Rotates [first, first + a + b), where the first part has a elements, with
//the stack buffer if the shorter part fits in it: the shorter part is moved
//to the buffer, the longer part is moved with one segmented move and the
//saved part is moved back. Returns false, and does nothing, if it does not
//fit.
//
//With s elements in the shorter part and l in the longer part, the buffer
//does l + 2s moves and ends the rotation. Block swaps do 3 moves per swapped
//element, at least 3l moves for the complete rotation. Also for trivially
//copyable elements and parts of similar length the buffer is faster: a block
//swap leaves a rest that needs more steps.
//
//The elements of the sequence are only assigned. The buffer holds temporary
//objects, constructed with placement new and destroyed before the function
//returns, also if a move throws. Then the elements of the sequence are valid
//but their values are unspecified.
template <std::size_t BufN, class RAIt>
BOOST_CONTAINER_FORCEINLINE bool segmented_rotate_buffered
   ( RAIt first, typename iterator_traits<RAIt>::difference_type a
   , typename iterator_traits<RAIt>::difference_type b, dtl::true_type)
{
   typedef typename iterator_traits<RAIt>::value_type value_type;
   typedef new_allocator<value_type>                 buf_allocator_t;
   typedef allocator_traits<buf_allocator_t>         buf_traits_t;

   const bool first_is_shorter = a <= b;
   const std::size_t s = std::size_t(first_is_shorter ? a : b);
   if(s > BufN)
      return false;

   typename dtl::aligned_storage<sizeof(value_type)*BufN, dtl::alignment_of<value_type>::value>::type storage;
   value_type *const buf = static_cast<value_type*>(static_cast<void*>(&storage));
   buf_allocator_t buf_alloc;
   if(first_is_shorter) {
      //[first, first + a) goes after the next b elements
      (void)(segmented_uninitialized_move_n<buf_traits_t>)(buf_alloc, first, a, buf);
      const segmented_rotate_buffer_destroyer<value_type> destroyer(buf, s);
      (void)(segmented_move_n)(first + a, b, first);
      (void)(segmented_move_n)(buf, a, first + b);
   }
   else {
      //The b elements at first + a go to first
      (void)(segmented_uninitialized_move_n<buf_traits_t>)(buf_alloc, first + a, b, buf);
      const segmented_rotate_buffer_destroyer<value_type> destroyer(buf, s);
      (void)(segmented_move_backward_n)(first + a, a, first + (a + b));
      (void)(segmented_move_n)(buf, b, first);
   }
   return true;
}

//No buffer: the elements are larger than the buffer
template <std::size_t BufN, class RAIt>
BOOST_CONTAINER_FORCEINLINE bool segmented_rotate_buffered
   ( RAIt, typename iterator_traits<RAIt>::difference_type
   , typename iterator_traits<RAIt>::difference_type, dtl::false_type)
{  return false;  }

//Random-access iterators: Gries-Mills block swaps. Each step swaps the
//shorter part with the elements next to it, which puts that part in its
//final position, and continues with the rest. The two ranges of a swap never
//overlap, so segmented_swap_ranges walks the segments of both.
//
//A step only removes the length of the shorter part, so a short part gives
//many steps (one per element when it has one element). The rotation ends
//with the stack buffer as soon as the shorter part fits in it.
template <class RAIt>
typename iterator_enable_if_tag<RAIt, std::random_access_iterator_tag, RAIt>::type
   segmented_rotate_dispatch(RAIt first, RAIt middle, RAIt last)
{
   typedef typename iterator_traits<RAIt>::value_type      value_type;
   typedef typename iterator_traits<RAIt>::difference_type difference_type;
   typedef segmented_iterator_traits<RAIt>                 traits;
   typedef typename traits::is_segmented_iterator          is_seg_t;
   typedef typename iterator_traits<RAIt>::iterator_category cat_t;
   const std::size_t buf_n = segmented_rotate_buffer_size<value_type>::value;

   difference_type a = middle - first;
   difference_type b = last - middle;
   const RAIt ret = first + b;

   //Rotation needs only moves, so it can use a more efficient block swaps than plain
   //swap_ranges for trivially copy/movable types (seg_move_swap_t).
   while(a && b) {
      if((segmented_rotate_buffered<buf_n>)(first, a, b, dtl::bool_<buf_n != 0u>()))
         break;
      if(a <= b) {
         //[first, first + a) goes after the next a elements
         (void)(segmented_swap_ranges_bounded)
            ( first, first + a, first + a, unreachable_sentinel_t()
            , is_seg_t(), is_seg_t(), cat_t(), seg_move_swap_t());
         first += a;
         b -= a;
      }
      else {
         //The b elements at first + a go to first
         (void)(segmented_swap_ranges_bounded)
            ( first, first + b, first + a, unreachable_sentinel_t()
            , is_seg_t(), is_seg_t(), cat_t(), seg_move_swap_t());
         first += b;
         a -= b;
      }
   }
   return ret;
}

//Other iterators: forward rotate. Each step swaps [first, middle) with
//[i, last) until one of them ends, with segmented_swap_ranges_bounded, so
//segmentation is exploited on both ranges:
//- the first part ends: the swapped elements are in their final position and
//  the rest of the first part is now [i_old, i).
//- the second part ends: the rest of the first part, [first, middle), is
//  rotated with [middle, last).
template <class FwdIt>
typename iterator_disable_if_tag<FwdIt, std::random_access_iterator_tag, FwdIt>::type
   segmented_rotate_dispatch(FwdIt first, FwdIt middle, FwdIt last)
{
   typedef segmented_iterator_traits<FwdIt>                 traits;
   typedef typename traits::is_segmented_iterator           is_seg_t;
   typedef typename iterator_traits<FwdIt>::iterator_category cat_t;

   //Until the second part ends for the first time: then first is the new
   //position of the element at the original first
   FwdIt i = middle;
   for(;;) {
      const segduo<FwdIt, FwdIt> r = (segmented_swap_ranges_bounded)
         (first, middle, i, last, is_seg_t(), is_seg_t(), cat_t(), seg_move_swap_t());
      first = r.first;
      i = r.second;
      if(i == last)
         break;
      middle = i;
   }
   const FwdIt ret = first;

   i = middle;
   while(first != middle) {
      const segduo<FwdIt, FwdIt> r = (segmented_swap_ranges_bounded)
         (first, middle, i, last, is_seg_t(), is_seg_t(), cat_t(), seg_move_swap_t());
      first = r.first;
      i = r.second;
      if(i == last)
         i = middle;
      else
         middle = i;
   }
   return ret;
}

} // namespace detail_algo

//! Rotates the elements of [first, last) so that \c middle becomes the first
//! element, and returns the new position of the element at \c first:
//! <code>first + (last - middle)</code>.
//!
//! With random-access iterators the elements are swapped in blocks (Gries-Mills)
//! and each block swap exploits segmentation on both ranges. When the
//! iterators of the segments are contiguous, the block swaps of elements with
//! trivial move operations and a trivial destructor use a loop on raw pointers
//! that the compiler can vectorize. When the shorter part fits in a stack
//! buffer of 128 pointers (512 bytes or 1 KB), it is moved there, the longer
//! part is moved with one segmented move (memmove for trivially copyable
//! elements) and the saved part is moved back. With other
//! iterators the forward rotate swaps the elements in steps that exploit
//! segmentation on both ranges.
//!
//! The elements of [first, last) are only assigned, never constructed or
//! destroyed. If a move or a swap throws, they are valid but their values are
//! unspecified.
template <class FwdIt>
BOOST_CONTAINER_FORCEINLINE
FwdIt segmented_rotate(FwdIt first, FwdIt middle, FwdIt last)
{
   if(first == middle)
      return last;
   if(middle == last)
      return first;
   return detail_algo::segmented_rotate_dispatch(first, middle, last);
}

} // namespace container
} // namespace boost

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_EXPERIMENTAL_SEGMENTED_ROTATE_HPP
