//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2005-2013.
//
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#ifndef BOOST_CONTAINER_CONTAINER_DETAIL_MPL_HPP
#define BOOST_CONTAINER_CONTAINER_DETAIL_MPL_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/detail/is_pair.hpp>
#include <boost/move/detail/type_traits.hpp>
#include <boost/intrusive/detail/mpl.hpp>

#include <cstddef>

namespace boost {
namespace container {
namespace dtl {

using boost::move_detail::integral_constant;
using boost::move_detail::true_type;
using boost::move_detail::false_type;
using boost::move_detail::enable_if_c;
using boost::move_detail::enable_if;
using boost::move_detail::enable_if_convertible;
using boost::move_detail::disable_if_c;
using boost::move_detail::disable_if;
using boost::move_detail::disable_if_convertible;
using boost::move_detail::is_convertible;
using boost::move_detail::if_c;
using boost::move_detail::if_;
using boost::move_detail::identity;
using boost::move_detail::bool_;
using boost::move_detail::true_;
using boost::move_detail::false_;
using boost::move_detail::yes_type;
using boost::move_detail::no_type;
using boost::move_detail::bool_;
using boost::move_detail::true_;
using boost::move_detail::false_;
using boost::move_detail::unvoid_ref;
using boost::move_detail::and_;
using boost::move_detail::or_;
using boost::move_detail::not_;
using boost::move_detail::enable_if_and;
using boost::move_detail::disable_if_and;
using boost::move_detail::enable_if_or;
using boost::move_detail::disable_if_or;
using boost::move_detail::remove_const;

//Equivalent to C++20 std::type_identity. Its only purpose is to put its
//template argument in a non-deduced context. It is used for the allocator
//argument of allocator-extended copy/move constructors so that class template
//argument deduction is driven by the source container and not by the allocator
//argument.
template<typename T>
struct type_identity
{
   typedef T type;
};

#if !defined(BOOST_NO_CXX11_TEMPLATE_ALIASES)
template<typename T>
using type_identity_t = typename type_identity<T>::type;
#endif

template <class FirstType>
struct select1st
{
   typedef FirstType type;

   template<class T>
   BOOST_CONTAINER_FORCEINLINE const type& operator()(const T& x) const
   {  return x.first;   }

   template<class T>
   BOOST_CONTAINER_FORCEINLINE type& operator()(T& x)
   {  return const_cast<type&>(x.first);   }
};

//True if V is a pair whose first member is of type Key (cv-qualifiers are
//ignored). first_type is only read when V is a pair.
template<class Key, class V, bool = is_pair<typename boost::move_detail::remove_cvref<V>::type>::value>
struct select1st_is_direct
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

template<class Key, class V>
struct select1st_is_direct<Key, V, true>
{
   BOOST_STATIC_CONSTEXPR bool value = boost::move_detail::is_same
      < typename remove_const<Key>::type
      , typename remove_const<typename boost::move_detail::remove_cvref<V>::type::first_type>::type
      >::value;
};

//True if emplace can get the key from its arguments without a conversion/construction of value
//
//  - sets, one argument of the key type
//  - maps, one pair argument whose first member is of the key type
//  - maps, two arguments, the first one of the key type
template<class A>
struct emplace_arg_type
{
   typedef typename boost::move_detail::remove_cvref
      <typename boost::move_detail::remove_rvalue_reference<A>::type>::type type;
};

template<class KeyOfValue, class A0>
struct emplace_key_is_direct1
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

template<class T, class A0>
struct emplace_key_is_direct1<identity<T>, A0>
{
   BOOST_STATIC_CONSTEXPR bool value = boost::move_detail::is_same
      < typename remove_const<T>::type
      , typename emplace_arg_type<A0>::type
      >::value;
};

template<class Key, class A0>
struct emplace_key_is_direct1<select1st<Key>, A0>
{
   BOOST_STATIC_CONSTEXPR bool value = select1st_is_direct<Key, typename emplace_arg_type<A0>::type>::value;
};

template<class KeyOfValue, class A0, class A1>
struct emplace_key_is_direct2
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

template<class Key, class A0, class A1>
struct emplace_key_is_direct2<select1st<Key>, A0, A1>
{
   BOOST_STATIC_CONSTEXPR bool value = boost::move_detail::is_same
      < typename remove_const<Key>::type
      , typename emplace_arg_type<A0>::type
      >::value;
};

#if !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

template<class KeyOfValue, class ...Args>
struct emplace_key_is_direct
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

#else

//Up to 9 arguments, as the emplace functions
template<class KeyOfValue, class A0 = void, class A1 = void, class A2 = void, class A3 = void
        , class A4 = void, class A5 = void, class A6 = void, class A7 = void, class A8 = void>
struct emplace_key_is_direct
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

#endif

template<class KeyOfValue, class A0>
struct emplace_key_is_direct<KeyOfValue, A0>
   : emplace_key_is_direct1<KeyOfValue, A0>
{};

template<class KeyOfValue, class A0, class A1>
struct emplace_key_is_direct<KeyOfValue, A0, A1>
   : emplace_key_is_direct2<KeyOfValue, A0, A1>
{};


template<typename T>
struct void_t { typedef void type; };

template <class T, class=void>
struct is_transparent_base
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

template <class T>
struct is_transparent_base<T, typename void_t<typename T::is_transparent>::type>
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

template <class T>
struct is_transparent
   : is_transparent_base<T>
{};

template <typename C, class /*Dummy*/, typename R>
struct enable_if_transparent
   : boost::move_detail::enable_if_c<dtl::is_transparent<C>::value, R>
{};

//Disabled also if K is convertible to an iterator, so that overloads
//taking a position are preferred to overloads taking a transparent key.
template <class Container, class K, typename R>
struct enable_if_transparent_key
   : boost::move_detail::enable_if_c
      < dtl::is_transparent<typename Container::key_compare>::value
        && !dtl::is_convertible<K, typename Container::iterator>::value
        && !dtl::is_convertible<K, typename Container::const_iterator>::value
      , R>
{};

#ifndef BOOST_CONTAINER_NO_CXX17_CTAD

// void_t (void_t for C++11)
template<typename...> using variadic_void_t = void;

// Trait to detect Allocator-like types.
template<typename Allocator, typename = void>
struct is_allocator
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

template <typename T>
T&& ctad_declval();

template<typename Allocator>
struct is_allocator < Allocator,
   variadic_void_t< typename Allocator::value_type
                  , decltype(ctad_declval<Allocator&>().allocate(size_t{})) >>
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

template<class T>
using require_allocator_t = typename enable_if_c<is_allocator<T>::value, T>::type;

template<class T>
using require_nonallocator_t = typename enable_if_c<!is_allocator<T>::value, T>::type;

//For the deduction guides with a single trailing argument, that can be the
//comparator or the allocator. The other one takes the default type.
template<class AllocatorOrCompare, class DefaultCompare>
using ctad_compare_t = typename if_c
   <is_allocator<AllocatorOrCompare>::value, DefaultCompare, AllocatorOrCompare>::type;

template<class AllocatorOrCompare, class DefaultAllocator>
using ctad_alloc_t = typename if_c
   <is_allocator<AllocatorOrCompare>::value, AllocatorOrCompare, DefaultAllocator>::type;

#endif

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#include <boost/container/detail/config_end.hpp>

#endif   //#ifndef BOOST_CONTAINER_CONTAINER_DETAIL_MPL_HPP

