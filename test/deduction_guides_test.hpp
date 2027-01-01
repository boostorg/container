//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_TEST_DEDUCTION_GUIDES_TEST_HPP
#define BOOST_CONTAINER_TEST_DEDUCTION_GUIDES_TEST_HPP

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/detail/mpl.hpp>
#include <boost/container/new_allocator.hpp>
#include <functional>   //std::less, std::greater
#include <memory>       //std::allocator
#include <boost/intrusive/detail/minimal_pair_header.hpp>   //std::pair

//Compile-time tests of the types deduced by the deduction guides. Each function
//takes the container as a template template argument and always returns true:
//a wrong type is an error at the assertion of that guide.

//Old Clang versions have defects in class template argument deduction
#if !defined(BOOST_CONTAINER_NO_CXX17_CTAD) && (!defined(BOOST_CLANG) || (BOOST_CLANG_VERSION >= 90001))
   #define BOOST_CONTAINER_TEST_HAS_CTAD
#endif

#if defined(BOOST_CONTAINER_TEST_HAS_CTAD)

namespace boost {
namespace container {
namespace test {

template<template<class...> class Cont>
constexpr bool sequence_deduction_guides()
{
   typedef const short*          it_t;
   typedef std::allocator<short> alloc_t;

   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<decltype(Cont(it_t(), it_t())), Cont<short> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<decltype(Cont(it_t(), it_t(), alloc_t())), Cont<short, alloc_t> >::value));
   //Two integers are not a range
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<decltype(Cont(5, 3)), Cont<int> >::value));
   return true;
}

//Args are the element types: the key, or the key and the mapped type
template<template<class...> class Cont, class OrderedTag, class It, class ...Args>
constexpr bool associative_deduction_guides()
{
   typedef typename Cont<Args...>::value_type   value_type;
   typedef std::less<int>                       def_comp_t;
   typedef std::greater<int>                    comp_t;
   typedef new_allocator<value_type>            def_alloc_t;
   typedef std::allocator<value_type>           alloc_t;

   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<decltype(Cont(It(), It()))
      , Cont<Args...> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<decltype(Cont(It(), It(), comp_t()))
      , Cont<Args..., comp_t, def_alloc_t> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<decltype(Cont(It(), It(), alloc_t()))
      , Cont<Args..., def_comp_t, alloc_t> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<decltype(Cont(It(), It(), comp_t(), alloc_t()))
      , Cont<Args..., comp_t, alloc_t> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<decltype(Cont(OrderedTag(), It(), It()))
      , Cont<Args...> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<decltype(Cont(OrderedTag(), It(), It(), comp_t()))
      , Cont<Args..., comp_t, def_alloc_t> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<decltype(Cont(OrderedTag(), It(), It(), alloc_t()))
      , Cont<Args..., def_comp_t, alloc_t> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<decltype(Cont(OrderedTag(), It(), It(), comp_t(), alloc_t()))
      , Cont<Args..., comp_t, alloc_t> >::value));
   return true;
}

//OrderedTag is ordered_unique_range_t or ordered_range_t
template<template<class...> class Set, class OrderedTag>
constexpr bool set_deduction_guides()
{  return associative_deduction_guides<Set, OrderedTag, const int*, int>();  }

//The key of the source pairs can be const
template<template<class...> class Map, class OrderedTag>
constexpr bool map_deduction_guides()
{
   return associative_deduction_guides<Map, OrderedTag, const std::pair<int, long>*, int, long>()
       && associative_deduction_guides<Map, OrderedTag, const std::pair<const int, long>*, int, long>();
}

}  //namespace test {
}  //namespace container {
}  //namespace boost {

#endif   //#if defined(BOOST_CONTAINER_TEST_HAS_CTAD)

#include <boost/container/detail/config_end.hpp>

#endif   //#ifndef BOOST_CONTAINER_TEST_DEDUCTION_GUIDES_TEST_HPP
