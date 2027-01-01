//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2004-2013. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
// the tests trigger deprecation warnings when compiled with msvc in C++17 mode
#if defined(_MSVC_LANG) && _MSVC_LANG > 201402
// warning STL4009: std::allocator<void> is deprecated in C++17
# define _SILENCE_CXX17_ALLOCATOR_VOID_DEPRECATION_WARNING
#endif

#define STABLE_VECTOR_ENABLE_INVARIANT_CHECKING
#include <memory>
#include <vector>
#include <stdexcept>
#include <functional>

#include <boost/container/stable_vector.hpp>
#include <boost/container/node_allocator.hpp>

#include "check_equal_containers.hpp"
#include "movable_int.hpp"
#include "expand_bwd_test_allocator.hpp"
#include "expand_bwd_test_template.hpp"
#include "dummy_test_allocator.hpp"
#include "propagate_allocator_test.hpp"
#include "allocator_test.hpp"
#include <boost/container/new_allocator.hpp>
#include "vector_test.hpp"
#include "default_init_test.hpp"
#include "../../intrusive/test/iterator_test.hpp"
#include "iterator_noexcept_utils.hpp"
#include "container_noexcept_utils.hpp"
#include "unqualified_swap_test.hpp"
#include "propagation_test_allocator.hpp"
#include "deduction_guides_test.hpp"

using namespace boost::container;

class recursive_vector
{
   public:
   stable_vector<recursive_vector> vector_;
   stable_vector<recursive_vector>::iterator it_;
   stable_vector<recursive_vector>::const_iterator cit_;
   stable_vector<recursive_vector>::reverse_iterator rit_;
   stable_vector<recursive_vector>::const_reverse_iterator crit_;

   recursive_vector (const recursive_vector &o)
      : vector_(o.vector_)
   {}

   recursive_vector &operator=(const recursive_vector &o)
   { vector_ = o.vector_;  return *this; }
};

void recursive_vector_test()//Test for recursive types
{
   stable_vector<recursive_vector> recursive, copy;
   //Test to test both move emulations
   if(!copy.size()){
      copy = recursive;
   }
}

template<class VoidAllocator>
struct GetAllocatorCont
{
   template<class ValueType>
   struct apply
   {
      typedef stable_vector< ValueType
                           , typename allocator_traits<VoidAllocator>
                              ::template portable_rebind_alloc<ValueType>::type
                           > type;
   };
};

template<class VoidAllocator>
int test_cont_variants()
{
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

struct boost_container_stable_vector;

namespace boost { namespace container {   namespace test {

template<>
struct alloc_propagate_base<boost_container_stable_vector>
{
   template <class T, class Allocator>
   struct apply
   {
      typedef boost::container::stable_vector<T, Allocator> type;
   };
};

}}}   //namespace boost::container::test


//Test the expected sizeof()
BOOST_CONTAINER_STATIC_ASSERT_MSG(5*sizeof(void*) == sizeof(stable_vector<int>), "sizeof has an unexpected value");

bool test_unqualified_swap()
{
   namespace us = boost_container_test_unqualified_swap;
   {  typedef boost::container::stable_vector<int> cont;
      cont a;  a.push_back(1);  a.push_back(2);
      cont b;  b.push_back(7);  b.push_back(8);  b.push_back(9);
      if(!us::test_unqualified_swap(a, b))
         return false;
   }
   return true;
}

//Predicate for erase_if: true for even values. It throws if it is called with throw_at
struct is_even_or_throw
{
   int throw_at;

   explicit is_even_or_throw(int t = -1)
      : throw_at(t)
   {}

   bool operator()(int v) const
   {
      #ifndef BOOST_NO_EXCEPTIONS
      if(v == throw_at)
         throw throw_at;
      #endif
      return (v & 1) == 0;
   }
};

//The free erase and erase_if do not move the kept elements: references
//and iterators to them keep their value
bool test_erase_if_keeps_references()
{
   typedef boost::container::stable_vector<int> cont;
   typedef cont::size_type size_type;
   const int n = 100;
   {
      cont c;
      for(int i = 0; i != n; ++i)
         c.push_back(i);
      const int *refs[n];
      cont::iterator its[n];
      for(int i = 0; i != n; ++i){
         refs[i] = &c[size_type(i)];
         its[i] = c.begin() + i;
      }
      if(boost::container::erase_if(c, is_even_or_throw()) != size_type(n/2) || c.size() != size_type(n/2))
         return false;
      for(int i = 1; i < n; i += 2){
         if(*refs[i] != i || *its[i] != i || &c[size_type(i/2)] != refs[i])
            return false;
      }
      //The nodes of the erased elements are reused
      for(int i = 0; i != n; ++i)
         c.push_back(i);
      if(c.size() != size_type(n/2 + n) || *refs[1] != 1 || c.back() != n - 1)
         return false;
   }
   {  //erase by value, including the first and the last elements
      cont c;
      for(int i = 0; i != 10; ++i)
         c.push_back(i % 3);
      const int *p = &c[1];
      if(boost::container::erase(c, 0) != 4u || c.size() != 6u || *p != 1 || &c[0] != p)
         return false;
      for(size_type i = 0; i != c.size(); ++i){
         if(c[i] != int(i % 2u) + 1)
            return false;
      }
      if(boost::container::erase(c, 5) != 0u || c.size() != 6u)
         return false;
      if(boost::container::erase(c, 1) != 3u || boost::container::erase(c, 2) != 3u || !c.empty())
         return false;
      if(boost::container::erase(c, 1) != 0u)
         return false;
      c.push_back(7);
      if(c.size() != 1u || c[0] != 7)
         return false;
   }
   #ifndef BOOST_NO_EXCEPTIONS
   {  //If the predicate throws, the elements that are not tested yet are kept
      cont c;
      for(int i = 0; i != n; ++i)
         c.push_back(i);
      const int *p = &c[51];
      bool thrown = false;
      try{
         boost::container::erase_if(c, is_even_or_throw(50));
      }
      catch(int){
         thrown = true;
      }
      //0, 2, ..., 48 are erased
      if(!thrown || c.size() != size_type(n - 25))
         return false;
      for(size_type i = 0; i != c.size(); ++i){
         if(c[i] != (i < 25u ? int(2u*i + 1u) : int(i + 25u)))
            return false;
      }
      if(*p != 51 || &c[26] != p)
         return false;
   }
   #endif   //BOOST_NO_EXCEPTIONS
   return true;
}

//The members remove and remove_if do not move the kept elements and
//return the number of removed elements
bool test_remove_members()
{
   typedef boost::container::stable_vector<int> cont;
   typedef cont::size_type size_type;
   const int n = 100;
   {
      cont c;
      for(int i = 0; i != n; ++i)
         c.push_back(i);
      const int *refs[n];
      for(int i = 0; i != n; ++i)
         refs[i] = &c[size_type(i)];
      if(c.remove_if(is_even_or_throw()) != size_type(n/2) || c.size() != size_type(n/2))
         return false;
      for(int i = 1; i < n; i += 2){
         if(*refs[i] != i || &c[size_type(i/2)] != refs[i])
            return false;
      }
      if(c.remove_if(is_even_or_throw()) != 0u || c.size() != size_type(n/2))
         return false;
      if(c.remove(1) != 1u || c.remove(n - 1) != 1u || c.remove(n) != 0u)
         return false;
      if(c.size() != size_type(n/2 - 2) || c.front() != 3 || c.back() != n - 3 || &c[0] != refs[3])
         return false;
   }
   {  //Empty container and all the elements removed
      cont c;
      if(c.remove(0) != 0u || c.remove_if(is_even_or_throw()) != 0u || !c.empty())
         return false;
      c.push_back(2);
      c.push_back(2);
      if(c.remove(2) != 2u || !c.empty())
         return false;
      c.push_back(3);
      if(c.size() != 1u || c[0] != 3)
         return false;
   }
   #ifndef BOOST_NO_EXCEPTIONS
   {  //If the predicate throws, the elements that are not tested yet are kept
      cont c;
      for(int i = 0; i != n; ++i)
         c.push_back(i);
      bool thrown = false;
      try{
         c.remove_if(is_even_or_throw(50));
      }
      catch(int){
         thrown = true;
      }
      if(!thrown || c.size() != size_type(n - 25) || c[25] != 50)
         return false;
      //The kept elements are the odd values before 50 and all the values from 50.
      //Iterator positions must be correct before and after the throw point.
      size_type pos = 0;
      for(cont::iterator it = c.begin(); it != c.end(); ++it, ++pos){
         const int expected = pos < 25u ? int(2*pos + 1) : int(pos + 25);
         if(*it != expected || c.index_of(it) != pos || c.nth(pos) != it || &c[pos] != &*it)
            return false;
      }
      if(pos != c.size() || c.index_of(c.end()) != c.size())
         return false;
   }
   #endif   //BOOST_NO_EXCEPTIONS
   return true;
}

inline int splice_value(int v)
{  return v;  }

inline int splice_value(const test::non_copymovable_int &v)
{  return v.get_int();  }

//Checks that c holds the values of v, in order, through iterators and operator[]
template<class Cont>
bool splice_check(const Cont &c, const int *v, std::size_t n)
{
   if(c.size() != n)
      return false;
   std::size_t i = 0;
   for(typename Cont::const_iterator it = c.begin(); it != c.end(); ++it, ++i){
      if(splice_value(*it) != v[i] || splice_value(c[i]) != v[i])
         return false;
   }
   return true;
}

//Checks that c holds the values first, first + 1, ... in order
template<class Cont>
bool splice_check_sequence(const Cont &c, int first, std::size_t n)
{
   if(c.size() != n)
      return false;
   for(std::size_t i = 0; i != n; ++i){
      if(splice_value(c[i]) != first + int(i))
         return false;
   }
   return true;
}

//Elements are transferred between two containers without copies, moves or destructions
bool test_splice_other()
{
   typedef stable_vector<test::non_copymovable_int> cont;
   {
      cont a, b, c;
      for(int i = 0; i < 5; ++i)
         a.emplace_back(i);         //0 1 2 3 4
      for(int i = 10; i < 13; ++i)
         b.emplace_back(i);         //10 11 12
      const unsigned int count = test::non_copymovable_int::count;
      const test::non_copymovable_int *const p11 = &b[1], *const p2 = &a[2], *const p4 = &a[4];
      const cont::const_iterator b_end = b.cend();

      //All of b, in the middle of a
      a.splice(a.cbegin() + 2, b);
      {  const int v[] = { 0, 1, 10, 11, 12, 2, 3, 4 };
         if(!splice_check(a, v, 8u) || !b.empty() || b.cend() != b_end)
            return false;
      }
      if(&a[3] != p11 || &a[5] != p2 || &a[7] != p4)
         return false;

      //One element, into an empty container
      c.splice(c.cend(), a, a.cbegin() + 3);
      {  const int v[] = { 11 }, w[] = { 0, 1, 10, 12, 2, 3, 4 };
         if(!splice_check(c, v, 1u) || !splice_check(a, w, 7u) || &c[0] != p11)
            return false;
      }

      //A range at the end of a, to the beginning of c
      c.splice(c.cbegin(), a, a.cbegin() + 4, a.cend());
      {  const int v[] = { 2, 3, 4, 11 }, w[] = { 0, 1, 10, 12 };
         if(!splice_check(c, v, 4u) || !splice_check(a, w, 4u) || &c[0] != p2 || &c[2] != p4)
            return false;
      }

      //An empty range has no effects
      a.splice(a.cend(), c, c.cbegin() + 1, c.cbegin() + 1);
      {  const int v[] = { 2, 3, 4, 11 }, w[] = { 0, 1, 10, 12 };
         if(!splice_check(c, v, 4u) || !splice_check(a, w, 4u))
            return false;
      }

      //The rvalue overloads
      c.splice(c.cend(), boost::move(a), a.cbegin());
      c.splice(c.cbegin(), boost::move(a), a.cbegin() + 1, a.cend());
      {  const int v[] = { 10, 12, 2, 3, 4, 11, 0 }, w[] = { 1 };
         if(!splice_check(c, v, 7u) || !splice_check(a, w, 1u))
            return false;
      }
      a.splice(a.cbegin(), boost::move(c));
      {  const int v[] = { 10, 12, 2, 3, 4, 11, 0, 1 };
         if(!splice_check(a, v, 8u) || !c.empty())
            return false;
      }

      //No element was constructed or destroyed
      if(test::non_copymovable_int::count != count)
         return false;

      //Both containers work as usual after the splice
      a.erase(a.cbegin() + 2);
      a.emplace(a.cbegin(), 7);
      c.emplace_back(20);
      c.splice(c.cbegin(), a);
      {  const int v[] = { 7, 10, 12, 3, 4, 11, 0, 1, 20 };
         if(!splice_check(c, v, 9u) || !a.empty())
            return false;
      }
   }
   {  //Many elements: the index of the receiving container grows, and back
      cont a, b;
      a.emplace_back(-1);
      a.emplace_back(-2);
      for(int i = 0; i < 1000; ++i)
         b.emplace_back(i);
      const test::non_copymovable_int *const p0 = &b[0], *const p999 = &b[999];
      a.splice(a.cbegin() + 1, b);
      if(a.size() != 1002u || !b.empty() || &a[1] != p0 || &a[1000] != p999)
         return false;
      b.splice(b.cend(), a, a.cbegin() + 1, a.cbegin() + 1001);
      if(!splice_check_sequence(b, 0, 1000u) || a.size() != 2u || &b[0] != p0 || &b[999] != p999)
         return false;
      //One element each time
      while(!b.empty())
         a.splice(a.cend() - 1, b, b.cbegin());
      if(a.size() != 1002u || a[0].get_int() != -1 || a[1001].get_int() != -2 || &a[1] != p0 || &a[1000] != p999)
         return false;
   }
   return true;
}

//The receiving container has free nodes in its pool. The index must keep room for them
bool test_splice_other_with_pool()
{
   typedef stable_vector<int> cont;
   cont r, s;
   //Free nodes after reserve
   r.reserve(100u);
   const cont::size_type cap = r.capacity();
   for(int i = 0; i < 50; ++i)
      s.push_back(i);
   r.splice(r.cend(), s);
   if(!splice_check_sequence(r, 0, 50u) || !s.empty() || r.capacity() < cap)
      return false;
   //The free nodes of r that do not fit in its index were moved to the pool of s
   if(s.capacity() < 50u)
      return false;
   for(int i = 0; i < 50; ++i)
      s.push_back(i);
   if(!splice_check_sequence(s, 0, 50u))
      return false;
   s.clear();
   //The new elements use the free nodes
   for(int i = 50; i < 100; ++i)
      r.push_back(i);
   if(!splice_check_sequence(r, 0, 100u))
      return false;
   //Free nodes after erase
   r.erase(r.cbegin(), r.cbegin() + 60);
   for(int i = 0; i < 30; ++i)
      s.push_back(i);
   r.splice(r.cbegin(), s, s.cbegin() + 10, s.cend());
   if(!splice_check_sequence(s, 0, 10u) || r.size() != 60u || r[0] != 10 || r[19] != 29 || r[20] != 60 || r[59] != 99)
      return false;
   r.splice(r.cbegin() + 20, s);
   if(r.size() != 70u || !s.empty() || r[19] != 29 || r[20] != 0 || r[29] != 9 || r[30] != 60)
      return false;
   for(int i = 0; i < 100; ++i)
      r.push_back(i);
   r.shrink_to_fit();
   return r.size() == 170u && r[0] == 10 && r[20] == 0 && r[30] == 60 && r[69] == 99 && r[169] == 99;
}

//Splice inside one container only changes the order of the elements
bool test_splice_self()
{
   typedef stable_vector<int> cont;
   cont c;
   for(int i = 0; i < 10; ++i)
      c.push_back(i);
   const int *addr[10];
   for(int i = 0; i < 10; ++i)
      addr[i] = &c[cont::size_type(i)];
   const cont::const_iterator e = c.cend();

   //Range after p
   c.splice(c.cbegin() + 1, c, c.cbegin() + 5, c.cbegin() + 8);
   {  const int v[] = { 0, 5, 6, 7, 1, 2, 3, 4, 8, 9 };
      if(!splice_check(c, v, 10u))
         return false;
   }
   //Range before p
   c.splice(c.cend(), c, c.cbegin(), c.cbegin() + 2);
   {  const int v[] = { 6, 7, 1, 2, 3, 4, 8, 9, 0, 5 };
      if(!splice_check(c, v, 10u))
         return false;
   }
   //p == first and p == last have no effects, as an empty range
   c.splice(c.cbegin() + 3, c, c.cbegin() + 3, c.cbegin() + 5);
   c.splice(c.cbegin() + 5, c, c.cbegin() + 3, c.cbegin() + 5);
   c.splice(c.cbegin(), c, c.cbegin() + 4, c.cbegin() + 4);
   {  const int v[] = { 6, 7, 1, 2, 3, 4, 8, 9, 0, 5 };
      if(!splice_check(c, v, 10u))
         return false;
   }
   //One element
   c.splice(c.cbegin(), c, c.cend() - 1);
   c.splice(c.cbegin() + 2, c, c.cbegin() + 1);   //p == i + 1: no effects
   c.splice(c.cbegin() + 2, c, c.cbegin() + 2);   //p == i: no effects
   c.splice(c.cend(), c, c.cbegin() + 2);
   {  const int v[] = { 5, 6, 1, 2, 3, 4, 8, 9, 0, 7 };
      if(!splice_check(c, v, 10u))
         return false;
   }
   //The rvalue overloads
   c.splice(c.cbegin(), boost::move(c), c.cend() - 2, c.cend());
   c.splice(c.cend(), boost::move(c), c.cbegin() + 2);
   {  const int v[] = { 0, 7, 6, 1, 2, 3, 4, 8, 9, 5 };
      if(!splice_check(c, v, 10u))
         return false;
   }
   //The elements were not moved and end() is still valid
   for(cont::size_type i = 0; i != c.size(); ++i){
      if(&c[i] != addr[c[i]])
         return false;
   }
   return c.cend() == e;
}

#ifndef BOOST_NO_EXCEPTIONS

struct splice_alloc_state
{
   static bool throw_on_allocate;
};

bool splice_alloc_state::throw_on_allocate = false;

//Allocator with a small max_size() that throws on request
template<class T>
class splice_test_allocator
{
   public:
   typedef T value_type;

   template<class U>
   struct rebind
   {  typedef splice_test_allocator<U> other;  };

   splice_test_allocator()
   {}

   template<class U>
   splice_test_allocator(const splice_test_allocator<U> &)
   {}

   T* allocate(std::size_t n)
   {
      if(splice_alloc_state::throw_on_allocate)
         throw std::bad_alloc();
      return static_cast<T*>(::operator new(n*sizeof(T)));
   }

   void deallocate(T *p, std::size_t)
   {  ::operator delete(p);  }

   std::size_t max_size() const
   {  return 300u;  }

   friend bool operator==(const splice_test_allocator &, const splice_test_allocator &)
   {  return true;  }

   friend bool operator!=(const splice_test_allocator &, const splice_test_allocator &)
   {  return false;  }
};

//If splice throws, neither container changes
bool test_splice_exceptions()
{
   typedef stable_vector<int, splice_test_allocator<int> > cont;
   {  //length_error: the result would be greater than max_size()
      cont a, b;
      for(int i = 0; i < 205; ++i)
         a.push_back(i);
      for(int i = 0; i < 150; ++i)
         b.push_back(1000 + i);
      bool thrown = false;
      try{
         a.splice(a.cbegin() + 10, b);
      }
      catch(length_error_t &){
         thrown = true;
      }
      if(!thrown || !splice_check_sequence(a, 0, 205u) || !splice_check_sequence(b, 1000, 150u))
         return false;
      thrown = false;
      try{
         a.splice(a.cbegin(), b, b.cbegin() + 50, b.cbegin() + 150);
      }
      catch(length_error_t &){
         thrown = true;
      }
      if(!thrown || !splice_check_sequence(a, 0, 205u) || !splice_check_sequence(b, 1000, 150u))
         return false;
      //The result is equal to max_size(): the free nodes of a do not fit in its index
      //and are moved to the pool of b
      a.erase(a.cend() - 5, a.cend());
      b.erase(b.cbegin(), b.cbegin() + 53);
      if(a.size() + b.size() != a.max_size())
         return false;
      a.splice(a.cend(), b);
      if(a.size() != a.max_size() || !b.empty() || a.capacity() != a.size() || b.capacity() < 58u)
         return false;
      if(a[199] != 199 || a[200] != 1053 || a.back() != 1149)
         return false;
   }
   {  //bad_alloc: the index must grow
      cont a, b;
      for(int i = 0; i < 10; ++i)
         a.push_back(i);
      for(int i = 0; i < 5; ++i)
         b.push_back(100 + i);
      a.shrink_to_fit();
      bool thrown = false;
      splice_alloc_state::throw_on_allocate = true;
      try{
         a.splice(a.cbegin() + 3, b);
      }
      catch(std::bad_alloc &){
         thrown = true;
      }
      splice_alloc_state::throw_on_allocate = false;
      if(!thrown || !splice_check_sequence(a, 0, 10u) || !splice_check_sequence(b, 100, 5u))
         return false;
      //Splice inside one container does not allocate
      splice_alloc_state::throw_on_allocate = true;
      a.splice(a.cbegin(), a, a.cend() - 2, a.cend());
      splice_alloc_state::throw_on_allocate = false;
      a.splice(a.cbegin() + 3, b);
      const int v[] = { 8, 9, 0, 100, 101, 102, 103, 104, 1, 2, 3, 4, 5, 6, 7 };
      if(!splice_check(a, v, 15u) || !b.empty())
         return false;
   }
   return true;
}

struct counting_arena
{
   counting_arena()
      : blocks(0), calls_left(-1)
   {}

   int blocks;       //Blocks that are not deallocated
   int calls_left;   //allocate throws when it is zero
};

//Allocator that counts the blocks of its arena. It propagates on copy assignment
template<class T>
class arena_allocator
{
   public:
   typedef T value_type;
   typedef boost::container::dtl::true_type propagate_on_container_copy_assignment;

   template<class U>
   struct rebind
   {  typedef arena_allocator<U> other;  };

   explicit arena_allocator(counting_arena &a)
      : arena(&a)
   {}

   template<class U>
   arena_allocator(const arena_allocator<U> &o)
      : arena(o.arena)
   {}

   T* allocate(std::size_t n)
   {
      if(arena->calls_left == 0)
         throw std::bad_alloc();
      if(arena->calls_left > 0)
         --arena->calls_left;
      T *const p = static_cast<T*>(::operator new(n*sizeof(T)));
      ++arena->blocks;
      return p;
   }

   void deallocate(T *p, std::size_t)
   {  --arena->blocks;  ::operator delete(p);  }

   friend bool operator==(const arena_allocator &a, const arena_allocator &b)
   {  return a.arena == b.arena;  }

   friend bool operator!=(const arena_allocator &a, const arena_allocator &b)
   {  return a.arena != b.arena;  }

   counting_arena *arena;
};

//If the allocation of the first node throws, the container is empty and capacity() is zero,
//but the index has memory. shrink_to_fit and the copy assignment must deallocate it
bool test_index_without_nodes()
{
   typedef arena_allocator<int> allocator_t;
   typedef stable_vector<int, allocator_t> cont;
   for(int assign = 0; assign != 2; ++assign){
      counting_arena a1, a2;
      {
         const allocator_t al1(a1), al2(a2);
         cont a(al1), b(al2);
         b.push_back(1);
         b.push_back(2);

         bool thrown = false;
         a1.calls_left = 1;
         try{
            a.push_back(0);
         }
         catch(std::bad_alloc &){
            thrown = true;
         }
         a1.calls_left = -1;
         if(!thrown || !a.empty() || a.capacity() || a1.blocks != 1)
            return false;

         if(assign){
            a = b;
            if(a != b || a.get_allocator() != al2)
               return false;
         }
         else{
            a.shrink_to_fit();
         }
         if(a1.blocks != 0)
            return false;

         //The container is usable
         a.push_back(3);
         if(a.back() != 3 || a.size() != (assign ? 3u : 1u))
            return false;
      }
      if(a1.blocks != 0 || a2.blocks != 0)
         return false;
   }
   return true;
}

#endif   //BOOST_NO_EXCEPTIONS

//Value with a key and a tag. Only the key is compared: the tag shows the relative order
//of equivalent elements
struct key_tag
{
   key_tag(int k, int t)
      : key(k), tag(t)
   {}

   int key;
   int tag;
};

struct key_less
{
   bool operator()(const key_tag &a, const key_tag &b) const
   {  return a.key < b.key;  }
};

//Comparison and predicate that throw on the n-th call
struct throwing_call_count
{
   static int calls_left;
};

int throwing_call_count::calls_left = -1;

inline void throwing_call_count_step()
{
   #ifndef BOOST_NO_EXCEPTIONS
   if(throwing_call_count::calls_left == 0)
      throw std::runtime_error("throwing_call_count");
   #endif
   if(throwing_call_count::calls_left > 0)
      --throwing_call_count::calls_left;
}

struct throwing_key_less
{
   bool operator()(const key_tag &a, const key_tag &b) const
   {  throwing_call_count_step();  return a.key < b.key;  }
};

struct throwing_int_equal
{
   bool operator()(int a, int b) const
   {  throwing_call_count_step();  return a == b;  }
};

//Removes the elements that are less than 3 above the last kept one
struct near_pred
{
   bool operator()(int kept, int tested) const
   {  return tested - kept < 3;  }
};

//Deterministic pseudo-random keys
inline int pseudo_random_key(unsigned &seed, int range)
{
   seed = seed*1103515245u + 12345u;
   return int((seed >> 16) % unsigned(range));
}

//The keys are sorted, and equivalent elements have increasing tags
template<class Cont>
bool is_stable_sorted(const Cont &c)
{
   for(typename Cont::size_type i = 1; i < c.size(); ++i){
      if(c[i].key < c[i-1].key || (c[i].key == c[i-1].key && c[i].tag < c[i-1].tag))
         return false;
   }
   return true;
}

template<class Cont>
bool is_key_sorted(const Cont &c)
{
   for(typename Cont::size_type i = 1; i < c.size(); ++i){
      if(c[i].key < c[i-1].key)
         return false;
   }
   return true;
}

//Each tag of [0, n) appears once in c, and each element is at the address
//it had before (addr[tag])
template<class Cont>
bool same_elements(const Cont &c, const key_tag *const *addr, std::size_t n)
{
   if(c.size() != n)
      return false;
   std::vector<bool> seen(n, false);
   for(typename Cont::size_type i = 0; i != c.size(); ++i){
      const int t = c[i].tag;
      if(t < 0 || std::size_t(t) >= n || seen[std::size_t(t)] || &c[i] != addr[t])
         return false;
      seen[std::size_t(t)] = true;
   }
   return true;
}

bool test_unique()
{
   {  //Elements are destroyed, the kept ones are not moved
      typedef stable_vector<test::non_copymovable_int> cont;
      cont c;
      const int src[] = { 1, 1, 2, 3, 3, 3, 1, 4, 4 };
      for(std::size_t i = 0; i != sizeof(src)/sizeof(src[0]); ++i)
         c.emplace_back(src[i]);
      const test::non_copymovable_int *const p2 = &c[2], *const p6 = &c[6], *const p7 = &c[7];
      const cont::const_iterator e = c.cend();
      const unsigned int count = test::non_copymovable_int::count;
      if(c.unique() != 4u)
         return false;
      {  const int v[] = { 1, 2, 3, 1, 4 };
         if(!splice_check(c, v, 5u) || &c[1] != p2 || &c[3] != p6 || &c[4] != p7)
            return false;
      }
      if(test::non_copymovable_int::count != count - 4u || c.cend() != e)
         return false;
      //No duplicates: no effects
      if(c.unique() != 0u || c.size() != 5u)
         return false;
      //The container works as usual
      c.emplace_back(4);
      c.emplace(c.cbegin(), 1);
      if(c.unique() != 2u)
         return false;
      const int v[] = { 1, 2, 3, 1, 4 };
      if(!splice_check(c, v, 5u))
         return false;
   }
   {  //Empty and one element
      stable_vector<int> c;
      if(c.unique() != 0u)
         return false;
      c.push_back(1);
      if(c.unique() != 0u || c.size() != 1u)
         return false;
   }
   {  //The predicate gets the last kept element first and the tested element second
      stable_vector<int> c;
      const int src[] = { 0, 1, 2, 3, 4, 5, 6, 10, 11 };
      c.insert(c.cend(), src, src + sizeof(src)/sizeof(src[0]));
      if(c.unique(near_pred()) != 5u)
         return false;
      const int v[] = { 0, 3, 6, 10 };
      if(!splice_check(c, v, 4u))
         return false;
   }
   {  //Exactly size() - 1 calls
      stable_vector<int> c;
      for(int i = 0; i < 100; ++i)
         c.push_back(i/3);
      throwing_call_count::calls_left = 1000;
      if(c.unique(throwing_int_equal()) != 66u || throwing_call_count::calls_left != 1000 - 99)
         return false;
      throwing_call_count::calls_left = -1;
      if(!splice_check_sequence(c, 0, 34u))
         return false;
   }
   #ifndef BOOST_NO_EXCEPTIONS
   {  //If the predicate throws, the elements that are not tested yet are kept
      stable_vector<int> c;
      const int src[] = { 1, 1, 2, 2, 3, 3, 4, 4 };
      c.insert(c.cend(), src, src + sizeof(src)/sizeof(src[0]));
      const int *const p5 = &c[5];
      throwing_call_count::calls_left = 4;
      bool thrown = false;
      try{
         c.unique(throwing_int_equal());
      }
      catch(std::runtime_error &){
         thrown = true;
      }
      throwing_call_count::calls_left = -1;
      //Four calls end: the second 1 and the second 2 are removed. The call for the second 3 throws
      const int v[] = { 1, 2, 3, 3, 4, 4 };
      if(!thrown || !splice_check(c, v, 6u) || &c[3] != p5)
         return false;
      if(c.unique() != 2u || !splice_check_sequence(c, 1, 4u))
         return false;
   }
   #endif
   return true;
}

bool test_reverse()
{
   typedef stable_vector<int> cont;
   cont c;
   c.reverse();
   if(!c.empty())
      return false;
   c.push_back(0);
   c.reverse();
   if(c.size() != 1u || c[0] != 0)
      return false;
   for(int i = 1; i < 11; ++i)
      c.push_back(i);
   const int *addr[11];
   for(int i = 0; i < 11; ++i)
      addr[i] = &c[cont::size_type(i)];
   const cont::const_iterator e = c.cend();
   const cont::const_iterator it5 = c.cbegin() + 5;
   c.reverse();
   for(int i = 0; i < 11; ++i){
      if(c[cont::size_type(i)] != 10 - i || &c[cont::size_type(i)] != addr[10 - i])
         return false;
   }
   //Iterators refer to the same element, in its new position
   if(c.cend() != e || *it5 != 5 || it5 != c.cbegin() + 5)
      return false;
   c.pop_back();
   c.reverse();
   if(!splice_check_sequence(c, 1, 10u))
      return false;
   c.erase(c.cbegin());
   c.reverse();
   return c.size() == 9u && c.front() == 10 && c.back() == 2;
}

bool test_sort()
{
   typedef stable_vector<key_tag> cont;
   unsigned seed = 1u;
   //Many sizes and key ranges: the bottom-up passes have partial last runs
   const std::size_t sizes[] = { 0, 1, 2, 3, 5, 15, 16, 17, 31, 33, 100, 257, 1000 };
   const int ranges[] = { 1, 3, 1000 };
   for(std::size_t s = 0; s != sizeof(sizes)/sizeof(sizes[0]); ++s){
      for(std::size_t r = 0; r != sizeof(ranges)/sizeof(ranges[0]); ++r){
         const std::size_t n = sizes[s];
         cont c;
         for(std::size_t i = 0; i != n; ++i)
            c.push_back(key_tag(pseudo_random_key(seed, ranges[r]), int(i)));
         std::vector<const key_tag*> addr(n);
         for(std::size_t i = 0; i != n; ++i)
            addr[i] = &c[i];
         const cont::const_iterator e = c.cend();
         c.sort(key_less());
         if(!is_stable_sorted(c) || !same_elements(c, n ? &addr[0] : 0, n) || c.cend() != e)
            return false;
         //Sorted input
         c.sort(key_less());
         if(!is_stable_sorted(c))
            return false;
      }
   }
   {  //Reverse sorted input, the default comparison, no element constructed or destroyed
      typedef stable_vector<test::non_copymovable_int> nc_cont;
      nc_cont c;
      for(int i = 100; i > 0; --i)
         c.emplace_back(i);
      const test::non_copymovable_int *const p1 = &c[99];
      const unsigned int count = test::non_copymovable_int::count;
      const nc_cont::const_iterator it = c.cbegin();
      c.sort();
      if(!splice_check_sequence(c, 1, 100u) || &c[0] != p1 || test::non_copymovable_int::count != count)
         return false;
      if(it->get_int() != 100 || it != c.cend() - 1)
         return false;
      //The container works as usual
      c.emplace(c.cbegin(), 0);
      c.erase(c.cend() - 1);
      c.sort();
      if(!splice_check_sequence(c, 0, 100u))
         return false;
   }
   #ifndef BOOST_NO_EXCEPTIONS
   {  //If comp throws, the container keeps the same elements
      for(int calls = 0; calls < 3000; calls += 37){
         cont c;
         const std::size_t n = 300;
         for(std::size_t i = 0; i != n; ++i)
            c.push_back(key_tag(pseudo_random_key(seed, 50), int(i)));
         std::vector<const key_tag*> addr(n);
         for(std::size_t i = 0; i != n; ++i)
            addr[i] = &c[i];
         throwing_call_count::calls_left = calls;
         try{
            c.sort(throwing_key_less());
         }
         catch(std::runtime_error &){
         }
         throwing_call_count::calls_left = -1;
         if(!same_elements(c, &addr[0], n))
            return false;
         //The container works as usual
         c.sort(key_less());
         if(!is_key_sorted(c) || !same_elements(c, &addr[0], n))
            return false;
      }
   }
   #endif
   return true;
}

bool test_merge()
{
   typedef stable_vector<key_tag> cont;
   unsigned seed = 7u;
   {  //Stable merge of sorted ranges of many sizes
      const std::size_t sizes[] = { 0, 1, 2, 5, 50, 300 };
      for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i){
         for(std::size_t j = 0; j != sizeof(sizes)/sizeof(sizes[0]); ++j){
            const std::size_t na = sizes[i], nb = sizes[j];
            cont a, b;
            for(std::size_t k = 0; k != na; ++k)
               a.push_back(key_tag(pseudo_random_key(seed, 20), int(k)));
            for(std::size_t k = 0; k != nb; ++k)
               b.push_back(key_tag(pseudo_random_key(seed, 20), int(na + k)));
            a.sort(key_less());
            b.sort(key_less());
            std::vector<const key_tag*> addr(na + nb);
            for(std::size_t k = 0; k != na; ++k)
               addr[std::size_t(a[k].tag)] = &a[k];
            for(std::size_t k = 0; k != nb; ++k)
               addr[std::size_t(b[k].tag)] = &b[k];
            //The tags of b are greater, so a stable merge keeps equivalent tags increasing
            for(std::size_t k = 1; k < na; ++k){
               if(a[k].key == a[k-1].key && a[k].tag < a[k-1].tag)
                  return false;
            }
            const cont::const_iterator e = a.cend();
            a.merge(b, key_less());
            if(!b.empty() || !is_stable_sorted(a) || !same_elements(a, (na + nb) ? &addr[0] : 0, na + nb))
               return false;
            if(na && a.cend() != e)
               return false;
         }
      }
   }
   {  //At most size() + x.size() - 1 calls
      cont a, b;
      for(int k = 0; k < 50; ++k){
         a.push_back(key_tag(2*k, k));
         b.push_back(key_tag(2*k + 1, 50 + k));
      }
      throwing_call_count::calls_left = 1000;
      a.merge(b, throwing_key_less());
      if(throwing_call_count::calls_left < 1000 - 99 || a.size() != 100u || !is_key_sorted(a))
         return false;
      throwing_call_count::calls_left = -1;
   }
   {  //The default comparison, the rvalue overloads, no element constructed or destroyed
      typedef stable_vector<test::non_copymovable_int> nc_cont;
      nc_cont a, b, c;
      for(int k = 0; k < 10; k += 2)
         a.emplace_back(k);         //0 2 4 6 8
      for(int k = 1; k < 10; k += 2)
         b.emplace_back(k);         //1 3 5 7 9
      for(int k = 10; k < 13; ++k)
         c.emplace_back(k);         //10 11 12
      const test::non_copymovable_int *const p1 = &b[0], *const p8 = &a[4];
      const unsigned int count = test::non_copymovable_int::count;
      a.merge(b);
      if(!splice_check_sequence(a, 0, 10u) || !b.empty() || &a[1] != p1 || &a[8] != p8)
         return false;
      a.merge(boost::move(c));
      if(!splice_check_sequence(a, 0, 13u) || !c.empty())
         return false;
      b.emplace_back(5);
      a.merge(boost::move(b), std::less<test::non_copymovable_int>());
      if(a.size() != 14u || a[5].get_int() != 5 || a[6].get_int() != 5 || !b.empty())
         return false;
      //Into an empty container
      b.merge(a);
      if(b.size() != 14u || !a.empty() || &b[1] != p1)
         return false;
      if(test::non_copymovable_int::count != count + 1u)
         return false;
      //Merge with itself: no effects
      b.merge(b);
      if(b.size() != 14u || &b[1] != p1)
         return false;
   }
   {  //The receiving container has free nodes in its pool
      typedef stable_vector<int> int_cont;
      int_cont r, s;
      r.reserve(100u);
      for(int k = 0; k < 40; ++k)
         r.push_back(2*k);
      for(int k = 0; k < 50; ++k)
         s.push_back(2*k + 1);
      r.merge(s);
      if(r.size() != 90u || !s.empty())
         return false;
      for(int_cont::size_type k = 1; k < r.size(); ++k){
         if(r[k] < r[k-1])
            return false;
      }
      for(int k = 0; k < 50; ++k)
         s.push_back(k);
      for(int k = 0; k < 10; ++k)
         r.push_back(1000 + k);
      if(!splice_check_sequence(s, 0, 50u) || r.size() != 100u || r.back() != 1009)
         return false;
   }
   #ifndef BOOST_NO_EXCEPTIONS
   {  //If comp throws, the elements not merged yet stay in x and both stay sorted
      for(int calls = 0; calls < 120; calls += 7){
         cont a, b;
         for(int k = 0; k < 60; ++k)
            a.push_back(key_tag(pseudo_random_key(seed, 30), k));
         for(int k = 0; k < 60; ++k)
            b.push_back(key_tag(pseudo_random_key(seed, 30), 60 + k));
         a.sort(key_less());
         b.sort(key_less());
         std::vector<const key_tag*> addr(120);
         for(std::size_t k = 0; k != 60; ++k){
            addr[std::size_t(a[k].tag)] = &a[k];
            addr[std::size_t(b[k].tag)] = &b[k];
         }
         throwing_call_count::calls_left = calls;
         bool thrown = false;
         try{
            a.merge(b, throwing_key_less());
         }
         catch(std::runtime_error &){
            thrown = true;
         }
         throwing_call_count::calls_left = -1;
         //comp is only called while elements of x are not merged
         if(thrown == b.empty() || !is_key_sorted(a) || !is_key_sorted(b) || a.size() + b.size() != 120u)
            return false;
         for(std::size_t k = 0; k != b.size(); ++k){
            if(b[k].tag < 60 || &b[k] != addr[std::size_t(b[k].tag)])
               return false;
         }
         //Both containers work as usual
         a.merge(b, key_less());
         if(!b.empty() || !is_key_sorted(a) || !same_elements(a, &addr[0], 120u))
            return false;
      }
   }
   {  //length_error and bad_alloc: neither container changes
      typedef stable_vector<int, splice_test_allocator<int> > alloc_cont;
      alloc_cont a, b;
      for(int k = 0; k < 205; ++k)
         a.push_back(2*k);
      for(int k = 0; k < 150; ++k)
         b.push_back(2*k + 1);
      bool thrown = false;
      try{
         a.merge(b);
      }
      catch(length_error_t &){
         thrown = true;
      }
      if(!thrown || a.size() != 205u || b.size() != 150u || a[1] != 2 || b[1] != 3)
         return false;
      b.erase(b.cbegin() + 50, b.cend());
      a.shrink_to_fit();
      thrown = false;
      splice_alloc_state::throw_on_allocate = true;
      try{
         a.merge(b);
      }
      catch(std::bad_alloc &){
         thrown = true;
      }
      splice_alloc_state::throw_on_allocate = false;
      if(!thrown || a.size() != 205u || b.size() != 50u || a[1] != 2 || b[1] != 3)
         return false;
      a.merge(b);
      if(a.size() != 255u || !b.empty() || a[1] != 1 || a[99] != 99 || a[100] != 100 || a.back() != 408)
         return false;
   }
   #endif
   return true;
}

//The operations of the iterators cannot throw
#if !defined(BOOST_NO_CXX11_NOEXCEPT)
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::random_access_container_iterators_are_nothrow
   < boost::container::stable_vector<int> >::value));

//The operations that do not allocate memory or move elements cannot throw
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::reversible_container_ops_are_nothrow
   < boost::container::stable_vector<int> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::container_erase_is_nothrow
   < boost::container::stable_vector<int> >::value));

//swap cannot throw, also with an allocator that is not propagated on swap and is not always equal
typedef boost::container::stable_vector<int, propagation_test_allocator<int, 0> > nonpropagating_stable_vector_t;
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(boost::move_detail::declval<nonpropagating_stable_vector_t&>().swap(boost::move_detail::declval<nonpropagating_stable_vector_t&>())) ));
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(swap(boost::move_detail::declval<nonpropagating_stable_vector_t&>(), boost::move_detail::declval<nonpropagating_stable_vector_t&>())) ));
#endif

//Types deduced by the deduction guides
#if defined(BOOST_CONTAINER_TEST_HAS_CTAD)
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::sequence_deduction_guides<boost::container::stable_vector>()));
#endif

int main()
{
   if(!test_unqualified_swap())
      return 1;

   recursive_vector_test();
   {
      //Now test move semantics
      stable_vector<recursive_vector> original;
      stable_vector<recursive_vector> move_ctor(boost::move(original));
      stable_vector<recursive_vector> move_assign;
      move_assign = boost::move(move_ctor);
      move_assign.swap(original);
   }

   //Test non-copy-move operations
   {
      stable_vector<test::non_copymovable_int> sv;
      sv.emplace_back();
      sv.resize(10);
      sv.resize(1);
   }

   ////////////////////////////////////
   //    Void value_type allocator
   ////////////////////////////////////
   if(!test::test_void_allocator
         < stable_vector<int, new_allocator<void> >
         , new_allocator<int> >()) {
      std::cerr << "test_void_allocator stable_vector failed" << std::endl;
      return 1;
   }

   ////////////////////////////////////
   //    Testing allocator implementations
   ////////////////////////////////////
   //       std:allocator
   if(test_cont_variants< std::allocator<void> >()){
      std::cerr << "test_cont_variants< std::allocator<void> > failed" << std::endl;
      return 1;
   }
   //       boost::container::node_allocator
   if(test_cont_variants< node_allocator<void> >()){
      std::cerr << "test_cont_variants< node_allocator<void> > failed" << std::endl;
      return 1;
   }

   ////////////////////////////////////
   //    Default init test
   ////////////////////////////////////
   if(!test::default_init_test< stable_vector<int, test::default_init_allocator<int> > >()){
      std::cerr << "Default init test failed" << std::endl;
      return 1;
   }

   ////////////////////////////////////
   //    Emplace testing
   ////////////////////////////////////
   const test::EmplaceOptions Options = (test::EmplaceOptions)(test::EMPLACE_BACK | test::EMPLACE_BEFORE);
   if(!boost::container::test::test_emplace
      < stable_vector<test::EmplaceInt>, Options>())
      return 1;

   ////////////////////////////////////
   //    Allocator propagation testing
   ////////////////////////////////////
   if(!boost::container::test::test_propagate_allocator<boost_container_stable_vector>())
      return 1;

   ////////////////////////////////////
   //    Initializer lists testing
   ////////////////////////////////////
   if(!boost::container::test::test_vector_methods_with_initializer_list_as_argument_for
      < boost::container::stable_vector<int> >())
   {
       std::cerr << "test_methods_with_initializer_list_as_argument failed" << std::endl;
       return 1;
   }

   ////////////////////////////////////
   //    Iterator testing
   ////////////////////////////////////
   {
      typedef boost::container::stable_vector<int> cont_int;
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

#ifndef BOOST_CONTAINER_NO_CXX17_CTAD
   ////////////////////////////////////
   //    Constructor Template Auto Deduction testing
   ////////////////////////////////////
   {
      auto gold = std::vector{ 1, 2, 3 };
      auto test = boost::container::stable_vector(gold.begin(), gold.end());
      if (test.size() != 3) {
         return 1;
      }
      if (!(test[0] == 1 && test[1] == 2 && test[2] == 3)) {
         return 1;
      }
   }
   {
      boost::container::stable_vector test(5, 3);
      boost::container::stable_vector test2(5, 3, boost::container::new_allocator<int>());
      if (test.size() != 5u || test2.size() != 5u || test[4] != 3 || test2[4] != 3) {
         return 1;
      }
   }
#endif

   ////////////////////////////////////
   //    has_trivial_destructor_after_move testing
   ////////////////////////////////////
   // default allocator
   {
      typedef boost::container::stable_vector<int> cont;
      typedef cont::allocator_type allocator_type;
      typedef boost::container::allocator_traits<allocator_type>::pointer pointer;
      BOOST_CONTAINER_STATIC_ASSERT_MSG(
        !(boost::has_trivial_destructor_after_move<cont>::value !=
          boost::has_trivial_destructor_after_move<allocator_type>::value &&
          boost::has_trivial_destructor_after_move<pointer>::value)
        , "has_trivial_destructor_after_move(default allocator) test failed");
   }
   // std::allocator
   {
      typedef boost::container::stable_vector<int, std::allocator<int> > cont;
      typedef cont::allocator_type allocator_type;
      typedef boost::container::allocator_traits<allocator_type>::pointer pointer;
      BOOST_CONTAINER_STATIC_ASSERT_MSG(
        !(boost::has_trivial_destructor_after_move<cont>::value !=
          boost::has_trivial_destructor_after_move<allocator_type>::value &&
          boost::has_trivial_destructor_after_move<pointer>::value)
        , "has_trivial_destructor_after_move(std::allocator) test failed");
   }

   if(!test_erase_if_keeps_references())
      return 1;

   if(!test_remove_members())
      return 1;

   if(!test_splice_other())
      return 1;

   if(!test_splice_other_with_pool())
      return 1;

   if(!test_splice_self())
      return 1;

   #ifndef BOOST_NO_EXCEPTIONS
   if(!test_splice_exceptions())
      return 1;

   if(!test_index_without_nodes())
      return 1;
   #endif

   if(!test_unique())
      return 1;

   if(!test_reverse())
      return 1;

   if(!test_sort())
      return 1;

   if(!test_merge())
      return 1;

   return 0;
}
