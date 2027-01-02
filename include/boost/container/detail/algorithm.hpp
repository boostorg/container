//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2014-2014.
//
// Distributed under the Boost Software License, Version 1.0.
// (See accompanying file LICENSE_1_0.txt or copy at
// http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#ifndef BOOST_CONTAINER_DETAIL_ALGORITHM_HPP
#define BOOST_CONTAINER_DETAIL_ALGORITHM_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/intrusive/detail/algorithm.hpp>
#include <boost/move/utility_core.hpp>
#include <boost/move/detail/to_raw_pointer.hpp>

namespace boost {
namespace container {

using boost::intrusive::algo_equal;
using boost::intrusive::algo_lexicographical_compare;

template<class InputIt, class UnaryPredicate>
InputIt find_if(InputIt first, InputIt last, UnaryPredicate p)
{
   for (; first != last; ++first) {
      if (p(*first)) {
         return first;
      }
   }
   return last;
}

template<class InpIt, class U>
InpIt find(InpIt first, InpIt last, const U& value)
{
    for (; first != last; ++first)
        if (*first == value)
            return first;
 
    return last;
}


template<class FwdIt, class U>
FwdIt remove(FwdIt first, FwdIt last, const U& value)
{
    first = (find)(first, last, value);
    if (first != last)
        for (FwdIt i = first; ++i != last;)
            if (!(*i == value))
                *first++ = boost::move(*i);
    return first;
}

template<class FwdIt, class Pred>
FwdIt remove_if(FwdIt first, FwdIt last, Pred p)
{
    first = (find_if)(first, last, p);
    if (first != last)
        for (FwdIt i = first; ++i != last;)
            if (!p(*i))
                *first++ = boost::move(*i);
    return first;
}

//Erases the elements of a contiguous container that are equal to value. The elements
//are moved with raw pointers.
template<class Cont, class U>
typename Cont::size_type contiguous_container_erase(Cont& c, const U& value)
{
   typedef typename Cont::size_type       size_type;
   typedef typename Cont::difference_type difference_type;
   typename Cont::value_type *const raw_first = boost::movelib::to_raw_pointer(c.data());
   const size_type old_size = c.size();
   const difference_type new_size = static_cast<difference_type>
      ((boost::container::remove)(raw_first, raw_first + old_size, value) - raw_first);
   c.erase(c.begin() + new_size, c.end());
   return static_cast<size_type>(old_size - static_cast<size_type>(new_size));
}

//Same as contiguous_container_erase, for the elements that satisfy the predicate
template<class Cont, class Pred>
typename Cont::size_type contiguous_container_erase_if(Cont& c, Pred p)
{
   typedef typename Cont::size_type       size_type;
   typedef typename Cont::difference_type difference_type;
   typename Cont::value_type *const raw_first = boost::movelib::to_raw_pointer(c.data());
   const size_type old_size = c.size();
   const difference_type new_size = static_cast<difference_type>
      ((boost::container::remove_if)(raw_first, raw_first + old_size, p) - raw_first);
   c.erase(c.begin() + new_size, c.end());
   return static_cast<size_type>(old_size - static_cast<size_type>(new_size));
}

template <class Cont, class Pred>
typename Cont::size_type container_erase_if(Cont& c, Pred p)
{
   typedef typename Cont::size_type size_type;
   typedef typename Cont::iterator  it_t;

   const size_type prev_size = c.size();
   it_t it         = c.begin();

   //end() must be called each loop for non-node containers
   while ( it != c.end() ) {
      if (p(*it)) {
         it = c.erase(it);
      }
      else {
         ++it;
      }
   }

   return prev_size - c.size();
}

}  //namespace container {
}  //namespace boost {

#endif   //#ifndef BOOST_CONTAINER_DETAIL_ALGORITHM_HPP
