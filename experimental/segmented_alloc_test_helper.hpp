//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
//
// Types for the tests of the segmented algorithms that take allocator traits:
// an element type that counts live objects and can throw from its copy and
// move constructors, an allocator that counts construct and destroy calls,
// and allocator traits that are neither std::allocator_traits nor
// boost::container::allocator_traits.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_TEST_SEGMENTED_ALLOC_TEST_HELPER_HPP
#define BOOST_CONTAINER_TEST_SEGMENTED_ALLOC_TEST_HELPER_HPP

#include <boost/config.hpp>
#include <boost/move/utility_core.hpp>
#include <cstddef>
#include <new>

namespace test_detail {

struct tracked_counters
{
   int live;
   //The construction that throws: 1 = the next one, 0 = none
   int throw_at;
};

inline tracked_counters &tracked_cnt()
{
   static tracked_counters c = { 0, 0 };
   return c;
}

inline void tracked_maybe_throw()
{
   #ifndef BOOST_NO_EXCEPTIONS
   if(tracked_cnt().throw_at > 0 && --tracked_cnt().throw_at == 0)
      throw int(1);
   #endif
}

class tracked
{
   BOOST_COPYABLE_AND_MOVABLE(tracked)
   int v_;

   public:
   tracked(int v = 0) : v_(v) { ++tracked_cnt().live; }
   tracked(const tracked &o) : v_(o.v_) { tracked_maybe_throw(); ++tracked_cnt().live; }
   tracked(BOOST_RV_REF(tracked) o) : v_(o.v_) { tracked_maybe_throw(); o.v_ = -1; ++tracked_cnt().live; }
   tracked &operator=(BOOST_COPY_ASSIGN_REF(tracked) o) { v_ = o.v_; return *this; }
   tracked &operator=(BOOST_RV_REF(tracked) o) { v_ = o.v_; o.v_ = -1; return *this; }
   ~tracked() { --tracked_cnt().live; }

   int value() const { return v_; }
};

struct alloc_counters
{
   int constructs;
   int destroys;
};

inline alloc_counters &alloc_cnt()
{
   static alloc_counters c = { 0, 0 };
   return c;
}

//Allocator with construct and destroy members that count the calls
template<class T>
class counting_allocator
{
   public:
   typedef T value_type;

   counting_allocator() {}
   template<class U> counting_allocator(const counting_allocator<U> &) {}

   T *allocate(std::size_t n) { return static_cast<T*>(::operator new(n*sizeof(T))); }
   void deallocate(T *p, std::size_t) { ::operator delete(p); }

   template<class U, class V>
   void construct(U *p, const V &v)
   {  ++alloc_cnt().constructs; ::new((void*)p) U(v);   }

   template<class U>
   void destroy(U *p)
   {  ++alloc_cnt().destroys; p->~U();   }
};

//Allocator traits that only forward to the allocator's copy construct and destroy
template<class A>
struct simple_alloc_traits
{
   typedef A allocator_type;

   template<class T, class U>
   static void construct(A &a, T *p, const U &u) { a.construct(p, u); }

   template<class T>
   static void destroy(A &a, T *p) { a.destroy(p); }
};

}  //namespace test_detail {

#endif   //BOOST_CONTAINER_TEST_SEGMENTED_ALLOC_TEST_HELPER_HPP
