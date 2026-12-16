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

#include <vector>

#include <boost/container/flat_map.hpp>
#include <boost/container/allocator.hpp>
#include <boost/container/detail/container_or_allocator_rebind.hpp>

#include "print_container.hpp"
#include "dummy_test_allocator.hpp"
#include "movable_int.hpp"
#include "flat_map_test.hpp"
#include "propagate_allocator_test.hpp"
#include "allocator_test.hpp"
#include "container_common_tests.hpp"
#include "emplace_test.hpp"
#include "../../intrusive/test/iterator_test.hpp"
#include "iterator_noexcept_utils.hpp"
#include "container_noexcept_utils.hpp"
#include "flat_map_test.hpp"
#include "unqualified_swap_test.hpp"
#include "throwing_utilities.hpp"

#include <map>
#include <utility>


using namespace boost::container;

class recursive_flat_map
{
   public:
   recursive_flat_map(const recursive_flat_map &c)
      : map_(c.map_)
   {}

   recursive_flat_map & operator =(const recursive_flat_map &c)
   {
      map_= c.map_;
      return *this;
   }

   flat_map<recursive_flat_map, recursive_flat_map> map_;
   flat_map<recursive_flat_map, recursive_flat_map>::iterator it_;
   flat_map<recursive_flat_map, recursive_flat_map>::const_iterator cit_;
   flat_map<recursive_flat_map, recursive_flat_map>::reverse_iterator rit_;
   flat_map<recursive_flat_map, recursive_flat_map>::const_reverse_iterator crit_;

   friend bool operator< (const recursive_flat_map &a, const recursive_flat_map &b)
   {  return a.map_ < b.map_;   }
};


class recursive_flat_multimap
{
public:
   recursive_flat_multimap(const recursive_flat_multimap &c)
      : map_(c.map_)
   {}

   recursive_flat_multimap & operator =(const recursive_flat_multimap &c)
   {
      map_= c.map_;
      return *this;
   }
   flat_multimap<recursive_flat_multimap, recursive_flat_multimap> map_;
   flat_multimap<recursive_flat_multimap, recursive_flat_multimap>::iterator it_;
   flat_multimap<recursive_flat_multimap, recursive_flat_multimap>::const_iterator cit_;
   flat_multimap<recursive_flat_multimap, recursive_flat_multimap>::reverse_iterator rit_;
   flat_multimap<recursive_flat_multimap, recursive_flat_multimap>::const_reverse_iterator crit_;

   friend bool operator< (const recursive_flat_multimap &a, const recursive_flat_multimap &b)
   {  return a.map_ < b.map_;   }
};

template<class C>
void test_move()
{
   //Now test move semantics
   C original;
   C move_ctor(boost::move(original));
   C move_assign;
   move_assign = boost::move(move_ctor);
   move_assign.swap(original);
}


namespace boost{
namespace container {
namespace test{

bool constructor_template_auto_deduction_test()
{

#ifndef BOOST_CONTAINER_NO_CXX17_CTAD
   using namespace boost::container;
   const std::size_t NumElements = 100;
   {
      std::map<int, int> int_map;
      for(std::size_t i = 0; i != NumElements; ++i){
         int_map.insert(std::map<int, int>::value_type(static_cast<int>(i), static_cast<int>(i)));
      }
      std::multimap<int, int> int_mmap;
      for (std::size_t i = 0; i != NumElements; ++i) {
         int_mmap.insert(std::multimap<int, int>::value_type(static_cast<int>(i), static_cast<int>(i)));
      }

      typedef std::less<int> comp_int_t;
      typedef std::allocator<std::pair<int, int> > alloc_pair_int_t;

      //range
      {
         auto fmap = flat_map(int_map.begin(), int_map.end());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = flat_multimap(int_mmap.begin(), int_mmap.end());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+comp
      {
         auto fmap = flat_map(int_map.begin(), int_map.end(), comp_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = flat_multimap(int_mmap.begin(), int_mmap.end(), comp_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+comp+alloc
      {
         auto fmap = flat_map(int_map.begin(), int_map.end(), comp_int_t(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = flat_multimap(int_mmap.begin(), int_mmap.end(), comp_int_t(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+alloc
      {
         auto fmap = flat_map(int_map.begin(), int_map.end(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = flat_multimap(int_mmap.begin(), int_mmap.end(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }

      //ordered_unique_range / ordered_range

      //range
      {
         auto fmap = flat_map(ordered_unique_range, int_map.begin(), int_map.end());
         if(!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = flat_multimap(ordered_range, int_mmap.begin(), int_mmap.end());
         if(!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+comp
      {
         auto fmap = flat_map(ordered_unique_range, int_map.begin(), int_map.end(), comp_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = flat_multimap(ordered_range, int_mmap.begin(), int_mmap.end(), comp_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+comp+alloc
      {
         auto fmap = flat_map(ordered_unique_range, int_map.begin(), int_map.end(), comp_int_t(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = flat_multimap(ordered_range, int_mmap.begin(), int_mmap.end(), comp_int_t(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+alloc
      {
         auto fmap = flat_map(ordered_unique_range, int_map.begin(), int_map.end(),alloc_pair_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = flat_multimap(ordered_range, int_mmap.begin(), int_mmap.end(),alloc_pair_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
   }
#endif

   return true;
}

}}}

template<class VoidAllocatorOrContainer, bool Transparent = false>
struct GetMapContainer
{
   template<class ValueType>
   struct apply
   {
      typedef std::pair<ValueType, ValueType> type_t;
      typedef flat_map< ValueType
                 , ValueType
                 , typename dtl::if_c<Transparent, test::less_transparent, std::less<ValueType> >::type
                 , typename boost::container::dtl::container_or_allocator_rebind<VoidAllocatorOrContainer, type_t>::type
                 > map_type;

      typedef flat_multimap< ValueType
                 , ValueType
                 , typename dtl::if_c<Transparent, test::less_transparent, std::less<ValueType> >::type
                 , typename boost::container::dtl::container_or_allocator_rebind<VoidAllocatorOrContainer, type_t>::type
                 > multimap_type;
   };
};

//To test default parameters
template<bool Transparent>
struct GetMapContainer<void, Transparent>
{
   template<class ValueType>
   struct apply
   {
      typedef std::pair<ValueType, ValueType> type_t;
      typedef flat_map< ValueType
         , ValueType
      > map_type;

      typedef flat_multimap< ValueType
         , ValueType
      > multimap_type;
   };
};


struct boost_container_flat_map;
struct boost_container_flat_multimap;

namespace boost { namespace container {   namespace test {

template<>
struct alloc_propagate_base<boost_container_flat_map>
{
   template <class T, class Allocator>
   struct apply
   {
      typedef typename boost::container::allocator_traits<Allocator>::
         template portable_rebind_alloc<std::pair<T, T> >::type TypeAllocator;
      typedef boost::container::flat_map<T, T, std::less<T>, TypeAllocator> type;
   };
};

template<>
struct alloc_propagate_base<boost_container_flat_multimap>
{
   template <class T, class Allocator>
   struct apply
   {
      typedef typename boost::container::allocator_traits<Allocator>::
         template portable_rebind_alloc<std::pair<T, T> >::type TypeAllocator;
      typedef boost::container::flat_multimap<T, T, std::less<T>, TypeAllocator> type;
   };
};

template <class Key, class T, class Compare, class Allocator>
struct get_real_stored_allocator<flat_map<Key, T, Compare, Allocator> >
{
   typedef typename flat_map<Key, T, Compare, Allocator>::impl_stored_allocator_type type;
};

template <class Key, class T, class Compare, class Allocator>
struct get_real_stored_allocator<flat_multimap<Key, T, Compare, Allocator> >
{
   typedef typename flat_multimap<Key, T, Compare, Allocator>::impl_stored_allocator_type type;
};

// An ordered sequence of std:pair is also ordered by std::pair::first.
struct with_lookup_by_first
{
   typedef void is_transparent;
   inline bool operator()(std::pair<int, int> a, std::pair<int, int> b) const
   {
      return a < b;
   }
   inline bool operator()(std::pair<int, int> a, int first) const
   {
      return a.first < first;
   }
   inline bool operator()(int first, std::pair<int, int> b) const
   {
      return first < b.first;
   }
};

bool test_heterogeneous_lookup_by_partial_key()
{
   typedef flat_map<std::pair<int, int>,int, with_lookup_by_first> map_t;

   map_t map1;
   map1[std::pair<int, int>(0, 1)] = 3;
   map1[std::pair<int, int>(0, 2)] = 3;

   std::pair<map_t::iterator, map_t::iterator> const first_0_range = map1.equal_range(0);

   if(2 != (first_0_range.second - first_0_range.first))
      return false;

   if(2 != map1.count(0))
      return false;
   return true;
}

//try_emplace and operator[] with a sequence whose allocator does not understand
//Boost.Container construction tags (try_emplace_t)
bool test_try_emplace_std_sequence()
{
   //Old GCCs have problems (compiler bugs) with std::vector and flat_xxx
   #if defined(BOOST_CONTAINER_STD_PAIR_IS_MOVABLE) && (!defined(BOOST_GCC) || (BOOST_GCC >= 50000))
   typedef flat_map<int, int, std::less<int>, std::vector<std::pair<int, int> > > map_t;
   map_t m;
   m[3] = 30;
   if(m[1] != 0)
      return false;
   std::pair<map_t::iterator, bool> r = m.try_emplace(2, 20);
   if(!r.second || r.first->second != 20)
      return false;
   r = m.try_emplace(2, 200);
   if(r.second || r.first->second != 20)
      return false;
   map_t::iterator it = m.try_emplace(m.end(), 4, 40);
   if(it->first != 4 || it->second != 40)
      return false;
   it = m.try_emplace(m.begin(), 0);
   if(it->first != 0 || it->second != 0)
      return false;
   const int expected_keys[]   = { 0, 1, 2, 3, 4 };
   const int expected_values[] = { 0, 0, 20, 30, 40 };
   if(m.size() != 5u)
      return false;
   for(std::size_t i = 0; i != 5u; ++i){
      if(m.nth(i)->first != expected_keys[i] || m.nth(i)->second != expected_values[i])
         return false;
   }
   #endif
   return true;
}

}}}   //namespace boost::container::test

bool test_unqualified_swap()
{
   namespace us = boost_container_test_unqualified_swap;
   {  typedef boost::container::flat_map<int, int> cont;
      cont a;  a.insert(cont::value_type(1, 10));  a.insert(cont::value_type(2, 20));
      cont b;  b.insert(cont::value_type(7, 70));  b.insert(cont::value_type(8, 80));
      if(!us::test_unqualified_swap(a, b))
         return false;
   }
   {  typedef boost::container::flat_multimap<int, int> cont;
      cont a;  a.insert(cont::value_type(1, 10));  a.insert(cont::value_type(2, 20));
      cont b;  b.insert(cont::value_type(7, 70));  b.insert(cont::value_type(8, 80));
      if(!us::test_unqualified_swap(a, b))
         return false;
   }
   return true;
}

//The operations of the iterators cannot throw
#if !defined(BOOST_NO_CXX11_NOEXCEPT)
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::random_access_container_iterators_are_nothrow
   < boost::container::flat_map<int, int> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::random_access_container_iterators_are_nothrow
   < boost::container::flat_multimap<int, int> >::value));
#endif   //#if !defined(BOOST_NO_CXX11_NOEXCEPT)

//The operations that do not allocate memory cannot throw. erase cannot throw
//if the move assignment of the element cannot throw
#if !defined(BOOST_NO_CXX11_NOEXCEPT)
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::reversible_container_ops_are_nothrow
   < boost::container::flat_map<int, int> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::reversible_container_ops_are_nothrow
   < boost::container::flat_multimap<int, int> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::container_erase_is_nothrow
   < boost::container::flat_map<int, int> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::container_erase_is_nothrow
   < boost::container::flat_multimap<int, int> >::value));
#endif   //#if !defined(BOOST_NO_CXX11_NOEXCEPT)

#if !defined(BOOST_NO_CXX11_NOEXCEPT) && !defined(BOOST_NO_CXX11_RVALUE_REFERENCES)

//A sequence with a move constructor that is not noexcept
template<class T>
class throwing_move_vector
   : public boost::container::vector<T>
{
   typedef boost::container::vector<T> base_t;

   public:
   throwing_move_vector()
   {}

   throwing_move_vector(const throwing_move_vector &x)
      : base_t(x)
   {}

   throwing_move_vector(throwing_move_vector &&x) noexcept(false)
      : base_t(boost::move(static_cast<base_t&>(x)))
   {}

   throwing_move_vector& operator=(const throwing_move_vector &x)
   {  base_t::operator=(x); return *this;  }

   throwing_move_vector& operator=(throwing_move_vector &&x)
   {  base_t::operator=(boost::move(static_cast<base_t&>(x))); return *this;  }
};

//extract_sequence cannot throw if the move constructor of the sequence cannot throw
typedef boost::container::flat_map<int, int, std::less<int>, throwing_move_vector<std::pair<int, int> > >       throwing_flat_map_t;
typedef boost::container::flat_multimap<int, int, std::less<int>, throwing_move_vector<std::pair<int, int> > >  throwing_flat_multimap_t;
BOOST_CONTAINER_STATIC_ASSERT((  noexcept(boost::move_detail::declval<boost::container::flat_map<int, int>&>().extract_sequence()) ));
BOOST_CONTAINER_STATIC_ASSERT((  noexcept(boost::move_detail::declval<boost::container::flat_multimap<int, int>&>().extract_sequence()) ));
BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(boost::move_detail::declval<throwing_flat_map_t&>().extract_sequence()) ));
BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(boost::move_detail::declval<throwing_flat_multimap_t&>().extract_sequence()) ));

#endif

//key_comp and value_comp can throw only if the copy of the comparator can throw
#if !defined(BOOST_NO_CXX11_NOEXCEPT)
typedef boost::container::flat_map<int, int> plain_flat_map_t;
typedef boost::container::flat_map<int, int, boost::container::test::copy_assign_counting_less<int> > copy_less_flat_map_t;
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(boost::move_detail::declval<const plain_flat_map_t&>().key_comp()) ));
BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(boost::move_detail::declval<const copy_less_flat_map_t&>().key_comp()) ));
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(boost::move_detail::declval<const plain_flat_map_t&>().value_comp()) ));
BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(boost::move_detail::declval<const copy_less_flat_map_t&>().value_comp()) ));
#endif

//The deduction guides with a trailing argument that is a comparator or an allocator
#ifndef BOOST_CONTAINER_NO_CXX17_CTAD
namespace ctad_types_test {

using boost::container::dtl::is_same;
typedef std::pair<int, long>* it_t;
typedef std::greater<int> comp_t;
typedef std::allocator<std::pair<int, long> > alloc_t;
typedef boost::container::new_allocator<std::pair<int, long> > def_alloc_t;

BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::flat_map(it_t(), it_t(), comp_t()))
   , boost::container::flat_map<int, long, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::flat_map(it_t(), it_t(), alloc_t()))
   , boost::container::flat_map<int, long, std::less<int>, alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::flat_map(boost::container::ordered_unique_range, it_t(), it_t(), comp_t()))
   , boost::container::flat_map<int, long, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::flat_map(boost::container::ordered_unique_range, it_t(), it_t(), alloc_t()))
   , boost::container::flat_map<int, long, std::less<int>, alloc_t> >::value));

BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::flat_multimap(it_t(), it_t(), comp_t()))
   , boost::container::flat_multimap<int, long, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::flat_multimap(it_t(), it_t(), alloc_t()))
   , boost::container::flat_multimap<int, long, std::less<int>, alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::flat_multimap(boost::container::ordered_range, it_t(), it_t(), comp_t()))
   , boost::container::flat_multimap<int, long, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::flat_multimap(boost::container::ordered_range, it_t(), it_t(), alloc_t()))
   , boost::container::flat_multimap<int, long, std::less<int>, alloc_t> >::value));

}  //namespace ctad_types_test {
#endif

int main()
{
   if(!test_unqualified_swap())
      return 1;

   using namespace boost::container::test;

   //Allocator argument container
   {
      flat_map<int, int> map_((flat_map<int, int>::allocator_type()));
      flat_multimap<int, int> multimap_((flat_multimap<int, int>::allocator_type()));
   }
   //Now test move semantics
   {
      test_move<flat_map<recursive_flat_map, recursive_flat_map> >();
      test_move<flat_multimap<recursive_flat_multimap, recursive_flat_multimap> >();
   }
   //Now test nth/index_of
   {
      flat_map<int, int> map;
      flat_multimap<int, int> mmap;

      map.insert(std::pair<int, int>(0, 0));
      map.insert(std::pair<int, int>(1, 0));
      map.insert(std::pair<int, int>(2, 0));
      mmap.insert(std::pair<int, int>(0, 0));
      mmap.insert(std::pair<int, int>(1, 0));
      mmap.insert(std::pair<int, int>(2, 0));
      if(!boost::container::test::test_nth_index_of(map))
         return 1;
      if(!boost::container::test::test_nth_index_of(mmap))
         return 1;
   }

   ////////////////////////////////////
   //    Constructor Template Auto Deduction test
   ////////////////////////////////////
   if(!constructor_template_auto_deduction_test()){
      return 1;
   }

   if (!test::test_heterogeneous_lookup
         < flat_map<int, char, less_transparent>
         , flat_multimap<int, char, less_transparent>
         >())
      return 1;

   if (!test::test_heterogeneous_insert
         < flat_map<test::movable_int, char, less_transparent>
         >())
      return 1;

   if (!test_heterogeneous_lookup_by_partial_key())
      return 1;

   if (!test_try_emplace_std_sequence())
      return 1;

   if (!test::test_comparator_operations< flat_map<int, int>, flat_multimap<int, int> >())
      return 1;

   if (!test::test_function_pointer_comparator
         < flat_map<int, int, bool(*)(int, int)>
         , flat_multimap<int, int, bool(*)(int, int)>
         >())
      return 1;

   ////////////////////////////////////
   //    Void value_type allocator
   ////////////////////////////////////
   if(!test::test_void_allocator
         < flat_map<int, int, std::less<int>, new_allocator<void> >
         , new_allocator< std::pair<int, int> > >()) {
      std::cerr << "test_void_allocator flat_map failed" << std::endl;
      return 1;
   }

   ////////////////////////////////////
   //    Testing allocator implementations
   ////////////////////////////////////
   {
      typedef std::map<int, int>                                     MyStdMap;
      typedef std::multimap<int, int>                                MyStdMultiMap;

      if (0 != test::flat_map_test
         < GetMapContainer<void>::apply<int>::map_type
         , MyStdMap
         , GetMapContainer<void>::apply<int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in flat_map_test<std::allocator<void> >" << std::endl;
         return 1;
      }

      if (0 != test::flat_map_test
         < GetMapContainer<std::allocator<void> >::apply<int>::map_type
         , MyStdMap
         , GetMapContainer<std::allocator<void> >::apply<int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in flat_map_test<std::allocator<void> >" << std::endl;
         return 1;
      }

      if (0 != test::flat_map_test
         < GetMapContainer<new_allocator<void> >::apply<int>::map_type
         , MyStdMap
         , GetMapContainer<new_allocator<void> >::apply<int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in flat_map_test<new_allocator<void> >" << std::endl;
         return 1;
      }

      if (0 != test::flat_map_test
         < GetMapContainer<new_allocator<void> >::apply<test::movable_int>::map_type
         , MyStdMap
         , GetMapContainer<new_allocator<void> >::apply<test::movable_int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in flat_map_test<new_allocator<void> >" << std::endl;
         return 1;
      }

      if (0 != test::flat_map_test
         < GetMapContainer<new_allocator<void> >::apply<test::copyable_int>::map_type
         , MyStdMap
         , GetMapContainer<new_allocator<void> >::apply<test::copyable_int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in flat_map_test<new_allocator<void> >" << std::endl;
         return 1;
      }

      if (0 != test::flat_map_test
         < GetMapContainer<new_allocator<void> >::apply<test::movable_and_copyable_int>::map_type
         , MyStdMap
         , GetMapContainer<new_allocator<void> >::apply<test::movable_and_copyable_int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in flat_map_test<new_allocator<void> >" << std::endl;
         return 1;
      }

      if (0 != test::flat_map_test
         < GetMapContainer<new_allocator<void>, true>::apply<test::movable_and_copyable_int>::map_type
         , MyStdMap
         , GetMapContainer<new_allocator<void>, true>::apply<test::movable_and_copyable_int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in flat_map_test<new_allocator<void>, transparent >" << std::endl;
         return 1;
      }
   }

   if(!boost::container::test::test_map_support_for_initialization_list_for<flat_map<int, int> >())
      return 1;

   if (!boost::container::test::test_map_support_for_initialization_list_for<flat_multimap<int, int> >())
      return 1;

   ////////////////////////////////////
   //    Emplace testing
   ////////////////////////////////////
   const test::EmplaceOptions MapOptions = (test::EmplaceOptions)(test::EMPLACE_HINT_PAIR | test::EMPLACE_ASSOC_PAIR);

   if(!boost::container::test::test_emplace<flat_map<test::EmplaceInt, test::EmplaceInt>, MapOptions>())
      return 1;
   if(!boost::container::test::test_emplace<flat_multimap<test::EmplaceInt, test::EmplaceInt>, MapOptions>())
      return 1;

   ////////////////////////////////////
   //    Allocator propagation testing
   ////////////////////////////////////
   if(!boost::container::test::test_propagate_allocator<boost_container_flat_map>())
      return 1;

   if(!boost::container::test::test_propagate_allocator<boost_container_flat_multimap>())
      return 1;

   ////////////////////////////////////
   //    Iterator testing
   ////////////////////////////////////
   {
      typedef boost::container::flat_map<int, int> cont_int;
      cont_int a; a.insert(cont_int::value_type(0, 9)); a.insert(cont_int::value_type(1, 9)); a.insert(cont_int::value_type(2, 9));
      boost::intrusive::test::test_iterator_random< cont_int >(a);
      if(boost::report_errors() != 0) {
         return 1;
      }
   }
   {
      typedef boost::container::flat_multimap<int, int> cont_int;
      cont_int a; a.insert(cont_int::value_type(0, 9)); a.insert(cont_int::value_type(1, 9)); a.insert(cont_int::value_type(2, 9));
      boost::intrusive::test::test_iterator_random< cont_int >(a);
      if(boost::report_errors() != 0) {
         return 1;
      }
   }

   ////////////////////////////////////
   //    has_trivial_destructor_after_move testing
   ////////////////////////////////////
   {
      typedef boost::container::dtl::pair<int, int> value_t;
      typedef boost::container::dtl::select1st<int> key_of_value_t;
      // flat_map, default
      {
         typedef boost::container::new_allocator<value_t> alloc_or_cont_t;
         typedef boost::container::flat_map<int, int> cont;
         typedef boost::container::dtl::flat_tree<value_t, key_of_value_t, std::less<int>, alloc_or_cont_t> tree;
         BOOST_CONTAINER_STATIC_ASSERT_MSG( boost::has_trivial_destructor_after_move<cont>::value ==
                                  boost::has_trivial_destructor_after_move<tree>::value
                                , "has_trivial_destructor_after_move(flat_map, default) test failed");
      }
      // flat_map, vector
      {
         typedef boost::container::vector<value_t> alloc_or_cont_t;
         typedef boost::container::flat_map<int, int, std::less<int>, alloc_or_cont_t> cont;
         typedef boost::container::dtl::flat_tree<value_t, key_of_value_t, std::less<int>, alloc_or_cont_t> tree;
         BOOST_CONTAINER_STATIC_ASSERT_MSG( boost::has_trivial_destructor_after_move<cont>::value ==
                                  boost::has_trivial_destructor_after_move<tree>::value
                                , "has_trivial_destructor_after_move(flat_map, vector) test failed");
      }
      //Old GCCs have problems (compiler bugs) with std::vector and flat_xxx
      #if !defined(BOOST_GCC) || (BOOST_GCC >= 50000)
      // flat_map, std::vector
      {
         typedef std::vector<value_t> alloc_or_cont_t;
         typedef boost::container::flat_map<int, int, std::less<int>, alloc_or_cont_t> cont;
         typedef boost::container::dtl::flat_tree<value_t, key_of_value_t, std::less<int>, alloc_or_cont_t> tree;
         BOOST_CONTAINER_STATIC_ASSERT_MSG( boost::has_trivial_destructor_after_move<cont>::value ==
                                  boost::has_trivial_destructor_after_move<tree>::value
                                , "has_trivial_destructor_after_move(flat_map, std::vector) test failed");
      }
      #endif
      // flat_multimap, default
      {
         typedef boost::container::new_allocator<value_t> alloc_or_cont_t;
         typedef boost::container::flat_multimap<int, int> cont;
         typedef boost::container::dtl::flat_tree<value_t, key_of_value_t, std::less<int>, alloc_or_cont_t> tree;
         BOOST_CONTAINER_STATIC_ASSERT_MSG( boost::has_trivial_destructor_after_move<cont>::value ==
                                  boost::has_trivial_destructor_after_move<tree>::value
                                , "has_trivial_destructor_after_move(flat_multimap, default) test failed");
      }
      // flat_multimap, vector
      {
         typedef boost::container::vector<value_t> alloc_or_cont_t;
         typedef boost::container::flat_multimap<int, int, std::less<int>, alloc_or_cont_t> cont;
         typedef boost::container::dtl::flat_tree<value_t, key_of_value_t, std::less<int>, alloc_or_cont_t> tree;
         BOOST_CONTAINER_STATIC_ASSERT_MSG( boost::has_trivial_destructor_after_move<cont>::value ==
                                  boost::has_trivial_destructor_after_move<tree>::value
                                , "has_trivial_destructor_after_move(flat_multimap, vector) test failed");
      }
      //Old GCCs have problems (compiler bugs) with std::vector and flat_xxx
      #if !defined(BOOST_GCC) || (BOOST_GCC >= 50000)
      // flat_multimap, std::vector
      {
         typedef std::vector<value_t> alloc_or_cont_t;
         typedef boost::container::flat_multimap<int, int, std::less<int>, alloc_or_cont_t> cont;
         typedef boost::container::dtl::flat_tree<value_t, key_of_value_t, std::less<int>, alloc_or_cont_t> tree;
         BOOST_CONTAINER_STATIC_ASSERT_MSG (boost::has_trivial_destructor_after_move<cont>::value ==
                                  boost::has_trivial_destructor_after_move<tree>::value
                                 , "has_trivial_destructor_after_move(flat_multimap, std::vector) test failed");
      }
      #endif
   }

   return 0;
}
