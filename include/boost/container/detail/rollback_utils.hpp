//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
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
#include <boost/move/detail/iterator_to_raw_pointer.hpp>
#include <boost/move/algo/detail/rotate.hpp>

namespace boost {
namespace container {
namespace dtl {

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

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#include <boost/container/detail/config_end.hpp>

#endif   //#ifndef BOOST_CONTAINER_DETAIL_ROLLBACK_UTILS_HPP
