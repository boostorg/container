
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

#include <set>
#include <iostream>
#include <boost/container/set.hpp>
#include <boost/container/adaptive_pool.hpp>

#include "print_container.hpp"
#include "movable_int.hpp"
#include "dummy_test_allocator.hpp"
#include "set_test.hpp"
#include "propagate_allocator_test.hpp"
#include "allocator_test.hpp"
#include "emplace_test.hpp"
#include "../../intrusive/test/iterator_test.hpp"
#include "iterator_noexcept_utils.hpp"
#include "container_noexcept_utils.hpp"
#include "throwing_utilities.hpp"
#include "unqualified_swap_test.hpp"
#include "propagation_test_allocator.hpp"
#include <utility> //for std::pair

using namespace boost::container;

//Test recursive structures
class recursive_set
{
public:

   recursive_set()
   {}

   recursive_set(const recursive_set &x)
      : set_(x.set_)
   {}

   recursive_set & operator=(const recursive_set &x)
   {  set_ = x.set_; return *this; }

   set<recursive_set> set_;
   set<recursive_set>::iterator it_;
   set<recursive_set>::const_iterator cit_;
   set<recursive_set>::reverse_iterator rit_;
   set<recursive_set>::const_reverse_iterator crit_;

   friend bool operator< (const recursive_set &a, const recursive_set &b)
   {  return a.set_ < b.set_;   }
};

//Test recursive structures
class recursive_multiset
{
   public:
   recursive_multiset()
   {}

   recursive_multiset(const recursive_multiset &x)
      : multiset_(x.multiset_)
   {}

   recursive_multiset & operator=(const recursive_multiset &x)
   {  multiset_ = x.multiset_; return *this;  }

   multiset<recursive_multiset> multiset_;
   multiset<recursive_multiset>::iterator it_;
   multiset<recursive_multiset>::const_iterator cit_;
   multiset<recursive_multiset>::reverse_iterator rit_;
   multiset<recursive_multiset>::const_reverse_iterator crit_;

   friend bool operator< (const recursive_multiset &a, const recursive_multiset &b)
   {  return a.multiset_ < b.multiset_;   }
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
      typedef set<test::movable_int> set_type;
      set_type src;
      {
         test::movable_int mv_1(1), mv_2(2), mv_3(3);
         src.emplace(boost::move(mv_1)); 
         src.emplace(boost::move(mv_2)); 
         src.emplace(boost::move(mv_3)); 
      }
      if(src.size() != 3)
         return false;

      set_type dst;
      {
         test::movable_int mv_3(3);
         dst.emplace(boost::move(mv_3)); 
      }

      if(dst.size() != 1)
         return false;

      const test::movable_int mv_1(1);
      const test::movable_int mv_2(2);
      const test::movable_int mv_3(3);
      const test::movable_int mv_33(33);
      set_type::insert_return_type r;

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
      set_type::iterator it = dst.insert(dst.begin(), src.extract(mv_2)); // Hint version, successful
      if(! (it == dst.find(mv_2)) )
         return false;
      #endif
      r = dst.insert(src.extract(mv_3)); // Key type version, unsuccessful

      if(!src.empty())
         return false;
      if(dst.size() != 3)
         return false;
      if(! (r.position == dst.find(mv_3) && r.inserted == false && r.node.value() == mv_3) )
         return false;
   }

   {
      typedef multiset<test::movable_int> multiset_type;
      multiset_type src;
      {
         test::movable_int mv_1(1), mv_2(2), mv_3(3), mv_3bis(3);
         src.emplace(boost::move(mv_1));
         src.emplace(boost::move(mv_2));
         src.emplace(boost::move(mv_3));
         src.emplace_hint(src.begin(), boost::move(mv_3bis));
      }
      if(src.size() != 4)
         return false;

      multiset_type dst;
      {
         test::movable_int mv_3(3);
         dst.emplace(boost::move(mv_3)); 
      }

      if(dst.size() != 1)
         return false;

      const test::movable_int mv_1(1);
      const test::movable_int mv_2(2);
      const test::movable_int mv_3(3);
      const test::movable_int mv_4(4);
      multiset_type::iterator r;

      multiset_type::node_type nt(src.extract(mv_3));
      r = dst.insert(dst.begin(), boost::move(nt));
      if(! (*r == mv_3 && dst.find(mv_3) == r && nt.empty()) )
         return false;

      nt = src.extract(src.find(mv_1));
      r = dst.insert(boost::move(nt)); // Iterator version, successful
      if(! (*r == mv_1 && nt.empty()) )
         return false;

      nt = src.extract(mv_2);
      r = dst.insert(boost::move(nt)); // Key type version, successful
      if(! (*r == mv_2 && nt.empty()) )
         return false;

      r = dst.insert(src.extract(mv_3)); // Key type version, successful
      if(! (*r == mv_3 && r == --multiset_type::iterator(dst.upper_bound(mv_3)) && nt.empty()) )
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
      typedef set<test::movable_int, test::less_transparent> set_t;
      typedef multiset<test::movable_int, test::less_transparent> mset_t;

      set_t set1;
      mset_t mset1;
      //extract
      const test::non_copymovable_int extract_me(1);

      set1.insert(1);
      mset1.emplace(1);
      mset1.emplace(1);

      //extract
      if (!set1.extract(1))
         return false;
      if (set1.extract(1))
         return false;

      if (!mset1.extract(1))
         return false;
      if (!mset1.extract(1))
         return false;
      if (mset1.extract(1))
         return false;

   }
   return true;
}

struct boost_container_set;
struct boost_container_multiset;

namespace boost {
namespace container {
namespace test {

template<>
struct alloc_propagate_base<boost_container_set>
{
   template <class T, class Allocator>
   struct apply
   {
      typedef boost::container::set<T, std::less<T>, Allocator> type;
   };
};

template<>
struct alloc_propagate_base<boost_container_multiset>
{
   template <class T, class Allocator>
   struct apply
   {
      typedef boost::container::multiset<T, std::less<T>, Allocator> type;
   };
};

bool constructor_template_auto_deduction_test()
{
#ifndef BOOST_CONTAINER_NO_CXX17_CTAD
   using namespace boost::container;
   const std::size_t NumElements = 100;
   {
      std::set<int> int_set;
      for (std::size_t i = 0; i != NumElements; ++i) {
         int_set.insert(static_cast<int>(i));
      }
      std::multiset<int> int_mset;
      for (std::size_t i = 0; i != NumElements; ++i) {
         int_mset.insert(static_cast<int>(i));
      }

      typedef std::less<int> comp_int_t;
      typedef std::allocator<int> alloc_int_t;

      //range
      {
         auto fset = set(int_set.begin(), int_set.end());
         if (!CheckEqualContainers(int_set, fset))
            return false;
         auto fmset = multiset(int_mset.begin(), int_mset.end());
         if (!CheckEqualContainers(int_mset, fmset))
            return false;
      }
      //range+comp
      {
         auto fset = set(int_set.begin(), int_set.end(), comp_int_t());
         if (!CheckEqualContainers(int_set, fset))
            return false;
         auto fmset = multiset(int_mset.begin(), int_mset.end(), comp_int_t());
         if (!CheckEqualContainers(int_mset, fmset))
            return false;
      }
      //range+comp+alloc
      {
         auto fset = set(int_set.begin(), int_set.end(), comp_int_t(), alloc_int_t());
         if (!CheckEqualContainers(int_set, fset))
            return false;
         auto fmset = multiset(int_mset.begin(), int_mset.end(), comp_int_t(), alloc_int_t());
         if (!CheckEqualContainers(int_mset, fmset))
            return false;
      }
      //range+alloc
      {
         auto fset = set(int_set.begin(), int_set.end(), alloc_int_t());
         if (!CheckEqualContainers(int_set, fset))
            return false;
         auto fmset = multiset(int_mset.begin(), int_mset.end(), alloc_int_t());
         if (!CheckEqualContainers(int_mset, fmset))
            return false;
      }

      //ordered_unique_range / ordered_range

      //range
      {
         auto fset = set(ordered_unique_range, int_set.begin(), int_set.end());
         if (!CheckEqualContainers(int_set, fset))
            return false;
         auto fmset = multiset(ordered_range, int_mset.begin(), int_mset.end());
         if (!CheckEqualContainers(int_mset, fmset))
            return false;
      }
      //range+comp
      {
         auto fset = set(ordered_unique_range, int_set.begin(), int_set.end(), comp_int_t());
         if (!CheckEqualContainers(int_set, fset))
            return false;
         auto fmset = multiset(ordered_range, int_mset.begin(), int_mset.end(), comp_int_t());
         if (!CheckEqualContainers(int_mset, fmset))
            return false;
      }
      //range+comp+alloc
      {
         auto fset = set(ordered_unique_range, int_set.begin(), int_set.end(), comp_int_t(), alloc_int_t());
         if (!CheckEqualContainers(int_set, fset))
            return false;
         auto fmset = multiset(ordered_range, int_mset.begin(), int_mset.end(), comp_int_t(), alloc_int_t());
         if (!CheckEqualContainers(int_mset, fmset))
            return false;
      }
      //range+alloc
      {
         auto fset = set(ordered_unique_range, int_set.begin(), int_set.end(), alloc_int_t());
         if (!CheckEqualContainers(int_set, fset))
            return false;
         auto fmset = multiset(ordered_range, int_mset.begin(), int_mset.end(), alloc_int_t());
         if (!CheckEqualContainers(int_mset, fmset))
            return false;
      }
   }
#endif
   return true;
}

}}}   //boost::container::test

template<class VoidAllocator, boost::container::tree_type_enum tree_type_value, bool Transparent = false>
struct GetAllocatorSet
{
   template<class ValueType>
   struct apply
   {
      typedef set < ValueType
                  , typename dtl::if_c<Transparent, test::less_transparent, std::less<ValueType> >::type
                  , typename allocator_traits<VoidAllocator>
                     ::template portable_rebind_alloc<ValueType>::type
                  , typename boost::container::tree_assoc_options
                        < boost::container::tree_type<tree_type_value>
                        >::type
                  > set_type;

      typedef multiset < ValueType
                  , typename dtl::if_c<Transparent, test::less_transparent, std::less<ValueType> >::type
                  , typename allocator_traits<VoidAllocator>
                     ::template portable_rebind_alloc<ValueType>::type
                  , typename boost::container::tree_assoc_options
                        < boost::container::tree_type<tree_type_value>
                        >::type
                  > multiset_type;
   };
};

void test_merge_from_different_comparison()
{
   set<int> set1;
   set<int, std::greater<int> > set2;
   set1.merge(set2);
}

//Test the expected sizeof()
BOOST_CONTAINER_STATIC_ASSERT_MSG(4*sizeof(void*) == sizeof(set<int>), "sizeof has an unexpected value");
BOOST_CONTAINER_STATIC_ASSERT_MSG(4*sizeof(void*) == sizeof(multiset<int>), "sizeof has an unexpected value");

bool test_unqualified_swap()
{
   namespace us = boost_container_test_unqualified_swap;
   {  typedef boost::container::set<int> cont;
      cont a;  a.insert(1);  a.insert(2);
      cont b;  b.insert(7);  b.insert(8);  b.insert(9);
      if(!us::test_unqualified_swap(a, b))
         return false;
   }
   {  typedef boost::container::multiset<int> cont;
      cont a;  a.insert(1);  a.insert(2);
      cont b;  b.insert(7);  b.insert(8);  b.insert(9);
      if(!us::test_unqualified_swap(a, b))
         return false;
   }
   return true;
}


//The hint version returns an iterator and, if the insertion fails, nh keeps the node.
//With BOOST_CONTAINER_HINT_NODE_INSERT_RETURNS_INSERT_RETURN_TYPE it returns
//insert_return_type and, if the insertion fails, the node moves to its node member.
bool test_node_type_hint_insert()
{
   typedef boost::container::set<int> set_type;
   set_type dst, src;
   dst.insert(1);
   dst.insert(2);
   src.insert(2);
   src.insert(3);

   #if defined(BOOST_CONTAINER_HINT_NODE_INSERT_RETURNS_INSERT_RETURN_TYPE)
   set_type::insert_return_type r = dst.insert(dst.begin(), set_type::node_type());
   if(r.position != dst.end() || r.inserted || !r.node.empty() || dst.size() != 2)
      return false;

   r = dst.insert(dst.end(), src.extract(3));
   if(r.position != dst.find(3) || !r.inserted || !r.node.empty() || dst.size() != 3)
      return false;

   r = dst.insert(dst.end(), src.extract(2));
   if(r.position != dst.find(2) || r.inserted || dst.size() != 3)
      return false;
   if(r.node.empty() || r.node.value() != 2)
      return false;
   return true;
   #else
   set_type::node_type empty_nh;
   set_type::iterator it = dst.insert(dst.begin(), boost::move(empty_nh));
   if(it != dst.end() || dst.size() != 2)
      return false;

   set_type::node_type nh = src.extract(3);
   it = dst.insert(dst.end(), boost::move(nh));
   if(it != dst.find(3) || dst.size() != 3)
      return false;
   if(!nh.empty())
      return false;

   nh = src.extract(2);
   it = dst.insert(dst.end(), boost::move(nh));
   if(it != dst.find(2) || dst.size() != 3)
      return false;
   #if !defined(BOOST_NO_CXX11_RVALUE_REFERENCES)
   //Without rvalue references nh is passed by value, so it is always moved
   if(nh.empty() || nh.value() != 2)
      return false;
   #endif
   return true;
   #endif
}

//The operations of the iterators cannot throw
#if !defined(BOOST_NO_CXX11_NOEXCEPT)
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::bidirectional_container_iterators_are_nothrow
   < boost::container::set<int> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::bidirectional_container_iterators_are_nothrow
   < boost::container::multiset<int> >::value));

//The accessors, clear, erase and extract cannot throw, also with a comparator
//whose copy can throw
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::tree_container_ops_are_nothrow
   < boost::container::set<int> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::tree_container_ops_are_nothrow
   < boost::container::multiset<int> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::tree_container_ops_are_nothrow
   < boost::container::set<int, boost::container::test::copy_assign_counting_less<int> > >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::tree_container_ops_are_nothrow
   < boost::container::multiset<int, boost::container::test::copy_assign_counting_less<int> > >::value));

//swap cannot throw, also with an allocator that is not propagated on swap and is not always equal
typedef boost::container::set<int, std::less<int>, propagation_test_allocator<int, 0> > nonpropagating_set_t;
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(boost::move_detail::declval<nonpropagating_set_t&>().swap(boost::move_detail::declval<nonpropagating_set_t&>())) ));
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(swap(boost::move_detail::declval<nonpropagating_set_t&>(), boost::move_detail::declval<nonpropagating_set_t&>())) ));
#endif

//key_comp and value_comp can throw only if the copy of the comparator can throw
#if !defined(BOOST_NO_CXX11_NOEXCEPT)
typedef boost::container::set<int> plain_set_t;
typedef boost::container::set<int, boost::container::test::copy_assign_counting_less<int> > copy_less_set_t;
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(boost::move_detail::declval<const plain_set_t&>().key_comp()) ));
BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(boost::move_detail::declval<const copy_less_set_t&>().key_comp()) ));
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(boost::move_detail::declval<const plain_set_t&>().value_comp()) ));
BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(boost::move_detail::declval<const copy_less_set_t&>().value_comp()) ));
#endif

//The deduction guides with a trailing argument that is a comparator or an allocator
#ifndef BOOST_CONTAINER_NO_CXX17_CTAD
namespace ctad_types_test {

using boost::container::dtl::is_same;
typedef int* it_t;
typedef std::greater<int> comp_t;
typedef std::allocator<int > alloc_t;
typedef boost::container::new_allocator<int > def_alloc_t;

BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::set(it_t(), it_t(), comp_t()))
   , boost::container::set<int, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::set(it_t(), it_t(), alloc_t()))
   , boost::container::set<int, std::less<int>, alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::set(boost::container::ordered_unique_range, it_t(), it_t(), comp_t()))
   , boost::container::set<int, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::set(boost::container::ordered_unique_range, it_t(), it_t(), alloc_t()))
   , boost::container::set<int, std::less<int>, alloc_t> >::value));

BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::multiset(it_t(), it_t(), comp_t()))
   , boost::container::multiset<int, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::multiset(it_t(), it_t(), alloc_t()))
   , boost::container::multiset<int, std::less<int>, alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::multiset(boost::container::ordered_range, it_t(), it_t(), comp_t()))
   , boost::container::multiset<int, comp_t, def_alloc_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((is_same
   < decltype(boost::container::multiset(boost::container::ordered_range, it_t(), it_t(), alloc_t()))
   , boost::container::multiset<int, std::less<int>, alloc_t> >::value));

}  //namespace ctad_types_test {
#endif

int main ()
{
   if(!test_unqualified_swap())
      return 1;


   using namespace boost::container::test;
   //Recursive container instantiation
   {
      set<recursive_set> set_;
      multiset<recursive_multiset> multiset_;
   }
   //Allocator argument container
   {
      set<int> set_((set<int>::allocator_type()));
      multiset<int> multiset_((multiset<int>::allocator_type()));
   }
   //Now test move semantics
   {
      test_move<set<recursive_set> >();
      test_move<multiset<recursive_multiset> >();
   }
   //Test std::pair value type as tree has workarounds to make old std::pair
   //implementations movable that can break things
   {
      boost::container::set<std::pair<int,int> > s;
      std::pair<int,int> p(0, 0);
      s.insert(p);
      s.emplace(p);
   }

   if (!boost::container::test::instantiate_constructors<set<int>, multiset<int> >())
      return 1;

   if (!boost::container::test::test_comparator_operations< set<int>, multiset<int> >())
      return 1;

   if (!boost::container::test::test_function_pointer_comparator
         < set<int, bool(*)(int, int)>
         , multiset<int, bool(*)(int, int)>
         >())
      return 1;

   test_merge_from_different_comparison();

   ////////////////////////////////////
   //    Constructor Template Auto Deduction test
   ////////////////////////////////////
   if (!test::constructor_template_auto_deduction_test()) {
      return 1;
   }

   if (!test::test_heterogeneous_lookup
         < set<int, less_transparent>
         , multiset<int, less_transparent>
         >())
      return 1;

   if (!test::test_heterogeneous_insert
         < set<test::movable_int, less_transparent>
         >())
      return 1;

   ////////////////////////////////////
   //    Void value_type allocator
   ////////////////////////////////////
   if(!test::test_void_allocator
         < set<int, std::less<int>, new_allocator<void> >
         , new_allocator<int> >()) {
      std::cerr << "test_void_allocator set failed" << std::endl;
      return 1;
   }

   ////////////////////////////////////
   //    Testing allocator implementations
   ////////////////////////////////////
   {
      typedef std::set<int>                                          MyStdSet;
      typedef std::multiset<int>                                     MyStdMultiSet;

      if (0 != test::set_test
         < GetAllocatorSet<std::allocator<void>, red_black_tree>::apply<int>::set_type
         , MyStdSet
         , GetAllocatorSet<std::allocator<void>, red_black_tree>::apply<int>::multiset_type
         , MyStdMultiSet>()) {
         std::cout << "Error in set_test<std::allocator<void>, red_black_tree>" << std::endl;
         return 1;
      }

      if (0 != test::set_test
         < GetAllocatorSet<new_allocator<void>, avl_tree>::apply<int>::set_type
         , MyStdSet
         , GetAllocatorSet<new_allocator<void>, avl_tree>::apply<int>::multiset_type
         , MyStdMultiSet>()) {
         std::cout << "Error in set_test<new_allocator<void>, avl_tree>" << std::endl;
         return 1;
      }

      if (0 != test::set_test
         < GetAllocatorSet<adaptive_pool<void>, scapegoat_tree>::apply<int>::set_type
         , MyStdSet
         , GetAllocatorSet<adaptive_pool<void>, scapegoat_tree>::apply<int>::multiset_type
         , MyStdMultiSet>()) {
         std::cout << "Error in set_test<adaptive_pool<void>, scapegoat_tree>" << std::endl;
         return 1;
      }

      ///////////

     if (0 != test::set_test
         < GetAllocatorSet<new_allocator<void>, splay_tree>::apply<test::movable_int>::set_type
         , MyStdSet
         , GetAllocatorSet<new_allocator<void>, splay_tree>::apply<test::movable_int>::multiset_type
         , MyStdMultiSet>()) {
         std::cout << "Error in set_test<new_allocator<void>, splay_tree>" << std::endl;
         return 1;
      }

      if (0 != test::set_test
         < GetAllocatorSet<new_allocator<void>, red_black_tree>::apply<test::copyable_int>::set_type
         , MyStdSet
         , GetAllocatorSet<new_allocator<void>, red_black_tree>::apply<test::copyable_int>::multiset_type
         , MyStdMultiSet>()) {
         std::cout << "Error in set_test<new_allocator<void>, red_black_tree>" << std::endl;
         return 1;
      }

      if (0 != test::set_test
         < GetAllocatorSet<new_allocator<void>, red_black_tree>::apply<test::movable_and_copyable_int>::set_type
         , MyStdSet
         , GetAllocatorSet<new_allocator<void>, red_black_tree>::apply<test::movable_and_copyable_int>::multiset_type
         , MyStdMultiSet>()) {
         std::cout << "Error in set_test<new_allocator<void>, red_black_tree>" << std::endl;
         return 1;
      }

      if (0 != test::set_test
         < GetAllocatorSet<new_allocator<void>, red_black_tree>::apply<test::moveconstruct_int>::set_type
         , MyStdSet
         , GetAllocatorSet<new_allocator<void>, red_black_tree>::apply<test::moveconstruct_int>::multiset_type
         , MyStdMultiSet>()) {
         std::cout << "Error in set_test<new_allocator<void>, red_black_tree>" << std::endl;
         return 1;
      }

      if (0 != test::set_test
         < GetAllocatorSet<new_allocator<void>, red_black_tree>::apply<test::moveconstruct_int>::set_type
         , MyStdSet
         , GetAllocatorSet<new_allocator<void>, red_black_tree>::apply<test::moveconstruct_int>::multiset_type
         , MyStdMultiSet>()) {
         std::cout << "Error in set_test<new_allocator<void>, red_black_tree>" << std::endl;
         return 1;
      }

      if (0 != test::set_test
         < GetAllocatorSet<new_allocator<void>, red_black_tree, true>::apply<test::movable_and_copyable_int>::set_type
         , MyStdSet
         , GetAllocatorSet<new_allocator<void>, red_black_tree, true>::apply<test::movable_and_copyable_int>::multiset_type
         , MyStdMultiSet>()) {
         std::cout << "Error in set_test<new_allocator<void>, red_black_tree>>, transparent" << std::endl;
         return 1;
      }
   }

   ////////////////////////////////////
   //    Emplace testing
   ////////////////////////////////////
   const test::EmplaceOptions SetOptions = (test::EmplaceOptions)(test::EMPLACE_HINT | test::EMPLACE_ASSOC);
   if(!boost::container::test::test_emplace<set<test::EmplaceInt>, SetOptions>())
      return 1;
   if(!boost::container::test::test_emplace<multiset<test::EmplaceInt>, SetOptions>())
      return 1;

   ////////////////////////////////////
   //    Allocator propagation testing
   ////////////////////////////////////
   if(!boost::container::test::test_propagate_allocator<boost_container_set>())
      return 1;

   if(!boost::container::test::test_propagate_allocator<boost_container_multiset>())
      return 1;

   if (!boost::container::test::test_set_methods_with_initializer_list_as_argument_for<set<int> >())
      return 1;

   if (!boost::container::test::test_set_methods_with_initializer_list_as_argument_for<multiset<int> >())
      return 1;

   ////////////////////////////////////
   //    Test optimize_size option
   ////////////////////////////////////
   //
   // set
   //
   typedef set< int*, std::less<int*>, std::allocator<int*>
              , tree_assoc_options< optimize_size<false>, tree_type<red_black_tree> >::type > rbset_size_optimized_no;

   typedef set< int*, std::less<int*>, std::allocator<int*>
              , tree_assoc_options< optimize_size<true>, tree_type<avl_tree>  >::type > avlset_size_optimized_yes;
   //
   // multiset
   //
   typedef multiset< int*, std::less<int*>, std::allocator<int*>
                   , tree_assoc_options< optimize_size<true>, tree_type<red_black_tree>  >::type > rbmset_size_optimized_yes;

   typedef multiset< int*, std::less<int*>, std::allocator<int*>
                   , tree_assoc_options< optimize_size<false>, tree_type<avl_tree> >::type > avlmset_size_optimized_no;

   BOOST_CONTAINER_STATIC_ASSERT(sizeof(rbmset_size_optimized_yes) < sizeof(rbset_size_optimized_no));
   BOOST_CONTAINER_STATIC_ASSERT(sizeof(avlset_size_optimized_yes) < sizeof(avlmset_size_optimized_no));

   ////////////////////////////////////
   //    Iterator testing
   ////////////////////////////////////
   {
      typedef boost::container::set<int> cont_int;
      cont_int a; a.insert(0); a.insert(1); a.insert(2);
      boost::intrusive::test::test_iterator_bidirectional< cont_int >(a);
      if(boost::report_errors() != 0) {
         return 1;
      }
   }
   {
      typedef boost::container::multiset<int> cont_int;
      cont_int a; a.insert(0); a.insert(1); a.insert(2);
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
   //    has_trivial_destructor_after_move testing
   ////////////////////////////////////
   // set, default allocator
   {
      typedef boost::container::set<int> cont;
      typedef boost::container::dtl::tree<int, void, std::less<int>, void, void> tree;
      BOOST_CONTAINER_STATIC_ASSERT_MSG(
        !(boost::has_trivial_destructor_after_move<cont>::value !=
          boost::has_trivial_destructor_after_move<tree>::value)
        , "has_trivial_destructor_after_move(set, default allocator) test failed");
   }
   // set, std::allocator
   {
      typedef boost::container::set<int, std::less<int>, std::allocator<int> > cont;
      typedef boost::container::dtl::tree<int, void, std::less<int>, std::allocator<int>, void> tree;
      BOOST_CONTAINER_STATIC_ASSERT_MSG(
        !(boost::has_trivial_destructor_after_move<cont>::value !=
          boost::has_trivial_destructor_after_move<tree>::value)
        , "has_trivial_destructor_after_move(set, std::allocator) test failed");
   }
   // multiset, default allocator
   {
      typedef boost::container::multiset<int> cont;
      typedef boost::container::dtl::tree<int, void, std::less<int>, void, void> tree;
      BOOST_CONTAINER_STATIC_ASSERT_MSG(
        !(boost::has_trivial_destructor_after_move<cont>::value !=
          boost::has_trivial_destructor_after_move<tree>::value)
        , "has_trivial_destructor_after_move(multiset, default allocator) test failed");
   }
   // multiset, std::allocator
   {
      typedef boost::container::multiset<int, std::less<int>, std::allocator<int> > cont;
      typedef boost::container::dtl::tree<int, void, std::less<int>, std::allocator<int>, void> tree;
      BOOST_CONTAINER_STATIC_ASSERT_MSG(
        !(boost::has_trivial_destructor_after_move<cont>::value !=
          boost::has_trivial_destructor_after_move<tree>::value)
        , "has_trivial_destructor_after_move(multiset, std::allocator) test failed");
   }

   if(!test_node_type_hint_insert())
      return 1;

   return 0;
}
