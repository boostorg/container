//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2008. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_PROPAGATE_ALLOCATOR_TEST_HPP
#define BOOST_CONTAINER_PROPAGATE_ALLOCATOR_TEST_HPP

#include <boost/container/detail/config_begin.hpp>
#include "lightweight_test.hpp"
#include "dummy_test_allocator.hpp"

#include <cstddef>
#include <iostream>
#include <new>
#include <utility>

namespace boost{
namespace container {
namespace test{

template<class Selector>
struct alloc_propagate_base;

template<class T, class Allocator, class Selector>
class alloc_propagate_wrapper
   : public alloc_propagate_base<Selector>::template apply<T, Allocator>::type
{
   BOOST_COPYABLE_AND_MOVABLE(alloc_propagate_wrapper)

   public:   
   typedef typename alloc_propagate_base
      <Selector>::template apply<T, Allocator>::type  Base;

   typedef typename Base::allocator_type  allocator_type;
   typedef typename Base::value_type      value_type;
   typedef typename Base::size_type       size_type;

   alloc_propagate_wrapper()
      : Base()
   {}

   explicit alloc_propagate_wrapper(const allocator_type &a)
      : Base(a)
   {}
/*
   //sequence containers only
   explicit alloc_propagate_wrapper(size_type n, const value_type &v, const allocator_type &a)
      : Base(n, v, a)
   {}

   alloc_propagate_wrapper(size_type n, const allocator_type &a)
      : Base(n, a)
   {}*/

   template<class Iterator>
   alloc_propagate_wrapper(Iterator b, Iterator e, const allocator_type &a)
      : Base(b, e, a)
   {}

   #if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   alloc_propagate_wrapper(std::initializer_list<value_type> il, const allocator_type& a)
      : Base(il, a)
   {}
/*
   //associative containers only
   alloc_propagate_wrapper(std::initializer_list<value_type> il, const Compare& comp, const allocator_type& a)
      : Base(il, comp, a)
   {}*/

   #endif

   alloc_propagate_wrapper(const alloc_propagate_wrapper &x)
      : Base(x)
   {}

   alloc_propagate_wrapper(const alloc_propagate_wrapper &x, const allocator_type &a)
      : Base(x, a)
   {}

   alloc_propagate_wrapper(BOOST_RV_REF(alloc_propagate_wrapper) x)
      : Base(boost::move(static_cast<Base&>(x)))
   {}

   alloc_propagate_wrapper(BOOST_RV_REF(alloc_propagate_wrapper) x, const allocator_type &a)
      : Base(boost::move(static_cast<Base&>(x)), a)
   {}

   alloc_propagate_wrapper &operator=(BOOST_COPY_ASSIGN_REF(alloc_propagate_wrapper) x)
   {  this->Base::operator=((const Base &)x);  return *this; }

   alloc_propagate_wrapper &operator=(BOOST_RV_REF(alloc_propagate_wrapper) x)
   {  this->Base::operator=(boost::move(static_cast<Base&>(x)));  return *this; }

   void swap(alloc_propagate_wrapper &x)
   {  this->Base::swap(x);  }
};

template<class T>
struct get_real_stored_allocator
{
   typedef typename T::stored_allocator_type type;
};

template<class Container>
void test_propagate_allocator_allocator_arg();

//Values for the non-empty tests: value i of a sequence or set, or the pair (i, i) of a map
template<class V>
struct propagate_test_value
{
   static V make(int i) {  return V(char('A' + i));  }
};

template<class K, class M>
struct propagate_test_value< std::pair<K, M> >
{
   static std::pair<K, M> make(int i) {  return std::pair<K, M>(K(char('A' + i)), M(char('A' + i)));  }
};

//Inserts values [first, first + n) in key order
template<class Container>
void propagate_test_fill(Container &c, std::size_t n, int first)
{
   typedef typename Container::value_type value_type;
   for (std::size_t i = 0; i != n; ++i) {
      c.insert(c.end(), propagate_test_value<value_type>::make(first + int(i)));
   }
}

template<class Container>
bool propagate_test_check(const Container &c, std::size_t n, int first)
{
   typedef typename Container::value_type value_type;
   if (c.size() != n)
      return false;
   int i = first;
   for (typename Container::const_iterator it = c.begin(); it != c.end(); ++it, ++i) {
      if (!(*it == propagate_test_value<value_type>::make(i)))
         return false;
   }
   return true;
}

//Copy and move construction with an allocator, copy and move assignment and swap of
//non-empty containers whose allocators can compare unequal. The values and the allocator of
//each result are checked. propagation_test_allocator also checks that each memory block is
//freed by the allocator that allocated it.
template<class Container>
void test_propagate_allocator_nonempty()
{
   typedef typename Container::allocator_type            allocator_type;
   typedef allocator_traits<allocator_type>               alloc_traits;
   const bool pocca = alloc_traits::propagate_on_container_copy_assignment::value;
   const bool pocma = alloc_traits::propagate_on_container_move_assignment::value;
   const bool pocs  = alloc_traits::propagate_on_container_swap::value;
   const std::size_t sizes[] = { 0u, 2u, 30u };
   const std::size_t num_sizes = sizeof(sizes)/sizeof(sizes[0]);
   for (std::size_t i1 = 0; i1 != num_sizes; ++i1)
   for (std::size_t i2 = 0; i2 != num_sizes; ++i2) {
      const std::size_t n1 = sizes[i1], n2 = sizes[i2];
      const allocator_type a1;   //new id
      const allocator_type a2;   //new id: a2 != a1 if the allocator compares the ids
      {  //copy constructor with allocator
         Container c(a1);
         propagate_test_fill(c, n1, 0);
         Container c2(c, a2);
         BOOST_TEST (propagate_test_check(c2, n1, 0));
         BOOST_TEST (propagate_test_check(c, n1, 0));
         BOOST_TEST (c2.get_stored_allocator().id_ == a2.id_);
      }
      {  //move constructor with allocator
         Container c(a1);
         propagate_test_fill(c, n1, 0);
         Container c2(boost::move(c), a2);
         BOOST_TEST (propagate_test_check(c2, n1, 0));
         BOOST_TEST (c2.get_stored_allocator().id_ == a2.id_);
      }
      {  //copy assignment
         Container c(a1);
         propagate_test_fill(c, n1, 0);
         Container c2(a2);
         propagate_test_fill(c2, n2, 31);
         c2 = c;
         BOOST_TEST (propagate_test_check(c2, n1, 0));
         BOOST_TEST (propagate_test_check(c, n1, 0));
         BOOST_TEST (c2.get_stored_allocator().id_ == (pocca ? a1.id_ : a2.id_));
      }
      {  //move assignment
         Container c(a1);
         propagate_test_fill(c, n1, 0);
         Container c2(a2);
         propagate_test_fill(c2, n2, 31);
         c2 = boost::move(c);
         BOOST_TEST (propagate_test_check(c2, n1, 0));
         BOOST_TEST (c2.get_stored_allocator().id_ == (pocma ? a1.id_ : a2.id_));
      }
      //swap: unequal allocators that are not propagated are a precondition violation
      if (pocs || a1 == a2) {
         Container c(a1);
         propagate_test_fill(c, n1, 0);
         Container c2(a2);
         propagate_test_fill(c2, n2, 31);
         c.swap(c2);
         BOOST_TEST (propagate_test_check(c, n2, 31));
         BOOST_TEST (propagate_test_check(c2, n1, 0));
         BOOST_TEST (c.get_stored_allocator().id_  == (pocs ? a2.id_ : a1.id_));
         BOOST_TEST (c2.get_stored_allocator().id_ == (pocs ? a1.id_ : a2.id_));
      }
   }
}

//An allocator that is never propagated and can not be assigned or swapped (reference member)
template<class T>
class not_assignable_allocator
{
   public:
   typedef T value_type;

   template<class U>
   struct rebind
   {
      typedef not_assignable_allocator<U> other;
   };

   explicit not_assignable_allocator(int &blocks)
      : m_blocks(blocks)
   {}

   template<class U>
   not_assignable_allocator(const not_assignable_allocator<U> &x)
      : m_blocks(x.m_blocks)
   {}

   T* allocate(std::size_t n)
   {
      T *const p = static_cast<T*>(::operator new(n*sizeof(T)));
      ++m_blocks;
      return p;
   }

   void deallocate(T *p, std::size_t)
   {
      --m_blocks;
      ::operator delete(static_cast<void*>(p));
   }

   friend bool operator==(const not_assignable_allocator &a, const not_assignable_allocator &b)
   {  return &a.m_blocks == &b.m_blocks;  }

   friend bool operator!=(const not_assignable_allocator &a, const not_assignable_allocator &b)
   {  return &a.m_blocks != &b.m_blocks;  }

   int &m_blocks; //Number of allocated blocks
};

//The operations that do not propagate the allocator must not require an assignable allocator
template<class Selector>
void test_propagate_allocator_not_assignable()
{
   typedef alloc_propagate_wrapper<char, not_assignable_allocator<char>, Selector> Container;
   typedef typename Container::allocator_type allocator_type;
   const std::size_t sizes[] = { 0u, 2u, 30u };
   const std::size_t num_sizes = sizeof(sizes)/sizeof(sizes[0]);
   int blocks1 = 0, blocks2 = 0;
   for (std::size_t i1 = 0; i1 != num_sizes; ++i1)
   for (std::size_t i2 = 0; i2 != num_sizes; ++i2) {
      const std::size_t n1 = sizes[i1], n2 = sizes[i2];
      const allocator_type a1((not_assignable_allocator<char>(blocks1)));
      const allocator_type a2((not_assignable_allocator<char>(blocks2)));
      Container c(a1);
      propagate_test_fill(c, n1, 0);
      {  //copy assignment
         Container c2(a2);
         propagate_test_fill(c2, n2, 31);
         c2 = c;
         BOOST_TEST (propagate_test_check(c2, n1, 0));
         BOOST_TEST (propagate_test_check(c, n1, 0));
         BOOST_TEST (c2.get_allocator() == a2);
      }
      {  //move assignment
         Container c2(c, a1);
         Container c3(a2);
         propagate_test_fill(c3, n2, 31);
         c3 = boost::move(c2);
         BOOST_TEST (propagate_test_check(c3, n1, 0));
         BOOST_TEST (c3.get_allocator() == a2);
      }
      {  //swap, with equal allocators
         Container c2(a1);
         propagate_test_fill(c2, n2, 31);
         c2.swap(c);
         BOOST_TEST (propagate_test_check(c2, n1, 0));
         BOOST_TEST (propagate_test_check(c, n2, 31));
         BOOST_TEST (c2.get_allocator() == a1);
         BOOST_TEST (c.get_allocator() == a1);
      }
   }
   BOOST_TEST (blocks1 == 0);
   BOOST_TEST (blocks2 == 0);
}

template<class Selector>
bool test_propagate_allocator()
{
   {
      typedef propagation_test_allocator<char, true, true, true, true, true>  AlwaysPropagate;
      typedef alloc_propagate_wrapper<char, AlwaysPropagate, Selector>  PropagateCont;
      typedef typename get_real_stored_allocator<typename PropagateCont::Base>::type StoredAllocator;
      {
         //////////////////////////////////////////
         //Test AlwaysPropagate allocator propagation
         //////////////////////////////////////////
         
         //default constructor
         StoredAllocator::reset_unique_id(111);
         PropagateCont c;  //stored 112
         BOOST_TEST (c.get_stored_allocator().id_ == 112);
         BOOST_TEST (c.get_stored_allocator().ctr_copies_ == 0);
         BOOST_TEST (c.get_stored_allocator().ctr_moves_ == 0);
         BOOST_TEST (c.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c.get_stored_allocator().assign_moves_ == 0);
         BOOST_TEST (c.get_stored_allocator().swaps_ == 0);
      }
      {
         //copy constructor
         StoredAllocator::reset_unique_id(222);
         PropagateCont c; //stored 223
         BOOST_TEST (c.get_stored_allocator().id_ == 223);
         //propagate_on_copy_constructor produces copies, moves or RVO (depending on the compiler).
         //For allocators that copy in select_on_container_copy_construction, at least we must have a copy
         PropagateCont c2(c); //should propagate 223
         BOOST_TEST (c2.get_stored_allocator().id_ == 223);
         BOOST_TEST (c2.get_stored_allocator().ctr_copies_ >= 1);
         BOOST_TEST (c2.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_moves_ == 0);
         BOOST_TEST (c2.get_stored_allocator().swaps_ == 0);
      }
      {
         //move constructor
         StoredAllocator::reset_unique_id(333);
         PropagateCont c; //stored 334
         BOOST_TEST (c.get_stored_allocator().id_ == 334);
         PropagateCont c2(boost::move(c)); //should propagate 334
         BOOST_TEST (c2.get_stored_allocator().id_ == 334);
         BOOST_TEST (c2.get_stored_allocator().ctr_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().ctr_moves_ > 0);
         BOOST_TEST (c2.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_moves_ == 0);
         BOOST_TEST (c2.get_stored_allocator().swaps_ == 0);
      }
      {
         //copy assign
         StoredAllocator::reset_unique_id(444);
         PropagateCont c; //stored 445
         BOOST_TEST (c.get_stored_allocator().id_ == 445);
         PropagateCont c2; //stored 446
         BOOST_TEST (c2.get_stored_allocator().id_ == 446);
         c2 = c; //should propagate 445
         BOOST_TEST (c2.get_stored_allocator().id_ == 445);
         BOOST_TEST (c2.get_stored_allocator().ctr_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().ctr_moves_  == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_copies_ == 1);
         BOOST_TEST (c2.get_stored_allocator().assign_moves_ == 0);
         BOOST_TEST (c2.get_stored_allocator().swaps_ == 0);
      }
      {
         //move assign
         StoredAllocator::reset_unique_id(555);
         PropagateCont c; //stored 556
         BOOST_TEST (c.get_stored_allocator().id_ == 556);
         PropagateCont c2; //stored 557
         BOOST_TEST (c2.get_stored_allocator().id_ == 557);
         c = boost::move(c2); //should propagate 557
         BOOST_TEST (c.get_stored_allocator().id_ == 557);
         BOOST_TEST (c.get_stored_allocator().ctr_copies_    == 0);
         BOOST_TEST (c.get_stored_allocator().ctr_moves_     == 0);
         BOOST_TEST (c.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c.get_stored_allocator().assign_moves_ == 1);
         BOOST_TEST (c.get_stored_allocator().swaps_ == 0);
      }
      {
         //swap
         StoredAllocator::reset_unique_id(666);
         PropagateCont c; //stored 667
         BOOST_TEST (c.get_stored_allocator().id_ == 667);
         PropagateCont c2; //stored 668
         BOOST_TEST (c2.get_stored_allocator().id_ == 668);
         c.swap(c2);
         BOOST_TEST (c2.get_stored_allocator().ctr_copies_    == 0);
         BOOST_TEST (c.get_stored_allocator().ctr_copies_    == 0);
         BOOST_TEST (c2.get_stored_allocator().ctr_moves_     == 0);
         BOOST_TEST (c.get_stored_allocator().ctr_moves_     == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_moves_  == 0);
         BOOST_TEST (c.get_stored_allocator().assign_moves_  == 0);
         BOOST_TEST (c2.get_stored_allocator().swaps_  == 1);
         BOOST_TEST (c.get_stored_allocator().swaps_  == 1);
      }
      //And now allocator argument constructors
      test_propagate_allocator_allocator_arg<PropagateCont>();
      test_propagate_allocator_nonempty<PropagateCont>();
   }

   //////////////////////////////////////////
   //Test NeverPropagate allocator propagation
   //////////////////////////////////////////
   {
      typedef propagation_test_allocator<char, false, false, false, false, true> NeverPropagate;
      typedef alloc_propagate_wrapper<char, NeverPropagate, Selector>      NoPropagateCont;
      typedef typename get_real_stored_allocator<typename NoPropagateCont::Base>::type StoredAllocator;
      {
         //default constructor
         StoredAllocator::reset_unique_id(111);
         NoPropagateCont c; //stored 112
         BOOST_TEST (c.get_stored_allocator().id_ == 112);
         BOOST_TEST (c.get_stored_allocator().ctr_copies_ == 0);
         BOOST_TEST (c.get_stored_allocator().ctr_moves_ == 0);
         BOOST_TEST (c.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c.get_stored_allocator().assign_moves_ == 0);
         BOOST_TEST (c.get_stored_allocator().swaps_ == 0);
      }
      {
         //copy constructor
         //propagate_on_copy_constructor produces copies, moves or RVO (depending on the compiler)
         //For allocators that don't copy in select_on_container_copy_construction we must have a default
         //construction
         StoredAllocator::reset_unique_id(222);
         NoPropagateCont c; //stored 223
         BOOST_TEST (c.get_stored_allocator().id_ == 223);
         NoPropagateCont c2(c); //should NOT propagate 223
         BOOST_TEST (c2.get_stored_allocator().id_ == 224);
         BOOST_TEST (c2.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_moves_ == 0);
         BOOST_TEST (c2.get_stored_allocator().swaps_ == 0);
      }
      {
         //move constructor
         StoredAllocator::reset_unique_id(333);
         NoPropagateCont c; //stored 334
         BOOST_TEST (c.get_stored_allocator().id_ == 334);
         NoPropagateCont c2(boost::move(c)); // should NOT propagate 334
         BOOST_TEST (c2.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_moves_ == 0);
         BOOST_TEST (c2.get_stored_allocator().swaps_ == 0);
      }
      {
         //copy assign
         StoredAllocator::reset_unique_id(444);
         NoPropagateCont c; //stored 445
         NoPropagateCont c2; //stored 446
         c2 = c; // should NOT propagate 445
         BOOST_TEST (c2.get_stored_allocator().id_ == 446);
         BOOST_TEST (c2.get_stored_allocator().ctr_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().ctr_moves_  == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_moves_ == 0);
         BOOST_TEST (c2.get_stored_allocator().swaps_ == 0);
      }
      {
         //move assign
         StoredAllocator::reset_unique_id(555);
         NoPropagateCont c; //stored 556
         NoPropagateCont c2; //stored 557
         c2 = c; // should NOT propagate 556
         BOOST_TEST (c2.get_stored_allocator().id_ == 557);
         BOOST_TEST (c2.get_stored_allocator().ctr_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().ctr_moves_  == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_moves_ == 0);
         BOOST_TEST (c2.get_stored_allocator().swaps_ == 0);
      }
      //And now allocator argument constructors
      test_propagate_allocator_allocator_arg<NoPropagateCont>();
      test_propagate_allocator_nonempty<NoPropagateCont>();
   }
   {
      //Don't use unequal ids as unequal allocators -------------------------|,
      //because swap requires equal allocators                               v
      typedef propagation_test_allocator<char, false, false, false, false, false> NeverPropagate;
      typedef alloc_propagate_wrapper<char, NeverPropagate, Selector>      NoPropagateCont;
      typedef typename get_real_stored_allocator<typename NoPropagateCont::Base>::type StoredAllocator;
      {
         //swap
         StoredAllocator::reset_unique_id(666);
         NoPropagateCont c; //stored 667
         BOOST_TEST (c.get_stored_allocator().id_ == 667);
         NoPropagateCont c2; //stored 668
         BOOST_TEST (c2.get_stored_allocator().id_ == 668);
         c2.swap(c); // should NOT swap 667 and 668
         BOOST_TEST (c2.get_stored_allocator().id_ == 668);
         BOOST_TEST (c2.get_stored_allocator().ctr_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().ctr_moves_  == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c2.get_stored_allocator().assign_moves_ == 0);
         BOOST_TEST (c2.get_stored_allocator().swaps_ == 0);
         BOOST_TEST (c.get_stored_allocator().id_ == 667);
         BOOST_TEST (c.get_stored_allocator().ctr_copies_ == 0);
         BOOST_TEST (c.get_stored_allocator().ctr_moves_  == 0);
         BOOST_TEST (c.get_stored_allocator().assign_copies_ == 0);
         BOOST_TEST (c.get_stored_allocator().assign_moves_ == 0);
         BOOST_TEST (c.get_stored_allocator().swaps_ == 0);
      }
      test_propagate_allocator_nonempty<NoPropagateCont>();
   }

   test_propagate_allocator_not_assignable<Selector>();

   return report_errors() == 0;
}

template<class Container>
void test_propagate_allocator_allocator_arg()
{
   typedef typename Container::allocator_type         allocator_type;
   typedef typename get_real_stored_allocator<typename Container::Base>::type StoredAllocator;

   {  //The allocator must be always propagated
      //allocator constructor
      allocator_type::reset_unique_id(111);
      const allocator_type & a = allocator_type(); //stored 112
      Container c(a); //should propagate 112
      BOOST_TEST (c.get_stored_allocator().id_ == 112);
      BOOST_TEST (c.get_stored_allocator().ctr_copies_ > 0);
      BOOST_TEST (c.get_stored_allocator().ctr_moves_ == 0);
      BOOST_TEST (c.get_stored_allocator().assign_copies_ == 0);
      BOOST_TEST (c.get_stored_allocator().assign_moves_ == 0);
      BOOST_TEST (c.get_stored_allocator().swaps_ == 0);
   }
   {
      //copy allocator constructor
      StoredAllocator::reset_unique_id(999);
      Container c;
      //stored_allocator_type could be the same type as allocator_type
      //so reset it again to get a predictable result
      allocator_type::reset_unique_id(222);
      Container c2(c, allocator_type()); //should propagate 223
      BOOST_TEST (c2.get_stored_allocator().id_ == 223);
      BOOST_TEST (c2.get_stored_allocator().ctr_copies_ > 0);
      BOOST_TEST (c2.get_stored_allocator().ctr_moves_ == 0);
      BOOST_TEST (c2.get_stored_allocator().assign_copies_ == 0);
      BOOST_TEST (c2.get_stored_allocator().assign_moves_ == 0);
      BOOST_TEST (c2.get_stored_allocator().swaps_ == 0);
   }
   {
      //move allocator constructor
      StoredAllocator::reset_unique_id(999);
      Container c;
      //stored_allocator_type could be the same type as allocator_type
      //so reset it again to get a predictable result
      allocator_type::reset_unique_id(333);
      Container c2(boost::move(c), allocator_type()); //should propagate 334
      BOOST_TEST (c2.get_stored_allocator().id_ == 334);
      BOOST_TEST (c2.get_stored_allocator().ctr_copies_ > 0);
      BOOST_TEST (c2.get_stored_allocator().ctr_moves_ == 0);
      BOOST_TEST (c2.get_stored_allocator().assign_copies_ == 0);
      BOOST_TEST (c2.get_stored_allocator().assign_moves_ == 0);
      BOOST_TEST (c2.get_stored_allocator().swaps_ == 0);
   }
}

}  //namespace test{
}  //namespace container {
}  //namespace boost{

#include <boost/container/detail/config_end.hpp>

#endif   //#ifndef BOOST_CONTAINER_PROPAGATE_ALLOCATOR_TEST_HPP
