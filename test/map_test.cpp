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

#include <boost/container/map.hpp>
#include <boost/container/adaptive_pool.hpp>

#include <map>
#include <vector>
#include <string>
#include <iostream>

#include "print_container.hpp"
#include "movable_int.hpp"
#include "dummy_test_allocator.hpp"
#include "map_test.hpp"
#include "propagate_allocator_test.hpp"
#include "allocator_test.hpp"
#include "emplace_test.hpp"
#include "../../intrusive/test/iterator_test.hpp"
#include "iterator_noexcept_utils.hpp"
#include "container_noexcept_utils.hpp"
#include "throwing_utilities.hpp"
#include "unqualified_swap_test.hpp"
#include "propagation_test_allocator.hpp"

using namespace boost::container;

typedef std::pair<const test::movable_and_copyable_int, test::movable_and_copyable_int> pair_t;

class recursive_map
{
   public:
   recursive_map()
   {}

   recursive_map(const recursive_map &x)
      : map_(x.map_)
   {}

   recursive_map & operator=(const recursive_map &x)
   {  map_ = x.map_; return *this;  }

   map<recursive_map, recursive_map> map_;
   map<recursive_map, recursive_map>::iterator it_;
   map<recursive_map, recursive_map>::const_iterator cit_;
   map<recursive_map, recursive_map>::reverse_iterator rit_;
   map<recursive_map, recursive_map>::const_reverse_iterator crit_;

   friend bool operator< (const recursive_map &a, const recursive_map &b)
   {  return a.map_ < b.map_;   }
};

class recursive_multimap
{
   public:
   recursive_multimap()
   {}

   recursive_multimap(const recursive_multimap &x)
      : multimap_(x.multimap_)
   {}

   recursive_multimap & operator=(const recursive_multimap &x)
   {  multimap_ = x.multimap_; return *this;  }

   multimap<recursive_multimap, recursive_multimap> multimap_;
   multimap<recursive_multimap, recursive_multimap>::iterator it_;
   multimap<recursive_multimap, recursive_multimap>::const_iterator cit_;
   multimap<recursive_multimap, recursive_multimap>::reverse_iterator rit_;
   multimap<recursive_multimap, recursive_multimap>::const_reverse_iterator crit_;

   friend bool operator< (const recursive_multimap &a, const recursive_multimap &b)
   {  return a.multimap_ < b.multimap_;   }
};

template<class C>
void test_move()
{
   //Now test move semantics
   C original;
   original.emplace();
   C move_ctor(boost::move(original));
   C move_assign;
   move_assign.emplace();
   move_assign = boost::move(move_ctor);
   move_assign.swap(original);
}

bool node_type_test()
{
   using namespace boost::container;
   {
      typedef map<test::movable_int, test::movable_int> map_type;
      map_type src;
      {
         test::movable_int mv_1(1), mv_2(2), mv_3(3), mv_11(11), mv_12(12), mv_13(13);
         src.try_emplace(boost::move(mv_1), boost::move(mv_11)); 
         src.try_emplace(boost::move(mv_2), boost::move(mv_12)); 
         src.try_emplace(boost::move(mv_3), boost::move(mv_13)); 
      }
      if(src.size() != 3)
         return false;

      map_type dst;
      {
         test::movable_int mv_3(3), mv_33(33);
         dst.try_emplace(boost::move(mv_3), boost::move(mv_33)); 
      }

      if(dst.size() != 1)
         return false;

      const test::movable_int mv_1(1);
      const test::movable_int mv_2(2);
      const test::movable_int mv_3(3);
      const test::movable_int mv_33(33);
      const test::movable_int mv_13(13);
      map_type::insert_return_type r;

      r = dst.insert(src.extract(mv_33)); // Key version, try to insert empty node
      if(! (r.position == dst.end() && r.inserted == false && r.node.empty()) )
         return false;
      r = dst.insert(src.extract(src.find(mv_1))); // Iterator version, successful
      if(! (r.position == dst.find(mv_1) && r.inserted == true && r.node.empty()) )
         return false;
      #if defined(BOOST_CONTAINER_HINT_NODE_INSERT_RETURNS_INSERT_RETURN_TYPE)
      r = dst.insert(dst.begin(), src.extract(mv_2)); // Hint version, successful
      if(! (r.position == dst.find(mv_2) && r.inserted == true && r.node.empty()) )
         return false;
      #else
      map_type::iterator it = dst.insert(dst.begin(), src.extract(mv_2)); // Hint version, successful
      if(! (it == dst.find(mv_2)) )
         return false;
      #endif
      r = dst.insert(src.extract(mv_3)); // Key type version, unsuccessful

      if(!src.empty())
         return false;
      if(dst.size() != 3)
         return false;
      if(! (r.position == dst.find(mv_3) && r.inserted == false && r.node.key() == mv_3 && r.node.mapped() == mv_13) )
         return false;
   }

   {
      typedef multimap<test::movable_int, test::movable_int> multimap_type;
      multimap_type src;
      {
         test::movable_int mv_1(1), mv_2(2), mv_3(3), mv_3bis(3), mv_11(11), mv_12(12), mv_13(13), mv_23(23);
         src.emplace(boost::move(mv_1), boost::move(mv_11));
         src.emplace(boost::move(mv_2), boost::move(mv_12));
         src.emplace(boost::move(mv_3), boost::move(mv_13));
         src.emplace_hint(src.begin(), boost::move(mv_3bis), boost::move(mv_23));
      }
      if(src.size() != 4)
         return false;

      multimap_type dst;
      {
         test::movable_int mv_3(3), mv_33(33);
         dst.emplace(boost::move(mv_3), boost::move(mv_33)); 
      }

      if(dst.size() != 1)
         return false;

      const test::movable_int mv_1(1);
      const test::movable_int mv_2(2);
      const test::movable_int mv_3(3);
      const test::movable_int mv_4(4);
      const test::movable_int mv_33(33);
      const test::movable_int mv_13(13);
      const test::movable_int mv_23(23);
      multimap_type::iterator r;

      multimap_type::node_type nt(src.extract(mv_3));
      r = dst.insert(dst.begin(), boost::move(nt));
      if(! (r->first == mv_3 && r->second == mv_23 && dst.find(mv_3) == r && nt.empty()) )
         return false;

      nt = src.extract(src.find(mv_1));
      r = dst.insert(boost::move(nt)); // Iterator version, successful
      if(! (r->first == mv_1 && nt.empty()) )
         return false;

      nt = src.extract(mv_2);
      r = dst.insert(boost::move(nt)); // Key type version, successful
      if(! (r->first == mv_2 && nt.empty()) )
         return false;

      r = dst.insert(src.extract(mv_3)); // Key type version, successful
      if(! (r->first == mv_3 && r->second == mv_13 && r == --multimap_type::iterator(dst.upper_bound(mv_3)) && nt.empty()) )
         return false;

      r = dst.insert(src.extract(mv_4)); // Key type version, unsuccessful
      if(! (r == dst.end()) )
         return false;

      if(!src.empty())
         return false;
      if(dst.size() != 5)
         return false;
   }
   {
      typedef map<test::movable_int, char, test::less_transparent> map_t;
      typedef multimap<test::movable_int, char, test::less_transparent> mmap_t;

      map_t map1;
      mmap_t mmap1;

      //extract
      map1.try_emplace(1, 'a');
      mmap1.emplace(1, 'a');
      mmap1.emplace(1, 'b');

      if (!map1.extract(1))
         return false;
      if (map1.extract(1))
         return false;

      if (!mmap1.extract(1))
         return false;
      if (!mmap1.extract(1))
         return false;
      if (mmap1.extract(1))
         return false;
   }

   return true;
}

template<class VoidAllocator, boost::container::tree_type_enum tree_type_value, bool Transparent = false>
struct GetAllocatorMap
{
   template<class ValueType>
   struct apply
   {
      typedef map< ValueType
                 , ValueType
                 , typename dtl::if_c<Transparent, test::less_transparent, std::less<ValueType> >::type
                 , typename allocator_traits<VoidAllocator>
                    ::template portable_rebind_alloc< std::pair<const ValueType, ValueType> >::type
                  , typename boost::container::tree_assoc_options
                        < boost::container::tree_type<tree_type_value>
                        >::type
                 > map_type;

      typedef multimap< ValueType
                 , ValueType
                 , typename dtl::if_c<Transparent, test::less_transparent, std::less<ValueType> >::type
                 , typename allocator_traits<VoidAllocator>
                    ::template portable_rebind_alloc< std::pair<const ValueType, ValueType> >::type
                  , typename boost::container::tree_assoc_options
                        < boost::container::tree_type<tree_type_value>
                        >::type
                 > multimap_type;
   };
};

struct boost_container_map;
struct boost_container_multimap;

namespace boost { namespace container {   namespace test {

template<>
struct alloc_propagate_base<boost_container_map>
{
   template <class T, class Allocator>
   struct apply
   {
      typedef typename boost::container::allocator_traits<Allocator>::
         template portable_rebind_alloc<std::pair<const T, T> >::type TypeAllocator;
      typedef boost::container::map<T, T, std::less<T>, TypeAllocator> type;
   };
};

template<>
struct alloc_propagate_base<boost_container_multimap>
{
   template <class T, class Allocator>
   struct apply
   {
      typedef typename boost::container::allocator_traits<Allocator>::
         template portable_rebind_alloc<std::pair<const T, T> >::type TypeAllocator;
      typedef boost::container::multimap<T, T, std::less<T>, TypeAllocator> type;
   };
};

void test_merge_from_different_comparison()
{
   map<int, int> map1;
   map<int, int, std::greater<int> > map2;
   map1.merge(map2);
}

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
      typedef std::allocator<std::pair<const int, int> > alloc_pair_int_t;

      //range
      {
         auto fmap = map(int_map.begin(), int_map.end());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = multimap(int_mmap.begin(), int_mmap.end());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+comp
      {
         auto fmap = map(int_map.begin(), int_map.end(), comp_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = multimap(int_mmap.begin(), int_mmap.end(), comp_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+comp+alloc
      {
         auto fmap = map(int_map.begin(), int_map.end(), comp_int_t(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = multimap(int_mmap.begin(), int_mmap.end(), comp_int_t(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+alloc
      {
         auto fmap = map(int_map.begin(), int_map.end(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = multimap(int_mmap.begin(), int_mmap.end(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }

      //ordered_unique_range / ordered_range

      //range
      {
         auto fmap = map(ordered_unique_range, int_map.begin(), int_map.end());
         if(!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = multimap(ordered_range, int_mmap.begin(), int_mmap.end());
         if(!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+comp
      {
         auto fmap = map(ordered_unique_range, int_map.begin(), int_map.end(), comp_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = multimap(ordered_range, int_mmap.begin(), int_mmap.end(), comp_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+comp+alloc
      {
         auto fmap = map(ordered_unique_range, int_map.begin(), int_map.end(), comp_int_t(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = multimap(ordered_range, int_mmap.begin(), int_mmap.end(), comp_int_t(), alloc_pair_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
      //range+alloc
      {
         auto fmap = map(ordered_unique_range, int_map.begin(), int_map.end(),alloc_pair_int_t());
         if (!CheckEqualContainers(int_map, fmap))
            return false;
         auto fmmap = multimap(ordered_range, int_mmap.begin(), int_mmap.end(),alloc_pair_int_t());
         if (!CheckEqualContainers(int_mmap, fmmap))
            return false;
      }
   }
#endif

   return true;
}

}}}   //namespace boost::container::test

//Test the expected sizeof()
BOOST_CONTAINER_STATIC_ASSERT_MSG(4*sizeof(void*) == sizeof(map<int, int>), "sizeof has an unexpected value");
BOOST_CONTAINER_STATIC_ASSERT_MSG(4*sizeof(void*) == sizeof(multimap<int, int>), "sizeof has an unexpected value");

bool test_unqualified_swap()
{
   namespace us = boost_container_test_unqualified_swap;
   {  typedef boost::container::map<int, int> cont;
      cont a;  a.insert(cont::value_type(1, 10));  a.insert(cont::value_type(2, 20));
      cont b;  b.insert(cont::value_type(7, 70));  b.insert(cont::value_type(8, 80));
      if(!us::test_unqualified_swap(a, b))
         return false;
   }
   {  typedef boost::container::multimap<int, int> cont;
      cont a;  a.insert(cont::value_type(1, 10));  a.insert(cont::value_type(2, 20));
      cont b;  b.insert(cont::value_type(7, 70));  b.insert(cont::value_type(8, 80));
      if(!us::test_unqualified_swap(a, b))
         return false;
   }
   return true;
}

//A key type that can only be explicitly constructed from int
struct explicit_int_key
{
   int v;
   explicit explicit_int_key(int x) : v(x) {}
   friend bool operator<(const explicit_int_key &a, const explicit_int_key &b)
   {  return a.v < b.v;  }
};

//The range constructor and range insert of unique maps accept pairs
//whose first member is only convertible to the key type
bool test_range_of_convertible_pairs()
{
   {
      std::vector<std::pair<const char*, int> > v;
      v.push_back(std::pair<const char*, int>("b", 2));
      v.push_back(std::pair<const char*, int>("a", 1));
      v.push_back(std::pair<const char*, int>("b", 3));
      typedef map<std::string, int> map_t;
      map_t m(v.begin(), v.end());
      if(m.size() != 2u || m["a"] != 1 || m["b"] != 2)
         return false;
      map_t m2;
      m2.insert(v.begin(), v.end());
      m2.insert(v.begin(), v.end());
      if(m2 != m)
         return false;
   }
   {
      std::vector<std::pair<int, int> > v;
      v.push_back(std::pair<int, int>(2, 2));
      v.push_back(std::pair<int, int>(1, 1));
      v.push_back(std::pair<int, int>(2, 3));
      typedef map<explicit_int_key, int> map_t;
      map_t m(v.begin(), v.end());
      if(m.size() != 2u || m.begin()->first.v != 1 || m.rbegin()->second != 2)
         return false;
      map_t m2;
      m2.insert(v.begin(), v.end());
      if(m2.size() != 2u || m2.begin()->first.v != 1 || m2.rbegin()->second != 2)
         return false;
   }
   return true;
}


//The hint version returns an iterator and, if the insertion fails, nh keeps the node.
//With BOOST_CONTAINER_HINT_NODE_INSERT_RETURNS_INSERT_RETURN_TYPE it returns
//insert_return_type and, if the insertion fails, the node moves to its node member.
bool test_node_type_hint_insert()
{
   typedef boost::container::map<int, int> map_type;
   map_type dst, src;
   dst.emplace(1, 10);
   dst.emplace(2, 20);
   src.emplace(2, 99);
   src.emplace(3, 30);

   #if defined(BOOST_CONTAINER_HINT_NODE_INSERT_RETURNS_INSERT_RETURN_TYPE)
   map_type::insert_return_type r = dst.insert(dst.begin(), map_type::node_type());
   if(r.position != dst.end() || r.inserted || !r.node.empty() || dst.size() != 2)
      return false;

   r = dst.insert(dst.end(), src.extract(3));
   if(r.position != dst.find(3) || !r.inserted || !r.node.empty() || dst.size() != 3)
      return false;

   r = dst.insert(dst.end(), src.extract(2));
   if(r.position != dst.find(2) || r.inserted || r.position->second != 20 || dst.size() != 3)
      return false;
   if(r.node.empty() || r.node.key() != 2 || r.node.mapped() != 99)
      return false;
   return true;
   #else
   map_type::node_type empty_nh;
   map_type::iterator it = dst.insert(dst.begin(), boost::move(empty_nh));
   if(it != dst.end() || dst.size() != 2)
      return false;

   map_type::node_type nh = src.extract(3);
   it = dst.insert(dst.end(), boost::move(nh));
   if(it != dst.find(3) || it->second != 30 || dst.size() != 3)
      return false;
   if(!nh.empty())
      return false;

   nh = src.extract(2);
   it = dst.insert(dst.end(), boost::move(nh));
   if(it != dst.find(2) || it->second != 20 || dst.size() != 3)
      return false;
   #if !defined(BOOST_NO_CXX11_RVALUE_REFERENCES)
   //Without rvalue references nh is passed by value, so it is always moved
   if(nh.empty() || nh.key() != 2 || nh.mapped() != 99)
      return false;
   #endif
   return true;
   #endif
}

//The operations of the iterators cannot throw
#if !defined(BOOST_NO_CXX11_NOEXCEPT)
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::bidirectional_container_iterators_are_nothrow
   < boost::container::map<int, int> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::bidirectional_container_iterators_are_nothrow
   < boost::container::multimap<int, int> >::value));

//The accessors, clear, erase and extract cannot throw, also with a comparator
//whose copy can throw
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::tree_container_ops_are_nothrow
   < boost::container::map<int, int> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::tree_container_ops_are_nothrow
   < boost::container::multimap<int, int> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::tree_container_ops_are_nothrow
   < boost::container::map<int, int, boost::container::test::copy_assign_counting_less<int> > >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::tree_container_ops_are_nothrow
   < boost::container::multimap<int, int, boost::container::test::copy_assign_counting_less<int> > >::value));

//swap cannot throw, also with an allocator that is not propagated on swap and is not always equal
typedef boost::container::map<int, int, std::less<int>, propagation_test_allocator<std::pair<const int, int>, 0> > nonpropagating_map_t;
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(boost::move_detail::declval<nonpropagating_map_t&>().swap(boost::move_detail::declval<nonpropagating_map_t&>())) ));
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(swap(boost::move_detail::declval<nonpropagating_map_t&>(), boost::move_detail::declval<nonpropagating_map_t&>())) ));
#endif

//key_comp and value_comp can throw only if the copy of the comparator can throw
#if !defined(BOOST_NO_CXX11_NOEXCEPT)
typedef boost::container::map<int, int> plain_map_t;
typedef boost::container::map<int, int, boost::container::test::copy_assign_counting_less<int> > copy_less_map_t;
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(boost::move_detail::declval<const plain_map_t&>().key_comp()) ));
BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(boost::move_detail::declval<const copy_less_map_t&>().key_comp()) ));
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(boost::move_detail::declval<const plain_map_t&>().value_comp()) ));
BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(boost::move_detail::declval<const copy_less_map_t&>().value_comp()) ));
#endif

//The deduction guides with a trailing argument that is a comparator or an allocator
#ifndef BOOST_CONTAINER_NO_CXX17_CTAD
namespace ctad_types_test {

using boost::container::dtl::is_same;
typedef std::pair<int, long>* it_t;
typedef std::greater<int> comp_t;
typedef std::allocator<std::pair<const int, long> > alloc_t;
typedef boost::container::new_allocator<std::pair<const int, long> > def_alloc_t;

BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::map(it_t(), it_t(), comp_t()))
   , boost::container::map<int, long, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::map(it_t(), it_t(), alloc_t()))
   , boost::container::map<int, long, std::less<int>, alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::map(boost::container::ordered_unique_range, it_t(), it_t(), comp_t()))
   , boost::container::map<int, long, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::map(boost::container::ordered_unique_range, it_t(), it_t(), alloc_t()))
   , boost::container::map<int, long, std::less<int>, alloc_t> >::value));

BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::multimap(it_t(), it_t(), comp_t()))
   , boost::container::multimap<int, long, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::multimap(it_t(), it_t(), alloc_t()))
   , boost::container::multimap<int, long, std::less<int>, alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::multimap(boost::container::ordered_range, it_t(), it_t(), comp_t()))
   , boost::container::multimap<int, long, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::multimap(boost::container::ordered_range, it_t(), it_t(), alloc_t()))
   , boost::container::multimap<int, long, std::less<int>, alloc_t> >::value));

}  //namespace ctad_types_test {
#endif

int main ()
{
   if(!test_unqualified_swap())
      return 1;


   using namespace boost::container::test;
   //Recursive container instantiation
   {
      map<recursive_map, recursive_map> map_;
      multimap<recursive_multimap, recursive_multimap> multimap_;
   }
   //Allocator argument container
   {
      map<int, int> map_((map<int, int>::allocator_type()));
      multimap<int, int> multimap_((multimap<int, int>::allocator_type()));
   }
   //Now test move semantics
   {
      test_move<map<recursive_map, recursive_map> >();
      test_move<multimap<recursive_multimap, recursive_multimap> >();
   }

   //Test std::pair value type as tree has workarounds to make old std::pair
   //implementations movable that can break things
   {
      boost::container::map<pair_t, pair_t> s;
      std::pair<const pair_t,pair_t> p;
      s.insert(p);
      s.emplace(p);
   }

   ////////////////////////////////////
   //    Void value_type allocator
   ////////////////////////////////////
   if(!test::test_void_allocator
         < map<int, int, std::less<int>, new_allocator<void> >
         , new_allocator< std::pair<const int, int> > >()) {
      std::cerr << "test_void_allocator map failed" << std::endl;
      return 1;
   }

   ////////////////////////////////////
   //    Testing allocator implementations
   ////////////////////////////////////
   {
      typedef std::map<int, int>                                     MyStdMap;
      typedef std::multimap<int, int>                                MyStdMultiMap;

      if (0 != test::map_test
         < GetAllocatorMap<std::allocator<void>, red_black_tree>::apply<int>::map_type
         , MyStdMap
         , GetAllocatorMap<std::allocator<void>, red_black_tree>::apply<int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in map_test<std::allocator<void>, red_black_tree>" << std::endl;
         return 1;
      }

      if (0 != test::map_test
         < GetAllocatorMap<new_allocator<void>, avl_tree>::apply<int>::map_type
         , MyStdMap
         , GetAllocatorMap<new_allocator<void>, avl_tree>::apply<int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in map_test<new_allocator<void>, avl_tree>" << std::endl;
         return 1;
      }

      if (0 != test::map_test
         < GetAllocatorMap<adaptive_pool<void>, scapegoat_tree>::apply<int>::map_type
         , MyStdMap
         , GetAllocatorMap<adaptive_pool<void>, scapegoat_tree>::apply<int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in map_test<adaptive_pool<void>, scapegoat_tree>" << std::endl;
         return 1;
      }

      ///////////

     if (0 != test::map_test
         < GetAllocatorMap<new_allocator<void>, splay_tree>::apply<test::movable_int>::map_type
         , MyStdMap
         , GetAllocatorMap<new_allocator<void>, splay_tree>::apply<test::movable_int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in map_test<new_allocator<void>, splay_tree>" << std::endl;
         return 1;
      }

      if (0 != test::map_test
         < GetAllocatorMap<new_allocator<void>, red_black_tree>::apply<test::copyable_int>::map_type
         , MyStdMap
         , GetAllocatorMap<new_allocator<void>, red_black_tree>::apply<test::copyable_int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in map_test<new_allocator<void>, red_black_tree>" << std::endl;
         return 1;
      }

      if (0 != test::map_test
         < GetAllocatorMap<new_allocator<void>, red_black_tree>::apply<test::movable_and_copyable_int>::map_type
         , MyStdMap
         , GetAllocatorMap<new_allocator<void>, red_black_tree>::apply<test::movable_and_copyable_int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in map_test<new_allocator<void>, red_black_tree>" << std::endl;
         return 1;
      }

      if (0 != test::map_test
         < GetAllocatorMap<new_allocator<void>, red_black_tree>::apply<test::moveconstruct_int>::map_type
         , MyStdMap
         , GetAllocatorMap<new_allocator<void>, red_black_tree>::apply<test::moveconstruct_int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in map_test<new_allocator<void>, red_black_tree>" << std::endl;
         return 1;
      }

      if (0 != test::map_test
         < GetAllocatorMap<new_allocator<void>, red_black_tree, true>::apply<test::movable_and_copyable_int>::map_type
         , MyStdMap
         , GetAllocatorMap<new_allocator<void>, red_black_tree, true>::apply<test::movable_and_copyable_int>::multimap_type
         , MyStdMultiMap>()) {
         std::cout << "Error in map_test<new_allocator<void>, red_black_tree>>, transparent" << std::endl;
         return 1;
      }
   }

   ////////////////////////////////////
   //    Emplace testing
   ////////////////////////////////////
   const test::EmplaceOptions MapOptions = (test::EmplaceOptions)(test::EMPLACE_HINT_PAIR | test::EMPLACE_ASSOC_PAIR);
   if(!boost::container::test::test_emplace<map<test::EmplaceInt, test::EmplaceInt>, MapOptions>())
      return 1;
   if(!boost::container::test::test_emplace<multimap<test::EmplaceInt, test::EmplaceInt>, MapOptions>())
      return 1;

   ////////////////////////////////////
   //    Allocator propagation testing
   ////////////////////////////////////
   if(!boost::container::test::test_propagate_allocator<boost_container_map>())
      return 1;

   if(!boost::container::test::test_propagate_allocator<boost_container_multimap>())
      return 1;

   if (!boost::container::test::test_map_support_for_initialization_list_for<map<int, int> >())
      return 1;

   if (!boost::container::test::test_map_support_for_initialization_list_for<multimap<int, int> >())
      return 1;

   ////////////////////////////////////
   //    Iterator testing
   ////////////////////////////////////
   {
      typedef boost::container::map<int, int> cont_int;
      cont_int a; a.insert(cont_int::value_type(0, 9)); a.insert(cont_int::value_type(1, 9)); a.insert(cont_int::value_type(2, 9));
      boost::intrusive::test::test_iterator_bidirectional< cont_int >(a);
      if(boost::report_errors() != 0) {
         return 1;
      }
   }
   {
      typedef boost::container::multimap<int, int> cont_int;
      cont_int a; a.insert(cont_int::value_type(0, 9)); a.insert(cont_int::value_type(1, 9)); a.insert(cont_int::value_type(2, 9));
      boost::intrusive::test::test_iterator_bidirectional< cont_int >(a);
      if(boost::report_errors() != 0) {
         return 1;
      }
   }

   ////////////////////////////////////
   //    Node extraction/insertion testing functions
   ////////////////////////////////////
   if(!node_type_test())
      return 1;

   ////////////////////////////////////
   //    Constructor Template Auto Deduction test
   ////////////////////////////////////
   if (!test::constructor_template_auto_deduction_test()) {
      return 1;
   }

   if (!boost::container::test::instantiate_constructors<map<int, int>, multimap<int, int> >())
      return 1;

   if (!boost::container::test::test_comparator_operations< map<int, int>, multimap<int, int> >())
      return 1;

   if (!boost::container::test::test_function_pointer_comparator
         < map<int, int, bool(*)(int, int)>
         , multimap<int, int, bool(*)(int, int)>
         >())
      return 1;

   test::test_merge_from_different_comparison();

   if (!test::test_heterogeneous_lookup
         < map<int, char, less_transparent>
         , multimap<int, char, less_transparent>
         >())
      return 1;

   if (!test::test_heterogeneous_insert
         < map<test::movable_int, char, less_transparent>
         >())
      return 1;

   ////////////////////////////////////
   //    Test optimize_size option
   ////////////////////////////////////
   //
   // map
   //
   typedef map< int*, int*, std::less<int*>, std::allocator< std::pair<int *const, int*> >
              , tree_assoc_options< optimize_size<false>, tree_type<red_black_tree> >::type > rbmap_size_optimized_no;

   typedef map< int*, int*, std::less<int*>, std::allocator< std::pair<int *const, int*> >
              , tree_assoc_options< optimize_size<true>, tree_type<avl_tree>  >::type > avlmap_size_optimized_yes;
   //
   // multimap
   //
   typedef multimap< int*, int*, std::less<int*>, std::allocator< std::pair<int *const, int*> >
                   , tree_assoc_options< optimize_size<true>, tree_type<red_black_tree>  >::type > rbmmap_size_optimized_yes;
   typedef multimap< int*, int*, std::less<int*>, std::allocator< std::pair<int *const, int*> >
                   , tree_assoc_options< optimize_size<false>, tree_type<avl_tree> >::type > avlmmap_size_optimized_no;

   BOOST_CONTAINER_STATIC_ASSERT(sizeof(rbmmap_size_optimized_yes) < sizeof(rbmap_size_optimized_no));
   BOOST_CONTAINER_STATIC_ASSERT(sizeof(avlmap_size_optimized_yes) < sizeof(avlmmap_size_optimized_no));

   ////////////////////////////////////
   //    has_trivial_destructor_after_move testing
   ////////////////////////////////////
   {
      typedef std::pair<const int, int> value_type;
      //
      // map
      //
      // default allocator
      {
         typedef boost::container::map<int, int> cont;
         typedef boost::container::dtl::tree<value_type, int, std::less<int>, void, void> tree;
         BOOST_CONTAINER_STATIC_ASSERT_MSG(
           !(boost::has_trivial_destructor_after_move<cont>::value !=
             boost::has_trivial_destructor_after_move<tree>::value)
            , "has_trivial_destructor_after_move(map, default allocator) test failed");
      }
      // std::allocator
      {
         typedef boost::container::map<int, int, std::less<int>, std::allocator<value_type> > cont;
         typedef boost::container::dtl::tree<value_type, int, std::less<int>, std::allocator<value_type>, void> tree;
         BOOST_CONTAINER_STATIC_ASSERT_MSG(
            !(boost::has_trivial_destructor_after_move<cont>::value !=
             boost::has_trivial_destructor_after_move<tree>::value)
            , "has_trivial_destructor_after_move(map, std::allocator) test failed");
      }
      //
      // multimap
      //
      // default allocator
      {
         //       default allocator
         typedef boost::container::multimap<int, int> cont;
         typedef boost::container::dtl::tree<value_type, int, std::less<int>, void, void> tree;
         BOOST_CONTAINER_STATIC_ASSERT_MSG(
           !(boost::has_trivial_destructor_after_move<cont>::value !=
             boost::has_trivial_destructor_after_move<tree>::value)
           , "has_trivial_destructor_after_move(multimap, default allocator) test failed");
      }
      // std::allocator
      {
         typedef boost::container::multimap<int, int, std::less<int>, std::allocator<value_type> > cont;
         typedef boost::container::dtl::tree<value_type, int, std::less<int>, std::allocator<value_type>, void> tree;
         BOOST_CONTAINER_STATIC_ASSERT_MSG(
           !(boost::has_trivial_destructor_after_move<cont>::value !=
             boost::has_trivial_destructor_after_move<tree>::value)
           , "has_trivial_destructor_after_move(multimap, std::allocator) test failed");
      }
   }

   if(!test_range_of_convertible_pairs())
      return 1;

   if(!test_node_type_hint_insert())
      return 1;

   return 0;
}
