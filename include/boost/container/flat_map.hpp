//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2005-2013. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_FLAT_MAP_HPP
#define BOOST_CONTAINER_FLAT_MAP_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
// container
#include <boost/container/allocator_traits.hpp>
#include <boost/container/container_fwd.hpp>
#include <boost/container/new_allocator.hpp> //new_allocator
#include <boost/container/throw_exception.hpp>
// container/detail
#include <boost/container/detail/flat_tree.hpp>
#include <boost/container/detail/type_traits.hpp>
#include <boost/container/detail/mpl.hpp>
#include <boost/container/detail/algorithm.hpp> //equal()
#include <boost/container/detail/pair.hpp>
// move
#include <boost/move/utility_core.hpp>
#include <boost/move/traits.hpp>
// move/detail
#if defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)
#include <boost/move/detail/fwd_macros.hpp>
#endif
#include <boost/move/detail/move_helpers.hpp>
#include <boost/move/detail/force_ptr.hpp>
// intrusive
#include <boost/intrusive/detail/minimal_pair_header.hpp>      //pair
#include <boost/intrusive/detail/minimal_less_equal_header.hpp>//less, equal


#if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
#include <initializer_list>
#endif

#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

#if !defined(BOOST_NO_CXX11_RVALUE_REFERENCES)
#define BOOST_CONTAINER_STD_PAIR_IS_MOVABLE
#endif

#ifndef BOOST_CONTAINER_STD_PAIR_IS_MOVABLE
#include <boost/container/detail/container_or_allocator_rebind.hpp>
#endif

//for C++03 compilers, were type-puning is the only option for std::pair
//disable strict aliasing to reduce problems.
#if defined(BOOST_CONTAINER_GCC_PRAGMAS) && (BOOST_GCC >= 100000) && !defined(BOOST_CONTAINER_STD_PAIR_IS_MOVABLE)
#pragma GCC push_options
#pragma GCC optimize("no-strict-aliasing")
#endif

#endif   //#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

namespace boost {
   namespace container {

#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

      template <class Key, class T, class Compare, class AllocatorOrContainer>
      class flat_multimap;

#if !defined(BOOST_CONTAINER_STD_PAIR_IS_MOVABLE)

namespace forceimpl{

template<class T>
BOOST_CONTAINER_FORCEINLINE static const void* voidptr(const T& t)
{  return &t;  }

}  //namespace forceimpl{

#define BOOST_CONTAINER_FORCE(DEST_TYPE, SRC) \
   (*::boost::move_detail::launder_cast<DEST_TYPE*>(&(SRC)))

#define BOOST_CONTAINER_FORCECOPY(DEST_TYPE, SRC) \
   static_cast<DEST_TYPE>(*::boost::move_detail::launder_cast<const DEST_TYPE*>( \
      forceimpl::voidptr(SRC)))

#endif   //!defined(BOOST_CONTAINER_STD_PAIR_IS_MOVABLE)

namespace dtl {

//flat_map_tree<>::type is the base class of flat_map and flat_multimap: a flat_tree
//of std::pair or, if std::pair is not movable, a class with the same interface.
//flat_map_tree<>::impl_tree_t is the flat_tree that stores the elements.

#if defined(BOOST_CONTAINER_STD_PAIR_IS_MOVABLE)

template <class Key, class T, class Compare, class AllocatorOrContainer>
struct flat_map_tree
{
   typedef flat_tree<std::pair<Key, T>, select1st<Key>, Compare, AllocatorOrContainer>    type;
   typedef type                                                                           impl_tree_t;
};

template<class Tree, class Pred>
BOOST_CONTAINER_FORCEINLINE typename Tree::size_type flat_map_erase_if(Tree &t, Pred pred)
{  return (flat_tree_container_erase_if)(t.get_sequence_ref(), pred);  }

#else

//Stores a flat_tree of dtl::pair (movable) and offers the interface of a flat_tree of
//std::pair. Each function converts between the types of both trees.
template <class Key, class T, class Compare, class AllocatorOrContainer>
class flat_map_tree_adaptor
{
   BOOST_COPYABLE_AND_MOVABLE(flat_map_tree_adaptor)

   public:
   //This is the tree that we should store if pair was movable
   typedef flat_tree< std::pair<Key, T>
                    , select1st<Key>
                    , Compare
                    , AllocatorOrContainer>              tree_t;

   //This is the real tree stored here. It's based on a movable pair
   typedef dtl::pair<Key, T>                             impl_value_type;
   typedef flat_tree< impl_value_type
                    , select1st<Key>
                    , Compare
                    , typename container_or_allocator_rebind<AllocatorOrContainer, impl_value_type>::type
                    >                                    impl_tree_t;

   typedef typename impl_tree_t::const_iterator          impl_const_iterator;
   typedef typename impl_tree_t::iterator                impl_iterator;
   typedef typename impl_tree_t::allocator_type          impl_allocator_type;
   typedef typename impl_tree_t::sequence_type           impl_sequence_type;
   typedef typename impl_tree_t::get_stored_allocator_arg_t get_stored_allocator_arg_t;

   typedef Key                                           key_type;
   typedef Compare                                       key_compare;
   typedef typename tree_t::value_type                   value_type;
   typedef typename tree_t::value_compare                value_compare;
   typedef typename tree_t::sequence_type                sequence_type;
   typedef typename tree_t::stored_allocator_type        stored_allocator_type;
   typedef typename tree_t::allocator_type               allocator_type;
   typedef typename tree_t::size_type                    size_type;
   typedef typename tree_t::iterator                     iterator;
   typedef typename tree_t::const_iterator               const_iterator;
   typedef typename tree_t::reverse_iterator             reverse_iterator;
   typedef typename tree_t::const_reverse_iterator       const_reverse_iterator;

   private:
   typedef std::pair<iterator, bool>                     iterator_bool_t;
   typedef std::pair<iterator, iterator>                 iterator_iterator_t;
   typedef std::pair<const_iterator, const_iterator>     const_iterator_const_iterator_t;

   template <class, class, class, class>
   friend class flat_map_tree_adaptor;

   impl_tree_t m_flat_tree;

   public:

   //The first parameter of the range constructors is bool (true for unique keys),
   //ordered_unique_range_t or ordered_range_t

   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor()
      : m_flat_tree()
   {}

   BOOST_CONTAINER_FORCEINLINE explicit flat_map_tree_adaptor(const allocator_type& a)
      : m_flat_tree(BOOST_CONTAINER_FORCE(const impl_allocator_type, a))
   {}

   BOOST_CONTAINER_FORCEINLINE explicit flat_map_tree_adaptor(const Compare& comp)
      : m_flat_tree(comp)
   {}

   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor(const Compare& comp, const allocator_type& a)
      : m_flat_tree(comp, BOOST_CONTAINER_FORCE(const impl_allocator_type, a))
   {}

   template <class Tag, class InputIterator>
   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor(Tag tag, InputIterator first, InputIterator last)
      : m_flat_tree(tag, first, last)
   {}

   template <class Tag, class InputIterator>
   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor(Tag tag, InputIterator first, InputIterator last, const allocator_type& a)
      : m_flat_tree(tag, first, last, BOOST_CONTAINER_FORCE(const impl_allocator_type, a))
   {}

   template <class Tag, class InputIterator>
   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor(Tag tag, InputIterator first, InputIterator last, const Compare& comp)
      : m_flat_tree(tag, first, last, comp)
   {}

   template <class Tag, class InputIterator>
   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor(Tag tag, InputIterator first, InputIterator last, const Compare& comp, const allocator_type& a)
      : m_flat_tree(tag, first, last, comp, BOOST_CONTAINER_FORCE(const impl_allocator_type, a))
   {}

   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor(const flat_map_tree_adaptor& x)
      : m_flat_tree(x.m_flat_tree)
   {}

   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor(BOOST_RV_REF(flat_map_tree_adaptor) x)
      : m_flat_tree(boost::move(x.m_flat_tree))
   {}

   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor(const flat_map_tree_adaptor& x, const allocator_type& a)
      : m_flat_tree(x.m_flat_tree, BOOST_CONTAINER_FORCE(const impl_allocator_type, a))
   {}

   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor(BOOST_RV_REF(flat_map_tree_adaptor) x, const allocator_type& a)
      : m_flat_tree(boost::move(x.m_flat_tree), BOOST_CONTAINER_FORCE(const impl_allocator_type, a))
   {}

   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor& operator=(BOOST_COPY_ASSIGN_REF(flat_map_tree_adaptor) x)
   {  m_flat_tree = x.m_flat_tree;   return *this;  }

   BOOST_CONTAINER_FORCEINLINE flat_map_tree_adaptor& operator=(BOOST_RV_REF(flat_map_tree_adaptor) x)
   {  m_flat_tree = boost::move(x.m_flat_tree);   return *this;  }

   BOOST_CONTAINER_FORCEINLINE void swap(flat_map_tree_adaptor& x)
   {  m_flat_tree.swap(x.m_flat_tree);  }

   BOOST_CONTAINER_NODISCARD inline allocator_type get_allocator() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(allocator_type, m_flat_tree.get_allocator());  }

   BOOST_CONTAINER_NODISCARD inline stored_allocator_type &get_stored_allocator
      (get_stored_allocator_arg_t arg = get_stored_allocator_arg_t()) BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCE(stored_allocator_type, m_flat_tree.get_stored_allocator(arg));  }

   BOOST_CONTAINER_NODISCARD inline const stored_allocator_type &get_stored_allocator
      (get_stored_allocator_arg_t arg = get_stored_allocator_arg_t()) const BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCE(const stored_allocator_type, m_flat_tree.get_stored_allocator(arg));  }

   BOOST_CONTAINER_NODISCARD inline iterator begin() BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.begin());  }

   BOOST_CONTAINER_NODISCARD inline const_iterator begin() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator, m_flat_tree.begin());  }

   BOOST_CONTAINER_NODISCARD inline iterator end() BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.end());  }

   BOOST_CONTAINER_NODISCARD inline const_iterator end() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator, m_flat_tree.end());  }

   BOOST_CONTAINER_NODISCARD inline reverse_iterator rbegin() BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(reverse_iterator, m_flat_tree.rbegin());  }

   BOOST_CONTAINER_NODISCARD inline const_reverse_iterator rbegin() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(const_reverse_iterator, m_flat_tree.rbegin());  }

   BOOST_CONTAINER_NODISCARD inline reverse_iterator rend() BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(reverse_iterator, m_flat_tree.rend());  }

   BOOST_CONTAINER_NODISCARD inline const_reverse_iterator rend() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(const_reverse_iterator, m_flat_tree.rend());  }

   BOOST_CONTAINER_NODISCARD inline const_iterator cbegin() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator, m_flat_tree.cbegin());  }

   BOOST_CONTAINER_NODISCARD inline const_iterator cend() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator, m_flat_tree.cend());  }

   BOOST_CONTAINER_NODISCARD inline const_reverse_iterator crbegin() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(const_reverse_iterator, m_flat_tree.crbegin());  }

   BOOST_CONTAINER_NODISCARD inline const_reverse_iterator crend() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(const_reverse_iterator, m_flat_tree.crend());  }

   BOOST_CONTAINER_NODISCARD inline bool empty() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return m_flat_tree.empty();  }

   BOOST_CONTAINER_NODISCARD inline size_type size() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return m_flat_tree.size();  }

   BOOST_CONTAINER_NODISCARD inline size_type max_size() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return m_flat_tree.max_size();  }

   BOOST_CONTAINER_NODISCARD inline size_type capacity() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return m_flat_tree.capacity();  }

   BOOST_CONTAINER_FORCEINLINE void reserve(size_type cnt)
   {  m_flat_tree.reserve(cnt);  }

   BOOST_CONTAINER_FORCEINLINE void shrink_to_fit()
   {  m_flat_tree.shrink_to_fit();  }

   BOOST_CONTAINER_NODISCARD inline iterator nth(size_type n) BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.nth(n));  }

   BOOST_CONTAINER_NODISCARD inline const_iterator nth(size_type n) const BOOST_NOEXCEPT_OR_NOTHROW
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator, m_flat_tree.nth(n));  }

   BOOST_CONTAINER_NODISCARD inline size_type index_of(iterator p) BOOST_NOEXCEPT_OR_NOTHROW
   {  return m_flat_tree.index_of(BOOST_CONTAINER_FORCECOPY(impl_iterator, p));  }

   BOOST_CONTAINER_NODISCARD inline size_type index_of(const_iterator p) const BOOST_NOEXCEPT_OR_NOTHROW
   {  return m_flat_tree.index_of(BOOST_CONTAINER_FORCECOPY(impl_const_iterator, p));  }

   BOOST_CONTAINER_FORCEINLINE iterator erase(const_iterator p)
      BOOST_NOEXCEPT_IF(noexcept(boost::move_detail::declval<sequence_type&>().erase
         (boost::move_detail::declval<const_iterator>())))
   {
      return BOOST_CONTAINER_FORCECOPY(iterator,
         m_flat_tree.erase(BOOST_CONTAINER_FORCECOPY(impl_const_iterator, p)));
   }

   BOOST_CONTAINER_FORCEINLINE iterator erase(const_iterator first, const_iterator last)
      BOOST_NOEXCEPT_IF(noexcept(boost::move_detail::declval<sequence_type&>().erase
         (boost::move_detail::declval<const_iterator>(), boost::move_detail::declval<const_iterator>())))
   {
      return BOOST_CONTAINER_FORCECOPY(iterator,
         m_flat_tree.erase( BOOST_CONTAINER_FORCECOPY(impl_const_iterator, first)
                          , BOOST_CONTAINER_FORCECOPY(impl_const_iterator, last)));
   }

   BOOST_CONTAINER_FORCEINLINE size_type erase(const key_type& x)
   {  return m_flat_tree.erase(x);  }

   template <class K>
   BOOST_CONTAINER_FORCEINLINE typename dtl::enable_if_transparent_key<flat_map_tree_adaptor, K, size_type>::type
      erase(BOOST_FWD_REF(K) x)
   {  return m_flat_tree.erase(boost::forward<K>(x));  }

   BOOST_CONTAINER_NODISCARD inline size_type count(const key_type& x) const
   {  return m_flat_tree.count(x);  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline size_type count(const K& x) const
   {  return m_flat_tree.count(x);  }

   BOOST_CONTAINER_NODISCARD inline iterator_iterator_t equal_range(const key_type& x)
   {  return BOOST_CONTAINER_FORCECOPY(iterator_iterator_t, m_flat_tree.equal_range(x));  }

   BOOST_CONTAINER_NODISCARD inline const_iterator_const_iterator_t equal_range(const key_type& x) const
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator_const_iterator_t, m_flat_tree.equal_range(x));  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline iterator_iterator_t equal_range(const K& x)
   {  return BOOST_CONTAINER_FORCECOPY(iterator_iterator_t, m_flat_tree.equal_range(x));  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline const_iterator_const_iterator_t equal_range(const K& x) const
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator_const_iterator_t, m_flat_tree.equal_range(x));  }

   BOOST_CONTAINER_FORCEINLINE void clear() BOOST_NOEXCEPT_OR_NOTHROW
   {  m_flat_tree.clear();  }

   BOOST_CONTAINER_NODISCARD inline key_compare key_comp() const
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_copy_constructible<key_compare>::value)
   {  return BOOST_CONTAINER_FORCECOPY(key_compare, m_flat_tree.key_comp());  }

   BOOST_CONTAINER_NODISCARD inline value_compare value_comp() const
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_copy_constructible<key_compare>::value)
   {  return value_compare(BOOST_CONTAINER_FORCECOPY(key_compare, m_flat_tree.key_comp()));  }

   BOOST_CONTAINER_NODISCARD inline iterator find(const key_type& x)
   {  return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.find(x));  }

   BOOST_CONTAINER_NODISCARD inline const_iterator find(const key_type& x) const
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator, m_flat_tree.find(x));  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline iterator find(const K& x)
   {  return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.find(x));  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline const_iterator find(const K& x) const
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator, m_flat_tree.find(x));  }

   BOOST_CONTAINER_NODISCARD inline bool contains(const key_type& x) const
   {  return m_flat_tree.find(x) != m_flat_tree.end();  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline bool contains(const K& x) const
   {  return m_flat_tree.find(x) != m_flat_tree.end();  }

   BOOST_CONTAINER_NODISCARD inline iterator lower_bound(const key_type& x)
   {  return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.lower_bound(x));  }

   BOOST_CONTAINER_NODISCARD inline const_iterator lower_bound(const key_type& x) const
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator, m_flat_tree.lower_bound(x));  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline iterator lower_bound(const K& x)
   {  return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.lower_bound(x));  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline const_iterator lower_bound(const K& x) const
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator, m_flat_tree.lower_bound(x));  }

   BOOST_CONTAINER_NODISCARD inline iterator upper_bound(const key_type& x)
   {  return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.upper_bound(x));  }

   BOOST_CONTAINER_NODISCARD inline const_iterator upper_bound(const key_type& x) const
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator, m_flat_tree.upper_bound(x));  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline iterator upper_bound(const K& x)
   {  return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.upper_bound(x));  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline const_iterator upper_bound(const K& x) const
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator, m_flat_tree.upper_bound(x));  }

   BOOST_CONTAINER_NODISCARD inline sequence_type extract_sequence()
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_move_constructible<sequence_type>::value)
   {
      const flat_tree_clear_on_exit
         <impl_sequence_type, !dtl::is_nothrow_move_constructible<impl_sequence_type>::value> guard(m_flat_tree.get_sequence_ref());
      (void)guard;
      return boost::move(BOOST_CONTAINER_FORCE(sequence_type, m_flat_tree.get_sequence_ref()));
   }

   BOOST_CONTAINER_FORCEINLINE const sequence_type & sequence() const BOOST_NOEXCEPT
   {  return BOOST_CONTAINER_FORCE(sequence_type, m_flat_tree.sequence());  }

   BOOST_CONTAINER_NODISCARD inline friend bool operator==(const flat_map_tree_adaptor& x, const flat_map_tree_adaptor& y)
   {  return x.size() == y.size() && ::boost::container::algo_equal(x.begin(), x.end(), y.begin());  }

   BOOST_CONTAINER_NODISCARD inline friend bool operator!=(const flat_map_tree_adaptor& x, const flat_map_tree_adaptor& y)
   {  return !(x == y);  }

   BOOST_CONTAINER_NODISCARD inline friend bool operator<(const flat_map_tree_adaptor& x, const flat_map_tree_adaptor& y)
   {  return ::boost::container::algo_lexicographical_compare(x.begin(), x.end(), y.begin(), y.end());  }

   BOOST_CONTAINER_NODISCARD inline friend bool operator>(const flat_map_tree_adaptor& x, const flat_map_tree_adaptor& y)
   {  return y < x;  }

   BOOST_CONTAINER_NODISCARD inline friend bool operator<=(const flat_map_tree_adaptor& x, const flat_map_tree_adaptor& y)
   {  return !(y < x);  }

   BOOST_CONTAINER_NODISCARD inline friend bool operator>=(const flat_map_tree_adaptor& x, const flat_map_tree_adaptor& y)
   {  return !(x < y);  }

   BOOST_CONTAINER_FORCEINLINE impl_sequence_type &get_impl_sequence_ref()
   {  return m_flat_tree.get_sequence_ref();  }

   protected:

   #define BOOST_CONTAINER_FLAT_MAP_TREE_ADAPTOR_EMPLACE_CODE(N) \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE iterator_bool_t emplace_unique(BOOST_MOVE_UREF##N)\
   {  return BOOST_CONTAINER_FORCECOPY(iterator_bool_t, m_flat_tree.emplace_unique(BOOST_MOVE_FWD##N));  }\
   \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE iterator emplace_hint_unique(const_iterator hint BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.emplace_hint_unique\
         (BOOST_CONTAINER_FORCECOPY(impl_const_iterator, hint) BOOST_MOVE_I##N BOOST_MOVE_FWD##N));\
   }\
   \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE iterator emplace_equal(BOOST_MOVE_UREF##N)\
   {  return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.emplace_equal(BOOST_MOVE_FWD##N));  }\
   \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE iterator emplace_hint_equal(const_iterator hint BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      return BOOST_CONTAINER_FORCECOPY(iterator, m_flat_tree.emplace_hint_equal\
         (BOOST_CONTAINER_FORCECOPY(impl_const_iterator, hint) BOOST_MOVE_I##N BOOST_MOVE_FWD##N));\
   }\
   \
   template <class K BOOST_MOVE_I##N BOOST_MOVE_CLASS##N> \
   BOOST_CONTAINER_FORCEINLINE iterator_bool_t try_emplace(BOOST_FWD_REF(K) k BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      return BOOST_CONTAINER_FORCECOPY(iterator_bool_t,\
         m_flat_tree.try_emplace(boost::forward<K>(k) BOOST_MOVE_I##N BOOST_MOVE_FWD##N));\
   }\
   \
   template <class K BOOST_MOVE_I##N BOOST_MOVE_CLASS##N> \
   BOOST_CONTAINER_FORCEINLINE iterator_bool_t try_emplace(const_iterator hint, BOOST_FWD_REF(K) k BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      return BOOST_CONTAINER_FORCECOPY(iterator_bool_t, m_flat_tree.try_emplace\
         (BOOST_CONTAINER_FORCECOPY(impl_const_iterator, hint), boost::forward<K>(k) BOOST_MOVE_I##N BOOST_MOVE_FWD##N));\
   }
   //
   BOOST_MOVE_ITERATE_0TO9(BOOST_CONTAINER_FLAT_MAP_TREE_ADAPTOR_EMPLACE_CODE)
   #undef BOOST_CONTAINER_FLAT_MAP_TREE_ADAPTOR_EMPLACE_CODE

   template <class K, class M>
   BOOST_CONTAINER_FORCEINLINE iterator_bool_t insert_or_assign(BOOST_FWD_REF(K) k, BOOST_FWD_REF(M) obj)
   {
      return BOOST_CONTAINER_FORCECOPY(iterator_bool_t,
         m_flat_tree.insert_or_assign(boost::forward<K>(k), boost::forward<M>(obj)));
   }

   template <class K, class M>
   BOOST_CONTAINER_FORCEINLINE iterator_bool_t insert_or_assign(const_iterator hint, BOOST_FWD_REF(K) k, BOOST_FWD_REF(M) obj)
   {
      return BOOST_CONTAINER_FORCECOPY(iterator_bool_t, m_flat_tree.insert_or_assign
         (BOOST_CONTAINER_FORCECOPY(impl_const_iterator, hint), boost::forward<K>(k), boost::forward<M>(obj)));
   }

   BOOST_CONTAINER_FORCEINLINE iterator_bool_t insert_unique(const value_type& x)
   {
      return BOOST_CONTAINER_FORCECOPY(iterator_bool_t,
         m_flat_tree.insert_unique(BOOST_CONTAINER_FORCE(const impl_value_type, x)));
   }

   BOOST_CONTAINER_FORCEINLINE iterator_bool_t insert_unique(BOOST_RV_REF(value_type) x)
   {
      return BOOST_CONTAINER_FORCECOPY(iterator_bool_t,
         m_flat_tree.insert_unique(boost::move(BOOST_CONTAINER_FORCE(impl_value_type, x))));
   }

   BOOST_CONTAINER_FORCEINLINE iterator insert_unique(const_iterator p, const value_type& x)
   {
      return BOOST_CONTAINER_FORCECOPY(iterator,
         m_flat_tree.insert_unique( BOOST_CONTAINER_FORCECOPY(impl_const_iterator, p)
                                  , BOOST_CONTAINER_FORCE(const impl_value_type, x)));
   }

   BOOST_CONTAINER_FORCEINLINE iterator insert_unique(const_iterator p, BOOST_RV_REF(value_type) x)
   {
      return BOOST_CONTAINER_FORCECOPY(iterator,
         m_flat_tree.insert_unique( BOOST_CONTAINER_FORCECOPY(impl_const_iterator, p)
                                  , boost::move(BOOST_CONTAINER_FORCE(impl_value_type, x))));
   }

   BOOST_CONTAINER_FORCEINLINE iterator insert_equal(const value_type& x)
   {
      return BOOST_CONTAINER_FORCECOPY(iterator,
         m_flat_tree.insert_equal(BOOST_CONTAINER_FORCE(const impl_value_type, x)));
   }

   BOOST_CONTAINER_FORCEINLINE iterator insert_equal(const_iterator p, const value_type& x)
   {
      return BOOST_CONTAINER_FORCECOPY(iterator,
         m_flat_tree.insert_equal( BOOST_CONTAINER_FORCECOPY(impl_const_iterator, p)
                                 , BOOST_CONTAINER_FORCE(const impl_value_type, x)));
   }

   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE void insert_unique_range(InputIterator first, InputIterator last)
   {  m_flat_tree.insert_unique_range(first, last);  }

   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE void insert_unique_range(ordered_unique_range_t, InputIterator first, InputIterator last)
   {  m_flat_tree.insert_unique_range(ordered_unique_range, first, last);  }

   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE void insert_equal_range(InputIterator first, InputIterator last)
   {  m_flat_tree.insert_equal_range(first, last);  }

   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE void insert_equal_range(ordered_range_t, InputIterator first, InputIterator last)
   {  m_flat_tree.insert_equal_range(ordered_range, first, last);  }

   template<class C2>
   BOOST_CONTAINER_FORCEINLINE void merge_unique(flat_map_tree_adaptor<Key, T, C2, AllocatorOrContainer>& source)
   {  m_flat_tree.merge_unique(source.m_flat_tree);  }

   template<class C2>
   BOOST_CONTAINER_FORCEINLINE void merge_equal(flat_map_tree_adaptor<Key, T, C2, AllocatorOrContainer>& source)
   {  m_flat_tree.merge_equal(source.m_flat_tree);  }

   BOOST_CONTAINER_FORCEINLINE size_type erase_unique(const key_type& x)
   {  return m_flat_tree.erase_unique(x);  }

   BOOST_CONTAINER_NODISCARD inline iterator_iterator_t lower_bound_range(const key_type& x)
   {  return BOOST_CONTAINER_FORCECOPY(iterator_iterator_t, m_flat_tree.lower_bound_range(x));  }

   BOOST_CONTAINER_NODISCARD inline const_iterator_const_iterator_t lower_bound_range(const key_type& x) const
   {  return BOOST_CONTAINER_FORCECOPY(const_iterator_const_iterator_t, m_flat_tree.lower_bound_range(x));  }

   BOOST_CONTAINER_FORCEINLINE void adopt_sequence_unique(BOOST_RV_REF(sequence_type) seq)
   {  m_flat_tree.adopt_sequence_unique(boost::move(BOOST_CONTAINER_FORCE(impl_sequence_type, seq)));  }

   BOOST_CONTAINER_FORCEINLINE void adopt_sequence_unique(ordered_unique_range_t, BOOST_RV_REF(sequence_type) seq)
   {  m_flat_tree.adopt_sequence_unique(ordered_unique_range_t(), boost::move(BOOST_CONTAINER_FORCE(impl_sequence_type, seq)));  }

   BOOST_CONTAINER_FORCEINLINE void adopt_sequence_equal(BOOST_RV_REF(sequence_type) seq)
   {  m_flat_tree.adopt_sequence_equal(boost::move(BOOST_CONTAINER_FORCE(impl_sequence_type, seq)));  }

   BOOST_CONTAINER_FORCEINLINE void adopt_sequence_equal(ordered_range_t, BOOST_RV_REF(sequence_type) seq)
   {  m_flat_tree.adopt_sequence_equal(ordered_range_t(), boost::move(BOOST_CONTAINER_FORCE(impl_sequence_type, seq)));  }
};

template <class Key, class T, class Compare, class AllocatorOrContainer>
struct flat_map_tree
{
   typedef flat_map_tree_adaptor<Key, T, Compare, AllocatorOrContainer>    type;
   typedef typename type::impl_tree_t                                      impl_tree_t;
};

template<class Value, class Pred>
struct flat_map_value_pred
{
   Pred &pred;

   explicit flat_map_value_pred(Pred &p)
      : pred(p)
   {}

   template<class ImplValue>
   bool operator()(ImplValue &v) const
   {  return pred(BOOST_CONTAINER_FORCE(Value, v));  }
};

template<class Tree, class Pred>
BOOST_CONTAINER_FORCEINLINE typename Tree::size_type flat_map_erase_if(Tree &t, Pred pred)
{
   return (flat_tree_container_erase_if)
      (t.get_impl_sequence_ref(), flat_map_value_pred<typename Tree::value_type, Pred>(pred));
}

#endif   //BOOST_CONTAINER_STD_PAIR_IS_MOVABLE

}  //namespace dtl {

#endif   //#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

//! A flat_map is a kind of associative container that supports unique keys (contains at
//! most one of each key value) and provides for fast retrieval of values of another
//! type T based on the keys.
//!
//! A flat_map satisfies all of the requirements of a container, a reversible
//! container and an associative container. A flat_map also provides
//! most operations described for unique keys. For a
//! flat_map<Key,T> the key_type is Key and the value_type is std::pair<Key,T>
//! (unlike std::map<Key, T> which value_type is std::pair<<b>const</b> Key, T>).
//!
//! flat_map is similar to std::map but it's implemented by as an ordered sequence container.
//! The underlying sequence container is by default <i>vector</i> but it can also work
//! user-provided vector-like SequenceContainers (like <i>static_vector</i> or <i>small_vector</i>).
//!
//! Using vector-like sequence containers means that inserting a new element into a flat_map might invalidate
//! previous iterators and references (unless that sequence container is <i>stable_vector</i> or a similar
//! container that offers stable pointers and references). Similarly, erasing an element might invalidate
//! iterators and references pointing to the erased element and to the elements that come after it.
//! swap() and the moves follow the rules of the sequence container. For example, with vector they keep
//! the iterators, references and pointers to the elements valid, and they refer to the same elements in
//! the other container.
//!
//! This container provides random-access iterators.
//!
//! \tparam Key is the key_type of the map
//! \tparam Value is the <code>mapped_type</code>
//! \tparam Compare is the ordering function for Keys (e.g. <i>std::less<Key></i>).
//! \tparam AllocatorOrContainer is either:
//!   - The allocator to allocate <code>value_type</code>s (e.g. <i>allocator< std::pair<Key, T> > </i>).
//!     (in this case <i>sequence_type</i> will be vector<value_type, AllocatorOrContainer>)
//!   - The SequenceContainer to be used as the underlying <i>sequence_type</i>. It must be a vector-like
//!     sequence container with random-access iterators that meets the standard requirements of an
//!     allocator-aware container.
//!     If the insertion of one element throws, it must have no effects, unless the exception is thrown by the
//!     construction of the new element, by a copy/move construction (all of them through the allocator) or by a
//!     copy/move assignment of <code>value_type</code>. In these cases the sequence must only stay valid. This
//!     requirement is weaker than the guarantees of the standard <i>vector</i> and <i>deque</i>.
//!     <code>size()</code> and <code>max_size()</code> must not throw.
#ifdef BOOST_CONTAINER_DOXYGEN_INVOKED
template <class Key, class T, class Compare = std::less<Key>, class AllocatorOrContainer = new_allocator< std::pair< Key, T> > >
#else
template <class Key, class T, class Compare, class AllocatorOrContainer>
#endif
class flat_map
   ///@cond
   : public dtl::flat_map_tree<Key, T, Compare, AllocatorOrContainer>::type
   ///@endcond
{
   #ifndef BOOST_CONTAINER_DOXYGEN_INVOKED
   private:
   BOOST_COPYABLE_AND_MOVABLE(flat_map)
   typedef typename dtl::flat_map_tree<Key, T, Compare, AllocatorOrContainer>::type tree_t;
   typedef typename dtl::flat_map_tree<Key, T, Compare, AllocatorOrContainer>::impl_tree_t impl_tree_t;
   typedef dtl::pair<Key, T>                             dtl_pair_t;

   public:
   typedef typename impl_tree_t::stored_allocator_type   impl_stored_allocator_type;
   #endif   //#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

   public:

   //////////////////////////////////////////////
   //
   //                    types
   //
   //////////////////////////////////////////////
   typedef Key                                                                      key_type;
   typedef T                                                                        mapped_type;
   typedef Compare                                                                  key_compare;
   typedef std::pair<Key, T>                                                        value_type;
   typedef typename BOOST_CONTAINER_IMPDEF(tree_t::sequence_type)                   sequence_type;
   typedef typename sequence_type::allocator_type                                   allocator_type;
   typedef boost::container::allocator_traits<allocator_type>                     allocator_traits_type;
   typedef typename sequence_type::pointer                                          pointer;
   typedef typename sequence_type::const_pointer                                    const_pointer;
   typedef typename sequence_type::reference                                        reference;
   typedef typename sequence_type::const_reference                                  const_reference;
   typedef typename sequence_type::size_type                                        size_type;
   typedef typename sequence_type::difference_type                                  difference_type;
   typedef typename BOOST_CONTAINER_IMPDEF(tree_t::stored_allocator_type)           stored_allocator_type;
   typedef typename BOOST_CONTAINER_IMPDEF(tree_t::value_compare)                   value_compare;

   typedef typename sequence_type::iterator                                         iterator;
   typedef typename sequence_type::const_iterator                                   const_iterator;
   typedef typename sequence_type::reverse_iterator                                 reverse_iterator;
   typedef typename sequence_type::const_reverse_iterator                           const_reverse_iterator;
   typedef typename BOOST_CONTAINER_IMPDEF(impl_tree_t::value_type)                             movable_value_type;

   //AllocatorOrContainer::value_type must be std::pair<Key, T>
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<std::pair<Key, T>, value_type>::value));

   //////////////////////////////////////////////
   //
   //          construct/copy/destroy
   //
   //////////////////////////////////////////////

   //! <b>Effects</b>: Default constructs an empty flat_map.
   //!
   //! <b>Throws</b>: Nothing if the default constructors of sequence_type and Compare
   //!   cannot throw.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE flat_map() BOOST_NOEXCEPT_IF(dtl::is_nothrow_default_constructible<sequence_type>::value &&
                        dtl::is_nothrow_default_constructible<Compare>::value)
      : tree_t()
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified allocator.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE explicit flat_map(const allocator_type& a)
      : tree_t(a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified
   //! comparison object.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE explicit flat_map(const Compare& comp)
      : tree_t(comp)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified
   //! comparison object and allocator.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE flat_map(const Compare& comp, const allocator_type& a)
      : tree_t(comp, a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map and
   //! and inserts elements from the range [first ,last ).
   //!
   //! <b>Complexity</b>: Linear in N if the range [first ,last ) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE flat_map(InputIterator first, InputIterator last)
      : tree_t(true, first, last)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified
   //! allocator, and inserts elements from the range [first ,last ).
   //!
   //! <b>Complexity</b>: Linear in N if the range [first ,last ) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE flat_map(InputIterator first, InputIterator last, const allocator_type& a)
      : tree_t(true, first, last, a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified comparison object and
   //! and inserts elements from the range [first ,last ).
   //!
   //! <b>Complexity</b>: Linear in N if the range [first ,last ) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE flat_map(InputIterator first, InputIterator last, const Compare& comp)
      : tree_t(true, first, last, comp)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified comparison object and
   //! allocator, and inserts elements from the range [first ,last ).
   //!
   //! <b>Complexity</b>: Linear in N if the range [first ,last ) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE flat_map(InputIterator first, InputIterator last, const Compare& comp, const allocator_type& a)
      : tree_t(true, first, last, comp, a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map
   //! and inserts elements from the ordered range [first ,last). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [first ,last) must be ordered according to the predicate.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_map(ordered_unique_range_t, InputIterator first, InputIterator last)
      : tree_t(ordered_unique_range, first, last)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified comparison object and
   //! inserts elements from the ordered range [first ,last). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [first ,last) must be ordered according to the predicate.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_map(ordered_unique_range_t, InputIterator first, InputIterator last, const Compare& comp)
      : tree_t(ordered_unique_range, first, last, comp)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified comparison object and
   //! allocator, and inserts elements from the ordered range [first ,last). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [first ,last) must be ordered according to the predicate.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_map(ordered_unique_range_t, InputIterator first, InputIterator last, const Compare& comp, const allocator_type& a)
      : tree_t(ordered_unique_range, first, last, comp, a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified allocator and
   //! inserts elements from the ordered range [first ,last). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [first ,last) must be ordered according to the predicate.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
      flat_map(ordered_unique_range_t, InputIterator first, InputIterator last, const allocator_type& a)
      : tree_t(ordered_unique_range, first, last, Compare(), a)
   {}

#if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   //! <b>Effects</b>: Constructs an empty flat_map and
   //! inserts elements from the range [il.begin() ,il.end()).
   //!
   //! <b>Complexity</b>: Linear in N if the range [il.begin(), il.end()) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   BOOST_CONTAINER_FORCEINLINE flat_map(std::initializer_list<value_type> il)
      : tree_t(true, il.begin(), il.end())
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified
   //! allocator, and inserts elements from the range [il.begin() ,il.end()).
   //!
   //! <b>Complexity</b>: Linear in N if the range [il.begin(), il.end()) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   BOOST_CONTAINER_FORCEINLINE flat_map(std::initializer_list<value_type> il, const allocator_type& a)
      : tree_t(true, il.begin(), il.end(), a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified comparison object and
   //! inserts elements from the range [il.begin() ,il.end()).
   //!
   //! <b>Complexity</b>: Linear in N if the range [il.begin(), il.end()) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   BOOST_CONTAINER_FORCEINLINE flat_map(std::initializer_list<value_type> il, const Compare& comp)
      : tree_t(true, il.begin(), il.end(), comp)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified comparison object and
   //! allocator, and inserts elements from the range [il.begin() ,il.end()).
   //!
   //! <b>Complexity</b>: Linear in N if the range [il.begin(), il.end()) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   BOOST_CONTAINER_FORCEINLINE flat_map(std::initializer_list<value_type> il, const Compare& comp, const allocator_type& a)
      : tree_t(true, il.begin(), il.end(), comp, a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using and
   //! inserts elements from the ordered unique range [il.begin(), il.end()). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [il.begin(), il.end()) must be ordered according to the predicate and must be
   //! unique values.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_FORCEINLINE flat_map(ordered_unique_range_t, std::initializer_list<value_type> il)
      : tree_t(ordered_unique_range, il.begin(), il.end())
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified comparison object and
   //! inserts elements from the ordered unique range [il.begin(), il.end()). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [il.begin(), il.end()) must be ordered according to the predicate and must be
   //! unique values.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_FORCEINLINE flat_map(ordered_unique_range_t, std::initializer_list<value_type> il, const Compare& comp)
      : tree_t(ordered_unique_range, il.begin(), il.end(), comp)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified comparison object and
   //! allocator, and inserts elements from the ordered unique range [il.begin(), il.end()). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [il.begin(), il.end()) must be ordered according to the predicate and must be
   //! unique values.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_FORCEINLINE flat_map(ordered_unique_range_t, std::initializer_list<value_type> il, const Compare& comp, const allocator_type& a)
      : tree_t(ordered_unique_range, il.begin(), il.end(), comp, a)
   {}
#endif

   //! <b>Effects</b>: Copy constructs a flat_map.
   //!
   //! <b>Complexity</b>: Linear in x.size().
   BOOST_CONTAINER_FORCEINLINE flat_map(const flat_map& x)
      : tree_t(static_cast<const tree_t&>(x))
   {}

   //! <b>Effects</b>: Move constructs a flat_map.
   //!   Constructs *this using x's resources.
   //!
   //! <b>Throws</b>: Nothing if the move constructor of sequence_type and the copy
   //!   constructor of Compare cannot throw.
   //!
   //! <b>Complexity</b>: Constant.
   //!
   //! <b>Postcondition</b>: x is emptied.
   BOOST_CONTAINER_FORCEINLINE flat_map(BOOST_RV_REF(flat_map) x)
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_move_constructible<sequence_type>::value &&
                        dtl::is_nothrow_copy_constructible<Compare>::value)
      : tree_t(BOOST_MOVE_BASE(tree_t, x))
   {}

   //! <b>Effects</b>: Copy constructs a flat_map using the specified allocator.
   //!
   //! <b>Complexity</b>: Linear in x.size().
   BOOST_CONTAINER_FORCEINLINE flat_map(const flat_map& x, const BOOST_CONTAINER_DOC1ST(allocator_type, typename dtl::type_identity<allocator_type>::type) &a)
      : tree_t(static_cast<const tree_t&>(x), a)
   {}

   //! <b>Effects</b>: Move constructs a flat_map using the specified allocator.
   //!   Constructs *this using x's resources.
   //!
   //! <b>Complexity</b>: Constant if x.get_allocator() == a, linear otherwise.
   BOOST_CONTAINER_FORCEINLINE flat_map(BOOST_RV_REF(flat_map) x, const BOOST_CONTAINER_DOC1ST(allocator_type, typename dtl::type_identity<allocator_type>::type) &a)
      : tree_t(BOOST_MOVE_BASE(tree_t, x), a)
   {}

   //! <b>Effects</b>: Makes *this a copy of x.
   //!
   //! <b>Complexity</b>: Linear in x.size().
   BOOST_CONTAINER_FORCEINLINE flat_map& operator=(BOOST_COPY_ASSIGN_REF(flat_map) x)
   {  this->tree_t::operator=(static_cast<const tree_t&>(x));   return *this;  }

   //! <b>Effects</b>: Move assignment. Move assigns the underlying sequence of x to *this.
   //!
   //! <b>Throws</b>: If allocator_traits_type::propagate_on_container_move_assignment
   //!   is false and (allocation throws or value_type's move constructor throws).
   //!   Nothing if the move assignment of sequence_type and the copy assignment
   //!   of Compare cannot throw.
   //!
   //! <b>Complexity</b>: Constant if allocator_traits_type::
   //!   propagate_on_container_move_assignment is true or
   //!   this->get_allocator() == x.get_allocator(). Linear otherwise.
   BOOST_CONTAINER_FORCEINLINE flat_map& operator=(BOOST_RV_REF(flat_map) x)
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_move_assignable<sequence_type>::value &&
                        dtl::is_nothrow_copy_assignable<Compare>::value)
   {  this->tree_t::operator=(BOOST_MOVE_BASE(tree_t, x));   return *this;  }

#if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   //! <b>Effects</b>: Assign elements from il to *this
   flat_map& operator=(std::initializer_list<value_type> il)
   {
      this->clear();
      this->insert(il.begin(), il.end());
      return *this;
   }
#endif

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Returns a copy of the allocator that
   //!   was passed to the object's constructor.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD allocator_type get_allocator() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Requires</b>: The sequence container has get_stored_allocator(). Otherwise
   //!   a call does not compile.
   //!
   //! <b>Effects</b>: Returns a reference to the internal allocator.
   //!
   //! <b>Throws</b>: Nothing
   //!
   //! <b>Complexity</b>: Constant.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_NODISCARD stored_allocator_type &get_stored_allocator() BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Requires</b>: The sequence container has get_stored_allocator(). Otherwise
   //!   a call does not compile.
   //!
   //! <b>Effects</b>: Returns a reference to the internal allocator.
   //!
   //! <b>Throws</b>: Nothing
   //!
   //! <b>Complexity</b>: Constant.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_NODISCARD const stored_allocator_type &get_stored_allocator() const BOOST_NOEXCEPT_OR_NOTHROW;

   //////////////////////////////////////////////
   //
   //                iterators
   //
   //////////////////////////////////////////////

   //! <b>Effects</b>: Returns an iterator to the first element contained in the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD iterator begin() BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_iterator to the first element contained in the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_iterator begin() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns an iterator to the end of the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD iterator end() BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_iterator to the end of the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_iterator end() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a reverse_iterator pointing to the beginning
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD reverse_iterator rbegin() BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_reverse_iterator pointing to the beginning
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_reverse_iterator rbegin() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a reverse_iterator pointing to the end
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD reverse_iterator rend() BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_reverse_iterator pointing to the end
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_reverse_iterator rend() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_iterator to the first element contained in the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_iterator cbegin() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_iterator to the end of the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_iterator cend() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_reverse_iterator pointing to the beginning
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_reverse_iterator crbegin() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_reverse_iterator pointing to the end
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_reverse_iterator crend() const BOOST_NOEXCEPT_OR_NOTHROW;

   //////////////////////////////////////////////
   //
   //                capacity
   //
   //////////////////////////////////////////////

   //! <b>Effects</b>: Returns true if the container contains no elements.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD bool empty() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns the number of the elements contained in the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD size_type size() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns the largest possible size of the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD size_type max_size() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Number of elements for which memory has been allocated.
   //!   capacity() is always greater than or equal to size().
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD size_type capacity() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: If n is less than or equal to capacity(), or the
   //!   underlying container has no `reserve` member, this call has no
   //!   effect. Otherwise, it is a request for allocation of additional memory.
   //!   If the request is successful, then capacity() is greater than or equal to
   //!   n; otherwise, capacity() is unchanged. In either case, size() is unchanged.
   //!
   //! <b>Throws</b>: If memory allocation throws, or the move construction of an element (with the
   //!   allocator) throws.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move construction of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Note</b>: If capacity() is less than "cnt", iterators and references to
   //!   to values might be invalidated.
   void reserve(size_type cnt);

   //! <b>Effects</b>: Tries to deallocate the excess of memory created
   //    with previous allocations. The size of the vector is unchanged
   //!
   //! <b>Throws</b>: If memory allocation throws, or the move construction of an element (with the
   //!   allocator) throws.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move construction of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Linear to size().
   void shrink_to_fit();

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //////////////////////////////////////////////
   //
   //               element access
   //
   //////////////////////////////////////////////

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED) || (defined(BOOST_CXX_VERSION) &&(BOOST_CXX_VERSION >= 201103L))
   //! Effects: If there is no key equivalent to k in the flat_map, inserts
   //!   value_type(k, T()) into the flat_map.
   //!
   //! Returns: A reference to the mapped_type corresponding to k in *this.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! Complexity: Logarithmic search time plus linear insertion time in case no equivalent key is present.
   mapped_type &operator[](const key_type& k)
   {  return this->priv_subscript(k); }

   //! Effects: If there is no key equivalent to k in the flat_map, inserts
   //! value_type(move(k), T()) into the flat_map (the key is move-constructed)
   //!
   //! Returns: A reference to the mapped_type corresponding to k in *this.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! Complexity: Logarithmic search time plus linear insertion time in case no equivalent key is present.
   mapped_type &operator[](key_type &&k)
   {  return this->priv_subscript(boost::move(k)); }

   //! <b>Precondition</b>: This overload is available only if key_compare::is_transparent exists.
   //!
   //! <b>Effects</b>: If there is no key equivalent to x in the map, inserts
   //! value_type(boost::forward<K>(k), T()) into the map
   //!
   //! <b>Returns</b>: A reference to the mapped_type corresponding to k in *this.
   //!
   //! <b>Complexity</b>: Logarithmic search time plus linear insertion time in case no equivalent key is present
   template <class K>
   BOOST_CONTAINER_FORCEINLINE BOOST_CONTAINER_DOC1ST
         ( mapped_type&
         , typename dtl::enable_if_transparent< key_compare
                                                BOOST_MOVE_I K
                                                BOOST_MOVE_I mapped_type&
                                              >::type)  //transparent
      operator[](K &&k)
   {  return this->priv_subscript(boost::forward<K>(k)); }

   #else
      BOOST_MOVE_CONVERSION_AWARE_CATCH( operator[] , key_type, mapped_type&, this->priv_subscript)
   #endif

   //! Effects: If a key equivalent to k already exists in the container, assigns forward<M>(obj)
   //! to the mapped_type corresponding to the key k. If the key does not exist, inserts the new value
   //! as if by insert, constructing it from value_type(k, forward<M>(obj)).
   //! 
   //! Returns: The bool component is true if the insertion took place and false if the assignment
   //!   took place. The iterator component is pointing at the element that was inserted or updated.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! Complexity: Logarithmic search time plus linear insertion time in case no equivalent key is present.
   template <class M>
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator, bool> insert_or_assign(const key_type& k, BOOST_FWD_REF(M) obj)
   {  return this->tree_t::insert_or_assign(k, ::boost::forward<M>(obj));  }

   //! Effects: If a key equivalent to k already exists in the container, assigns forward<M>(obj)
   //! to the mapped_type corresponding to the key k. If the key does not exist, inserts the new value
   //! as if by insert, constructing it from value_type(k, move(obj)).
   //! 
   //! Returns: The bool component is true if the insertion took place and false if the assignment
   //!   took place. The iterator component is pointing at the element that was inserted or updated.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! Complexity: Logarithmic in the size of the container.
   template <class M>
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator, bool> insert_or_assign(BOOST_RV_REF(key_type) k, BOOST_FWD_REF(M) obj)
   {  return this->tree_t::insert_or_assign(::boost::move(k), ::boost::forward<M>(obj));  }

   //! <b>Requires</b>: This overload is available only if key_compare::is_transparent exists.
   //!
   //! <b>Effects</b>: If a key equivalent to k already exists in the container, assigns forward<M>(obj)
   //! to the mapped_type corresponding to the key k. If the key does not exist, inserts the new value
   //! as if by insert, constructing it from value_type(k, move(obj)).
   //! 
   //! <b>Returns</b>: The bool component is true if the insertion took place and false if the assignment
   //!   took place. The iterator component is pointing at the element that was inserted or updated.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic in the size of the container.
   template <class K, class M>
   BOOST_CONTAINER_FORCEINLINE BOOST_CONTAINER_DOC1ST
      (std::pair<iterator BOOST_MOVE_I bool>
         , typename dtl::enable_if_transparent_key<flat_map BOOST_MOVE_I K BOOST_MOVE_I std::pair<iterator BOOST_MOVE_I bool> >::type)
      insert_or_assign(BOOST_FWD_REF(K) k, BOOST_FWD_REF(M) obj)
   {  return this->tree_t::insert_or_assign(::boost::forward<K>(k), ::boost::forward<M>(obj));  }

   //! Effects: If a key equivalent to k already exists in the container, assigns forward<M>(obj)
   //! to the mapped_type corresponding to the key k. If the key does not exist, inserts the new value
   //! as if by insert, constructing it from value_type(k, forward<M>(obj)) and the new element
   //! to the container as close as possible to the position just before hint.
   //! 
   //! <b>Returns</b>: The returned iterator points to the map element whose key is equivalent to k.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! Complexity: Logarithmic in the size of the container in general, but amortized constant if
   //! the new element is inserted just before hint.
   template <class M>
   BOOST_CONTAINER_FORCEINLINE iterator insert_or_assign(const_iterator hint, const key_type& k, BOOST_FWD_REF(M) obj)
   {  return this->tree_t::insert_or_assign(hint, k, ::boost::forward<M>(obj)).first;  }

   //! Effects: If a key equivalent to k already exists in the container, assigns forward<M>(obj)
   //! to the mapped_type corresponding to the key k. If the key does not exist, inserts the new value
   //! as if by insert, constructing it from value_type(k, move(obj)) and the new element
   //! to the container as close as possible to the position just before hint.
   //! 
   //! <b>Returns</b>: The returned iterator points to the map element whose key is equivalent to k.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! Complexity: Logarithmic in the size of the container in general, but amortized constant if
   //! the new element is inserted just before hint.
   template <class M>
   BOOST_CONTAINER_FORCEINLINE iterator insert_or_assign(const_iterator hint, BOOST_RV_REF(key_type) k, BOOST_FWD_REF(M) obj)
   {  return this->tree_t::insert_or_assign(hint, ::boost::move(k), ::boost::forward<M>(obj)).first;  }

   //! <b>Requires</b>: This overload is available only if key_compare::is_transparent exists.
   //!
   //! <b>Effects</b>: If a key equivalent to k already exists in the container, assigns forward<M>(obj)
   //! to the mapped_type corresponding to the key k. If the key does not exist, inserts the new value
   //! as if by insert, constructing it from value_type(k, move(obj)) and the new element
   //! to the container as close as possible to the position just before hint.
   //! 
   //! <b>Returns</b>: The returned iterator points to the map element whose key is equivalent to k.
   //!
   //! <b>Complexity</b>: Logarithmic in the size of the container in general, but amortized constant if
   //! the new element is inserted just before hint.
   template <class K, class M>
   BOOST_CONTAINER_DOC1ST
      ( iterator
      , typename dtl::enable_if_transparent< key_compare
                                             BOOST_MOVE_I K
                                             BOOST_MOVE_I iterator
                                           >::type)  //transparent
      insert_or_assign(const_iterator hint, BOOST_FWD_REF(K) k, BOOST_FWD_REF(M) obj)
   {  return this->tree_t::insert_or_assign(hint, ::boost::forward<K>(k), ::boost::forward<M>(obj)).first;  }

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! @copydoc ::boost::container::flat_set::nth(size_type)
   BOOST_CONTAINER_NODISCARD iterator nth(size_type n) BOOST_NOEXCEPT_OR_NOTHROW;

   //! @copydoc ::boost::container::flat_set::nth(size_type) const
   BOOST_CONTAINER_NODISCARD const_iterator nth(size_type n) const BOOST_NOEXCEPT_OR_NOTHROW;

   //! @copydoc ::boost::container::flat_set::index_of(iterator)
   BOOST_CONTAINER_NODISCARD size_type index_of(iterator p) BOOST_NOEXCEPT_OR_NOTHROW;

   //! @copydoc ::boost::container::flat_set::index_of(const_iterator) const
   BOOST_CONTAINER_NODISCARD size_type index_of(const_iterator p) const BOOST_NOEXCEPT_OR_NOTHROW;

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! Returns: A reference to the element whose key is equivalent to x.
   //!
   //! Throws: An exception object of type out_of_range if no such element is present.
   //!
   //! Complexity: logarithmic.
   BOOST_CONTAINER_NODISCARD T& at(const key_type& k)
   {  return const_cast<T&>(this->priv_at(k));  }

   //! Returns: A reference to the element whose key is equivalent to x.
   //!
   //! Throws: An exception object of type out_of_range if no such element is present.
   //!
   //! Complexity: logarithmic.
   BOOST_CONTAINER_NODISCARD const T& at(const key_type& k) const
   {  return this->priv_at(k);  }

   //! <b>Precondition</b>: This overload is available only if key_compare::is_transparent exists.
   //!
   //! Returns: A reference to the element whose key is equivalent to x.
   //!
   //! Throws: An exception object of type out_of_range if no such element is present.
   //!
   //! Complexity: logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD
      BOOST_CONTAINER_DOC1ST
         ( T&
         , typename dtl::enable_if_transparent< key_compare
                                                BOOST_MOVE_I K
                                                BOOST_MOVE_I T&
                                              >::type)  //transparent
      at(const K& k)
   {  return const_cast<T&>(this->priv_at(k));  }

   //! <b>Precondition</b>: This overload is available only if key_compare::is_transparent exists.
   //!
   //! Returns: A reference to the element whose key is equivalent to x.
   //!
   //! Throws: An exception object of type out_of_range if no such element is present.
   //!
   //! Complexity: logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD
      BOOST_CONTAINER_DOC1ST
         ( const T&
         , typename dtl::enable_if_transparent< key_compare
                                                BOOST_MOVE_I K
                                                BOOST_MOVE_I const T&
                                              >::type)  //transparent
      at(const K& k) const
   {  return this->priv_at(k);  }

   //////////////////////////////////////////////
   //
   //                modifiers
   //
   //////////////////////////////////////////////

   #if !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES) || defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Inserts an object x of type value_type constructed with
   //!   std::forward<Args>(args)... if and only if there is no element in the container
   //!   with key equivalent to the key of x.
   //!
   //! <b>Returns</b>: The bool component of the returned pair is true if and only
   //!   if the insertion takes place, and the iterator component of the pair
   //!   points to the element with key equivalent to the key of x.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time plus linear insertion
   //!   to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   template <class... Args>
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator,bool> emplace(BOOST_FWD_REF(Args)... args)
   {  return this->tree_t::emplace_unique(boost::forward<Args>(args)...); }

   //! <b>Effects</b>: Inserts an object of type value_type constructed with
   //!   std::forward<Args>(args)... in the container if and only if there is
   //!   no element in the container with key equivalent to the key of x.
   //!   p is a hint pointing to where the insert should start to search.
   //!
   //! <b>Returns</b>: An iterator pointing to the element with key equivalent
   //!   to the key of x.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time (constant if x is inserted
   //!   right before p) plus insertion linear to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   template <class... Args>
   BOOST_CONTAINER_FORCEINLINE iterator emplace_hint(const_iterator hint, BOOST_FWD_REF(Args)... args)
   {  return this->tree_t::emplace_hint_unique(hint, boost::forward<Args>(args)...);  }

   //! <b>Requires</b>: value_type shall be EmplaceConstructible into map from piecewise_construct, 
   //! forward_as_tuple(k), forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Effects</b>: If the map already contains an element whose key is equivalent to k, there is no effect. Otherwise
   //! inserts an object of type value_type constructed with piecewise_construct, forward_as_tuple(k),
   //! forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Returns</b>: The bool component of the returned pair is true if and only if the
   //! insertion took place. The returned iterator points to the map element whose key is equivalent to k.
   //! 
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic.
   template <class... Args>
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator, bool> try_emplace(const key_type& k, BOOST_FWD_REF(Args)... args)
   {  return this->tree_t::try_emplace(k, boost::forward<Args>(args)...);  }

   //! <b>Requires</b>: value_type shall be EmplaceConstructible into map from piecewise_construct, 
   //! forward_as_tuple(k), forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Effects</b>: If the map already contains an element whose key is equivalent to k, there is no effect. Otherwise
   //! inserts an object of type value_type constructed with piecewise_construct, forward_as_tuple(k),
   //! forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Returns</b>: The returned iterator points to the map element whose key is equivalent to k.
   //! 
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic in general, but amortized constant if value
   //!   is inserted right before p.
   template <class... Args>
   BOOST_CONTAINER_FORCEINLINE iterator try_emplace(const_iterator hint, const key_type &k, BOOST_FWD_REF(Args)... args)
   {  return this->tree_t::try_emplace(hint, k, boost::forward<Args>(args)...).first;  }

   //! <b>Requires</b>: value_type shall be EmplaceConstructible into map from piecewise_construct, 
   //! forward_as_tuple(move(k)), forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Effects</b>: If the map already contains an element whose key is equivalent to k, there is no effect. Otherwise
   //! inserts an object of type value_type constructed with piecewise_construct, forward_as_tuple(move(k)),
   //! forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Returns</b>: The bool component of the returned pair is true if and only if the
   //! insertion took place. The returned iterator points to the map element whose key is equivalent to k.
   //! 
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time plus linear insertion time in case the key is not present.
   template <class... Args>
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator, bool> try_emplace(BOOST_RV_REF(key_type) k, BOOST_FWD_REF(Args)... args)
   {  return this->tree_t::try_emplace(boost::move(k), boost::forward<Args>(args)...);  }

   //! <b>Requires</b>: value_type shall be EmplaceConstructible into map from piecewise_construct, 
   //! forward_as_tuple(move(k)), forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Effects</b>: If the map already contains an element whose key is equivalent to k, there is no effect. Otherwise
   //! inserts an object of type value_type constructed with piecewise_construct, forward_as_tuple(move(k)),
   //! forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Returns</b>: The returned iterator points to the map element whose key is equivalent to k.
   //! 
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic in general, but amortized constant if value
   //!   is inserted right before p. Linear insertion time in case no equivalent key is present.
   template <class... Args>
   BOOST_CONTAINER_FORCEINLINE iterator try_emplace(const_iterator hint, BOOST_RV_REF(key_type) k, BOOST_FWD_REF(Args)... args)
   {  return this->tree_t::try_emplace(hint, boost::move(k), boost::forward<Args>(args)...).first;  }

   //! <b>Precondition</b>: This overload is available only if key_compare::is_transparent exists.
   //!
   //! <b>Requires</b>: value_type shall be EmplaceConstructible into map from piecewise_construct, 
   //! forward_as_tuple(move(k)), forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Effects</b>: If the map already contains an element whose key is equivalent to k, there is no effect. Otherwise
   //! inserts an object of type value_type constructed with piecewise_construct, forward_as_tuple(move(k)),
   //! forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Returns</b>: The bool component of the returned pair is true if and only if the
   //! insertion took place. The returned iterator points to the map element whose key is equivalent to k.
   //! 
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time plus linear insertion time in case the key is not present.
   template <class K, class... Args>
   BOOST_CONTAINER_FORCEINLINE BOOST_CONTAINER_DOC1ST
      (std::pair<iterator BOOST_MOVE_I bool>
         , typename dtl::enable_if_transparent_key<flat_map BOOST_MOVE_I K BOOST_MOVE_I std::pair<iterator BOOST_MOVE_I bool> >::type)
      try_emplace(BOOST_FWD_REF(K) k, BOOST_FWD_REF(Args)... args)
   {  return this->tree_t::try_emplace(boost::forward<K>(k), boost::forward<Args>(args)...);  }

   //! <b>Precondition</b>: This overload is available only if key_compare::is_transparent exists.
   //!
   //! <b>Requires</b>: value_type shall be EmplaceConstructible into map from piecewise_construct, 
   //! forward_as_tuple(move(k)), forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Effects</b>: If the map already contains an element whose key is equivalent to k, there is no effect. Otherwise
   //! inserts an object of type value_type constructed with piecewise_construct, forward_as_tuple(move(k)),
   //! forward_as_tuple(forward<Args>(args)...).
   //! 
   //! <b>Returns</b>: The returned iterator points to the map element whose key is equivalent to k.
   //! 
   //! <b>Complexity</b>: Logarithmic in general, but amortized constant if value
   //!   is inserted right before p. Linear insertion time in case no equivalent key is present.
   template <class K, class... Args>
   BOOST_CONTAINER_FORCEINLINE BOOST_CONTAINER_DOC1ST
      ( iterator
      , typename dtl::enable_if_transparent< key_compare
                                             BOOST_MOVE_I K
                                             BOOST_MOVE_I iterator
                                           >::type)  //transparent
      try_emplace(const_iterator hint, BOOST_FWD_REF(K) k, BOOST_FWD_REF(Args)... args)
   {  return this->tree_t::try_emplace(hint, boost::forward<K>(k), boost::forward<Args>(args)...).first;  }

   #else // !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

   #define BOOST_CONTAINER_FLAT_MAP_EMPLACE_CODE(N) \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator,bool> emplace(BOOST_MOVE_UREF##N)\
   {  return this->tree_t::emplace_unique(BOOST_MOVE_FWD##N);  }\
   \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE iterator emplace_hint(const_iterator hint BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {  return this->tree_t::emplace_hint_unique(hint BOOST_MOVE_I##N BOOST_MOVE_FWD##N);  }\
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator, bool> try_emplace(const key_type& k BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {  return this->tree_t::try_emplace(k BOOST_MOVE_I##N BOOST_MOVE_FWD##N);  }\
   \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE iterator try_emplace(const_iterator hint, const key_type &k BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {  return this->tree_t::try_emplace(hint, k BOOST_MOVE_I##N BOOST_MOVE_FWD##N).first; }\
   \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator, bool> try_emplace(BOOST_RV_REF(key_type) k BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {  return this->tree_t::try_emplace(boost::move(k) BOOST_MOVE_I##N BOOST_MOVE_FWD##N);  }\
   \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE iterator try_emplace(const_iterator hint, BOOST_RV_REF(key_type) k BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {  return this->tree_t::try_emplace(hint, boost::move(k) BOOST_MOVE_I##N BOOST_MOVE_FWD##N).first; }\
   \
   template <class K BOOST_MOVE_I##N BOOST_MOVE_CLASS##N> \
          typename dtl::enable_if_transparent_key<flat_map BOOST_MOVE_I K BOOST_MOVE_I std::pair<iterator BOOST_MOVE_I bool> >::type \
      try_emplace(BOOST_FWD_REF(K) k BOOST_MOVE_I##N BOOST_MOVE_UREF##N) \
   { \
      return this->tree_t::try_emplace(boost::forward<K>(k) BOOST_MOVE_I##N BOOST_MOVE_FWD##N); \
   } \
   \
   template <class K BOOST_MOVE_I##N BOOST_MOVE_CLASS##N> \
       typename dtl::enable_if_transparent< key_compare \
                                             BOOST_MOVE_I K \
                                             BOOST_MOVE_I iterator \
                                           >::type \
      try_emplace(const_iterator hint BOOST_MOVE_I BOOST_FWD_REF(K) k BOOST_MOVE_I##N BOOST_MOVE_UREF##N) \
   { \
      return this->tree_t::try_emplace(hint BOOST_MOVE_I boost::forward<K>(k) BOOST_MOVE_I##N BOOST_MOVE_FWD##N).first; \
   }
   //
   BOOST_MOVE_ITERATE_0TO9(BOOST_CONTAINER_FLAT_MAP_EMPLACE_CODE)
   #undef BOOST_CONTAINER_FLAT_MAP_EMPLACE_CODE

   #endif   // !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

   //! <b>Effects</b>: Inserts x if and only if there is no element in the container
   //!   with key equivalent to the key of x.
   //!
   //! <b>Returns</b>: The bool component of the returned pair is true if and only
   //!   if the insertion takes place, and the iterator component of the pair
   //!   points to the element with key equivalent to the key of x.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: copy and move construction,
   //!      and copy and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time plus linear insertion
   //!   to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator,bool> insert(const value_type& x)
   {  return this->tree_t::insert_unique(x); }

   //! <b>Effects</b>: Inserts a new value_type move constructed from the pair if and
   //! only if there is no element in the container with key equivalent to the key of x.
   //!
   //! <b>Returns</b>: The bool component of the returned pair is true if and only
   //!   if the insertion takes place, and the iterator component of the pair
   //!   points to the element with key equivalent to the key of x.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time plus linear insertion
   //!   to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator,bool> insert(BOOST_RV_REF(value_type) x)
   {  return this->tree_t::insert_unique(boost::move(x));  }

   //! <b>Effects</b>: Inserts a new value_type constructed from the pair if and
   //! only if there is no element in the container with key equivalent to the key of x.
   //!
   //! <b>Returns</b>: The bool component of the returned pair is true if and only
   //!   if the insertion takes place, and the iterator component of the pair
   //!   points to the element with key equivalent to the key of x.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time plus linear insertion
   //!   to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   template <class Pair>
   BOOST_CONTAINER_FORCEINLINE BOOST_CONTAINER_DOC1ST
         ( std::pair<iterator BOOST_MOVE_I bool>
         , typename dtl::enable_if_c<dtl::is_convertible<Pair BOOST_MOVE_I dtl_pair_t>::value
            BOOST_MOVE_I std::pair<iterator BOOST_MOVE_I bool> >::type)
      insert(BOOST_FWD_REF(Pair) x)
   {  return this->tree_t::emplace_unique(boost::forward<Pair>(x));  }

   //! <b>Effects</b>: Inserts a copy of x in the container if and only if there is
   //!   no element in the container with key equivalent to the key of x.
   //!   p is a hint pointing to where the insert should start to search.
   //!
   //! <b>Returns</b>: An iterator pointing to the element with key equivalent
   //!   to the key of x.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: copy and move construction,
   //!      and copy and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time (constant if x is inserted
   //!   right before p) plus insertion linear to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   BOOST_CONTAINER_FORCEINLINE iterator insert(const_iterator p, const value_type& x)
   {  return this->tree_t::insert_unique(p, x);  }

   //! <b>Effects</b>: Inserts an element move constructed from x in the container.
   //!   p is a hint pointing to where the insert should start to search.
   //!
   //! <b>Returns</b>: An iterator pointing to the element with key equivalent to the key of x.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time (constant if x is inserted
   //!   right before p) plus insertion linear to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   BOOST_CONTAINER_FORCEINLINE iterator insert(const_iterator p, BOOST_RV_REF(value_type) x)
   {  return this->tree_t::insert_unique(p, boost::move(x));  }

   //! <b>Effects</b>: Inserts an element constructed from x in the container.
   //!   p is a hint pointing to where the insert should start to search.
   //!
   //! <b>Returns</b>: An iterator pointing to the element with key equivalent to the key of x.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time (constant if x is inserted
   //!   right before p) plus insertion linear to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   template <class Pair>
   BOOST_CONTAINER_FORCEINLINE BOOST_CONTAINER_DOC1ST
         ( iterator
         , typename dtl::enable_if_c<dtl::is_convertible<Pair BOOST_MOVE_I dtl_pair_t>::value
            BOOST_MOVE_I iterator>::type)
      insert(const_iterator p, BOOST_FWD_REF(Pair) x)
   {  return this->tree_t::emplace_hint_unique(p, boost::forward<Pair>(x));  }

   //! <b>Requires</b>: first, last are not iterators into *this.
   //!
   //! <b>Effects</b>: inserts each element from the range [first,last) if and only
   //!   if there is no element with key equivalent to the key of that element.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default) and these operations are noexcept: comparison, move construction and move
   //!      assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: N log(size()+N).
   //!
   //! <b>Note</b>: Can invalidate all iterators and references, also when no element is inserted.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE void insert(InputIterator first, InputIterator last)
   {  this->tree_t::insert_unique_range(first, last);  }

   //! <b>Requires</b>: first, last are not iterators into *this.
   //!
   //! <b>Requires</b>: [first ,last) must be ordered according to the predicate and must be
   //! unique values.
   //!
   //! <b>Effects</b>: inserts each element from the range [first,last) if and only
   //!   if there is no element with key equivalent to the key of that element. This
   //!   function is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default) and these operations are noexcept: comparison, move construction and move
   //!      assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Linear.
   //!
   //! <b>Note</b>: Can invalidate all iterators and references, also when no element is inserted.
   //!
   //! <b>Note</b>: Non-standard extension.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE void insert(ordered_unique_range_t, InputIterator first, InputIterator last)
      {  this->tree_t::insert_unique_range(ordered_unique_range, first, last); }

#if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   //! <b>Effects</b>: inserts each element from the range [il.begin(), il.end()) if and only
   //!   if there is no element with key equivalent to the key of that element.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default) and these operations are noexcept: comparison, move construction and move
   //!      assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: N log(N).
   //!
   //! <b>Note</b>: Can invalidate all iterators and references, also when no element is inserted.
   BOOST_CONTAINER_FORCEINLINE void insert(std::initializer_list<value_type> il)
   {  this->tree_t::insert_unique_range(il.begin(), il.end());  }

   //! <b>Requires</b>: [il.begin(), il.end()) must be ordered according to the predicate and must be
   //! unique values.
   //!
   //! <b>Effects</b>: inserts each element from the range [il.begin(), il.end()) if and only
   //!   if there is no element with key equivalent to the key of that element. This
   //!   function is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default) and these operations are noexcept: comparison, move construction and move
   //!      assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Linear.
   //!
   //! <b>Note</b>: Can invalidate all iterators and references, also when no element is inserted.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_FORCEINLINE void insert(ordered_unique_range_t, std::initializer_list<value_type> il)
   {  this->tree_t::insert_unique_range(ordered_unique_range, il.begin(), il.end());  }
#endif

   //! <b>Requires</b>: this->get_allocator() == source.get_allocator().
   //!
   //! <b>Effects</b>: Moves into *this each element of source whose key is not equivalent to the key
   //!   of an element of *this, using the comparison object of *this. If several elements of source
   //!   have equivalent keys, only the first one is moved. The elements that are not moved stay
   //!   in source.
   //!
   //! <b>Complexity</b>: If C2 is the same type as key_compare and it is an empty class (a comparator
   //!   without state, e.g. std::less), linear in this->size() + source.size():
   //!   both sequences are sorted and are merged in place. Otherwise the elements of source are
   //!   sorted with the comparison object of *this, and the elements that stay in source are sorted
   //!   again with the comparison object of source: N*log(N), where N is source.size(), plus the linear merge.
   //!
   //! <b>Throws</b>: If memory allocation, or the move or the comparison of elements throws.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>If an exception is thrown, source is left empty and its elements are lost.</li>
   //!   <li>No effects in *this if sequence_type is a sequence container of Boost.Container (like
   //!      <i>vector</i>, the default) and these operations are noexcept: comparison, move
   //!      construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, *this can be left empty.</li>
   //! </ul>
   //!
   //! <b>Note</b>: Invalidates all iterators and references.
   //!
   //! <b>Note</b>: Non-standard extension (the standard flat containers have no merge). Merging from a container with
   //!   the same key_compare type, if it is an empty class, is more efficient, as the elements of source
   //!   do not need to be sorted.
   template<class C2>
   BOOST_CONTAINER_FORCEINLINE void merge(flat_map<Key, T, C2, AllocatorOrContainer>& source)
   {  this->tree_t::merge_unique(source);   }

   //! @copydoc ::boost::container::flat_map::merge(flat_map<Key, T, C2, AllocatorOrContainer>&)
   template<class C2>
   BOOST_CONTAINER_FORCEINLINE void merge(BOOST_RV_REF_BEG flat_map<Key, T, C2, AllocatorOrContainer> BOOST_RV_REF_END source)
   {  return this->merge(static_cast<flat_map<Key, T, C2, AllocatorOrContainer>&>(source)); }

   //! @copydoc ::boost::container::flat_map::merge(flat_map<Key, T, C2, AllocatorOrContainer>&)
   template<class C2>
   BOOST_CONTAINER_FORCEINLINE void merge(flat_multimap<Key, T, C2, AllocatorOrContainer>& source)
   {  this->tree_t::merge_unique(source);   }

   //! @copydoc ::boost::container::flat_map::merge(flat_map<Key, T, C2, AllocatorOrContainer>&)
   template<class C2>
   BOOST_CONTAINER_FORCEINLINE void merge(BOOST_RV_REF_BEG flat_multimap<Key, T, C2, AllocatorOrContainer> BOOST_RV_REF_END source)
   {  return this->merge(static_cast<flat_multimap<Key, T, C2, AllocatorOrContainer>&>(source));  }

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Erases the element pointed to by p.
   //!
   //! <b>Returns</b>: Returns an iterator pointing to the element immediately
   //!   following q prior to the element being erased. If no such element exists,
   //!   returns end().
   //!
   //! <b>Throws</b>: Nothing if erase of sequence_type cannot throw.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move assignment of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Linear to the elements after p
   //!
   //! <b>Note</b>: Invalidates iterators and references to the erased element and to the
   //!   elements after it, and the past-the-end iterator.
   iterator erase(const_iterator p)
      BOOST_NOEXCEPT_IF(noexcept(boost::move_detail::declval<sequence_type&>().erase
         (boost::move_detail::declval<const_iterator>())));

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   #ifndef BOOST_CONTAINER_DOXYGEN_INVOKED
   using tree_t::erase;
   #endif

   //! <b>Effects</b>: If present, erases the elements in the container with key equivalent to x.
   //!
   //! <b>Returns</b>: Returns the number of erased elements.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move assignment of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time plus erasure time
   //!   linear to the elements with bigger keys.
   BOOST_CONTAINER_FORCEINLINE size_type erase(const key_type& x)
      { return this->tree_t::erase_unique(x); }

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Effects</b>: If present, erases the elements in the container with key equivalent to x.
   //!
   //! <b>Returns</b>: Returns the number of erased elements.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move assignment of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   template <class K>
   BOOST_CONTAINER_DOC1ST
      (size_type
         , typename dtl::enable_if_transparent_key<flat_map BOOST_MOVE_I K BOOST_MOVE_I size_type>::type)
      erase(BOOST_FWD_REF(K) x);

   //! <b>Effects</b>: Erases all the elements in the range [first, last).
   //!
   //! <b>Returns</b>: An iterator to the element that last pointed to before the erasure.
   //!
   //! <b>Throws</b>: Nothing if erase of sequence_type cannot throw.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move assignment of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Linear to the distance between first and last, plus the number
   //!   of elements after last.
   iterator erase(const_iterator first, const_iterator last)
      BOOST_NOEXCEPT_IF(noexcept(boost::move_detail::declval<sequence_type&>().erase
         (boost::move_detail::declval<const_iterator>(), boost::move_detail::declval<const_iterator>())));

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Swaps the contents of *this and x.
   //!
   //! <b>Throws</b>: If the swap of the comparison objects or of the sequences throws.
   //!   It is noexcept if the swaps of Compare and sequence_type are noexcept.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE void swap(flat_map& x)
      BOOST_NOEXCEPT_IF(  boost::container::dtl::is_nothrow_swappable<sequence_type>::value
                       && boost::container::dtl::is_nothrow_swappable<Compare>::value )
   { this->tree_t::swap(x); }

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: erase(begin(),end()).
   //!
   //! <b>Postcondition</b>: size() == 0.
   //!
   //! <b>Complexity</b>: linear in size().
   void clear() BOOST_NOEXCEPT_OR_NOTHROW;

   //////////////////////////////////////////////
   //
   //                observers
   //
   //////////////////////////////////////////////

   //! <b>Effects</b>: Returns the comparison object out
   //!   of which a was constructed.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD key_compare key_comp() const
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_copy_constructible<key_compare>::value);

   //! <b>Effects</b>: Returns an object of value_compare constructed out
   //!   of the comparison object.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD value_compare value_comp() const
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_copy_constructible<key_compare>::value);

   //////////////////////////////////////////////
   //
   //              map operations
   //
   //////////////////////////////////////////////

   //! <b>Returns</b>: An iterator pointing to an element with the key
   //!   equivalent to x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   BOOST_CONTAINER_NODISCARD iterator find(const key_type& x);

   //! <b>Returns</b>: A const_iterator pointing to an element with the key
   //!   equivalent to x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   BOOST_CONTAINER_NODISCARD const_iterator find(const key_type& x) const;

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: An iterator pointing to an element with the key
   //!   equivalent to x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD iterator find(const K& x);

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: A const_iterator pointing to an element with the key
   //!   equivalent to x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD const_iterator find(const K& x) const;

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   #ifndef BOOST_CONTAINER_DOXYGEN_INVOKED
   using tree_t::count;
   #endif

   //! <b>Returns</b>: The number of elements with key equivalent to x.
   //!
   //! <b>Complexity</b>: log(size())+count(k)
   BOOST_CONTAINER_NODISCARD inline
      size_type count(const key_type& x) const
      {  return static_cast<size_type>(this->tree_t::find(x) != this->tree_t::end());  }

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: The number of elements with key equivalent to x.
   //!
   //! <b>Complexity</b>: log(size())+count(k)
   template<class K>
   BOOST_CONTAINER_NODISCARD size_type count(const K& x) const;

   //! <b>Returns</b>: Returns true if there is an element with key
   //!   equivalent to key in the container, otherwise false.
   //!
   //! <b>Complexity</b>: log(size()).
   BOOST_CONTAINER_NODISCARD bool contains(const key_type& x) const;

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: Returns true if there is an element with key
   //!   equivalent to key in the container, otherwise false.
   //!
   //! <b>Complexity</b>: log(size()).
   template<typename K>
   BOOST_CONTAINER_NODISCARD bool contains(const K& x) const;

   //! <b>Returns</b>: An iterator pointing to the first element with key not less
   //!   than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   BOOST_CONTAINER_NODISCARD iterator lower_bound(const key_type& x);

   //! <b>Returns</b>: A const iterator pointing to the first element with key not
   //!   less than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   BOOST_CONTAINER_NODISCARD const_iterator lower_bound(const key_type& x) const;

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: An iterator pointing to the first element with key not less
   //!   than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD iterator lower_bound(const K& x);

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: A const iterator pointing to the first element with key not
   //!   less than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD const_iterator lower_bound(const K& x) const;

   //! <b>Returns</b>: An iterator pointing to the first element with key greater
   //!   than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   BOOST_CONTAINER_NODISCARD iterator upper_bound(const key_type& x);

   //! <b>Returns</b>: A const iterator pointing to the first element with key
   //!   greater than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   BOOST_CONTAINER_NODISCARD const_iterator upper_bound(const key_type& x) const;

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: An iterator pointing to the first element with key greater
   //!   than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD iterator upper_bound(const K& x);

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: A const iterator pointing to the first element with key
   //!   greater than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD const_iterator upper_bound(const K& x) const;

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   #ifndef BOOST_CONTAINER_DOXYGEN_INVOKED
   using tree_t::equal_range;
   #endif

   //! <b>Effects</b>: Equivalent to std::make_pair(this->lower_bound(k), this->upper_bound(k)).
   //!
   //! <b>Complexity</b>: Logarithmic.
   BOOST_CONTAINER_NODISCARD inline
      std::pair<iterator,iterator> equal_range(const key_type& x)
      {  return this->tree_t::lower_bound_range(x); }

   //! <b>Effects</b>: Equivalent to std::make_pair(this->lower_bound(k), this->upper_bound(k)).
   //!
   //! <b>Complexity</b>: Logarithmic.
   BOOST_CONTAINER_NODISCARD inline
      std::pair<const_iterator, const_iterator> equal_range(const key_type& x) const
      {  return this->tree_t::lower_bound_range(x); }

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Effects</b>: Equivalent to std::make_pair(this->lower_bound(k), this->upper_bound(k)).
   //!
   //! <b>Complexity</b>: Logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD std::pair<iterator,iterator> equal_range(const K& x);

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Effects</b>: Equivalent to std::make_pair(this->lower_bound(k), this->upper_bound(k)).
   //!
   //! <b>Complexity</b>: Logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD std::pair<const_iterator, const_iterator> equal_range(const K& x) const;

   //! <b>Effects</b>: Extracts the internal sequence container.
   //!
   //! <b>Complexity</b>: Same as the move constructor of sequence_type, usually constant.
   //!
   //! <b>Postcondition</b>: this->empty()
   //!
   //! <b>Throws</b>: If secuence_type's move constructor throws 
   BOOST_CONTAINER_NODISCARD  sequence_type extract_sequence()
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_move_constructible<sequence_type>::value);

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Discards the internally hold sequence container and adopts the
   //!   one passed externally using the move assignment. Erases non-unique elements.
   //!
   //! <b>Complexity</b>: Assuming O(1) move assignment, O(NlogN) with N = seq.size()
   //!
   //! <b>Throws</b>: If the comparison or the move constructor throws
   BOOST_CONTAINER_FORCEINLINE void adopt_sequence(BOOST_RV_REF(sequence_type) seq)
   {  this->tree_t::adopt_sequence_unique(boost::move(seq));  }

   //! <b>Requires</b>: seq shall be ordered according to this->compare()
   //!   and shall contain unique elements.
   //!
   //! <b>Effects</b>: Discards the internally hold sequence container and adopts the
   //!   one passed externally using the move assignment.
   //!
   //! <b>Complexity</b>: Assuming O(1) move assignment, O(1)
   //!
   //! <b>Throws</b>: If the move assignment throws
   BOOST_CONTAINER_FORCEINLINE void adopt_sequence(ordered_unique_range_t, BOOST_RV_REF(sequence_type) seq)
   {  this->tree_t::adopt_sequence_unique(ordered_unique_range_t(), boost::move(seq));  }

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Returns a const view of the underlying sequence.
   //!
   //! <b>Complexity</b>: Constant
   //!
   //! <b>Throws</b>: Nothing
   const sequence_type & sequence() const BOOST_NOEXCEPT;

   //! <b>Effects</b>: Returns true if x and y are equal
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator==(const flat_map& x, const flat_map& y);

   //! <b>Effects</b>: Returns true if x and y are unequal
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator!=(const flat_map& x, const flat_map& y);

   //! <b>Effects</b>: Returns true if x is less than y
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator<(const flat_map& x, const flat_map& y);

   //! <b>Effects</b>: Returns true if x is greater than y
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator>(const flat_map& x, const flat_map& y);

   //! <b>Effects</b>: Returns true if x is equal or less than y
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator<=(const flat_map& x, const flat_map& y);

   //! <b>Effects</b>: Returns true if x is equal or greater than y
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator>=(const flat_map& x, const flat_map& y);

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: x.swap(y)
   //!
   //! <b>Throws</b>: If x.swap(y) throws. It is noexcept if x.swap(y) is noexcept.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE friend void swap(flat_map& x, flat_map& y)
       BOOST_NOEXCEPT_IF(BOOST_NOEXCEPT(x.swap(y)))
   {  x.swap(y);  }

   #ifndef BOOST_CONTAINER_DOXYGEN_INVOKED
   private:
   template<class K>
   BOOST_CONTAINER_FORCEINLINE mapped_type& priv_subscript(BOOST_FWD_REF(K) k)
   {  return this->tree_t::try_emplace(boost::forward<K>(k)).first->second;  }

   template<class K>
   const T& priv_at(const K& k) const
   {
      const const_iterator i = this->find(k);
      if(i == this->cend()){
         throw_out_of_range("flat_map::at key not found");
      }
      return i->second;
   }

   #endif   //#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED
};

//! <b>Effects</b>: Erases all elements that satisfy the predicate pred from the container c.
//!
//! <b>Throws</b>: If pred or the move assignment of the elements throws, c is left empty.
//!
//! <b>Complexity</b>: Linear.
template <class K, class M, class C, class A, class Pred>
BOOST_CONTAINER_FORCEINLINE typename flat_map<K, M, C, A>::size_type erase_if(flat_map<K, M, C, A>& c, Pred pred)
{
   return dtl::flat_map_erase_if(c, pred);
}

#ifndef BOOST_CONTAINER_NO_CXX17_CTAD

//! <b>Deduction guide</b>: allows a `flat_map` to be constructed from the iterator
//! range <code>[first, last)</code>, deducing the key and mapped types from the pair
//! value type of `InputIterator` and using the default comparator and allocator.
template <typename InputIterator>
flat_map(InputIterator, InputIterator) ->
   flat_map< it_based_non_const_first_type_t<InputIterator>
           , it_based_second_type_t<InputIterator>>;

//! <b>Deduction guide</b>: allows a `flat_map` to be constructed from the iterator
//! range <code>[first, last)</code>, deducing the key and mapped types from
//! `InputIterator`. The trailing argument is used as the allocator if it is an
//! allocator type, otherwise it is used as the comparator.
template < typename InputIterator, typename AllocatorOrCompare>
flat_map(InputIterator, InputIterator, AllocatorOrCompare const&) ->
   flat_map< it_based_non_const_first_type_t<InputIterator>
      , it_based_second_type_t<InputIterator>
      , dtl::ctad_compare_t<AllocatorOrCompare, std::less<it_based_non_const_first_type_t<InputIterator>>>
      , dtl::ctad_alloc_t<AllocatorOrCompare, new_allocator<std::pair<it_based_non_const_first_type_t<InputIterator>, it_based_second_type_t<InputIterator>>>>>;

//! <b>Deduction guide</b>: allows a `flat_map` to be constructed from the iterator
//! range <code>[first, last)</code>, deducing the key and mapped types from
//! `InputIterator` and taking the comparator and allocator types from the supplied
//! arguments.
template < typename InputIterator, typename Compare, typename Allocator
         , typename = dtl::require_nonallocator_t<Compare>
         , typename = dtl::require_allocator_t<Allocator>>
flat_map(InputIterator, InputIterator, Compare const&, Allocator const&) ->
   flat_map< it_based_non_const_first_type_t<InputIterator>
           , it_based_second_type_t<InputIterator>
           , Compare
           , Allocator>;

//! <b>Deduction guide</b>: allows a `flat_map` to be constructed from an already
//! ordered, unique iterator range <code>[first, last)</code>, deducing the key and
//! mapped types from `InputIterator` and using the default comparator and allocator.
template <typename InputIterator>
flat_map(ordered_unique_range_t, InputIterator, InputIterator) ->
   flat_map< it_based_non_const_first_type_t<InputIterator>
           , it_based_second_type_t<InputIterator>>;

//! <b>Deduction guide</b>: allows a `flat_map` to be constructed from an already
//! ordered, unique iterator range <code>[first, last)</code>, deducing the key and
//! mapped types from `InputIterator`. The trailing argument is used as the allocator
//! if it is an allocator type, otherwise it is used as the comparator.
template < typename InputIterator, typename AllocatorOrCompare>
flat_map(ordered_unique_range_t, InputIterator, InputIterator, AllocatorOrCompare const&) ->
   flat_map< it_based_non_const_first_type_t<InputIterator>
      , it_based_second_type_t<InputIterator>
      , dtl::ctad_compare_t<AllocatorOrCompare, std::less<it_based_non_const_first_type_t<InputIterator>>>
      , dtl::ctad_alloc_t<AllocatorOrCompare, new_allocator<std::pair<it_based_non_const_first_type_t<InputIterator>, it_based_second_type_t<InputIterator>>>>>;

//! <b>Deduction guide</b>: allows a `flat_map` to be constructed from an already
//! ordered, unique iterator range <code>[first, last)</code>, deducing the key and
//! mapped types from `InputIterator` and taking the comparator and allocator types
//! from the supplied arguments.
template < typename InputIterator, typename Compare, typename Allocator
         , typename = dtl::require_nonallocator_t<Compare>
         , typename = dtl::require_allocator_t<Allocator>>
flat_map(ordered_unique_range_t, InputIterator, InputIterator, Compare const&, Allocator const&) ->
   flat_map< it_based_non_const_first_type_t<InputIterator>
           , it_based_second_type_t<InputIterator>
           , Compare
           , Allocator>;

#endif

#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

}  //namespace container {

//!has_trivial_destructor_after_move<> == true_type
//!specialization for optimizations
template <class Key, class T, class Compare, class AllocatorOrContainer>
struct has_trivial_destructor_after_move<boost::container::flat_map<Key, T, Compare, AllocatorOrContainer> >
{
   typedef typename boost::container::flat_map<Key, T, Compare, AllocatorOrContainer>::value_type value_t;
   #ifdef BOOST_CONTAINER_STD_PAIR_IS_MOVABLE
   typedef AllocatorOrContainer alloc_or_cont_t;
   #else
   typedef typename ::boost::container::dtl::container_or_allocator_rebind<AllocatorOrContainer, value_t>::type alloc_or_cont_t;
   #endif
   typedef ::boost::container::dtl::flat_tree<value_t,::boost::container::dtl::select1st<Key>, Compare, alloc_or_cont_t> tree;
   BOOST_STATIC_CONSTEXPR bool value = ::boost::has_trivial_destructor_after_move<tree>::value;
};

namespace container {

#endif   //#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

//! A flat_multimap is a kind of associative container that supports equivalent keys
//! (possibly containing multiple copies of the same key value) and provides for
//! fast retrieval of values of another type T based on the keys. 
//!
//! A flat_multimap satisfies all of the requirements of a container and of a reversible
//! container and of an associative container. For a
//! flat_multimap<Key,T> the key_type is Key and the value_type is std::pair<Key,T>
//! (unlike std::multimap<Key, T> which value_type is std::pair<<b>const</b> Key, T>).
//!
//! flat_multimap is similar to std::multimap but it's implemented by as an ordered sequence container.
//! The underlying sequence container is by default <i>vector</i> but it can also work
//! user-provided vector-like SequenceContainers (like <i>static_vector</i> or <i>small_vector</i>).
//!
//! Using vector-like sequence containers means that inserting a new element into a flat_multimap might invalidate
//! previous iterators and references (unless that sequence container is <i>stable_vector</i> or a similar
//! container that offers stable pointers and references). Similarly, erasing an element might invalidate
//! iterators and references pointing to the erased element and to the elements that come after it.
//! swap() and the moves follow the rules of the sequence container. For example, with vector they keep
//! the iterators, references and pointers to the elements valid, and they refer to the same elements in
//! the other container.
//!
//! This container provides random-access iterators.
//!
//! \tparam Key is the key_type of the map
//! \tparam Value is the <code>mapped_type</code>
//! \tparam Compare is the ordering function for Keys (e.g. <i>std::less<Key></i>).
//! \tparam AllocatorOrContainer is either:
//!   - The allocator to allocate <code>value_type</code>s (e.g. <i>allocator< std::pair<Key, T> > </i>).
//!     (in this case <i>sequence_type</i> will be vector<value_type, AllocatorOrContainer>)
//!   - The SequenceContainer to be used as the underlying <i>sequence_type</i>. It must be a vector-like
//!     sequence container with random-access iterators that meets the standard requirements of an
//!     allocator-aware container.
//!     If the insertion of one element throws, it must have no effects, unless the exception is thrown by the
//!     construction of the new element, by a copy/move construction (all of them through the allocator) or by a
//!     copy/move assignment of <code>value_type</code>. In these cases the sequence must only stay valid. This
//!     requirement is weaker than the guarantees of the standard <i>vector</i> and <i>deque</i>.
//!     <code>size()</code> and <code>max_size()</code> must not throw.
#ifdef BOOST_CONTAINER_DOXYGEN_INVOKED
template <class Key, class T, class Compare = std::less<Key>, class AllocatorOrContainer = new_allocator< std::pair< Key, T> > >
#else
template <class Key, class T, class Compare, class AllocatorOrContainer>
#endif
class flat_multimap
   ///@cond
   : public dtl::flat_map_tree<Key, T, Compare, AllocatorOrContainer>::type
   ///@endcond
{
   #ifndef BOOST_CONTAINER_DOXYGEN_INVOKED
   private:
   BOOST_COPYABLE_AND_MOVABLE(flat_multimap)
   typedef typename dtl::flat_map_tree<Key, T, Compare, AllocatorOrContainer>::type tree_t;
   typedef typename dtl::flat_map_tree<Key, T, Compare, AllocatorOrContainer>::impl_tree_t impl_tree_t;
   typedef dtl::pair<Key, T>                             dtl_pair_t;

   public:
   typedef typename impl_tree_t::stored_allocator_type   impl_stored_allocator_type;
   #endif   //#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

   public:

   //////////////////////////////////////////////
   //
   //                    types
   //
   //////////////////////////////////////////////
   typedef Key                                                                      key_type;
   typedef T                                                                        mapped_type;
   typedef Compare                                                                  key_compare;
   typedef std::pair<Key, T>                                                        value_type;
   typedef typename BOOST_CONTAINER_IMPDEF(tree_t::sequence_type)                   sequence_type;
   typedef typename sequence_type::allocator_type                                   allocator_type;
   typedef boost::container::allocator_traits<allocator_type>                     allocator_traits_type;
   typedef typename sequence_type::pointer                                          pointer;
   typedef typename sequence_type::const_pointer                                    const_pointer;
   typedef typename sequence_type::reference                                        reference;
   typedef typename sequence_type::const_reference                                  const_reference;
   typedef typename sequence_type::size_type                                        size_type;
   typedef typename sequence_type::difference_type                                  difference_type;
   typedef typename BOOST_CONTAINER_IMPDEF(tree_t::stored_allocator_type)           stored_allocator_type;
   typedef typename BOOST_CONTAINER_IMPDEF(tree_t::value_compare)                   value_compare;

   typedef typename sequence_type::iterator                                         iterator;
   typedef typename sequence_type::const_iterator                                   const_iterator;
   typedef typename sequence_type::reverse_iterator                                 reverse_iterator;
   typedef typename sequence_type::const_reverse_iterator                           const_reverse_iterator;
   typedef typename BOOST_CONTAINER_IMPDEF(impl_tree_t::value_type)                             movable_value_type;

   //AllocatorOrContainer::value_type must be std::pair<Key, T>
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_same<std::pair<Key, T>, value_type>::value));

   //////////////////////////////////////////////
   //
   //          construct/copy/destroy
   //
   //////////////////////////////////////////////

   //! <b>Effects</b>: Default constructs an empty flat_multimap.
   //!
   //! <b>Throws</b>: Nothing if the default constructors of sequence_type and Compare
   //!   cannot throw.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE flat_multimap()
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_default_constructible<sequence_type>::value &&
                        dtl::is_nothrow_default_constructible<Compare>::value)
      : tree_t()
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap using the specified allocator.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE explicit flat_multimap(const allocator_type& a)
      : tree_t(a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap using the specified comparison
   //!   object .
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE explicit flat_multimap(const Compare& comp)
      : tree_t(comp)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap using the specified comparison
   //!   object and allocator.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(const Compare& comp, const allocator_type& a)
      : tree_t(comp, a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap
   //!   and inserts elements from the range [first ,last ).
   //!
   //! <b>Complexity</b>: Linear in N if the range [first ,last ) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(InputIterator first, InputIterator last)
      : tree_t(false, first, last)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap using the specified
   //!   allocator, and inserts elements from the range [first ,last ).
   //!
   //! <b>Complexity</b>: Linear in N if the range [first ,last ) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(InputIterator first, InputIterator last, const allocator_type& a)
      : tree_t(false, first, last, a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap using the specified comparison object
   //!   and inserts elements from the range [first ,last ).
   //!
   //! <b>Complexity</b>: Linear in N if the range [first ,last ) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(InputIterator first, InputIterator last, const Compare& comp)
      : tree_t(false, first, last, comp)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap using the specified comparison object
   //!   and allocator, and inserts elements from the range [first ,last ).
   //!
   //! <b>Complexity</b>: Linear in N if the range [first ,last ) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(InputIterator first, InputIterator last, const Compare& comp, const allocator_type& a)
      : tree_t(false, first, last, comp, a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap
   //! and inserts elements from the ordered range [first ,last). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [first ,last) must be ordered according to the predicate.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(ordered_range_t, InputIterator first, InputIterator last)
      : tree_t(ordered_range, first, last)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap using the specified comparison object and
   //! inserts elements from the ordered range [first ,last). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [first ,last) must be ordered according to the predicate.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(ordered_range_t, InputIterator first, InputIterator last, const Compare& comp)
      : tree_t(ordered_range, first, last, comp)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap using the specified comparison object and
   //! allocator, and inserts elements from the ordered range [first ,last). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [first ,last) must be ordered according to the predicate.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(ordered_range_t, InputIterator first, InputIterator last, const Compare& comp, const allocator_type& a)
      : tree_t(ordered_range, first, last, comp, a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap using the specified allocator and
   //! inserts elements from the ordered range [first ,last). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [first ,last) must be ordered according to the predicate.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
      flat_multimap(ordered_range_t, InputIterator first, InputIterator last, const allocator_type &a)
      : tree_t(ordered_range, first, last, Compare(), a)
   {}

#if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   //! <b>Effects</b>: Constructs an empty flat_map and
   //! inserts elements from the range [il.begin(), il.end()).
   //!
   //! <b>Complexity</b>: Linear in N if the range [il.begin(), il.end()) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(std::initializer_list<value_type> il)
      : tree_t(false, il.begin(), il.end())
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified
   //! allocator, and inserts elements from the range [il.begin(), il.end()).
   //!
   //! <b>Complexity</b>: Linear in N if the range [il.begin(), il.end()) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(std::initializer_list<value_type> il, const allocator_type& a)
      : tree_t(false, il.begin(), il.end(), a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified comparison object and
   //! inserts elements from the range [il.begin(), il.end()).
   //!
   //! <b>Complexity</b>: Linear in N if the range [il.begin(), il.end()) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(std::initializer_list<value_type> il, const Compare& comp)
      : tree_t(false, il.begin(), il.end(), comp)
   {}

   //! <b>Effects</b>: Constructs an empty flat_map using the specified comparison object and
   //! allocator, and inserts elements from the range [il.begin(), il.end()).
   //!
   //! <b>Complexity</b>: Linear in N if the range [il.begin(), il.end()) is already sorted using
   //! the predicate and otherwise N logN, where N is last - first.
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(std::initializer_list<value_type> il, const Compare& comp, const allocator_type& a)
      : tree_t(false, il.begin(), il.end(), comp, a)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap and
   //! inserts elements from the ordered range [il.begin(), il.end()). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [il.begin(), il.end()) must be ordered according to the predicate.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(ordered_range_t, std::initializer_list<value_type> il)
      : tree_t(ordered_range, il.begin(), il.end())
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap using the specified comparison object and
   //! inserts elements from the ordered range [il.begin(), il.end()). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [il.begin(), il.end()) must be ordered according to the predicate.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(ordered_range_t, std::initializer_list<value_type> il, const Compare& comp)
      : tree_t(ordered_range, il.begin(), il.end(), comp)
   {}

   //! <b>Effects</b>: Constructs an empty flat_multimap using the specified comparison object and
   //! allocator, and inserts elements from the ordered range [il.begin(), il.end()). This function
   //! is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Requires</b>: [il.begin(), il.end()) must be ordered according to the predicate.
   //!
   //! <b>Complexity</b>: Linear in N.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(ordered_range_t, std::initializer_list<value_type> il, const Compare& comp, const allocator_type& a)
      : tree_t(ordered_range, il.begin(), il.end(), comp, a)
   {}
#endif

   //! <b>Effects</b>: Copy constructs a flat_multimap.
   //!
   //! <b>Complexity</b>: Linear in x.size().
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(const flat_multimap& x)
      : tree_t(static_cast<const tree_t&>(x))
   {}

   //! <b>Effects</b>: Move constructs a flat_multimap. Constructs *this using x's resources.
   //!
   //! <b>Throws</b>: Nothing if the move constructor of sequence_type and the copy
   //!   constructor of Compare cannot throw.
   //!
   //! <b>Complexity</b>: Constant.
   //!
   //! <b>Postcondition</b>: x is emptied.
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(BOOST_RV_REF(flat_multimap) x)
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_move_constructible<sequence_type>::value &&
                        dtl::is_nothrow_copy_constructible<Compare>::value)
      : tree_t(BOOST_MOVE_BASE(tree_t, x))
   {}

   //! <b>Effects</b>: Copy constructs a flat_multimap using the specified allocator.
   //!
   //! <b>Complexity</b>: Linear in x.size().
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(const flat_multimap& x, const BOOST_CONTAINER_DOC1ST(allocator_type, typename dtl::type_identity<allocator_type>::type) &a)
      : tree_t(static_cast<const tree_t&>(x), a)
   {}

   //! <b>Effects</b>: Move constructs a flat_multimap using the specified allocator.
   //!                 Constructs *this using x's resources.
   //!
   //! <b>Complexity</b>: Constant if a == x.get_allocator(), linear otherwise.
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap(BOOST_RV_REF(flat_multimap) x, const BOOST_CONTAINER_DOC1ST(allocator_type, typename dtl::type_identity<allocator_type>::type) &a)
      : tree_t(BOOST_MOVE_BASE(tree_t, x), a)
   {}

   //! <b>Effects</b>: Makes *this a copy of x.
   //!
   //! <b>Complexity</b>: Linear in x.size().
   BOOST_CONTAINER_FORCEINLINE
   flat_multimap& operator=(BOOST_COPY_ASSIGN_REF(flat_multimap) x)
      {  this->tree_t::operator=(static_cast<const tree_t&>(x));   return *this;  }

   //! <b>Effects</b>: this->swap(x.get()).
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE
   //! <b>Effects</b>: Move assignment. Move assigns the underlying sequence of x to *this.
   //!
   //! <b>Throws</b>: Nothing if the move assignment of sequence_type and the copy assignment
   //!   of Compare cannot throw.
   flat_multimap& operator=(BOOST_RV_REF(flat_multimap) x)
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_move_assignable<sequence_type>::value &&
                        dtl::is_nothrow_copy_assignable<Compare>::value)
      {  this->tree_t::operator=(BOOST_MOVE_BASE(tree_t, x));   return *this;  }

#if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   //! <b>Effects</b>: Assign content of il to *this
   //!
   //! <b>Complexity</b>: Linear in il.size().
   inline
   flat_multimap& operator=(std::initializer_list<value_type> il)
   {
      this->clear();
      this->insert(il.begin(), il.end());
      return *this;
   }
#endif

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Returns a copy of the allocator that
   //!   was passed to the object's constructor.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD allocator_type get_allocator() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Requires</b>: The sequence container has get_stored_allocator(). Otherwise
   //!   a call does not compile.
   //!
   //! <b>Effects</b>: Returns a reference to the internal allocator.
   //!
   //! <b>Throws</b>: Nothing
   //!
   //! <b>Complexity</b>: Constant.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_NODISCARD stored_allocator_type &get_stored_allocator() BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Requires</b>: The sequence container has get_stored_allocator(). Otherwise
   //!   a call does not compile.
   //!
   //! <b>Effects</b>: Returns a reference to the internal allocator.
   //!
   //! <b>Throws</b>: Nothing
   //!
   //! <b>Complexity</b>: Constant.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_NODISCARD const stored_allocator_type &get_stored_allocator() const BOOST_NOEXCEPT_OR_NOTHROW;

   //////////////////////////////////////////////
   //
   //                iterators
   //
   //////////////////////////////////////////////

   //! <b>Effects</b>: Returns an iterator to the first element contained in the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD iterator begin() BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_iterator to the first element contained in the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_iterator begin() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns an iterator to the end of the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD iterator end() BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_iterator to the end of the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_iterator end() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a reverse_iterator pointing to the beginning
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD reverse_iterator rbegin() BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_reverse_iterator pointing to the beginning
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_reverse_iterator rbegin() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a reverse_iterator pointing to the end
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD reverse_iterator rend() BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_reverse_iterator pointing to the end
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_reverse_iterator rend() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_iterator to the first element contained in the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_iterator cbegin() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_iterator to the end of the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_iterator cend() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_reverse_iterator pointing to the beginning
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_reverse_iterator crbegin() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns a const_reverse_iterator pointing to the end
   //! of the reversed container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD const_reverse_iterator crend() const BOOST_NOEXCEPT_OR_NOTHROW;

   //////////////////////////////////////////////
   //
   //                capacity
   //
   //////////////////////////////////////////////

   //! <b>Effects</b>: Returns true if the container contains no elements.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD bool empty() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns the number of the elements contained in the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD size_type size() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Returns the largest possible size of the container.
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD size_type max_size() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: Number of elements for which memory has been allocated.
   //!   capacity() is always greater than or equal to size().
   //!
   //! <b>Throws</b>: Nothing.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD size_type capacity() const BOOST_NOEXCEPT_OR_NOTHROW;

   //! <b>Effects</b>: If n is less than or equal to capacity(), or the
   //!   underlying container has no `reserve` member, this call has no
   //!   effect. Otherwise, it is a request for allocation of additional memory.
   //!   If the request is successful, then capacity() is greater than or equal to
   //!   n; otherwise, capacity() is unchanged. In either case, size() is unchanged.
   //!
   //! <b>Throws</b>: If memory allocation throws, or the move construction of an element (with the
   //!   allocator) throws.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move construction of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Note</b>: If capacity() is less than "cnt", iterators and references to
   //!   to values might be invalidated.
   void reserve(size_type cnt);

   //! <b>Effects</b>: Tries to deallocate the excess of memory created
   //    with previous allocations. The size of the vector is unchanged
   //!
   //! <b>Throws</b>: If memory allocation throws, or the move construction of an element (with the
   //!   allocator) throws.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move construction of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Linear to size().
   void shrink_to_fit();

   //! @copydoc ::boost::container::flat_set::nth(size_type)
   BOOST_CONTAINER_NODISCARD iterator nth(size_type n) BOOST_NOEXCEPT_OR_NOTHROW;

   //! @copydoc ::boost::container::flat_set::nth(size_type) const
   BOOST_CONTAINER_NODISCARD const_iterator nth(size_type n) const BOOST_NOEXCEPT_OR_NOTHROW;

   //! @copydoc ::boost::container::flat_set::index_of(iterator)
   BOOST_CONTAINER_NODISCARD size_type index_of(iterator p) BOOST_NOEXCEPT_OR_NOTHROW;

   //! @copydoc ::boost::container::flat_set::index_of(const_iterator) const
   BOOST_CONTAINER_NODISCARD size_type index_of(const_iterator p) const BOOST_NOEXCEPT_OR_NOTHROW;

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   #if !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES) || defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Inserts an object of type value_type constructed with
   //!   std::forward<Args>(args)... and returns the iterator pointing to the
   //!   newly inserted element.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time plus linear insertion
   //!   to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   template <class... Args>
   BOOST_CONTAINER_FORCEINLINE
   iterator emplace(BOOST_FWD_REF(Args)... args)
   {  return this->tree_t::emplace_equal(boost::forward<Args>(args)...); }

   //! <b>Effects</b>: Inserts an object of type value_type constructed with
   //!   std::forward<Args>(args)... in the container.
   //!   p is a hint pointing to where the insert should start to search.
   //!
   //! <b>Returns</b>: An iterator pointing to the element with key equivalent
   //!   to the key of x.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time (constant time if the value
   //!   is to be inserted before p) plus linear insertion
   //!   to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   template <class... Args>
   BOOST_CONTAINER_FORCEINLINE
   iterator emplace_hint(const_iterator hint, BOOST_FWD_REF(Args)... args)
   {  return this->tree_t::emplace_hint_equal(hint, boost::forward<Args>(args)...);  }

   #else // !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

   #define BOOST_CONTAINER_FLAT_MULTIMAP_EMPLACE_CODE(N) \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE iterator emplace(BOOST_MOVE_UREF##N)\
   {  return this->tree_t::emplace_equal(BOOST_MOVE_FWD##N);  }\
   \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE iterator emplace_hint(const_iterator hint BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {  return this->tree_t::emplace_hint_equal(hint BOOST_MOVE_I##N BOOST_MOVE_FWD##N);  }\
   //
   BOOST_MOVE_ITERATE_0TO9(BOOST_CONTAINER_FLAT_MULTIMAP_EMPLACE_CODE)
   #undef BOOST_CONTAINER_FLAT_MULTIMAP_EMPLACE_CODE

   #endif   // !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

   //! <b>Effects</b>: Inserts x and returns the iterator pointing to the
   //!   newly inserted element.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: copy and move construction,
   //!      and copy and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time plus linear insertion
   //!   to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   BOOST_CONTAINER_FORCEINLINE iterator insert(const value_type& x)
   {  return this->tree_t::insert_equal(x);  }

   //! <b>Effects</b>: Inserts a new value constructed from x and returns
   //!   the iterator pointing to the newly inserted element.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time plus linear insertion
   //!   to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   template<class Pair>
   BOOST_CONTAINER_FORCEINLINE BOOST_CONTAINER_DOC1ST
         ( iterator
         , typename dtl::enable_if_c<dtl::is_convertible<Pair BOOST_MOVE_I dtl_pair_t>::value
            BOOST_MOVE_I iterator >::type)
      insert(BOOST_FWD_REF(Pair) x)
   { return this->tree_t::emplace_equal(boost::forward<Pair>(x)); }

   //! <b>Effects</b>: Inserts a copy of x in the container.
   //!   p is a hint pointing to where the insert should start to search.
   //!
   //! <b>Returns</b>: An iterator pointing to the element with key equivalent
   //!   to the key of x.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: copy and move construction,
   //!      and copy and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time (constant time if the value
   //!   is to be inserted before p) plus linear insertion
   //!   to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   BOOST_CONTAINER_FORCEINLINE iterator insert(const_iterator p, const value_type& x)
   {  return this->tree_t::insert_equal(p, x);  }

   //! <b>Effects</b>: Inserts a value constructed from x in the container.
   //!   p is a hint pointing to where the insert should start to search.
   //!
   //! <b>Returns</b>: An iterator pointing to the element with key equivalent
   //!   to the key of x.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default), and the move construction and the move assignment of value_type are noexcept.</li>
   //!   <li>Otherwise, no effects if these operations are noexcept: new element construction,
   //!      move construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time (constant time if the value
   //!   is to be inserted before p) plus linear insertion
   //!   to the elements with bigger keys than x.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   template<class Pair>
   BOOST_CONTAINER_FORCEINLINE BOOST_CONTAINER_DOC1ST
         ( iterator
         , typename dtl::enable_if_c<dtl::is_convertible<Pair BOOST_MOVE_I dtl_pair_t>::value
            BOOST_MOVE_I iterator>::type)
      insert(const_iterator p, BOOST_FWD_REF(Pair) x)
   {  return this->tree_t::emplace_hint_equal(p, boost::forward<Pair>(x));  }

   //! <b>Requires</b>: first, last are not iterators into *this.
   //!
   //! <b>Effects</b>: inserts each element from the range [first,last) .
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default) and these operations are noexcept: comparison, move construction and move
   //!      assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: N log(N).
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE void insert(InputIterator first, InputIterator last)
      {  this->tree_t::insert_equal_range(first, last); }

   //! <b>Requires</b>: first, last are not iterators into *this.
   //!
   //! <b>Requires</b>: [first ,last) must be ordered according to the predicate.
   //!
   //! <b>Effects</b>: inserts each element from the range [first,last) if and only
   //!   if there is no element with key equivalent to the key of that element. This
   //!   function is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default) and these operations are noexcept: comparison, move construction and move
   //!      assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Linear.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   //!
   //! <b>Note</b>: Non-standard extension.
   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE void insert(ordered_range_t, InputIterator first, InputIterator last)
      {  this->tree_t::insert_equal_range(ordered_range, first, last); }

#if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   //! <b>Effects</b>: inserts each element from the range [il.begin(), il.end()) .
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default) and these operations are noexcept: comparison, move construction and move
   //!      assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: N log(N).
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   BOOST_CONTAINER_FORCEINLINE void insert(std::initializer_list<value_type> il)
   {  this->tree_t::insert_equal_range(il.begin(), il.end());  }

   //! <b>Requires</b>: [il.begin(), il.end()) must be ordered according to the predicate.
   //!
   //! <b>Effects</b>: inserts each element from the range [il.begin(), il.end()) if and only
   //!   if there is no element with key equivalent to the key of that element. This
   //!   function is more efficient than the normal range creation for ordered ranges.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a sequence container of Boost.Container (like <i>vector</i>,
   //!      the default) and these operations are noexcept: comparison, move construction and move
   //!      assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Linear.
   //!
   //! <b>Note</b>: If an element is inserted it might invalidate elements.
   //!
   //! <b>Note</b>: Non-standard extension.
   BOOST_CONTAINER_FORCEINLINE void insert(ordered_range_t, std::initializer_list<value_type> il)
   {  this->tree_t::insert_equal_range(ordered_range, il.begin(), il.end());  }
#endif

   //! <b>Requires</b>: this->get_allocator() == source.get_allocator().
   //!
   //! <b>Effects</b>: Moves all the elements of source into *this, ordered with the comparison
   //!   object of *this. Equivalent elements keep their relative order, and the elements from
   //!   source go after the equivalent elements of *this. source is empty after the call.
   //!
   //! <b>Complexity</b>: If C2 is the same type as key_compare and it is an empty class (a comparator
   //!   without state, e.g. std::less), linear in this->size() + source.size():
   //!   both sequences are sorted and are merged in place. Otherwise the elements of source are
   //!   sorted first: N*log(N), where N is source.size(), plus the linear merge.
   //!
   //! <b>Throws</b>: If memory allocation, or the move or the comparison of elements throws.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>If an exception is thrown, source is left empty and its elements are lost.</li>
   //!   <li>No effects in *this if sequence_type is a sequence container of Boost.Container (like
   //!      <i>vector</i>, the default) and these operations are noexcept: comparison, move
   //!      construction and move assignment of value_type.</li>
   //!   <li>Otherwise, if an exception is thrown, *this can be left empty.</li>
   //! </ul>
   //!
   //! <b>Note</b>: Invalidates all iterators and references.
   //!
   //! <b>Note</b>: Non-standard extension (the standard flat containers have no merge). Merging from a container with
   //!   the same key_compare type, if it is an empty class, is more efficient, as the elements of source
   //!   do not need to be sorted.
   template<class C2>
   BOOST_CONTAINER_FORCEINLINE void merge(flat_multimap<Key, T, C2, AllocatorOrContainer>& source)
   {  this->tree_t::merge_equal(source);   }

   //! @copydoc ::boost::container::flat_multimap::merge(flat_multimap<Key, T, C2, AllocatorOrContainer>&)
   template<class C2>
   BOOST_CONTAINER_FORCEINLINE void merge(BOOST_RV_REF_BEG flat_multimap<Key, T, C2, AllocatorOrContainer> BOOST_RV_REF_END source)
   {  return this->merge(static_cast<flat_multimap<Key, T, C2, AllocatorOrContainer>&>(source)); }

   //! @copydoc ::boost::container::flat_multimap::merge(flat_multimap<Key, T, C2, AllocatorOrContainer>&)
   template<class C2>
   BOOST_CONTAINER_FORCEINLINE void merge(flat_map<Key, T, C2, AllocatorOrContainer>& source)
   {  this->tree_t::merge_equal(source);   }

   //! @copydoc ::boost::container::flat_multimap::merge(flat_map<Key, T, C2, AllocatorOrContainer>&)
   template<class C2>
   BOOST_CONTAINER_FORCEINLINE void merge(BOOST_RV_REF_BEG flat_map<Key, T, C2, AllocatorOrContainer> BOOST_RV_REF_END source)
   {  return this->merge(static_cast<flat_map<Key, T, C2, AllocatorOrContainer>&>(source)); }

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Erases the element pointed to by p.
   //!
   //! <b>Returns</b>: Returns an iterator pointing to the element immediately
   //!   following q prior to the element being erased. If no such element exists,
   //!   returns end().
   //!
   //! <b>Throws</b>: Nothing if erase of sequence_type cannot throw.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move assignment of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Linear to the elements after p
   //!
   //! <b>Note</b>: Invalidates iterators and references to the erased element and to the
   //!   elements after it, and the past-the-end iterator.
   iterator erase(const_iterator p)
      BOOST_NOEXCEPT_IF(noexcept(boost::move_detail::declval<sequence_type&>().erase
         (boost::move_detail::declval<const_iterator>())));

   //! <b>Effects</b>: Erases all elements in the container with key equivalent to x.
   //!
   //! <b>Returns</b>: Returns the number of erased elements.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move assignment of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Logarithmic search time plus erasure time
   //!   linear to the elements with bigger keys.
   size_type erase(const key_type& x);

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Effects</b>: Erases all elements in the container with key equivalent to x.
   //!
   //! <b>Returns</b>: Returns the number of erased elements.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move assignment of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   template <class K>
   BOOST_CONTAINER_DOC1ST
   (size_type
      , typename dtl::enable_if_transparent_key<flat_multimap BOOST_MOVE_I K BOOST_MOVE_I size_type>::type)
      erase(const K& x);

   //! <b>Effects</b>: Erases all the elements in the range [first, last).
   //!
   //! <b>Returns</b>: An iterator to the element that last pointed to before the erasure.
   //!
   //! <b>Throws</b>: Nothing if erase of sequence_type cannot throw.
   //!
   //! <b>Exception safety</b>:
   //! <ul>
   //!   <li>No effects if sequence_type is a known node-based container like <i>stable_vector</i>.</li>
   //!   <li>Otherwise, no effects if the move assignment of value_type is noexcept.</li>
   //!   <li>Otherwise, if an exception is thrown, the container can be left empty.</li>
   //! </ul>
   //!
   //! <b>Complexity</b>: Linear to the distance between first and last, plus the number
   //!   of elements after last.
   iterator erase(const_iterator first, const_iterator last)
      BOOST_NOEXCEPT_IF(noexcept(boost::move_detail::declval<sequence_type&>().erase
         (boost::move_detail::declval<const_iterator>(), boost::move_detail::declval<const_iterator>())));

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Swaps the contents of *this and x.
   //!
   //! <b>Throws</b>: If the swap of the comparison objects or of the sequences throws.
   //!   It is noexcept if the swaps of Compare and sequence_type are noexcept.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE void swap(flat_multimap& x)
      BOOST_NOEXCEPT_IF(  boost::container::dtl::is_nothrow_swappable<sequence_type>::value
                       && boost::container::dtl::is_nothrow_swappable<Compare>::value )
   { this->tree_t::swap(x); }

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: erase(begin(),end()).
   //!
   //! <b>Postcondition</b>: size() == 0.
   //!
   //! <b>Complexity</b>: linear in size().
   void clear() BOOST_NOEXCEPT_OR_NOTHROW;

   //////////////////////////////////////////////
   //
   //                observers
   //
   //////////////////////////////////////////////

   //! <b>Effects</b>: Returns the comparison object out
   //!   of which a was constructed.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD key_compare key_comp() const
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_copy_constructible<key_compare>::value);

   //! <b>Effects</b>: Returns an object of value_compare constructed out
   //!   of the comparison object.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_NODISCARD value_compare value_comp() const
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_copy_constructible<key_compare>::value);

   //////////////////////////////////////////////
   //
   //              map operations
   //
   //////////////////////////////////////////////

   //! <b>Returns</b>: An iterator pointing to an element with the key
   //!   equivalent to x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   BOOST_CONTAINER_NODISCARD iterator find(const key_type& x);

   //! <b>Returns</b>: An const_iterator pointing to an element with the key
   //!   equivalent to x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   BOOST_CONTAINER_NODISCARD const_iterator find(const key_type& x) const;

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: An iterator pointing to an element with the key
   //!   equivalent to x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD iterator find(const K& x);

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: An const_iterator pointing to an element with the key
   //!   equivalent to x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic.
   template<class K>
   BOOST_CONTAINER_NODISCARD const_iterator find(const K& x) const;

   //! <b>Returns</b>: The number of elements with key equivalent to x.
   //!
   //! <b>Complexity</b>: log(size())+count(k)
   BOOST_CONTAINER_NODISCARD size_type count(const key_type& x) const;

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: The number of elements with key equivalent to x.
   //!
   //! <b>Complexity</b>: log(size())+count(k)
   template<class K>
   BOOST_CONTAINER_NODISCARD size_type count(const K& x) const;

   //! <b>Returns</b>: Returns true if there is an element with key
   //!   equivalent to key in the container, otherwise false.
   //!
   //! <b>Complexity</b>: log(size()).
   BOOST_CONTAINER_NODISCARD bool contains(const key_type& x) const;

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: Returns true if there is an element with key
   //!   equivalent to key in the container, otherwise false.
   //!
   //! <b>Complexity</b>: log(size()).
   template<typename K>
   BOOST_CONTAINER_NODISCARD bool contains(const K& x) const;

   //! <b>Returns</b>: An iterator pointing to the first element with key not less
   //!   than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic
   BOOST_CONTAINER_NODISCARD iterator lower_bound(const key_type& x);

   //! <b>Returns</b>: An iterator pointing to the first element with key not less
   //!   than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic
   BOOST_CONTAINER_NODISCARD const_iterator lower_bound(const key_type& x) const;

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: An iterator pointing to the first element with key not less
   //!   than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic
   template<class K>
   BOOST_CONTAINER_NODISCARD iterator lower_bound(const K& x);

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: An iterator pointing to the first element with key not less
   //!   than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic
   template<class K>
   BOOST_CONTAINER_NODISCARD const_iterator lower_bound(const K& x) const;

   //! <b>Returns</b>: An iterator pointing to the first element with key greater
   //!   than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic
   BOOST_CONTAINER_NODISCARD iterator upper_bound(const key_type& x);

   //! <b>Returns</b>: A const iterator pointing to the first element with key
   //!   greater than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic
   BOOST_CONTAINER_NODISCARD const_iterator upper_bound(const key_type& x) const;

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: An iterator pointing to the first element with key greater
   //!   than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic
   template<class K>
   BOOST_CONTAINER_NODISCARD iterator upper_bound(const K& x);

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Returns</b>: A const iterator pointing to the first element with key
   //!   greater than x, or end() if such an element is not found.
   //!
   //! <b>Complexity</b>: Logarithmic
   template<class K>
   BOOST_CONTAINER_NODISCARD const_iterator upper_bound(const K& x) const;

   //! <b>Effects</b>: Equivalent to std::make_pair(this->lower_bound(k), this->upper_bound(k)).
   //!
   //! <b>Complexity</b>: Logarithmic
   BOOST_CONTAINER_NODISCARD std::pair<iterator,iterator> equal_range(const key_type& x);

   //! <b>Effects</b>: Equivalent to std::make_pair(this->lower_bound(k), this->upper_bound(k)).
   //!
   //! <b>Complexity</b>: Logarithmic
   BOOST_CONTAINER_NODISCARD std::pair<const_iterator, const_iterator> equal_range(const key_type& x) const;

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Effects</b>: Equivalent to std::make_pair(this->lower_bound(k), this->upper_bound(k)).
   //!
   //! <b>Complexity</b>: Logarithmic
   template<class K>
   BOOST_CONTAINER_NODISCARD std::pair<iterator,iterator> equal_range(const K& x);

   //! <b>Requires</b>: This overload is available only if
   //! key_compare::is_transparent exists.
   //!
   //! <b>Effects</b>: Equivalent to std::make_pair(this->lower_bound(k), this->upper_bound(k)).
   //!
   //! <b>Complexity</b>: Logarithmic
   template<class K>
   BOOST_CONTAINER_NODISCARD std::pair<const_iterator, const_iterator> equal_range(const K& x) const;

   //! <b>Effects</b>: Extracts the internal sequence container.
   //!
   //! <b>Complexity</b>: Same as the move constructor of sequence_type, usually constant.
   //!
   //! <b>Postcondition</b>: this->empty()
   //!
   //! <b>Throws</b>: If secuence_type's move constructor throws 
   BOOST_CONTAINER_NODISCARD sequence_type extract_sequence()
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_move_constructible<sequence_type>::value);

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Discards the internally hold sequence container and adopts the
   //!   one passed externally using the move assignment.
   //!
   //! <b>Complexity</b>: Assuming O(1) move assignment, O(NlogN) with N = seq.size()
   //!
   //! <b>Throws</b>: If the comparison or the move constructor throws
   BOOST_CONTAINER_FORCEINLINE void adopt_sequence(BOOST_RV_REF(sequence_type) seq)
   {  this->tree_t::adopt_sequence_equal(boost::move(seq));  }

   //! <b>Requires</b>: seq shall be ordered according to this->compare().
   //!
   //! <b>Effects</b>: Discards the internally hold sequence container and adopts the
   //!   one passed externally using the move assignment.
   //!
   //! <b>Complexity</b>: Assuming O(1) move assignment, O(1)
   //!
   //! <b>Throws</b>: If the move assignment throws
   BOOST_CONTAINER_FORCEINLINE void adopt_sequence(ordered_range_t, BOOST_RV_REF(sequence_type) seq)
   {  this->tree_t::adopt_sequence_equal(ordered_range_t(), boost::move(seq));  }

   #if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: Returns a const view of the underlying sequence.
   //!
   //! <b>Complexity</b>: Constant
   //!
   //! <b>Throws</b>: Nothing
   const sequence_type & sequence() const BOOST_NOEXCEPT;

   //! <b>Effects</b>: Returns true if x and y are equal
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator==(const flat_multimap& x, const flat_multimap& y);

   //! <b>Effects</b>: Returns true if x and y are unequal
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator!=(const flat_multimap& x, const flat_multimap& y);

   //! <b>Effects</b>: Returns true if x is less than y
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator<(const flat_multimap& x, const flat_multimap& y);

   //! <b>Effects</b>: Returns true if x is greater than y
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator>(const flat_multimap& x, const flat_multimap& y);

   //! <b>Effects</b>: Returns true if x is equal or less than y
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator<=(const flat_multimap& x, const flat_multimap& y);

   //! <b>Effects</b>: Returns true if x is equal or greater than y
   //!
   //! <b>Complexity</b>: Linear to the number of elements in the container.
   BOOST_CONTAINER_NODISCARD friend bool operator>=(const flat_multimap& x, const flat_multimap& y);

   #endif   //#if defined(BOOST_CONTAINER_DOXYGEN_INVOKED)

   //! <b>Effects</b>: x.swap(y)
   //!
   //! <b>Throws</b>: If x.swap(y) throws. It is noexcept if x.swap(y) is noexcept.
   //!
   //! <b>Complexity</b>: Constant.
   BOOST_CONTAINER_FORCEINLINE friend void swap(flat_multimap& x, flat_multimap& y)
       BOOST_NOEXCEPT_IF(BOOST_NOEXCEPT(x.swap(y)))
   {  x.swap(y);  }
};

#if defined(BOOST_CONTAINER_GCC_PRAGMAS) && (BOOST_GCC >= 100000) && !defined(BOOST_CONTAINER_STD_PAIR_IS_MOVABLE)
#pragma GCC pop_options
#endif

//! <b>Effects</b>: Erases all elements that satisfy the predicate pred from the container c.
//!
//! <b>Throws</b>: If pred or the move assignment of the elements throws, c is left empty.
//!
//! <b>Complexity</b>: Linear.
template <class K, class M, class C, class A, class Pred>
BOOST_CONTAINER_FORCEINLINE typename flat_multimap<K, M, C, A>::size_type erase_if(flat_multimap<K, M, C, A>& c, Pred pred)
{
   return dtl::flat_map_erase_if(c, pred);
}

#ifndef BOOST_CONTAINER_NO_CXX17_CTAD

//! <b>Deduction guide</b>: allows a `flat_multimap` to be constructed from the
//! iterator range <code>[first, last)</code>, deducing the key and mapped types from
//! the pair value type of `InputIterator` and using the default comparator and allocator.
template <typename InputIterator>
flat_multimap(InputIterator, InputIterator) ->
   flat_multimap< it_based_non_const_first_type_t<InputIterator>
                , it_based_second_type_t<InputIterator>>;

//! <b>Deduction guide</b>: allows a `flat_multimap` to be constructed from the
//! iterator range <code>[first, last)</code>, deducing the key and mapped types from
//! `InputIterator`. The trailing argument is used as the allocator if it is an
//! allocator type, otherwise it is used as the comparator.
template < typename InputIterator, typename AllocatorOrCompare>
flat_multimap(InputIterator, InputIterator, AllocatorOrCompare const&) ->
   flat_multimap< it_based_non_const_first_type_t<InputIterator>
      , it_based_second_type_t<InputIterator>
      , dtl::ctad_compare_t<AllocatorOrCompare, std::less<it_based_non_const_first_type_t<InputIterator>>>
      , dtl::ctad_alloc_t<AllocatorOrCompare, new_allocator<std::pair<it_based_non_const_first_type_t<InputIterator>, it_based_second_type_t<InputIterator>>>>>;

//! <b>Deduction guide</b>: allows a `flat_multimap` to be constructed from the
//! iterator range <code>[first, last)</code>, deducing the key and mapped types from
//! `InputIterator` and taking the comparator and allocator types from the supplied
//! arguments.
template < typename InputIterator, typename Compare, typename Allocator
         , typename = dtl::require_nonallocator_t<Compare>
         , typename = dtl::require_allocator_t<Allocator>>
flat_multimap(InputIterator, InputIterator, Compare const&, Allocator const&) ->
   flat_multimap< it_based_non_const_first_type_t<InputIterator>
                , it_based_second_type_t<InputIterator>
                , Compare
                , Allocator>;

//! <b>Deduction guide</b>: allows a `flat_multimap` to be constructed from an already
//! ordered iterator range <code>[first, last)</code>, deducing the key and mapped
//! types from `InputIterator` and using the default comparator and allocator.
template <typename InputIterator>
flat_multimap(ordered_range_t, InputIterator, InputIterator) ->
   flat_multimap< it_based_non_const_first_type_t<InputIterator>
                , it_based_second_type_t<InputIterator>>;

//! <b>Deduction guide</b>: allows a `flat_multimap` to be constructed from an already
//! ordered iterator range <code>[first, last)</code>, deducing the key and mapped
//! types from `InputIterator`. The trailing argument is used as the allocator if it
//! is an allocator type, otherwise it is used as the comparator.
template < typename InputIterator, typename AllocatorOrCompare>
flat_multimap(ordered_range_t, InputIterator, InputIterator, AllocatorOrCompare const&) ->
   flat_multimap< it_based_non_const_first_type_t<InputIterator>
      , it_based_second_type_t<InputIterator>
      , dtl::ctad_compare_t<AllocatorOrCompare, std::less<it_based_non_const_first_type_t<InputIterator>>>
      , dtl::ctad_alloc_t<AllocatorOrCompare, new_allocator<std::pair<it_based_non_const_first_type_t<InputIterator>, it_based_second_type_t<InputIterator>>>>>;

//! <b>Deduction guide</b>: allows a `flat_multimap` to be constructed from an already
//! ordered iterator range <code>[first, last)</code>, deducing the key and mapped
//! types from `InputIterator` and taking the comparator and allocator types from the
//! supplied arguments.
template < typename InputIterator, typename Compare, typename Allocator
         , typename = dtl::require_nonallocator_t<Compare>
         , typename = dtl::require_allocator_t<Allocator>>
flat_multimap(ordered_range_t, InputIterator, InputIterator, Compare const&, Allocator const&) ->
   flat_multimap< it_based_non_const_first_type_t<InputIterator>
                , it_based_second_type_t<InputIterator>
                , Compare
                , Allocator>;

#endif

}}

#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

namespace boost {

//!has_trivial_destructor_after_move<> == true_type
//!specialization for optimizations
template <class Key, class T, class Compare, class AllocatorOrContainer>
struct has_trivial_destructor_after_move< boost::container::flat_multimap<Key, T, Compare, AllocatorOrContainer> >
{
   typedef typename boost::container::flat_multimap<Key, T, Compare, AllocatorOrContainer>::value_type value_t;
   #ifdef BOOST_CONTAINER_STD_PAIR_IS_MOVABLE
   typedef AllocatorOrContainer alloc_or_cont_t;
   #else
   typedef typename ::boost::container::dtl::container_or_allocator_rebind<AllocatorOrContainer, value_t>::type alloc_or_cont_t;
   #endif
   typedef ::boost::container::dtl::flat_tree<value_t,::boost::container::dtl::select1st<Key>, Compare, alloc_or_cont_t> tree;
   BOOST_STATIC_CONSTEXPR bool value = ::boost::has_trivial_destructor_after_move<tree>::value;
};

}  //namespace boost {

#endif   //#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

#include <boost/container/detail/config_end.hpp>

#endif   // BOOST_CONTAINER_FLAT_MAP_HPP
