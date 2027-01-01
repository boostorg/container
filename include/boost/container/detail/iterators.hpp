//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2005-2013.
// (C) Copyright Gennaro Prota 2003 - 2004.
//
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#ifndef BOOST_CONTAINER_DETAIL_ITERATORS_HPP
#define BOOST_CONTAINER_DETAIL_ITERATORS_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/allocator_traits.hpp>
#include <boost/container/detail/type_traits.hpp>
#include <boost/container/detail/value_init.hpp>
#include <boost/move/utility_core.hpp>
#include <boost/move/detail/iterator_traits.hpp>
#include <boost/intrusive/detail/reverse_iterator.hpp>

#if defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)
#include <boost/move/detail/fwd_macros.hpp>
#else
#include <boost/container/detail/variadic_templates_tools.hpp>
#endif
#include <boost/container/detail/iterator.hpp>

namespace boost {
namespace container {

//Base of the iterators that count the elements of a range with an integer:
//the iterator position is the number of remaining elements. Derived is the
//iterator class. This base gives the increment, decrement, comparison
//and signed arithmetic operations.
template <class Derived, class T>
class counting_iterator_base
  : public ::boost::container::iterator
      <std::random_access_iterator_tag, T, std::ptrdiff_t, const T*, const T &>
{
   public:
   inline Derived& operator++() BOOST_NOEXCEPT_OR_NOTHROW
   {  --m_num;   return this->derived();   }

   inline Derived operator++(int) BOOST_NOEXCEPT_OR_NOTHROW
   {
      Derived result (this->derived());
      --m_num;
      return result;
   }

   inline Derived& operator--() BOOST_NOEXCEPT_OR_NOTHROW
   {  ++m_num;   return this->derived();   }

   inline Derived operator--(int) BOOST_NOEXCEPT_OR_NOTHROW
   {
      Derived result (this->derived());
      ++m_num;
      return result;
   }

   inline friend bool operator== (const Derived& i, const Derived& i2) BOOST_NOEXCEPT_OR_NOTHROW
   {  return i.m_num == i2.m_num;  }

   inline friend bool operator!= (const Derived& i, const Derived& i2) BOOST_NOEXCEPT_OR_NOTHROW
   {  return !(i == i2);  }

   inline friend bool operator< (const Derived& i, const Derived& i2) BOOST_NOEXCEPT_OR_NOTHROW
   {  return i2.m_num < i.m_num;  }

   inline friend bool operator> (const Derived& i, const Derived& i2) BOOST_NOEXCEPT_OR_NOTHROW
   {  return i2 < i;  }

   inline friend bool operator<= (const Derived& i, const Derived& i2) BOOST_NOEXCEPT_OR_NOTHROW
   {  return !(i > i2);  }

   inline friend bool operator>= (const Derived& i, const Derived& i2) BOOST_NOEXCEPT_OR_NOTHROW
   {  return !(i < i2);  }

   inline friend std::ptrdiff_t operator- (const Derived& i, const Derived& i2) BOOST_NOEXCEPT_OR_NOTHROW
   {  return std::ptrdiff_t(i2.m_num - i.m_num);  }

   inline Derived& operator+=(std::ptrdiff_t off) BOOST_NOEXCEPT_OR_NOTHROW
   {  m_num = std::size_t(std::ptrdiff_t(m_num) - off);  return this->derived();  }

   inline Derived operator+(std::ptrdiff_t off) const BOOST_NOEXCEPT_OR_NOTHROW
   {
      Derived other(this->derived());
      other += off;
      return other;
   }

   inline friend Derived operator+(std::ptrdiff_t off, const Derived& right) BOOST_NOEXCEPT_OR_NOTHROW
   {  return right + off;  }

   inline Derived& operator-=(std::ptrdiff_t off) BOOST_NOEXCEPT_OR_NOTHROW
   {  return *this += -off;  }

   inline Derived operator-(std::ptrdiff_t off) const BOOST_NOEXCEPT_OR_NOTHROW
   {  return *this + (-off);  }

   protected:
   inline explicit counting_iterator_base(std::size_t range_size) BOOST_NOEXCEPT_OR_NOTHROW
      :  m_num(range_size){}

   private:
   inline Derived& derived() BOOST_NOEXCEPT_OR_NOTHROW
   {  return *static_cast<Derived*>(this);  }

   inline const Derived& derived() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return *static_cast<const Derived*>(this);  }

   std::size_t m_num;
};

template <class T>
class constant_iterator
  : public counting_iterator_base<constant_iterator<T>, T>
{
   typedef counting_iterator_base<constant_iterator<T>, T> base_t;

   public:
   inline explicit constant_iterator(const T &ref, std::size_t range_size) BOOST_NOEXCEPT_OR_NOTHROW
      :  base_t(range_size), m_ptr(&ref){}

   inline constant_iterator() BOOST_NOEXCEPT_OR_NOTHROW
      :  base_t(0u), m_ptr(0){}

   using base_t::operator+=;
   using base_t::operator+;
   using base_t::operator-=;
   using base_t::operator-;

   inline const T& operator[] (std::ptrdiff_t ) const BOOST_NOEXCEPT_OR_NOTHROW
   {  return *m_ptr;  }

   inline const T& operator*() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return *m_ptr;  }

   inline const T* operator->() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return m_ptr;  }

   //Arithmetic unsigned
   inline constant_iterator& operator+=(std::size_t off) BOOST_NOEXCEPT_OR_NOTHROW
   {  return *this += std::ptrdiff_t(off);  }

   inline constant_iterator operator+(std::size_t off) const BOOST_NOEXCEPT_OR_NOTHROW
   {  return *this + std::ptrdiff_t(off);  }

   inline friend constant_iterator operator+(std::size_t off, const constant_iterator& right) BOOST_NOEXCEPT_OR_NOTHROW
   {  return std::ptrdiff_t(off) + right;  }

   inline constant_iterator& operator-=(std::size_t off) BOOST_NOEXCEPT_OR_NOTHROW
   {  return *this -= std::ptrdiff_t(off);  }

   inline constant_iterator operator-(std::size_t off) const BOOST_NOEXCEPT_OR_NOTHROW
   {  return *this - std::ptrdiff_t(off);  }

   inline const T& operator[] (std::size_t off) const BOOST_NOEXCEPT_OR_NOTHROW
   {  return (*this)[std::ptrdiff_t(off)];  }

   private:
   const T *   m_ptr;
};

template <class T>
class value_init_construct_iterator
  : public counting_iterator_base<value_init_construct_iterator<T>, T>
{
   typedef counting_iterator_base<value_init_construct_iterator<T>, T> base_t;

   public:
   inline explicit value_init_construct_iterator(std::size_t range_size) BOOST_NOEXCEPT_OR_NOTHROW
      :  base_t(range_size){}

   inline value_init_construct_iterator() BOOST_NOEXCEPT_OR_NOTHROW
      :  base_t(0u){}

   //This pseudo-iterator's dereference operations have no sense since value is not
   //constructed until ::boost::container::construct_in_place is called.
   // 
   //const T& operator[](difference_type) const;
   //const T* operator->() const;
   inline const value_init_t& operator*() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return value_init;  }
};

template <class T>
class default_init_construct_iterator
  : public counting_iterator_base<default_init_construct_iterator<T>, T>
{
   typedef counting_iterator_base<default_init_construct_iterator<T>, T> base_t;

   public:
   inline explicit default_init_construct_iterator(std::size_t range_size) BOOST_NOEXCEPT_OR_NOTHROW
      :  base_t(range_size){}

   inline default_init_construct_iterator() BOOST_NOEXCEPT_OR_NOTHROW
      :  base_t(0u){}

   //This pseudo-iterator's dereference operations have no sense since value is not
   //constructed until ::boost::container::construct_in_place is called.
   //So comment them to catch bad uses
   //const T& operator*() const;
   //const T& operator[](difference_type) const;
   //const T* operator->() const;
};


template <class T, class EmplaceFunctor>
class emplace_iterator
  : public counting_iterator_base<emplace_iterator<T, EmplaceFunctor>, T>
{
   typedef counting_iterator_base<emplace_iterator<T, EmplaceFunctor>, T> base_t;

   public:
   typedef std::ptrdiff_t difference_type;
   inline explicit emplace_iterator(EmplaceFunctor&e) BOOST_NOEXCEPT_OR_NOTHROW
      :  base_t(1u), m_pe(&e){}

   inline emplace_iterator() BOOST_NOEXCEPT_OR_NOTHROW
      :  base_t(0u), m_pe(0){}

   private:
   //This pseudo-iterator's dereference operations have no sense since value is not
   //constructed until ::boost::container::construct_in_place is called.
   //So comment them to catch bad uses
   const T& operator*() const;
   const T& operator[](difference_type) const;
   const T* operator->() const;

   public:
   template<class Allocator>
   inline void construct_in_place(Allocator &a, T* ptr)
   {  (*m_pe)(a, ptr);  }

   template<class DestIt>
   inline void assign_in_place(DestIt dest)
   {  (*m_pe)(dest);  }

   private:
   EmplaceFunctor *            m_pe;
};

#if !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

template<class ...Args>
struct emplace_functor
{
   typedef typename dtl::build_number_seq<sizeof...(Args)>::type index_tuple_t;

   inline emplace_functor(BOOST_FWD_REF(Args)... args)
      : args_(args...)
   {}

   template<class Allocator, class T>
   inline void operator()(Allocator &a, T *ptr)
   {  emplace_functor::inplace_impl(a, ptr, index_tuple_t());  }

   template<class DestIt>
   inline void operator()(DestIt dest)
   {  emplace_functor::inplace_impl(dest, index_tuple_t());  }

   private:
   template<class Allocator, class T, std::size_t ...IdxPack>
   inline void inplace_impl(Allocator &a, T* ptr, const dtl::index_tuple<IdxPack...>&)
   {
      allocator_traits<Allocator>::construct
         (a, ptr, ::boost::forward<Args>(dtl::get<IdxPack>(args_))...);
   }

   template<class DestIt, std::size_t ...IdxPack>
   inline void inplace_impl(DestIt dest, const dtl::index_tuple<IdxPack...>&)
   {
      typedef typename boost::container::iterator_traits<DestIt>::value_type value_type;
      *dest = value_type(::boost::forward<Args>(dtl::get<IdxPack>(args_))...);
   }

   dtl::tuple<Args&...> args_;
};

template<class ...Args>
struct emplace_functor_type
{
   typedef emplace_functor<Args...> type;
};

#else // !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

//Partial specializations cannot match argument list for primary template, so add an extra argument
template <BOOST_MOVE_CLASSDFLT9, class Dummy = void>
struct emplace_functor_type;

#define BOOST_MOVE_ITERATOR_EMPLACE_FUNCTOR_CODE(N) \
BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
struct emplace_functor##N\
{\
   inline explicit emplace_functor##N( BOOST_MOVE_UREF##N )\
      BOOST_MOVE_COLON##N BOOST_MOVE_FWD_INIT##N{}\
   \
   template<class Allocator, class T>\
   inline void operator()(Allocator &a, T *ptr)\
   {  allocator_traits<Allocator>::construct(a, ptr BOOST_MOVE_I##N BOOST_MOVE_MFWD##N);  }\
   \
   template<class DestIt>\
   inline void operator()(DestIt dest)\
   {\
      typedef typename boost::container::iterator_traits<DestIt>::value_type value_type;\
      BOOST_MOVE_IF(N, value_type tmp(BOOST_MOVE_MFWD##N), dtl::value_init<value_type> tmp) ;\
      *dest = ::boost::move(const_cast<value_type &>(BOOST_MOVE_IF(N, tmp, tmp.get())));\
   }\
   \
   BOOST_MOVE_MREF##N\
};\
\
template <BOOST_MOVE_CLASS##N>\
struct emplace_functor_type<BOOST_MOVE_TARG##N>\
{\
   typedef emplace_functor##N BOOST_MOVE_LT##N BOOST_MOVE_TARG##N BOOST_MOVE_GT##N type;\
};\
//

BOOST_MOVE_ITERATE_0TO9(BOOST_MOVE_ITERATOR_EMPLACE_FUNCTOR_CODE)

#undef BOOST_MOVE_ITERATOR_EMPLACE_FUNCTOR_CODE

#endif

namespace dtl {

//Range functions use the multi-pass algorithm only for a forward or better iterator.
//Other iterators (input, output, no tag or an unknown tag) use the single-pass algorithm.
using ::boost::movelib::is_forward_or_better_iterator;

template<class IINodeType>
struct iiterator_node_value_type {
  typedef typename IINodeType::value_type type;
};

template<class IIterator>
struct iiterator_types
{
   typedef typename IIterator::value_type                            it_value_type;
   typedef typename iiterator_node_value_type<it_value_type>::type   value_type;
   typedef typename boost::container::iterator_traits<IIterator>::pointer         it_pointer;
   typedef typename boost::container::iterator_traits<IIterator>::difference_type difference_type;
   typedef typename ::boost::intrusive::pointer_traits<it_pointer>::
      template rebind_pointer<value_type>::type                      pointer;
   typedef typename ::boost::intrusive::pointer_traits<it_pointer>::
      template rebind_pointer<const value_type>::type                const_pointer;
   typedef typename ::boost::intrusive::
      pointer_traits<pointer>::reference                             reference;
   typedef typename ::boost::intrusive::
      pointer_traits<const_pointer>::reference                       const_reference;
   typedef typename IIterator::iterator_category                     iterator_category;
};

template<class IIterator, bool IsConst>
struct iterator_types
{
   typedef typename ::boost::container::iterator
      < typename iiterator_types<IIterator>::iterator_category
      , typename iiterator_types<IIterator>::value_type
      , typename iiterator_types<IIterator>::difference_type
      , typename iiterator_types<IIterator>::const_pointer
      , typename iiterator_types<IIterator>::const_reference> type;
};

template<class IIterator>
struct iterator_types<IIterator, false>
{
   typedef typename ::boost::container::iterator
      < typename iiterator_types<IIterator>::iterator_category
      , typename iiterator_types<IIterator>::value_type
      , typename iiterator_types<IIterator>::difference_type
      , typename iiterator_types<IIterator>::pointer
      , typename iiterator_types<IIterator>::reference> type;
};

template<class IIterator, bool IsConst>
class iterator_from_iiterator
{
   typedef typename iterator_types<IIterator, IsConst>::type   types_t;
   class nat
   {
      public:
      IIterator get() const
      {  return IIterator(); }
   };
   typedef typename dtl::if_c< IsConst
                             , iterator_from_iiterator<IIterator, false>
                             , nat>::type                      nonconst_iterator;

   public:
   typedef typename types_t::pointer             pointer;
   typedef typename types_t::reference           reference;
   typedef typename types_t::difference_type     difference_type;
   typedef typename types_t::iterator_category   iterator_category;
   typedef typename types_t::value_type          value_type;

   inline iterator_from_iiterator() BOOST_NOEXCEPT_OR_NOTHROW
      : m_iit()
   {}

   inline explicit iterator_from_iiterator(IIterator iit) BOOST_NOEXCEPT_OR_NOTHROW
      : m_iit(iit)
   {}

   //Implicit copy operations: keeps the iterator trivially copyable (passed in registers)
   inline iterator_from_iiterator(const nonconst_iterator& other) BOOST_NOEXCEPT_OR_NOTHROW
      :  m_iit(other.get())
   {}

   inline iterator_from_iiterator& operator++() BOOST_NOEXCEPT_OR_NOTHROW
   {  ++this->m_iit;   return *this;  }

   inline iterator_from_iiterator operator++(int) BOOST_NOEXCEPT_OR_NOTHROW
   {
      iterator_from_iiterator result (*this);
      ++this->m_iit;
      return result;
   }

   inline iterator_from_iiterator& operator--() BOOST_NOEXCEPT_OR_NOTHROW
   {
      //If the iterator_from_iiterator is not a bidirectional iterator, operator-- should not exist
      BOOST_CONTAINER_STATIC_ASSERT((is_bidirectional_or_better_iterator<iterator_from_iiterator>::value));
      --this->m_iit;   return *this;
   }

   inline iterator_from_iiterator operator--(int) BOOST_NOEXCEPT_OR_NOTHROW
   {
      iterator_from_iiterator result (*this);
      --this->m_iit;
      return result;
   }

   inline friend bool operator== (const iterator_from_iiterator& l, const iterator_from_iiterator& r) BOOST_NOEXCEPT_OR_NOTHROW
   {  return l.m_iit == r.m_iit;   }

   inline friend bool operator!= (const iterator_from_iiterator& l, const iterator_from_iiterator& r) BOOST_NOEXCEPT_OR_NOTHROW
   {  return l.m_iit != r.m_iit;   }

   inline reference operator*()  const BOOST_NOEXCEPT_OR_NOTHROW
   {  return this->m_iit->get_data();  }

   inline pointer   operator->() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return ::boost::intrusive::pointer_traits<pointer>::pointer_to(this->operator*());  }

   inline const IIterator &get() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return this->m_iit;   }

   private:
   IIterator m_iit;
};

}  //namespace dtl {

using ::boost::intrusive::reverse_iterator;

}  //namespace container {
}  //namespace boost {

#include <boost/container/detail/config_end.hpp>

#endif   //#ifndef BOOST_CONTAINER_DETAIL_ITERATORS_HPP
