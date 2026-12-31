//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2005-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_DETAIL_ROLLBACK_UTILS_HPP
#define BOOST_CONTAINER_DETAIL_ROLLBACK_UTILS_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>

#include <boost/container/allocator_traits.hpp>
#include <boost/container/detail/version_type.hpp>
#include <boost/container/detail/type_traits.hpp>
#include <boost/move/utility_core.hpp>
#if defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)
#include <boost/move/detail/fwd_macros.hpp>
#endif
#include <boost/move/detail/launder.hpp>
#include <boost/move/detail/to_raw_pointer.hpp>
#include <boost/move/detail/iterator_to_raw_pointer.hpp>
#include <boost/move/algo/detail/rotate.hpp>

namespace boost {
namespace container {
namespace dtl {

//!A deleter for scoped_ptr that deallocates the memory
//!allocated for an object using a STL allocator.
template <class Allocator>
struct scoped_deallocator
{
   typedef allocator_traits<Allocator> allocator_traits_type;
   typedef typename allocator_traits_type::pointer pointer;
   typedef dtl::integral_constant<unsigned,
      boost::container::dtl::
         version<Allocator>::value>                   alloc_version;

   private:
   void priv_deallocate(version_1)
   {  m_alloc.deallocate(m_ptr, 1); }

   void priv_deallocate(version_2)
   {  m_alloc.deallocate_one(m_ptr); }

   BOOST_MOVABLE_BUT_NOT_COPYABLE(scoped_deallocator)

   public:

   pointer     m_ptr;
   Allocator&  m_alloc;

   scoped_deallocator(pointer p, Allocator& a)
      : m_ptr(p), m_alloc(a)
   {}

   ~scoped_deallocator()
   {  if (m_ptr)priv_deallocate(alloc_version());  }

   scoped_deallocator(BOOST_RV_REF(scoped_deallocator) o)
      :  m_ptr(o.m_ptr), m_alloc(o.m_alloc)
   {  o.release();  }

   pointer get() const
   {  return m_ptr;  }

   void set(const pointer &p)
   {  m_ptr = p;  }

   void release()
   {  m_ptr = pointer(); }
};

//!A deleter for scoped_ptr that deallocates the memory
//!allocated for an array of objects using a STL allocator.
template <class Allocator>
struct scoped_array_deallocator
{
   typedef boost::container::allocator_traits<Allocator> AllocTraits;
   typedef typename AllocTraits::pointer    pointer;
   typedef typename AllocTraits::size_type  size_type;

   scoped_array_deallocator(pointer p, Allocator& a, std::size_t length)
      : m_ptr(p), m_alloc(a), m_length(length) {}

   ~scoped_array_deallocator()
   {  if (m_ptr) m_alloc.deallocate(m_ptr, size_type(m_length));  }

   void release()
   {  m_ptr = pointer(); }

   private:
   pointer           m_ptr;
   Allocator&        m_alloc;
   const std::size_t m_length;
};

template <class Allocator>
struct scoped_node_destroy_deallocator
{
   typedef boost::container::allocator_traits<Allocator> AllocTraits;
   typedef typename AllocTraits::pointer    pointer;
   typedef dtl::integral_constant<unsigned,
      boost::container::dtl::
         version<Allocator>::value>                          alloc_version;

   scoped_node_destroy_deallocator(pointer p, Allocator& a)
      : m_ptr(p), m_alloc(a) {}

   ~scoped_node_destroy_deallocator()
   {
      if(m_ptr){
         boost::movelib::to_raw_pointer(m_ptr)->destructor(m_alloc);
         priv_deallocate(m_ptr, alloc_version());
      }
   }

   void release()
   {  m_ptr = pointer(); }

   private:

   void priv_deallocate(const pointer &p, version_1)
   {  AllocTraits::deallocate(m_alloc, p, 1); }

   void priv_deallocate(const pointer &p, version_2)
   {  m_alloc.deallocate_one(p); }

   pointer     m_ptr;
   Allocator&  m_alloc;
};


//!Object of type T constructed with allocator_traits<Allocator>::construct and destroyed
//!with allocator_traits<Allocator>::destroy at the end of the scope.
template<class Allocator, class T>
class scoped_alloc_temporary
{
   scoped_alloc_temporary(const scoped_alloc_temporary &);
   scoped_alloc_temporary &operator=(const scoped_alloc_temporary &);

   typename dtl::aligned_storage<sizeof(T), dtl::alignment_of<T>::value>::type m_storage;
   Allocator &m_a;

   public:
   #if !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

   template<class ...Args>
   BOOST_CONTAINER_FORCEINLINE explicit scoped_alloc_temporary(Allocator &a, BOOST_FWD_REF(Args) ...args)
      : m_a(a)
   {  allocator_traits<Allocator>::construct(a, (T *)(&m_storage), ::boost::forward<Args>(args)...);  }

   #else // !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

   #define BOOST_CONTAINER_SCOPED_ALLOC_TEMPORARY_CODE(N) \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE explicit scoped_alloc_temporary(Allocator &a BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
      : m_a(a)\
   {  allocator_traits<Allocator>::construct(a, (T *)(&m_storage) BOOST_MOVE_I##N BOOST_MOVE_FWD##N);  }\
   //
   BOOST_MOVE_ITERATE_0TO9(BOOST_CONTAINER_SCOPED_ALLOC_TEMPORARY_CODE)
   #undef BOOST_CONTAINER_SCOPED_ALLOC_TEMPORARY_CODE

   #endif   // !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

   //Not called if the construction throws
   BOOST_CONTAINER_FORCEINLINE ~scoped_alloc_temporary()
   {  allocator_traits<Allocator>::destroy(m_a, move_detail::launder_cast<T *>(&m_storage));  }

   BOOST_CONTAINER_FORCEINLINE T &get()
   {  return *move_detail::launder_cast<T *>(&m_storage);  }
};

//!Destroys n objects that start at p when destroyed, unless release() is called.
//!Ptr can be a pointer or an iterator of a non-contiguous range (e.g. deque).
//!If value_type is trivially destructible, the specialization does nothing.
template < class Allocator
         , class Ptr = typename allocator_traits<Allocator>::pointer
         , bool TrivialDtor = dtl::is_trivially_destructible
            <typename allocator_traits<Allocator>::value_type>::value>
struct scoped_destructor_n
{
   typedef boost::container::allocator_traits<Allocator> AllocTraits;
   typedef Ptr    pointer;
   typedef typename AllocTraits::value_type value_type;

   inline scoped_destructor_n(Ptr p, Allocator& a, std::size_t n)
      : m_p(p), m_n(n), m_a(a)
   {}

   inline void release()
   {  m_p = Ptr(); m_n = 0; }

   inline void increment_size(std::size_t inc)
   {  m_n += inc;   }

   inline void increment_size_backwards(std::size_t inc)
   {  m_n += inc;   m_p -= std::ptrdiff_t(inc);  }

   inline void shrink_forward(std::size_t inc)
   {  m_n -= inc;   m_p += std::ptrdiff_t(inc);  }

   inline void set_size(std::size_t sz)
   {  m_n = sz;   }

   ~scoped_destructor_n()
   {
      while(m_n){
         --m_n;
         AllocTraits::destroy(m_a, boost::movelib::iterator_to_raw_pointer(m_p));
         ++m_p;
      }
   }

   private:
   pointer     m_p;
   std::size_t m_n;
   Allocator& m_a;
};

template <class Allocator, class Ptr>
struct scoped_destructor_n<Allocator, Ptr, true>
{
   typedef Ptr pointer;

   inline scoped_destructor_n(Ptr, Allocator&, std::size_t)
   {}

   inline void increment_size(std::size_t)
   {}

   inline void increment_size_backwards(std::size_t)
   {}

   inline void set_size(std::size_t )
   {}

   inline void shrink_forward(std::size_t)
   {}

   inline void release()
   {}
};


//!Destroys the objects of [p, e) when destroyed, unless release() is called.
//!If value_type is trivially destructible, the specialization does nothing.
template < class Allocator
         , bool TrivialDtor = dtl::is_trivially_destructible
            <typename allocator_traits<Allocator>::value_type>::value>
struct scoped_destructor_range
{
   typedef boost::container::allocator_traits<Allocator> AllocTraits;
   typedef typename AllocTraits::pointer    pointer;
   typedef typename AllocTraits::value_type value_type;
   
   inline scoped_destructor_range(pointer p, pointer e, Allocator& a)
      : m_p(p), m_e(e), m_a(a)
   {}

   inline void release()
   {  m_p = pointer(); m_e = pointer(); }

   inline void set_end(pointer e)
   {  m_e = e;   }

   inline void set_begin(pointer b)
   {  m_p = b;  }

   inline void set_range(pointer b, pointer e)
   {  m_p = b; m_e = e;   }

   ~scoped_destructor_range()
   {
      while(m_p != m_e){
         value_type *const raw_ptr = boost::movelib::to_raw_pointer(m_p);
         AllocTraits::destroy(m_a, raw_ptr);
         ++m_p;
      }
   }

   private:
   pointer     m_p;
   pointer     m_e;
   Allocator & m_a;
};

template <class Allocator>
struct scoped_destructor_range<Allocator, true>
{
   typedef typename allocator_traits<Allocator>::pointer pointer;

   inline scoped_destructor_range(pointer, pointer, Allocator&)
   {}

   inline void release()
   {}

   inline void set_end(pointer)
   {}

   inline void set_begin(pointer)
   {}

   inline void set_range(pointer, pointer)
   {}
};


template <class Allocator>
class allocator_node_destroyer
{
   typedef boost::container::allocator_traits<Allocator> AllocTraits;
   typedef typename AllocTraits::value_type value_type;
   typedef typename AllocTraits::pointer    pointer;
   typedef dtl::integral_constant<unsigned,
      boost::container::dtl::
         version<Allocator>::value>                           alloc_version;

   private:
   Allocator & a_;

   private:
   inline void priv_deallocate(const pointer &p, version_1)
   {  AllocTraits::deallocate(a_,p, 1); }

   inline void priv_deallocate(const pointer &p, version_2)
   {  a_.deallocate_one(p); }

   public:
   inline explicit allocator_node_destroyer(Allocator &a)
      : a_(a)
   {}

   inline void operator()(const pointer &p)
   {
      boost::movelib::to_raw_pointer(p)->destructor(a_);
      this->priv_deallocate(p, alloc_version());
   }
};

template<class Allocator>
class scoped_node_destructor
{
   typedef boost::container::allocator_traits<Allocator> AllocTraits;
   public:
   typedef typename Allocator::value_type value_type;
   inline scoped_node_destructor(Allocator &a, value_type *pv)
      : pv_(pv), a_(a)
   {}

   inline ~scoped_node_destructor()
   {
      if(pv_){
         pv_->destructor(a_);
      }
   }

   inline void release()
   {  pv_ = BOOST_NULLPTR; }


   inline void set(value_type *ptr) { pv_ = ptr; }

   inline value_type *get() const { return pv_; }

   private:
   value_type *pv_;
   Allocator &a_;
};



template <class Allocator>
class allocator_node_destroyer_and_chain_builder
{
   typedef allocator_traits<Allocator> allocator_traits_type;
   typedef typename allocator_traits_type::value_type value_type;
   typedef typename Allocator::multiallocation_chain    multiallocation_chain;

   Allocator & a_;
   multiallocation_chain &c_;

   public:
   inline allocator_node_destroyer_and_chain_builder(Allocator &a, multiallocation_chain &c)
      :  a_(a), c_(c)
   {}

   inline void operator()(const typename Allocator::pointer &p)
   {
      boost::movelib::to_raw_pointer(p)->destructor(a_);
      c_.push_back(p);
   }
};

template <class Allocator>
class allocator_multialloc_chain_node_deallocator
{
   typedef allocator_traits<Allocator> allocator_traits_type;
   typedef typename allocator_traits_type::value_type value_type;
   typedef typename Allocator::multiallocation_chain    multiallocation_chain;
   typedef allocator_node_destroyer_and_chain_builder<Allocator> chain_builder;

   Allocator & a_;
   multiallocation_chain c_;

   public:
   inline allocator_multialloc_chain_node_deallocator(Allocator &a)
      :  a_(a), c_()
   {}

   inline chain_builder get_chain_builder()
   {  return chain_builder(a_, c_);  }

   inline ~allocator_multialloc_chain_node_deallocator()
   {
      a_.deallocate_individual(c_);
   }
};


//Used by the contiguous containers to insert or assign a range of input iterators: the
//elements are appended one by one and then rotated to their position (insert) or the old
//elements are erased (assign). If an append throws, the destructor erases the appended
//elements, so the operation has no effects. Erasing elements at the end does not throw.
//An append that gives only the basic guarantee (e.g. devector, when it moves the elements
//in its buffer) can leave less than the old elements: then there is nothing to erase.
template<class Container>
class append_rollback
{
   typedef typename Container::size_type        size_type;
   typedef typename Container::difference_type  difference_type;
   typedef typename Container::iterator         iterator;
   typedef typename Container::value_type       value_type;

   Container &m_c;
   const size_type m_old_size;
   bool m_released;

   append_rollback(const append_rollback &);
   append_rollback &operator=(const append_rollback &);

   public:
   explicit append_rollback(Container &c)
      : m_c(c), m_old_size(c.size()), m_released(false)
   {}

   ~append_rollback()
   {
      if (!m_released && m_c.size() > m_old_size)
         m_c.erase(m_c.begin() + difference_type(m_old_size), m_c.end());
   }

   size_type old_size() const
   {  return m_old_size;  }

   void release()
   {  m_released = true;  }

   //Releases the guard and moves the appended elements before the element at index pos.
   //Returns an iterator to the first appended element.
   iterator release_and_rotate(size_type pos)
   {
      m_released = true;
      const iterator b = m_c.begin();
      if (m_old_size != m_c.size()){
         value_type *const raw_b = boost::movelib::iterator_to_raw_pointer(b);
         boost::movelib::rotate_gcd(raw_b + pos, raw_b + m_old_size, raw_b + m_c.size());
      }
      return b + difference_type(pos);
   }
};

//!Erases the n elements of the container that start at index pos when destroyed, unless
//!release() is called. If Enable is false, it does nothing.
template<class Container, bool Enable>
class scoped_range_eraser
{
   typedef typename Container::size_type        size_type;
   typedef typename Container::difference_type  difference_type;
   typedef typename Container::iterator         iterator;

   Container &m_c;
   const size_type m_pos;
   size_type m_n;

   scoped_range_eraser(const scoped_range_eraser &);
   scoped_range_eraser &operator=(const scoped_range_eraser &);

   public:
   inline scoped_range_eraser(Container &c, size_type pos, size_type n)
      : m_c(c), m_pos(pos), m_n(n)
   {}

   inline void release()
   {  m_n = 0;  }

   inline ~scoped_range_eraser()
   {
      if (BOOST_UNLIKELY(m_n != 0)){
         const iterator first = m_c.begin() + difference_type(m_pos);
         m_c.erase(first, first + difference_type(m_n));
      }
   }
};

template<class Container>
class scoped_range_eraser<Container, false>
{
   typedef typename Container::size_type        size_type;

   public:
   inline scoped_range_eraser(Container &, size_type, size_type)
   {}

   inline void release()
   {}
};

//!Move assigns n elements that start at from to the elements that start at to when destroyed,
//!unless release() is called. If Enable is false, it does nothing.
template<class Iterator, bool Enable>
class scoped_mover_n
{
   Iterator m_from;
   Iterator m_to;
   std::size_t m_n;

   scoped_mover_n(const scoped_mover_n &);
   scoped_mover_n &operator=(const scoped_mover_n &);

   public:
   inline scoped_mover_n(Iterator from, std::size_t n, Iterator to)
      : m_from(from), m_to(to), m_n(n)
   {}

   inline void release()
   {  m_n = 0;  }

   inline ~scoped_mover_n()
   {
      for (; BOOST_UNLIKELY(m_n != 0); --m_n, ++m_from, ++m_to)
         *m_to = ::boost::move(*m_from);
   }
};

template<class Iterator>
class scoped_mover_n<Iterator, false>
{
   public:
   inline scoped_mover_n(Iterator, std::size_t, Iterator)
   {}

   inline void release()
   {}
};

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#include <boost/container/detail/config_end.hpp>

#endif   //#ifndef BOOST_CONTAINER_DETAIL_ROLLBACK_UTILS_HPP
