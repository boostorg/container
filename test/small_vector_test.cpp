
//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2004-2013. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#include <boost/container/small_vector.hpp>
#include "vector_test.hpp"
#include "movable_int.hpp"
#include "propagate_allocator_test.hpp"
#include "allocator_test.hpp"
#include "default_init_test.hpp"
#include "../../intrusive/test/iterator_test.hpp"
#include "iterator_noexcept_utils.hpp"
#include "container_noexcept_utils.hpp"
#include "unqualified_swap_test.hpp"
#include "throwing_utilities.hpp"

#include <boost/container/allocator_traits.hpp>

#ifdef _MSC_VER
#pragma warning(disable : 4530) // C++ exception handler used, but unwind semantics are not enabled
#endif
#include <iostream>

struct boost_container_small_vector;

namespace boost { namespace container {   namespace test {

template<>
struct alloc_propagate_base<boost_container_small_vector>
{
   template <class T, class Allocator>
   struct apply
   {
      typedef boost::container::small_vector<T, 10, Allocator> type;
   };
};

}}}   //namespace boost::container::test


bool test_small_vector_shrink_to_fit()
{
   boost::container::small_vector<int, 5> sm5;
   boost::container::vector<int> v;
   sm5.push_back(1);
   sm5.push_back(2);
   sm5.push_back(3);
   sm5.push_back(4);
   sm5.push_back(5);

   v.push_back(1);
   v.push_back(2);
   v.push_back(3);
   v.push_back(4);
   v.push_back(5);

   if (!sm5.is_small())
      return false;
   if (!boost::container::algo_equal(sm5.begin(), sm5.end(), v.begin(), v.end()))
      return false;

   //Shrinking a when internal storage is used is a no-op
   sm5.shrink_to_fit();

   if (!sm5.is_small())
      return false;
   if (!boost::container::algo_equal(sm5.begin(), sm5.end(), v.begin(), v.end()))
      return false;

   //If dynamic memory is used, shrink_to_fit will move elements to the internal storage
   sm5.push_back(6);
   v.push_back(6);
   if (sm5.is_small())
      return false;
   sm5.pop_back();
   v.pop_back();
   if (sm5.is_small())
      return false;

   sm5.shrink_to_fit();
   if (!sm5.is_small())
      return false;
   if (!boost::container::algo_equal(sm5.begin(), sm5.end(), v.begin(), v.end()))
      return false;

   //If dynamic memory is used, and size is zero the dynamic storage is deallocated
   sm5.push_back(6);
   v.push_back(6);
   if (sm5.is_small())
      return false;
   sm5.clear();
   v.clear();
   if (sm5.is_small())
      return false;

   sm5.shrink_to_fit();
   if (!sm5.is_small())
      return false;
   if (!boost::container::algo_equal(sm5.begin(), sm5.end(), v.begin(), v.end()))
      return false;

   return true;
}

bool test_small_vector_base_test()
{
   typedef boost::container::small_vector_base<int> smb_t;
   {
      typedef boost::container::small_vector<int, 5> sm5_t;
      BOOST_CONTAINER_STATIC_ASSERT(sm5_t::static_capacity == 5);
      sm5_t sm5;
      smb_t &smb = sm5;
      smb.push_back(1);
      sm5_t sm5_copy(sm5);
      sm5_copy.push_back(1);
      if (!boost::container::test::CheckEqualContainers(sm5, smb))
         return false;
   }
   {
      typedef boost::container::small_vector<int, 7> sm7_t;
      BOOST_CONTAINER_STATIC_ASSERT(sm7_t::static_capacity == 7);
      sm7_t sm7;
      smb_t &smb = sm7;
      smb.push_back(2);
      sm7_t sm7_copy(sm7);
      sm7_copy.push_back(2);
      if (!boost::container::test::CheckEqualContainers(sm7, smb))
         return false;
   }
   {
      typedef boost::container::small_vector<int, 5> sm5_t;
      sm5_t sm5;
      smb_t &smb = sm5;
      smb.push_back(1);
      sm5_t sm5_copy(smb);
      if (!boost::container::test::CheckEqualContainers(sm5, sm5_copy))
         return false;
      smb.push_back(2);
      if(smb.size() != 2){
         return false;
      }
      sm5_copy = smb;
      if (!boost::container::test::CheckEqualContainers(sm5, sm5_copy))
         return false;
      sm5_t sm5_move(boost::move(smb));
      smb.clear();
      if (!boost::container::test::CheckEqualContainers(sm5_move, sm5_copy))
         return false;
      smb = sm5_copy;
      sm5_move = boost::move(smb);
      smb.clear();
      if (!boost::container::test::CheckEqualContainers(sm5_move, sm5_copy))
         return false;
   }
   {
      typedef boost::container::small_vector<int, 5> sm5_t;
      typedef boost::container::small_vector<int, 7> sm7_t;

      {
         //Both in static memory
         sm5_t sm5;
         sm5.push_back(1);

         sm7_t sm7;
         sm7.push_back(2);

         sm5_t sm5_copy(sm5);
         sm7_t sm7_copy(sm7);
         smb_t& smb5 = sm5_copy;
         smb_t& smb7 = sm7_copy;
         if (!sm5.is_small() || !sm7.is_small())
            return false;

         smb5.swap(smb7);
         if (!boost::container::test::CheckEqualContainers(sm5_copy, sm7))
            return false;
         if (!boost::container::test::CheckEqualContainers(sm7_copy, sm5))
            return false;

         if (!sm5.is_small() || !sm7.is_small())
            return false;

         smb5.swap(smb7);
         if (!boost::container::test::CheckEqualContainers(sm7_copy, sm7))
            return false;
         if (!boost::container::test::CheckEqualContainers(sm5_copy, sm5))
            return false;

         if (!sm5.is_small() || !sm7.is_small())
            return false;
      }
      {
         //Both in dynamic memory
         sm5_t sm5;
         for(std::size_t i = 0, max = sm5.capacity()+1; i != max; ++i){
            sm5.push_back(int(i));
         }

         sm7_t sm7;
         for(std::size_t i = 0, max = sm7.capacity()+1; i != max; ++i){
            sm7.push_back(int(i));
         }

         sm5_t sm5_copy(sm5);
         sm7_t sm7_copy(sm7);
         smb_t& smb5 = sm5_copy;
         smb_t& smb7 = sm7_copy;

         if (smb5.is_small() || smb7.is_small())
            return false;

         smb5.swap(smb7);
         if (!boost::container::test::CheckEqualContainers(sm5_copy, sm7))
            return false;
         if (!boost::container::test::CheckEqualContainers(sm7_copy, sm5))
            return false;

         if (smb5.is_small() || smb7.is_small())
            return false;

         smb5.swap(smb7);
         if (!boost::container::test::CheckEqualContainers(sm7_copy, sm7))
            return false;
         if (!boost::container::test::CheckEqualContainers(sm5_copy, sm5))
            return false;

         if (smb5.is_small() || smb7.is_small())
            return false;
      }
      {
         //sm7 in dynamic memory
         sm5_t sm5;
         for(std::size_t i = 0, max = sm5.capacity()-1; i != max; ++i){
            sm5.push_back(int(i));
         }

         sm7_t sm7;
         for(std::size_t i = 0, max = sm7.capacity()+1; i != max; ++i){
            sm7.push_back(int(i));
         }

         sm5_t sm5_copy(sm5);
         sm7_t sm7_copy(sm7);
         smb_t& smb5 = sm5_copy;
         smb_t& smb7 = sm7_copy;

         if (!smb5.is_small() || smb7.is_small())
            return false;

         //As small_vector_base is capacity-erased, will make an element-wise swap,
         //remaining smb7 elements won't fit in smb5's internal buffer so both will be dynamic
         smb5.swap(smb7);
         if (!boost::container::test::CheckEqualContainers(sm5_copy, sm7))
            return false;
         if (!boost::container::test::CheckEqualContainers(sm7_copy, sm5))
            return false;

         if (smb5.is_small() || smb7.is_small())
            return false;

         //Swap them again (both dynamic)
         smb5.swap(smb7);
         if (!boost::container::test::CheckEqualContainers(sm7_copy, sm7))
            return false;
         if (!boost::container::test::CheckEqualContainers(sm5_copy, sm5))
            return false;

         if (smb5.is_small() || smb7.is_small())
            return false;

         //Try again with one dynamic, but the reverse option
         //shrink to fit should free the dynamic buffer after clear
         //and both should be small again using the internal buffer
         sm5_copy.clear();
         sm5_copy.shrink_to_fit();
         sm7_copy.clear();
         sm7_copy.shrink_to_fit();
      
         if (!smb5.is_small() || !smb7.is_small())
            return false;

         sm5_copy = sm5;
         sm7_copy = sm7;

         if (!smb5.is_small() || smb7.is_small())
            return false;
      }
   }

   return true;
}

//small vector has internal storage so some special swap cases must be tested
bool test_swap()
{
   {  //Unqualified swap must use small_vector's capacity-aware swap through ADL
      typedef boost::container::small_vector<int, 2> small_vec;
      small_vec v;
      v.push_back(1);
      v.push_back(11);

      small_vec w;
      w.push_back(2);
      w.push_back(22);

      small_vec v_copy = v;
      small_vec w_copy = w;

      swap(v, w);

      if (w != v_copy || v != w_copy || !v.is_small() || !w.is_small())
         return false;
   }

   typedef boost::container::small_vector<int, 10> vec;
   {  //v bigger than static capacity, w empty
      vec v;
      for(std::size_t i = 0, max = v.capacity()+1; i != max; ++i){
         v.push_back(int(i));
      }
      vec w;
      vec v_copy = v;
      vec w_copy = w;
      v.swap(w);
      if (w != v_copy || v != w_copy)
         return false;
   }
   {  //v smaller than static capacity, w empty
      vec v;
      for(std::size_t i = 0, max = v.capacity()-1; i != max; ++i){
         v.push_back(int(i));
      }
      vec w;
      vec v_copy = v;
      vec w_copy = w;
      v.swap(w);
      if (w != v_copy || v != w_copy)
         return false;
   }
   {  //v bigger than static capacity, w enough capacity for static
      vec v;
      for (std::size_t i = 0, max = v.capacity() + 1; i != max; ++i) {
         v.push_back(int(i));
      }
      vec w;
      for (std::size_t i = 0, max = w.capacity() / 2; i != max; ++i) {
         w.push_back(int(i));
      }
      vec v_copy = v;
      vec w_copy = w;
      v.swap(w);
      if (w != v_copy || v != w_copy)
         return false;
   }
   {  //v & w smaller than static capacity
      vec v;
      for(std::size_t i = 0, max = v.capacity()-1; i != max; ++i){
         v.push_back(int(i));
      }
      vec w;
      for(std::size_t i = 0, max = w.capacity()/2; i != max; ++i){
         w.push_back(int(i));
      }
      vec v_copy = v;
      vec w_copy = w;
      v.swap(w);
      if (w != v_copy || v != w_copy)
         return false;
   }
   {  //v & w bigger than static capacity
      vec v;
      for(std::size_t i = 0, max = v.capacity()+1; i != max; ++i){
         v.push_back(int(i));
      }
      vec w;
      for(std::size_t i = 0, max = w.capacity()*2; i != max; ++i){
         w.push_back(int(i));
      }
      vec v_copy = v;
      vec w_copy = w;
      v.swap(w);
      if (w != v_copy || v != w_copy)
         return false;
   }

   //Now test internal buffer/dynamic buffer swapping
   {
      typedef boost::container::small_vector<int, 5> sm5_t;

      {
         sm5_t sm5;
         for (std::size_t i = 0, max = sm5.capacity() - 1; i != max; ++i) {
            sm5.push_back(int(i));
         }

         sm5_t sm5_copy(sm5);
         {
            sm5_t sm5_dyn(sm5);
            sm5_dyn.resize(sm5_dyn.capacity() + 1u);
            sm5_dyn.resize(sm5.size());

            if (sm5_dyn != sm5 || sm5_dyn.is_small())
               return false;

            //Swap derived small vector one static one dynamic
            sm5_copy.swap(sm5_dyn);

            if (sm5_dyn != sm5)
               return false;

            //Dynamic buffer should be transferred, the old dynamic should be small now
            if (sm5_copy.is_small() || !sm5_dyn.is_small())
               return false;

            //Swap derived small vector one static one dynamic
            sm5_copy.swap(sm5_dyn);

            if (sm5_dyn != sm5)
               return false;

            //Dynamic buffer should be transferred, the old dynamic should be small now
            if (!sm5_copy.is_small() || sm5_dyn.is_small())
               return false;
         }
         {
            sm5_t sm5_int(sm5);
            if (sm5_int != sm5 || !sm5_int.is_small())
               return false;

            //Swap derived small vector one static one dynamic
            sm5_copy.swap(sm5_int);

            if (sm5_int != sm5)
               return false;

            //No dynamic memory should be present as small capacity is enough
            if (!sm5_copy.is_small() || !sm5_int.is_small())
               return false;

            //Swap derived small vector one static one dynamic
            sm5_copy.swap(sm5_int);

            if (sm5_int != sm5)
               return false;

            //No dynamic memory should be present as small capacity is enough
            if (!sm5_copy.is_small() || !sm5_int.is_small())
               return false;
         }
      }
   }
   return true;
}

template<class VoidAllocator>
struct GetAllocatorCont
{
   template<class ValueType>
   struct apply
   {
      typedef boost::container::small_vector< ValueType, 10
         , typename boost::container::allocator_traits<VoidAllocator>
            ::template portable_rebind_alloc<ValueType>::type
      > type;
   };
};

template<class VoidAllocator>
int test_cont_variants()
{
   using namespace boost::container;
   typedef typename GetAllocatorCont<VoidAllocator>::template apply<int>::type MyCont;
   typedef typename GetAllocatorCont<VoidAllocator>::template apply<test::movable_int>::type MyMoveCont;
   typedef typename GetAllocatorCont<VoidAllocator>::template apply<test::movable_and_copyable_int>::type MyCopyMoveCont;
   typedef typename GetAllocatorCont<VoidAllocator>::template apply<test::copyable_int>::type MyCopyCont;
   typedef typename GetAllocatorCont<VoidAllocator>::template apply<test::moveconstruct_int>::type MyMoveConstructCont;

   if (test::vector_test<MyCont>())
      return 1;
   if (test::vector_test<MyMoveCont>())
      return 1;
   if (test::vector_test<MyCopyMoveCont>())
      return 1;
   if (test::vector_test<MyCopyCont>())
      return 1;
   if (test::vector_test<MyMoveConstructCont>())
      return 1;

   return 0;
}

using namespace boost::container;

//Test the expected sizeof()
BOOST_CONTAINER_STATIC_ASSERT_MSG(7*sizeof(void*) == sizeof(small_vector<void*, 4>), "sizeof has an unexpected value");

struct small_vector_data
{
   template<class C>
   const char *operator()(const C &c) const
   {  return reinterpret_cast<const char *>(c.data());  }
};

struct small_vector_is_small
{
   template<class C>
   bool operator()(const C &c) const
   {  return c.is_small();  }
};

bool test_unqualified_swap()
{
   namespace us = boost_container_test_unqualified_swap;
   typedef boost::container::small_vector<int, 4>   small_vec;
   typedef boost::container::small_vector_base<int> small_vec_base;

   //small_vector itself
   {
      small_vec a;  a.push_back(1);  a.push_back(2);
      small_vec b;  b.push_back(7);  b.push_back(8);  b.push_back(9);
      if(!us::test_unqualified_swap_internal_buffer
            (a, b, small_vector_data(), small_vector_is_small()))
         return false;
   }
   //...and through small_vector_base, the documented way to pass a
   //small_vector to a function without templating on N
   {
      small_vec a;  a.push_back(1);  a.push_back(2);
      small_vec b;  b.push_back(7);  b.push_back(8);  b.push_back(9);
      small_vec_base &ba = a;
      small_vec_base &bb = b;
      swap(ba, bb);
      if(a.size() != 3u || a[0] != 7 || a[1] != 8 || a[2] != 9)
         return false;
      if(b.size() != 2u || b[0] != 1 || b[1] != 2)
         return false;
      //Each must still be using its own inline buffer, not the other's
      if(!a.is_small() || !b.is_small())
         return false;
      if(small_vector_data()(a) <  reinterpret_cast<const char *>(&a) ||
         small_vector_data()(a) >= reinterpret_cast<const char *>(&a) + sizeof a)
         return false;
      if(small_vector_data()(b) <  reinterpret_cast<const char *>(&b) ||
         small_vector_data()(b) >= reinterpret_cast<const char *>(&b) + sizeof b)
         return false;
   }
   return true;
}

//Move constructs a small_vector from a small_vector_base with another internal capacity
template<std::size_t SrcN, std::size_t DstN>
bool test_move_from_base_with_other_capacity()
{
   typedef boost::container::small_vector_base<int> base_t;
   const std::size_t sizes[] = { 0u, 1u, DstN, DstN + 1u, SrcN, SrcN + 1u, 3u*(SrcN + DstN) + 5u };
   for (std::size_t si = 0; si != sizeof(sizes)/sizeof(sizes[0]); ++si) {
      const std::size_t n = sizes[si];
      small_vector<int, SrcN> src;
      for (std::size_t i = 0; i != n; ++i) {
         src.push_back(int(i));
      }
      small_vector<int, DstN> dst(boost::move(static_cast<base_t&>(src)));
      if (dst.size() != n || dst.capacity() < n)
         return false;
      for (std::size_t i = 0; i != n; ++i) {
         if (dst[i] != int(i))
            return false;
      }
      dst.push_back(-1);
   }
   return true;
}

//Swaps through small_vector_base (different internal capacities) and small_vector<T, 0>
//with a propagating (POCS) allocator that compares unequal. propagation_test_allocator checks
//that each block is freed by the allocator that allocated it.
template<std::size_t N1, std::size_t N2>
bool test_swap_with_propagated_unequal_allocators()
{
   typedef test::propagation_test_allocator<int, true, true, true, true, true> alloc_t;
   typedef small_vector<int, N1, alloc_t>       sv1_t;
   typedef small_vector<int, N2, alloc_t>       sv2_t;
   typedef small_vector_base<int, alloc_t>      base_t;
   const std::size_t sizes[] = { 0u, 1u, 3u, 9u, 30u };
   const std::size_t num_sizes = sizeof(sizes)/sizeof(sizes[0]);
   for (std::size_t i1 = 0; i1 != num_sizes; ++i1)
   for (std::size_t i2 = 0; i2 != num_sizes; ++i2) {
      const alloc_t a1, a2;   //different ids: unequal
      sv1_t v1(a1);
      sv2_t v2(a2);
      for (std::size_t i = 0; i != sizes[i1]; ++i) v1.push_back(int(i));
      for (std::size_t i = 0; i != sizes[i2]; ++i) v2.push_back(int(100 + i));
      static_cast<base_t&>(v1).swap(static_cast<base_t&>(v2));
      if (v1.size() != sizes[i2] || v2.size() != sizes[i1])
         return false;
      if (v1.get_stored_allocator().id_ != a2.id_ || v2.get_stored_allocator().id_ != a1.id_)
         return false;
      for (std::size_t i = 0; i != v1.size(); ++i) if (v1[i] != int(100 + i)) return false;
      for (std::size_t i = 0; i != v2.size(); ++i) if (v2[i] != int(i)) return false;
      v1.push_back(-1);   //may reallocate: frees with v1's allocator
      v2.push_back(-1);
   }
   return true;
}

#ifndef BOOST_NO_EXCEPTIONS
using boost::container::test::throwing_copy_value;
using boost::container::test::throwing_move_ctor_value;

template<std::size_t N>
bool test_move_assignment_from_internal_buffer_can_throw()
{
   typedef small_vector<throwing_copy_value, N> svec_t;
   typedef small_vector_base<throwing_copy_value> base_t;
   for(int through_base = 0; through_base != 2; ++through_base){
      svec_t a, b;
      b.push_back(throwing_copy_value(1));
      throwing_copy_value::throw_on_copy = true;
      bool thrown = false;
      try{
         if(through_base)
            static_cast<base_t&>(a) = boost::move(static_cast<base_t&>(b));
         else
            a = boost::move(b);
      }
      catch(int){
         thrown = true;
      }
      throwing_copy_value::throw_on_copy = false;
      if(!thrown)
         return false;
   }
   return true;
}

#else //BOOST_NO_EXCEPTIONS
template<std::size_t>
bool test_move_assignment_from_internal_buffer_can_throw() { return true; }
#endif   //BOOST_NO_EXCEPTIONS

//A type whose move assignment does not throw but whose move constructor can.
#ifndef BOOST_NO_EXCEPTIONS
bool test_move_assignment_move_constructs_extra_elements()
{
   typedef small_vector<throwing_move_ctor_value, 4> svec_t;
   #if !defined(BOOST_NO_CXX11_NOEXCEPT)
   using boost::move_detail::declval;
   BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(declval<svec_t&>() = declval<svec_t>()) ));
   BOOST_CONTAINER_STATIC_ASSERT((  noexcept(declval<small_vector<int, 4>&>() = declval<small_vector<int, 4> >()) ));
   #endif
   svec_t a, b;
   b.push_back(throwing_move_ctor_value(1));
   b.push_back(throwing_move_ctor_value(2));
   throwing_move_ctor_value::throw_on_move = true;
   bool thrown = false;
   try{
      a = boost::move(b);
   }
   catch(int){
      thrown = true;
   }
   throwing_move_ctor_value::throw_on_move = false;
   if(!thrown)
      return false;
   return true;
}

#else //BOOST_NO_EXCEPTIONS
bool test_move_assignment_move_constructs_extra_elements() { return true; }
#endif   //BOOST_NO_EXCEPTIONS

//small_vector<T, 0> has no internal elements, but it has the alignment of the
//internal storage: with an over-aligned T (or the inplace_alignment option) the
//internal storage computation asserted on construction
#if defined(BOOST_MSVC)
#pragma warning(push)
#pragma warning(disable : 4324) // structure was padded due to alignment specifier
#endif

struct BOOST_ALIGNMENT(32) aligned_32
{
   int v;
};

#if defined(BOOST_MSVC)
#pragma warning(pop)
#endif

template<class SmallVector>
bool test_zero_capacity_alignment()
{
   typedef typename SmallVector::value_type value_type;
   BOOST_CONTAINER_STATIC_ASSERT(( boost::container::dtl::alignment_of<SmallVector>::value >=
                                   boost::container::dtl::alignment_of<value_type>::value ));
   SmallVector a;
   for(int i = 0; i != 10; ++i){
      value_type v = value_type();
      v.v = i;
      a.push_back(v);
   }
   SmallVector b(a);
   SmallVector c(boost::move(a));
   a = b;
   b.swap(c);
   c.clear();
   c.shrink_to_fit();
   return a.size() == 10u && b.size() == 10u && c.empty() && b[9].v == 9;
}

struct int_holder
{
   int v;
};

//Copy and move assignment with a propagating allocator that compares unequal: the
//old buffer is freed by the allocator that allocated it (propagation_test_allocator
//checks it), and the internal buffer is used again when the elements fit in it.
//Through small_vector_base the internal capacity is unknown, so only a target that
//already uses its internal buffer keeps it.
template<std::size_t N>
bool test_assignment_with_propagated_unequal_allocators()
{
   typedef test::propagation_test_allocator<int, true, true, true, true, true> alloc_t;
   typedef small_vector<int, N, alloc_t>        sv_t;
   typedef small_vector_base<int, alloc_t>      base_t;
   const std::size_t sizes[] = { 0u, 1u, N, N + 5u };
   const std::size_t num_sizes = sizeof(sizes)/sizeof(sizes[0]);

   for (std::size_t it = 0; it != num_sizes; ++it)
      for (std::size_t is = 0; is != num_sizes; ++is)
         for (int op = 0; op != 5; ++op) {
            const std::size_t ts = sizes[it], ss = sizes[is];
            const alloc_t a1, a2;   //different ids: unequal   
            sv_t t(a1), s(a2);
            for (std::size_t i = 0; i != ts; ++i)
               t.push_back(int(i));

            for (std::size_t i = 0; i != ss; ++i)
               s.push_back(int(100 + i));

            switch (op) {
               case 0: t = s; break;
               case 1: t = boost::move(s); break;
               case 2: t = static_cast<const base_t&>(s); break;
               case 3: static_cast<base_t&>(t) = static_cast<const base_t&>(s); break;
               default: static_cast<base_t&>(t) = boost::move(static_cast<base_t&>(s)); break;
            }

            if (t.size() != ss || t.get_stored_allocator().id_ != a2.id_)
               return false;

            for (std::size_t i = 0; i != ss; ++i)
               if (t[i] != int(100 + i))
                  return false;
            //A moved heap buffer is stolen, else the elements are copied or moved one by one
            const bool stolen = (op == 1 || op == 4) && ss > N;
            const bool small_expected = !stolen && ss <= N && (op <= 2 || ts <= N);
            if (small_expected && !t.is_small())
               return false;
            t.push_back(-1);   //may reallocate: frees with t's allocator
         }
   return true;
}

//The operations of the iterators cannot throw
#if !defined(BOOST_NO_CXX11_NOEXCEPT)
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::random_access_container_iterators_are_nothrow
   < boost::container::small_vector<int, 4> >::value));
#endif   //#if !defined(BOOST_NO_CXX11_NOEXCEPT)

//The operations that do not allocate memory cannot throw. erase cannot throw
//if the move assignment of the element cannot throw
#if !defined(BOOST_NO_CXX11_NOEXCEPT)
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::reversible_container_ops_are_nothrow
   < boost::container::small_vector<int, 4> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::container_erase_is_nothrow
   < boost::container::small_vector<int, 4> >::value));
//The constructor from an allocator does not allocate memory
BOOST_CONTAINER_STATIC_ASSERT((noexcept(boost::container::small_vector<int, 4>
   (boost::move_detail::declval<const boost::container::small_vector<int, 4>::allocator_type&>()))));
#endif   //#if !defined(BOOST_NO_CXX11_NOEXCEPT)

//shrink_to_fit() called through small_vector_base must not leave the in-place storage
bool test_base_shrink_to_fit_keeps_internal_buffer()
{
   typedef small_vector<int, 4> sv_t;
   typedef sv_t::base_type svb_t;
   sv_t v;
   svb_t &b = v;
   v.push_back(1);
   v.push_back(2);
   b.shrink_to_fit();
   if(!v.is_small() || v.capacity() != sv_t::static_capacity || v.size() != 2u || v[0] != 1 || v[1] != 2)
      return false;
   v.clear();
   b.shrink_to_fit();
   if(!v.is_small() || v.capacity() != sv_t::static_capacity)
      return false;
   //Dynamic storage: the elements go to a new dynamic buffer of size() elements
   for(int i = 0; i != 10; ++i)
      v.push_back(i);
   b.shrink_to_fit();
   if(v.is_small() || v.capacity() != 10u || v.size() != 10u || v[0] != 0 || v[9] != 9)
      return false;
   return true;
}

int main()
{
   if(!test_move_assignment_from_internal_buffer_can_throw<4>())
      return 1;

   if(!test_move_assignment_move_constructs_extra_elements())
      return 1;

   if(!test_swap_with_propagated_unequal_allocators<4, 4>() || !test_swap_with_propagated_unequal_allocators<2, 16>() ||
      !test_swap_with_propagated_unequal_allocators<0, 0>() || !test_swap_with_propagated_unequal_allocators<0, 5>())
      return 1;

   if(!test_move_from_base_with_other_capacity<16, 2>() || !test_move_from_base_with_other_capacity<2, 16>() ||
      !test_move_from_base_with_other_capacity<4, 0>()  || !test_move_from_base_with_other_capacity<0, 4>())
      return 1;

   if(!test_swap())
      return 1;

   if(!test_unqualified_swap())
      return 1;

   if (test::vector_test< small_vector<int, 0> >())
      return 1;

   if (test::vector_test< small_vector<int, 2000> >())
      return 1;

   ////////////////////////////////////
   //    Void value_type allocator
   ////////////////////////////////////
   if(!test::test_void_allocator
         < small_vector<int, 8, new_allocator<void> >
         , new_allocator<int> >()) {
      std::cerr << "test_void_allocator small_vector failed" << std::endl;
      return 1;
   }

   if (test_cont_variants< new_allocator<void> >())
      return 1;

   ////////////////////////////////////
   //    Default init test
   ////////////////////////////////////
   if(!test::default_init_test< small_vector<int, 5, test::default_init_allocator<int> > >()){
      std::cerr << "Default init test failed" << std::endl;
      return 1;
   }

   ////////////////////////////////////
   //    Emplace testing
   ////////////////////////////////////
   const test::EmplaceOptions Options = (test::EmplaceOptions)(test::EMPLACE_BACK | test::EMPLACE_BEFORE | test::UNCHECKED_EMPLACE_BACK);
   if(!boost::container::test::test_emplace< small_vector<test::EmplaceInt, 5>, Options>()){
      return 1;
   }

   ////////////////////////////////////
   //    Allocator propagation testing
   ////////////////////////////////////
   if(!boost::container::test::test_propagate_allocator<boost_container_small_vector>()){
      return 1;
   }

   ////////////////////////////////////
   //    Initializer lists testing
   ////////////////////////////////////
   if(!boost::container::test::test_vector_methods_with_initializer_list_as_argument_for
      < boost::container::small_vector<int, 5> >()) {
      return 1;
   }

   ////////////////////////////////////
   //       Small vector base
   ////////////////////////////////////
   if (!test_small_vector_shrink_to_fit()){
      return 1;
   }

   ////////////////////////////////////
   //    Iterator testing
   ////////////////////////////////////
   {
      typedef boost::container::small_vector<int, 10> cont_int;
      for (std::size_t i = 10; i <= 10000; i *= 10) {
         cont_int a;
         for (int j = 0; j < (int)i; ++j)
            a.push_back((int)j);
         boost::intrusive::test::test_iterator_random< cont_int >(a);
         if (boost::report_errors() != 0) {
            return 1;
         }
      }
   }

   ////////////////////////////////////
   //    has_trivial_destructor_after_move testing
   ////////////////////////////////////
   // default allocator
   {
      typedef boost::container::small_vector<int, 0> cont;
      BOOST_CONTAINER_STATIC_ASSERT(!boost::has_trivial_destructor_after_move<cont>::value);
   }
   // std::allocator
   {
      typedef boost::container::small_vector<int, 0, std::allocator<int> > cont;
      BOOST_CONTAINER_STATIC_ASSERT(!boost::has_trivial_destructor_after_move<cont>::value);
   }

   if(!test_zero_capacity_alignment< small_vector<aligned_32, 0> >())
      return 1;
   {
      typedef small_vector_options< inplace_alignment<64u> >::type options_t;
      typedef small_vector<int_holder, 0, void, options_t> sv_t;
      BOOST_CONTAINER_STATIC_ASSERT(( boost::container::dtl::alignment_of<sv_t>::value >= 64u ));
      if(!test_zero_capacity_alignment<sv_t>())
         return 1;
   }

   if(!test_assignment_with_propagated_unequal_allocators<4u>())
      return 1;

   if(!test_base_shrink_to_fit_keeps_internal_buffer())
      return 1;

   return 0;
}
