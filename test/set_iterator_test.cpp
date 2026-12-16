// Copyright Akshay Kumar Sharma 2026.
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// https://www.boost.org/LICENSE_1_0.txt)

#include <boost/container/map.hpp>
#include <boost/container/set.hpp>
#include <boost/core/lightweight_test.hpp>
#include <utility>

namespace bc = boost::container;

template<class Set>
void test_key_access()
{
   typedef typename Set::iterator iterator;
   typedef typename Set::const_iterator const_iterator;
   typedef typename Set::reverse_iterator reverse_iterator;
   typedef typename Set::value_type key_type;
   #if defined(BOOST_CONTAINER_MUTABLE_SET_ITERATOR)
   typedef key_type accessible_key;
   #else
   typedef const key_type accessible_key;
   #endif
   BOOST_CONTAINER_STATIC_ASSERT((bc::dtl::is_same<typename iterator::reference, accessible_key&>::value));
   BOOST_CONTAINER_STATIC_ASSERT((bc::dtl::is_same<typename iterator::pointer, accessible_key*>::value));
   BOOST_CONTAINER_STATIC_ASSERT((bc::dtl::is_same<typename reverse_iterator::reference, accessible_key&>::value));
   BOOST_CONTAINER_STATIC_ASSERT((bc::dtl::is_convertible<iterator, const_iterator>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!bc::dtl::is_convertible<const_iterator, iterator>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!bc::dtl::is_convertible<iterator&, const_iterator&>::value));

   Set values;
   #if !defined(BOOST_NO_CXX11_DECLTYPE)
   BOOST_CONTAINER_STATIC_ASSERT((bc::dtl::is_same<decltype(*values.begin()), accessible_key&>::value));
   BOOST_CONTAINER_STATIC_ASSERT((bc::dtl::is_same<decltype(values.begin().operator->()), accessible_key*>::value));
   #endif
   values.insert(key_type(1, 2));
   values.insert(key_type(1, 4));
   iterator pos(values.begin());
   const const_iterator& saved = pos;
   ++pos;
   BOOST_TEST_EQ(saved->second, 2);
   BOOST_TEST_EQ(pos->second, 4);
   typename Set::node_type node(values.extract(values.begin()));
   node.value().second = 6;
   values.insert(boost::move(node));
   BOOST_TEST_EQ(values.begin()->second, 4);
   BOOST_TEST_EQ(values.rbegin()->second, 6);
}

int main()
{
   //Maps with exactly the same value_type must still allow mapped values to change.
   typedef std::pair<const int, int> key_type;
   test_key_access<bc::set<key_type> >();
   test_key_access<bc::multiset<key_type> >();
   bc::map<int, int> values;
   values[1] = 2;
   values.begin()->second = 3;
   BOOST_TEST_EQ(values.begin()->second, 3);
   return boost::report_errors();
}
