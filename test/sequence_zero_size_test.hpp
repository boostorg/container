//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#ifndef BOOST_CONTAINER_TEST_SEQUENCE_ZERO_SIZE_TEST_HPP
#define BOOST_CONTAINER_TEST_SEQUENCE_ZERO_SIZE_TEST_HPP

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/container_fwd.hpp>
#include <boost/container/detail/mpl.hpp>
#include <boost/intrusive/detail/mpl.hpp>
#include <boost/move/utility_core.hpp>
#include "movable_int.hpp"
#include "input_from_forward_iterator.hpp"

#include <cstddef>

//Tests the operations of a sequence container with zero elements or with a
//zero count: empty containers (that might have no memory allocated), empty
//ranges (forward and input iterators), zero counts and resizes to zero.

namespace boost{
namespace container {
namespace test{

BOOST_INTRUSIVE_HAS_MEMBER_FUNC_CALLED(zero_size_has_reserve, reserve)
BOOST_INTRUSIVE_HAS_MEMBER_FUNC_CALLED(zero_size_has_shrink_to_fit, shrink_to_fit)
BOOST_INTRUSIVE_HAS_MEMBER_FUNC_CALLED(zero_size_has_before_begin, before_begin)
BOOST_INTRUSIVE_HAS_MEMBER_FUNC_CALLED(zero_size_has_unique, unique)

template<class Cont>
bool zero_size_check(const Cont &c, std::size_t n)
{
   std::size_t d = 0;
   for(typename Cont::const_iterator it = c.begin(), itend = c.end(); it != itend; ++it){
      ++d;
   }
   return c.size() == n && d == n && c.empty() == (n == 0u) && (c.cbegin() == c.cend()) == (n == 0u);
}

template<class Cont>
bool zero_size_check(const Cont &c)
{  return zero_size_check(c, 0u);   }

//////////////////////////////////////////
//
//    Optional members
//
//////////////////////////////////////////

template<class Cont>
bool zero_size_reserve(Cont &, dtl::false_type)
{  return true;   }

template<class Cont>
bool zero_size_reserve(Cont &c, dtl::true_type)
{
   const std::size_t n = c.size();
   c.reserve(0u);
   return zero_size_check(c, n);
}

template<class Cont>
bool zero_size_shrink_to_fit(Cont &, dtl::false_type)
{  return true;   }

template<class Cont>
bool zero_size_shrink_to_fit(Cont &c, dtl::true_type)
{
   const std::size_t n = c.size();
   c.shrink_to_fit();
   return zero_size_check(c, n);
}

template<class Cont>
bool zero_size_capacity_ops(Cont &c)
{
   return zero_size_reserve(c, dtl::bool_<zero_size_has_reserve<Cont>::value>())
       && zero_size_shrink_to_fit(c, dtl::bool_<zero_size_has_shrink_to_fit<Cont>::value>());
}

//sort, unique, reverse, remove, merge and splice (list and slist)
template<class Cont>
bool zero_size_list_ops(dtl::false_type)
{  return true;   }

template<class Cont>
bool zero_size_list_ops(dtl::true_type)
{
   typedef typename Cont::value_type IntType;
   Cont c, o;
   c.sort();
   c.unique();
   c.reverse();
   c.remove(IntType(1));
   c.merge(o);
   c.splice(c.end(), o);
   if(!zero_size_check(c) || !zero_size_check(o)) return false;

   Cont c5(5u);
   c5.merge(o);
   c5.splice(c5.begin(), o);
   c5.splice(c5.end(), o);
   if(!zero_size_check(c5, 5u) || !zero_size_check(o)) return false;
   c.merge(c5);
   return zero_size_check(c, 5u) && zero_size_check(c5);
}

//insert_after and erase_after (slist)
template<class Cont>
bool zero_size_after_range_ops(Cont &, dtl::false_type)
{  return true;   }

template<class Cont>
bool zero_size_after_range_ops(Cont &c, dtl::true_type)
{
   const int arr[1] = { 0 };
   const std::size_t n = c.size();
   typename Cont::iterator it = c.insert_after(c.before_begin(), &arr[0], &arr[0]);
   if(it != c.before_begin() || !zero_size_check(c, n)) return false;
   it = c.insert_after(c.before_begin(), make_input_from_forward_iterator(&arr[0])
                                       , make_input_from_forward_iterator(&arr[0]));
   if(it != c.before_begin() || !zero_size_check(c, n)) return false;
   it = c.erase_after(c.before_begin(), c.begin());
   return it == c.begin() && zero_size_check(c, n);
}

template<class Cont>
bool zero_size_after_copy_ops(Cont &, dtl::false_type)
{  return true;   }

template<class Cont>
bool zero_size_after_copy_ops(Cont &c, dtl::true_type)
{
   typedef typename Cont::value_type IntType;
   const IntType v(1);
   const std::size_t n = c.size();
   typename Cont::iterator it = c.insert_after(c.before_begin(), 0u, v);
   return it == c.before_begin() && zero_size_check(c, n);
}

//////////////////////////////////////////
//
//    Constructors with an allocator argument
//
//////////////////////////////////////////

template<class Cont>
bool zero_size_alloc_ctors(dtl::false_type)
{  return true;   }

template<class Cont>
bool zero_size_alloc_ctors(dtl::true_type)
{
   typedef typename Cont::allocator_type allocator_type;
   const int arr[1] = { 0 };
   const allocator_type a = allocator_type();
   {  Cont c(0u, a);                      if(!zero_size_check(c)) return false; }
   {  Cont c(&arr[0], &arr[0], a);        if(!zero_size_check(c)) return false; }
   {
      Cont c;
      Cont c2(::boost::move(c), a);
      if(!zero_size_check(c2)) return false;
   }
   return true;
}

template<class Cont>
bool zero_size_alloc_input_ctors(dtl::false_type)
{  return true;   }

template<class Cont>
bool zero_size_alloc_input_ctors(dtl::true_type)
{
   const int arr[1] = { 0 };
   const typename Cont::allocator_type a = typename Cont::allocator_type();
   Cont c(make_input_from_forward_iterator(&arr[0]), make_input_from_forward_iterator(&arr[0]), a);
   return zero_size_check(c);
}

template<class Cont>
bool zero_size_alloc_copy_ctors(dtl::false_type)
{  return true;   }

template<class Cont>
bool zero_size_alloc_copy_ctors(dtl::true_type)
{
   typedef typename Cont::value_type IntType;
   const typename Cont::allocator_type a = typename Cont::allocator_type();
   const IntType v(1);
   {  Cont c(0u, v, a);       if(!zero_size_check(c)) return false; }
   {
      const Cont e;
      Cont c(e, a);
      if(!zero_size_check(c)) return false;
   }
   return true;
}

//////////////////////////////////////////
//
//    default_init_t
//
//////////////////////////////////////////

template<class Cont, bool AllocCtors>
bool zero_size_default_init(dtl::false_type)
{  return true;   }

template<class Cont>
bool zero_size_default_init_alloc(dtl::false_type)
{  return true;   }

template<class Cont>
bool zero_size_default_init_alloc(dtl::true_type)
{
   const typename Cont::allocator_type a = typename Cont::allocator_type();
   Cont c(0u, default_init, a);
   return zero_size_check(c);
}

template<class Cont, bool AllocCtors>
bool zero_size_default_init(dtl::true_type)
{
   {  Cont c(0u, default_init);  if(!zero_size_check(c)) return false; }
   return zero_size_default_init_alloc<Cont>(dtl::bool_<AllocCtors>());
}

template<class Cont>
bool zero_size_default_init_resize(dtl::false_type)
{  return true;   }

template<class Cont>
bool zero_size_default_init_resize(dtl::true_type)
{
   {  Cont c;     c.resize(0u, default_init);   if(!zero_size_check(c)) return false; }
   {  Cont c(5u); c.resize(0u, default_init);   if(!zero_size_check(c)) return false; }
   {  Cont c(5u); c.resize(5u, default_init);   if(!zero_size_check(c, 5u)) return false; }
   return true;
}

//////////////////////////////////////////
//
//    Operations that move elements to other positions
//
//////////////////////////////////////////

template<class Cont, bool DefaultInit, bool AllocCtors>
bool zero_size_move_assignable(dtl::false_type)
{  return true;   }

template<class Cont, bool DefaultInit, bool AllocCtors>
bool zero_size_move_assignable(dtl::true_type)
{
   typedef typename Cont::iterator iterator;
   const int arr[1] = { 0 };
   const int *const fwd = &arr[0];
   const input_iterator_wrapper<const int*> in = make_input_from_forward_iterator(fwd);

   {  Cont c(in, in);   if(!zero_size_check(c)) return false; }
   if(!zero_size_alloc_input_ctors<Cont>(dtl::bool_<AllocCtors>()))
      return false;
   {  Cont c;     c.resize(0u);     if(!zero_size_check(c)) return false; }
   {  Cont c(5u); c.resize(0u);     if(!zero_size_check(c)) return false; }
   {  Cont c(5u); c.resize(5u);     if(!zero_size_check(c, 5u)) return false; }
   if(!zero_size_default_init_resize<Cont>(dtl::bool_<DefaultInit>()))
      return false;
   {
      Cont c, c2;
      c.swap(c2);
      if(!zero_size_check(c) || !zero_size_check(c2)) return false;
   }
   {
      Cont c;
      if(!zero_size_capacity_ops(c)) return false;
      Cont c5(5u);
      if(!zero_size_capacity_ops(c5)) return false;
   }

   //Empty containers and containers with elements
   for(std::size_t n = 0u; n <= 5u; n += 5u){
      {  Cont c(n); c.assign(fwd, fwd);   if(!zero_size_check(c)) return false; }
      {  Cont c(n); c.assign(in, in);     if(!zero_size_check(c)) return false; }
      {
         Cont c(n);
         iterator it = c.insert(c.begin(), fwd, fwd);
         if(it != c.begin() || !zero_size_check(c, n)) return false;
         it = c.insert(c.end(), fwd, fwd);
         if(it != c.end() || !zero_size_check(c, n)) return false;
         it = c.insert(c.begin(), in, in);
         if(it != c.begin() || !zero_size_check(c, n)) return false;
         it = c.insert(c.end(), in, in);
         if(it != c.end() || !zero_size_check(c, n)) return false;
      }
      {
         Cont c(n);
         iterator it = c.erase(c.begin(), c.begin());
         if(it != c.begin() || !zero_size_check(c, n)) return false;
         it = c.erase(c.end(), c.end());
         if(it != c.end() || !zero_size_check(c, n)) return false;
         it = c.erase(c.begin(), c.end());
         if(it != c.end() || !zero_size_check(c)) return false;
         if(!zero_size_capacity_ops(c)) return false;
      }
      {
         Cont c(n), e;
         c = ::boost::move(e);
         if(!zero_size_check(c)) return false;
      }
      {
         Cont c(n);
         if(!zero_size_after_range_ops(c, dtl::bool_<zero_size_has_before_begin<Cont>::value>()))
            return false;
      }
   }
   return true;
}

//////////////////////////////////////////
//
//    Operations that copy values
//
//////////////////////////////////////////

template<class Cont, bool AllocCtors>
bool zero_size_copyable(dtl::false_type)
{  return true;   }

template<class Cont, bool AllocCtors>
bool zero_size_copyable(dtl::true_type)
{
   typedef typename Cont::value_type IntType;
   typedef typename Cont::iterator iterator;
   const IntType v(1);
   const Cont e;

   {  Cont c(0u, v);    if(!zero_size_check(c)) return false; }
   {  Cont c(e);        if(!zero_size_check(c)) return false; }
   if(!zero_size_alloc_copy_ctors<Cont>(dtl::bool_<AllocCtors>()))
      return false;

   //Empty containers and containers with elements
   for(std::size_t n = 0u; n <= 5u; n += 5u){
      {  Cont c(n); c = e;             if(!zero_size_check(c)) return false; }
      {  Cont c(n); c.assign(0u, v);   if(!zero_size_check(c)) return false; }
      {  Cont c(n); c.resize(0u, v);   if(!zero_size_check(c)) return false; }
      {  Cont c(n); c.resize(n, v);    if(!zero_size_check(c, n)) return false; }
      {
         Cont c(n);
         iterator it = c.insert(c.begin(), 0u, v);
         if(it != c.begin() || !zero_size_check(c, n)) return false;
         it = c.insert(c.end(), 0u, v);
         if(it != c.end() || !zero_size_check(c, n)) return false;
      }
      {
         Cont c(n);
         if(!zero_size_after_copy_ops(c, dtl::bool_<zero_size_has_before_begin<Cont>::value>()))
            return false;
      }
   }
   return true;
}

//////////////////////////////////////////
//
//    Main test
//
//////////////////////////////////////////

//DefaultInit:   the container has the default_init_t constructors and resize
//AllocCtors:    the constructors have an overload with an allocator argument
template<class Cont, bool DefaultInit, bool AllocCtors>
bool sequence_zero_size_test()
{
   typedef typename Cont::value_type IntType;

   {  Cont c;                       if(!zero_size_check(c)) return false; }
   {
      const typename Cont::allocator_type a = typename Cont::allocator_type();
      Cont c(a);
      if(!zero_size_check(c)) return false;
   }
   {  Cont c(0u);                   if(!zero_size_check(c)) return false; }
   {
      const int arr[1] = { 0 };
      Cont c(&arr[0], &arr[0]);
      if(!zero_size_check(c)) return false;
   }
   {
      Cont c;
      Cont c2(::boost::move(c));
      if(!zero_size_check(c2)) return false;
   }
   if(!zero_size_alloc_ctors<Cont>(dtl::bool_<AllocCtors>()))
      return false;
   {  Cont c;     c.clear();        if(!zero_size_check(c)) return false; }
   if(!zero_size_default_init<Cont, AllocCtors>(dtl::bool_<DefaultInit>()))
      return false;
   if(!zero_size_list_ops<Cont>(dtl::bool_<zero_size_has_unique<Cont>::value>()))
      return false;
   if(!zero_size_move_assignable<Cont, DefaultInit, AllocCtors>
         (dtl::bool_<boost::container::test::is_move_assignable<IntType>::value>()))
      return false;
   if(!zero_size_copyable<Cont, AllocCtors>
         (dtl::bool_<boost::container::test::is_copyable<IntType>::value>()))
      return false;
   return true;
}

}  //namespace test{
}  //namespace container {
}  //namespace boost{

#include <boost/container/detail/config_end.hpp>

#endif   //BOOST_CONTAINER_TEST_SEQUENCE_ZERO_SIZE_TEST_HPP
