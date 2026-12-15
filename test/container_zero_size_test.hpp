//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#ifndef BOOST_CONTAINER_TEST_CONTAINER_ZERO_SIZE_TEST_HPP
#define BOOST_CONTAINER_TEST_CONTAINER_ZERO_SIZE_TEST_HPP

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/container_fwd.hpp>
#include <boost/container/detail/mpl.hpp>
#include <boost/container/detail/pair.hpp>
#include <boost/intrusive/detail/mpl.hpp>
#include <boost/move/iterator.hpp>
#include <boost/move/utility_core.hpp>
#include "movable_int.hpp"
#include "input_from_forward_iterator.hpp"

#include <cstddef>

#if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
#include <initializer_list>
#endif

//Tests the operations of the containers with zero elements:
//   - sequence_zero_size_test:    sequence containers
//   - associative_zero_size_test: ordered associative containers (tree and flat)

namespace boost{
namespace container {
namespace test{

//////////////////////////////////////////////////////////////////////
//
//    Sequence containers
//
//    Operations with zero elements or with a zero count: empty containers (that
//    might have no memory allocated), empty ranges (forward and input
//    iterators), zero counts and resizes to zero.
//
//////////////////////////////////////////////////////////////////////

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

//////////////////////////////////////////////////////////////////////
//
//    Associative containers
//
//    Operations with zero elements: empty containers (that might have no memory
//    allocated), empty ranges (forward and input iterators, ordered or not) and
//    keys that are not in the container.
//
//////////////////////////////////////////////////////////////////////

BOOST_INTRUSIVE_HAS_MEMBER_FUNC_CALLED(assoc_zero_size_has_nth, nth)
BOOST_INTRUSIVE_HAS_MEMBER_FUNC_CALLED(assoc_zero_size_has_extract, extract)

//Elem is the key for sets and dtl::pair<key, mapped> for maps
template<class Elem>
struct assoc_zero_size_inserter
{
   template<class Cont>
   static void insert(Cont &c, int i)
   {
      Elem e(i);
      c.insert(boost::move(e));
   }
};

template<class T1, class T2>
struct assoc_zero_size_inserter< dtl::pair<T1, T2> >
{
   template<class Cont>
   static void insert(Cont &c, int i)
   {
      T1 t1(i);
      T2 t2(i);
      dtl::pair<T1, T2> e(boost::move(t1), boost::move(t2));
      c.insert(boost::move(e));
   }
};

//Inserts n elements with keys 0...n-1
template<class Elem, class Cont>
void assoc_zero_size_fill(Cont &c, std::size_t n)
{
   for(std::size_t i = 0; i != n; ++i)
      assoc_zero_size_inserter<Elem>::insert(c, int(i));
}

struct assoc_zero_size_true
{
   template<class T>
   bool operator()(const T &) const
   {  return true;   }
};

//////////////////////////////////////////
//
//    Constructors from empty ranges
//
//////////////////////////////////////////

template<class Cont, class It, class OrderedTag>
bool assoc_zero_size_ordered_alloc_ctor(It, OrderedTag, dtl::false_type)
{  return true;   }

template<class Cont, class It, class OrderedTag>
bool assoc_zero_size_ordered_alloc_ctor(It it, OrderedTag tag, dtl::true_type)
{
   const typename Cont::allocator_type a = typename Cont::allocator_type();
   const Cont c(tag, it, it, a);
   return zero_size_check(c);
}

template<class Cont, bool OrderedAllocCtor, class It, class OrderedTag>
bool assoc_zero_size_range_ctors(It it, OrderedTag tag)
{
   const typename Cont::allocator_type a = typename Cont::allocator_type();
   const typename Cont::key_compare comp = typename Cont::key_compare();

   {  const Cont c(it, it);                  if(!zero_size_check(c)) return false; }
   {  const Cont c(it, it, a);               if(!zero_size_check(c)) return false; }
   {  const Cont c(it, it, comp);            if(!zero_size_check(c)) return false; }
   {  const Cont c(it, it, comp, a);         if(!zero_size_check(c)) return false; }
   {  const Cont c(tag, it, it);             if(!zero_size_check(c)) return false; }
   {  const Cont c(tag, it, it, comp);       if(!zero_size_check(c)) return false; }
   {  const Cont c(tag, it, it, comp, a);    if(!zero_size_check(c)) return false; }
   return assoc_zero_size_ordered_alloc_ctor<Cont>(it, tag, dtl::bool_<OrderedAllocCtor>());
}

//////////////////////////////////////////
//
//    Flat containers: ordered insertion, nth, index_of and the sequence
//
//////////////////////////////////////////

template<class Cont, class It, class OrderedTag>
bool assoc_zero_size_flat_insert(Cont &, It, OrderedTag, dtl::false_type)
{  return true;   }

template<class Cont, class It, class OrderedTag>
bool assoc_zero_size_flat_insert(Cont &c, It it, OrderedTag tag, dtl::true_type)
{
   const std::size_t n = c.size();
   c.insert(tag, it, it);
   return zero_size_check(c, n);
}

template<class Cont, class OrderedTag>
bool assoc_zero_size_flat_ops(Cont &, OrderedTag, dtl::false_type)
{  return true;   }

template<class Cont, class OrderedTag>
bool assoc_zero_size_flat_ops(Cont &c, OrderedTag tag, dtl::true_type)
{
   typedef typename Cont::sequence_type sequence_type;
   const Cont &cc = c;
   const std::size_t n = c.size();
   if(c.nth(c.size()) != c.end() || c.index_of(c.end()) != n) return false;
   if(cc.nth(cc.size()) != cc.end() || cc.index_of(cc.end()) != n) return false;

   //Assign the returned sequence: with emulated rvalue references the
   //initialization from a temporary needs the copy constructor
   sequence_type seq;
   seq = c.extract_sequence();
   if(seq.size() != n || !zero_size_check(c)) return false;
   c.adopt_sequence(boost::move(seq));
   if(!zero_size_check(c, n)) return false;

   seq = c.extract_sequence();
   if(seq.size() != n || !zero_size_check(c)) return false;
   c.adopt_sequence(tag, boost::move(seq));
   if(!zero_size_check(c, n)) return false;

   c.adopt_sequence(c.extract_sequence());
   if(!zero_size_check(c, n)) return false;

   //An empty sequence replaces the elements
   sequence_type empty_seq;
   c.adopt_sequence(boost::move(empty_seq));
   return zero_size_check(c);
}

//////////////////////////////////////////
//
//    Node containers: extract and insertion of an empty node
//
//////////////////////////////////////////

template<class Cont>
bool assoc_zero_size_node_ops(Cont &, dtl::false_type)
{  return true;   }

//The hinted insertion of a node returns an iterator or, if
//BOOST_CONTAINER_HINT_NODE_INSERT_RETURNS_INSERT_RETURN_TYPE is defined, an insert_return_type
template<class Iterator>
Iterator zero_size_node_position(const Iterator &, const Iterator &it)
{  return it;   }

template<class Iterator, class InsertReturnType>
Iterator zero_size_node_position(const Iterator &, const InsertReturnType &r)
{  return r.position;   }

template<class Cont>
bool assoc_zero_size_node_ops(Cont &c, dtl::true_type)
{
   typedef typename Cont::key_type  key_type;
   typedef typename Cont::node_type node_type;
   const std::size_t n = c.size();
   const key_type absent(99);
   node_type nh(c.extract(absent));
   if(!nh.empty() || !zero_size_check(c, n)) return false;
   c.insert(boost::move(nh));
   if(!zero_size_check(c, n)) return false;
   node_type nh2;
   return zero_size_node_position(c.end(), c.insert(c.cend(), boost::move(nh2))) == c.end()
      && zero_size_check(c, n);
}

//////////////////////////////////////////
//
//    Search of a key that is not in the container
//
//////////////////////////////////////////

template<class Cont>
bool assoc_zero_size_search(Cont &c)
{
   typedef typename Cont::key_type key_type;
   const key_type absent(99);
   const Cont &cc = c;

   if(c.find(absent)  != c.end()  || c.lower_bound(absent)  != c.end()  || c.upper_bound(absent)  != c.end())
      return false;
   if(cc.find(absent) != cc.end() || cc.lower_bound(absent) != cc.end() || cc.upper_bound(absent) != cc.end())
      return false;
   if(c.equal_range(absent).first   != c.end()  || c.equal_range(absent).second  != c.end())
      return false;
   if(cc.equal_range(absent).first  != cc.end() || cc.equal_range(absent).second != cc.end())
      return false;
   return cc.count(absent) == 0u && !cc.contains(absent);
}

//////////////////////////////////////////
//
//    Operations that copy values
//
//////////////////////////////////////////

template<class Cont, class Elem, class OrderedTag>
bool assoc_zero_size_copyable(OrderedTag, dtl::false_type)
{  return true;   }

template<class Cont, class Elem, class OrderedTag>
bool assoc_zero_size_copyable(OrderedTag tag, dtl::true_type)
{
   const typename Cont::allocator_type a = typename Cont::allocator_type();
   const Cont e;
   {  const Cont c(e);     if(!zero_size_check(c)) return false; }
   {  const Cont c(e, a);  if(!zero_size_check(c)) return false; }
   for(std::size_t n = 0u; n <= 5u; n += 5u){
      Cont c;
      assoc_zero_size_fill<Elem>(c, n);
      c = e;
      if(!zero_size_check(c) || !zero_size_check(e)) return false;
   }
   #if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   const typename Cont::key_compare comp = typename Cont::key_compare();
   const std::initializer_list<typename Cont::value_type> il = std::initializer_list<typename Cont::value_type>();
   {  const Cont c(il);             if(!zero_size_check(c)) return false; }
   {  const Cont c(il, a);          if(!zero_size_check(c)) return false; }
   {  const Cont c(il, comp);       if(!zero_size_check(c)) return false; }
   {  const Cont c(il, comp, a);    if(!zero_size_check(c)) return false; }
   {  const Cont c(tag, il);           if(!zero_size_check(c)) return false; }
   {  const Cont c(tag, il, comp);     if(!zero_size_check(c)) return false; }
   {  const Cont c(tag, il, comp, a);  if(!zero_size_check(c)) return false; }
   for(std::size_t n = 0u; n <= 5u; n += 5u){
      Cont c;
      assoc_zero_size_fill<Elem>(c, n);
      c.insert(il);
      if(!zero_size_check(c, n)) return false;
      c = il;
      if(!zero_size_check(c)) return false;
   }
   #else
   (void)tag;
   #endif
   return true;
}

//////////////////////////////////////////
//
//    Main test
//
//////////////////////////////////////////

//Elem:              the key for sets, dtl::pair<key, mapped> for maps
//OrderedAllocCtor:  the container has the constructor (tag, first, last, alloc)
//tag:               ordered_unique_range or ordered_range
template<class Cont, class Elem, bool OrderedAllocCtor, class OrderedTag>
bool associative_zero_size_test(OrderedTag tag)
{
   typedef typename Cont::key_type        key_type;
   typedef typename Cont::iterator        iterator;
   typedef typename Cont::allocator_type  allocator_type;
   typedef typename Cont::key_compare     key_compare;
   typedef dtl::bool_<assoc_zero_size_has_nth<Cont>::value>       is_flat_t;
   typedef dtl::bool_<assoc_zero_size_has_extract<Cont>::value>   is_node_t;
   typedef dtl::bool_<is_copyable<key_type>::value>               copyable_t;

   Elem arr[1];
   const boost::move_iterator<Elem*> fwd(boost::make_move_iterator(&arr[0]));
   const boost::move_iterator< input_iterator_wrapper<Elem*> > in
      (boost::make_move_iterator(make_input_from_forward_iterator(&arr[0])));
   const allocator_type a = allocator_type();
   const key_compare comp = key_compare();
   const key_type absent(99);

   {  const Cont c;           if(!zero_size_check(c)) return false; }
   {  const Cont c(a);        if(!zero_size_check(c)) return false; }
   {  const Cont c(comp);     if(!zero_size_check(c)) return false; }
   {  const Cont c(comp, a);  if(!zero_size_check(c)) return false; }
   if(!assoc_zero_size_range_ctors<Cont, OrderedAllocCtor>(fwd, tag)) return false;
   if(!assoc_zero_size_range_ctors<Cont, OrderedAllocCtor>(in, tag))  return false;
   {
      Cont c;
      Cont c2(boost::move(c));
      if(!zero_size_check(c) || !zero_size_check(c2)) return false;
      Cont c3(boost::move(c2), a);
      if(!zero_size_check(c2) || !zero_size_check(c3)) return false;
   }

   //Empty containers and containers with elements
   for(std::size_t n = 0u; n <= 5u; n += 5u){
      {
         Cont c;
         assoc_zero_size_fill<Elem>(c, n);
         if(!zero_size_check(c, n)) return false;
         c.insert(fwd, fwd);
         if(!zero_size_check(c, n)) return false;
         c.insert(in, in);
         if(!zero_size_check(c, n)) return false;
         if(!assoc_zero_size_flat_insert(c, fwd, tag, is_flat_t())) return false;
         if(!assoc_zero_size_flat_insert(c, in, tag, is_flat_t()))  return false;
         if(!assoc_zero_size_search(c))               return false;
         if(!assoc_zero_size_node_ops(c, is_node_t())) return false;
         if(!zero_size_capacity_ops(c))               return false;
         if(!assoc_zero_size_flat_ops(c, tag, is_flat_t())) return false;
      }
      {
         Cont c;
         assoc_zero_size_fill<Elem>(c, n);
         if(c.erase(absent) != 0u || !zero_size_check(c, n)) return false;
         iterator it = c.erase(c.cbegin(), c.cbegin());
         if(it != c.begin() || !zero_size_check(c, n)) return false;
         it = c.erase(c.cend(), c.cend());
         if(it != c.end() || !zero_size_check(c, n)) return false;
         it = c.erase(c.cbegin(), c.cend());
         if(it != c.end() || !zero_size_check(c)) return false;
         if(!zero_size_capacity_ops(c) || !assoc_zero_size_search(c)) return false;
      }
      {
         Cont c;
         assoc_zero_size_fill<Elem>(c, n);
         if(erase_if(c, assoc_zero_size_true()) != n || !zero_size_check(c)) return false;
      }
      {
         Cont c;
         assoc_zero_size_fill<Elem>(c, n);
         c.clear();
         if(!zero_size_check(c)) return false;
         //The container is still usable
         assoc_zero_size_fill<Elem>(c, 5u);
         if(!zero_size_check(c, 5u)) return false;
      }
      {
         Cont c, e;
         assoc_zero_size_fill<Elem>(c, n);
         c.swap(e);
         if(!zero_size_check(c) || !zero_size_check(e, n)) return false;
         c.swap(e);
         if(!zero_size_check(c, n) || !zero_size_check(e)) return false;
         if((c == e) != (n == 0u) || (c != e) != (n != 0u)) return false;
         if((e < c) != (n != 0u) || c < e) return false;
      }
      {
         Cont c, e;
         assoc_zero_size_fill<Elem>(c, n);
         c.merge(e);
         if(!zero_size_check(c, n) || !zero_size_check(e)) return false;
         e.merge(c);
         if(!zero_size_check(c) || !zero_size_check(e, n)) return false;
      }
      {
         Cont c, e;
         assoc_zero_size_fill<Elem>(c, n);
         c = boost::move(e);
         if(!zero_size_check(c)) return false;
      }
   }
   return assoc_zero_size_copyable<Cont, Elem>(tag, copyable_t());
}

}  //namespace test{
}  //namespace container {
}  //namespace boost{

#include <boost/container/detail/config_end.hpp>

#endif   //BOOST_CONTAINER_TEST_CONTAINER_ZERO_SIZE_TEST_HPP
