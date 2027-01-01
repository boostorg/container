////////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2005-2015. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
////////////////////////////////////////////////////////////////////////////////

#ifndef BOOST_CONTAINER_FLAT_TREE_HPP
#define BOOST_CONTAINER_FLAT_TREE_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>

#include <boost/container/container_fwd.hpp>

#include <boost/move/utility_core.hpp>

#include <boost/container/vector.hpp>
#include <boost/container/allocator_traits.hpp>

#include <boost/container/detail/value_init.hpp>
#include <boost/container/detail/copy_move_algo.hpp>
#include <boost/container/detail/rollback_utils.hpp>
#include <boost/container/detail/algorithm.hpp> //algo_equal(), algo_lexicographical_compare
#include <boost/container/detail/iterator.hpp>
#include <boost/container/detail/is_sorted.hpp>
#include <boost/container/detail/type_traits.hpp>
#include <boost/container/detail/iterators.hpp>
#include <boost/container/detail/mpl.hpp>
#include <boost/container/detail/is_contiguous_container.hpp>
#include <boost/container/detail/is_container.hpp>

#include <boost/intrusive/detail/minimal_pair_header.hpp>      //pair
#include <boost/intrusive/detail/ebo_functor_holder.hpp>      //ebo_functor_holder

#include <boost/move/iterator.hpp>
#include <boost/move/adl_move_swap.hpp>
#include <boost/move/detail/iterator_to_raw_pointer.hpp>
#include <boost/move/detail/to_raw_pointer.hpp>
#include <boost/move/detail/force_ptr.hpp>
#include <boost/move/detail/launder.hpp>
#include <boost/move/algo/adaptive_sort.hpp>
#include <boost/move/algo/detail/pdqsort.hpp>
#include <boost/move/algo/detail/set_difference.hpp>

#if defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)
#include <boost/move/detail/fwd_macros.hpp>
#endif

#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

#if defined(BOOST_GCC) && (BOOST_GCC >= 40600)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-result"
#endif

//merge_unique
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_FUNCNAME merge_unique
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_BEG namespace boost { namespace container { namespace dtl {
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_END   }}}
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MIN 3
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MAX 3
#include <boost/intrusive/detail/has_member_function_callable_with.hpp>

//merge_equal
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_FUNCNAME merge
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_BEG namespace boost { namespace container { namespace dtl {
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_END   }}}
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MIN 3
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MAX 3
#include <boost/intrusive/detail/has_member_function_callable_with.hpp>

//index_of
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_FUNCNAME index_of
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_BEG namespace boost { namespace container { namespace dtl {
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_END   }}}
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MIN 1
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MAX 1
#include <boost/intrusive/detail/has_member_function_callable_with.hpp>

//nth
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_FUNCNAME nth
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_BEG namespace boost { namespace container { namespace dtl {
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_END   }}}
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MIN 1
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MAX 1
#include <boost/intrusive/detail/has_member_function_callable_with.hpp>

//reserve
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_FUNCNAME reserve
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_BEG namespace boost { namespace container { namespace dtl {
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_END   }}}
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MIN 1
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MAX 1
#include <boost/intrusive/detail/has_member_function_callable_with.hpp>

//capacity
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_FUNCNAME capacity
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_BEG namespace boost { namespace container { namespace dtl {
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_NS_END   }}}
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MIN 0
#define BOOST_INTRUSIVE_HAS_MEMBER_FUNCTION_CALLABLE_WITH_MAX 0
#include <boost/intrusive/detail/has_member_function_callable_with.hpp>

#if defined(BOOST_GCC) && (BOOST_GCC >= 40600)
#pragma GCC diagnostic pop
#endif


#endif   //#ifndef BOOST_CONTAINER_DOXYGEN_INVOKED

namespace boost {
namespace container {
namespace dtl {


///////////////////////////////////////
//
// Helper functions to merge elements
//
///////////////////////////////////////

BOOST_INTRUSIVE_INSTANTIATE_DEFAULT_TYPE_TMPLT(stored_allocator_type)

///////////////////////////////////////
//
//  flat_tree_clear_on_throw
//
///////////////////////////////////////

//The following traits are true if the container must be cleared when an operation of the sequence
//throws, because an existing element can be moved-from. Each trait checks only the operations of
//the existing elements that the sequence uses. If they cannot throw, only other operations can
//throw (e.g. the memory allocation), which are done before any element is moved.

//True if the sequence never moves its elements
template<class SequenceContainer>
struct flat_tree_has_stable_elements
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

//stable_vector is node-based, so other elements never move
template<class T, class Allocator>
struct flat_tree_has_stable_elements< stable_vector<T, Allocator> >
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

//erase: the elements after the erased ones are move assigned
template<class SequenceContainer>
struct flat_tree_erase_can_break
{
   BOOST_STATIC_CONSTEXPR bool value =
      //Elements that never move cannot be moved-from
      !flat_tree_has_stable_elements<SequenceContainer>::value &&
      //No element is constructed, so the move construction is not checked
      !is_nothrow_move_assignable<typename SequenceContainer::value_type>::value;
};

//reserve and shrink_to_fit: the elements are move constructed in the new buffer, with the allocator
template<class SequenceContainer>
struct flat_tree_reallocation_can_break
{
   typedef typename SequenceContainer::allocator_type allocator_type;
   typedef typename SequenceContainer::value_type value_type;
   typedef typename move_detail::move_deduced_type<value_type>::type move_arg_type;
   BOOST_STATIC_CONSTEXPR bool value =
      //Elements that never move cannot be moved-from
      !flat_tree_has_stable_elements<SequenceContainer>::value &&
      //No element is assigned, so the move assignment is not checked
      !is_nothrow_allocator_construct<allocator_type, value_type, move_arg_type>::value;
};

//Any insertion, also at the end: the elements can be moved in the same buffer or to a new one.
template<class SequenceContainer>
struct flat_tree_insertion_can_break
{
   BOOST_STATIC_CONSTEXPR bool value =
      //Elements that never move cannot be moved-from
      !flat_tree_has_stable_elements<SequenceContainer>::value &&
      //Checks the move construction, with the allocator, and the move assignment
      !is_nothrow_relocatable_in_buffer<typename SequenceContainer::allocator_type>::value;
};

//True if a failed insertion has no effects when the moves of the elements cannot throw, for any other
//exception (e.g. thrown by the construction of a new element). Other sequences (e.g. std::vector)
//can move the existing elements before they construct the new ones, and not move them back.
template<class SequenceContainer>
struct flat_tree_restores_elements
{
   BOOST_STATIC_CONSTEXPR bool value = flat_tree_has_stable_elements<SequenceContainer>::value;
};

template<class T, class Allocator, class Options>
struct flat_tree_restores_elements< vector<T, Allocator, Options> >
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

template<class T, std::size_t N, class Allocator, class Options>
struct flat_tree_restores_elements< small_vector<T, N, Allocator, Options> >
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

template<class T, std::size_t Capacity, class Options>
struct flat_tree_restores_elements< static_vector<T, Capacity, Options> >
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

template<class T, class Allocator, class Options>
struct flat_tree_restores_elements< devector<T, Allocator, Options> >
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

template<class T, class Allocator, class Options>
struct flat_tree_restores_elements< deque<T, Allocator, Options> >
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

template<class T, class Allocator, class Options>
struct flat_tree_restores_elements< segtor<T, Allocator, Options> >
{
   BOOST_STATIC_CONSTEXPR bool value = true;
};

//Insertion of a range at the end
template<class SequenceContainer>
struct flat_tree_append_can_break
{
   BOOST_STATIC_CONSTEXPR bool value =
      flat_tree_insertion_can_break<SequenceContainer>::value || !flat_tree_restores_elements<SequenceContainer>::value;
};

//Insertion of an element constructed from Args
#if !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

template<class SequenceContainer, class ...Args>
struct flat_tree_emplace_can_break
{
   BOOST_STATIC_CONSTEXPR bool value =
      //The moves of the existing elements can throw
      flat_tree_insertion_can_break<SequenceContainer>::value ||
      //The construction of the new element can throw after these moves
      ( !flat_tree_restores_elements<SequenceContainer>::value &&
        !is_nothrow_allocator_construct
            < typename SequenceContainer::allocator_type
            , typename SequenceContainer::value_type, Args...>::value );
};

template<class SequenceContainer, class Arg>
struct flat_tree_emplace_can_break<SequenceContainer, Arg>

#else // !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

//The construction from several arguments cannot be checked without variadic templates: it can throw
template<class SequenceContainer, class A0, class A1 = void>
struct flat_tree_emplace_can_break
{
   BOOST_STATIC_CONSTEXPR bool value = flat_tree_append_can_break<SequenceContainer>::value;
};

template<class SequenceContainer, class Arg>
struct flat_tree_emplace_can_break<SequenceContainer, Arg, void>

#endif   // !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)
{
   typedef typename SequenceContainer::allocator_type allocator_type;
   typedef typename SequenceContainer::value_type value_type;
   //An argument that is not moved can be copy assigned to a moved-from element. The move
   //assignment is already checked by flat_tree_insertion_can_break.
   typedef typename move_detail::move_deduced_type<value_type>::type move_arg_type;
   BOOST_STATIC_CONSTEXPR bool is_copy = !is_same<Arg, move_arg_type>::value &&
      is_same<typename remove_cvref<Arg>::type, value_type>::value;
   BOOST_STATIC_CONSTEXPR bool value =
      //The moves of the existing elements can throw
      flat_tree_insertion_can_break<SequenceContainer>::value ||
      //The construction or the copy assignment of the new element can throw after these moves
      ( !flat_tree_restores_elements<SequenceContainer>::value &&
        ( !is_nothrow_allocator_construct<allocator_type, value_type, Arg>::value ||
          (is_copy && !is_nothrow_copy_assignable<value_type>::value) ) );
};

//Clears the sequence in the destructor, unless release() is called.
template<class SequenceContainer, bool Active>
class flat_tree_clear_on_throw
{
   flat_tree_clear_on_throw(const flat_tree_clear_on_throw &);
   flat_tree_clear_on_throw &operator=(const flat_tree_clear_on_throw &);

   SequenceContainer *m_seq;

   public:
   BOOST_CONTAINER_FORCEINLINE explicit flat_tree_clear_on_throw(SequenceContainer &seq) BOOST_NOEXCEPT_OR_NOTHROW
      : m_seq(&seq)
   {}

   BOOST_CONTAINER_FORCEINLINE void release() BOOST_NOEXCEPT_OR_NOTHROW
   {  m_seq = 0;  }

   BOOST_CONTAINER_FORCEINLINE ~flat_tree_clear_on_throw()
   {  if(m_seq) m_seq->clear();  }
};

template<class SequenceContainer>
class flat_tree_clear_on_throw<SequenceContainer, false>
{
   flat_tree_clear_on_throw(const flat_tree_clear_on_throw &);
   flat_tree_clear_on_throw &operator=(const flat_tree_clear_on_throw &);

   public:
   BOOST_CONTAINER_FORCEINLINE explicit flat_tree_clear_on_throw(SequenceContainer &) BOOST_NOEXCEPT_OR_NOTHROW
   {}

   BOOST_CONTAINER_FORCEINLINE void release() BOOST_NOEXCEPT_OR_NOTHROW
   {}
};

//Clears the sequence in the destructor, unless release() is called, if a failed insertion of an
//element constructed from Args can break it.
#if !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)
template<class SequenceContainer, class ...Args>
class flat_tree_emplace_guard
   : public flat_tree_clear_on_throw
      <SequenceContainer, flat_tree_emplace_can_break<SequenceContainer, Args...>::value>
{
   typedef flat_tree_clear_on_throw
      <SequenceContainer, flat_tree_emplace_can_break<SequenceContainer, Args...>::value> base_t;

   public:
   BOOST_CONTAINER_FORCEINLINE explicit flat_tree_emplace_guard(SequenceContainer &seq) BOOST_NOEXCEPT_OR_NOTHROW
      : base_t(seq)
   {}
};
#else
template<class SequenceContainer, class A0, class A1 = void>
class flat_tree_emplace_guard
   : public flat_tree_clear_on_throw
      <SequenceContainer, flat_tree_emplace_can_break<SequenceContainer, A0, A1>::value>
{
   typedef flat_tree_clear_on_throw
      <SequenceContainer, flat_tree_emplace_can_break<SequenceContainer, A0, A1>::value> base_t;

   public:
   BOOST_CONTAINER_FORCEINLINE explicit flat_tree_emplace_guard(SequenceContainer &seq) BOOST_NOEXCEPT_OR_NOTHROW
      : base_t(seq)
   {}
};
#endif

//Clears the source of a move construction in the destructor, also if there is no exception.
template<class SequenceContainer, bool Active>
class flat_tree_clear_on_exit
{
   flat_tree_clear_on_exit(const flat_tree_clear_on_exit &);
   flat_tree_clear_on_exit &operator=(const flat_tree_clear_on_exit &);

   SequenceContainer &m_seq;

   public:
   BOOST_CONTAINER_FORCEINLINE explicit flat_tree_clear_on_exit(SequenceContainer &seq) BOOST_NOEXCEPT_OR_NOTHROW
      : m_seq(seq)
   {}

   BOOST_CONTAINER_FORCEINLINE const flat_tree_clear_on_exit &ref() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return *this;  }

   BOOST_CONTAINER_FORCEINLINE ~flat_tree_clear_on_exit()
   {  m_seq.clear();  }
};

template<class SequenceContainer>
class flat_tree_clear_on_exit<SequenceContainer, false>
{
   flat_tree_clear_on_exit(const flat_tree_clear_on_exit &);
   flat_tree_clear_on_exit &operator=(const flat_tree_clear_on_exit &);

   public:
   BOOST_CONTAINER_FORCEINLINE explicit flat_tree_clear_on_exit(SequenceContainer &) BOOST_NOEXCEPT_OR_NOTHROW
   {}

   BOOST_CONTAINER_FORCEINLINE const flat_tree_clear_on_exit &ref() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return *this;  }
};

///////////////////////////////////////
//
//  flat_tree_container_inplace_merge
//
///////////////////////////////////////
template<class SequenceContainer, class Compare>
inline void flat_tree_container_inplace_merge //is_contiguous_container == true
   (SequenceContainer& dest, typename SequenceContainer::iterator it, Compare comp , dtl::true_)
{
   typedef typename SequenceContainer::value_type value_type;
   typedef typename SequenceContainer::size_type  size_type;

   value_type *const braw = boost::movelib::to_raw_pointer(dest.data());
   value_type *const iraw = boost::movelib::iterator_to_raw_pointer(it);
   //Don't use iterator_to_raw_pointer for end as debug iterators can assert when
   //"operator ->" is used with the end iterator
   value_type *const eraw = braw + dest.size();
   size_type dest_unused_storage_size = 0;
   value_type *const dest_unused_storage_addr =
      unused_storage<SequenceContainer>::get(dest, dest_unused_storage_size);
   boost::movelib::adaptive_merge
      (braw, iraw, eraw, comp, dest_unused_storage_addr, dest_unused_storage_size);
}

template<class SequenceContainer, class Compare>
BOOST_CONTAINER_FORCEINLINE void flat_tree_container_inplace_merge //is_contiguous_container == false
   (SequenceContainer& dest, typename SequenceContainer::iterator it, Compare comp, dtl::false_)
{
   boost::movelib::adaptive_merge(dest.begin(), it, dest.end(), comp);
}

///////////////////////////////////////
//
//  flat_tree_container_merge_ending
//
///////////////////////////////////////
//Merges the sorted range [old_sz, size()) with the sorted range [0, old_sz).
//If an exception is thrown, the sequence can be unsorted: clear it.
template<class SequenceContainer, class Compare>
void flat_tree_container_merge_ending
   (SequenceContainer& dest, typename SequenceContainer::size_type old_sz, Compare comp)
{
   typedef typename SequenceContainer::difference_type difference_type;
   if(dest.size() != old_sz){
      BOOST_CONTAINER_TRY{
         (flat_tree_container_inplace_merge)
            ( dest, dest.begin() + difference_type(old_sz), comp
            , dtl::bool_<is_contiguous_container<SequenceContainer>::value>());
      }
      BOOST_CONTAINER_CATCH(...){
         dest.clear();
         BOOST_CONTAINER_RETHROW
      }
      BOOST_CONTAINER_CATCH_END
   }
}

///////////////////////////////////////
//
//  flat_tree_container_erase_if
//
///////////////////////////////////////
//Erases the elements that satisfy pred in one pass, so the cost is linear.
//If an exception is thrown, the sequence can hold moved-from elements and be
//unsorted: clear it.
template<class SequenceContainer, class Pred>
BOOST_CONTAINER_FORCEINLINE typename SequenceContainer::size_type flat_tree_container_remove_if
   (SequenceContainer& seq, Pred pred, dtl::true_)   //is_contiguous_container == true
{
   return (boost::container::contiguous_container_erase_if)(seq, pred);
}

template<class SequenceContainer, class Pred>
inline typename SequenceContainer::size_type flat_tree_container_remove_if
   (SequenceContainer& seq, Pred pred, dtl::false_)  //is_contiguous_container == false
{
   const typename SequenceContainer::size_type old_sz = seq.size();
   seq.erase((boost::container::remove_if)(seq.begin(), seq.end(), pred), seq.end());
   return static_cast<typename SequenceContainer::size_type>(old_sz - seq.size());
}

template<class SequenceContainer, class Pred>
typename SequenceContainer::size_type flat_tree_container_erase_if
   (SequenceContainer& seq, Pred pred)
{
   typename SequenceContainer::size_type erased = 0;
   BOOST_CONTAINER_TRY{
      erased = (flat_tree_container_remove_if)
         (seq, pred, dtl::bool_<is_contiguous_container<SequenceContainer>::value>());
   }
   BOOST_CONTAINER_CATCH(...){
      seq.clear();
      BOOST_CONTAINER_RETHROW
   }
   BOOST_CONTAINER_CATCH_END
   return erased;
}

///////////////////////////////////////
//
//  flat_tree_container_equal/less
//
///////////////////////////////////////
template<class SequenceContainer>
inline bool flat_tree_container_equal //is_contiguous_container == true
   (const SequenceContainer& x, const SequenceContainer& y, dtl::true_)
{
   typedef typename SequenceContainer::value_type value_type;
   const value_type *const xraw = boost::movelib::to_raw_pointer(x.data());
   return x.size() == y.size() &&
      ::boost::container::algo_equal(xraw, xraw + x.size(), boost::movelib::to_raw_pointer(y.data()));
}

template<class SequenceContainer>
inline bool flat_tree_container_equal //is_contiguous_container == false
   (const SequenceContainer& x, const SequenceContainer& y, dtl::false_)
{
   return x.size() == y.size() && ::boost::container::algo_equal(x.begin(), x.end(), y.begin());
}

template<class SequenceContainer>
inline bool flat_tree_container_less //is_contiguous_container == true
   (const SequenceContainer& x, const SequenceContainer& y, dtl::true_)
{
   typedef typename SequenceContainer::value_type value_type;
   const value_type *const xraw = boost::movelib::to_raw_pointer(x.data());
   const value_type *const yraw = boost::movelib::to_raw_pointer(y.data());
   return ::boost::container::algo_lexicographical_compare(xraw, xraw + x.size(), yraw, yraw + y.size());
}

template<class SequenceContainer>
inline bool flat_tree_container_less //is_contiguous_container == false
   (const SequenceContainer& x, const SequenceContainer& y, dtl::false_)
{
   return ::boost::container::algo_lexicographical_compare(x.begin(), x.end(), y.begin(), y.end());
}

///////////////////////////////////////
//
//  flat_tree_container_append
//
///////////////////////////////////////
//Inserts the range at the end. Clears the sequence if an exception can leave moved-from elements.
template<class SequenceContainer, class Iterator>
BOOST_CONTAINER_FORCEINLINE void flat_tree_container_append
   (SequenceContainer& dest, Iterator first, Iterator last)
{
   flat_tree_clear_on_throw<SequenceContainer, flat_tree_append_can_break<SequenceContainer>::value> guard(dest);
   dest.insert(dest.cend(), first, last);
   guard.release();
}

///////////////////////////////////////
//
//  flat_tree_container_erase_ending
//
///////////////////////////////////////
//Called when an exception is thrown before the new elements, in the range [old_sz, size()), are
//merged: erases them. The sequence is shorter than old_sz if flat_tree_container_append cleared it.
template<class SequenceContainer>
BOOST_CONTAINER_FORCEINLINE void flat_tree_container_erase_ending
   (SequenceContainer& dest, typename SequenceContainer::size_type old_sz)
{
   typedef typename SequenceContainer::difference_type difference_type;
   if(dest.size() < old_sz)
      dest.clear();
   else
      dest.erase(dest.begin() + difference_type(old_sz), dest.end());
}

///////////////////////////////////////
//
//  flat_tree_container_inplace_sort_ending
//
///////////////////////////////////////
template<class SequenceContainer, class Compare>
inline void flat_tree_container_inplace_sort_ending //is_contiguous_container == true
   (SequenceContainer& dest, typename SequenceContainer::iterator it, Compare comp, dtl::true_)
{
   typedef typename SequenceContainer::value_type value_type;
   typedef typename SequenceContainer::size_type  size_type;

   value_type *const iraw = boost::movelib::iterator_to_raw_pointer(it);
   //Don't use iterator_to_raw_pointer for end as debug iterators can assert when
   //"operator ->" is used with the end iterator
   value_type* const eraw = boost::movelib::to_raw_pointer(dest.data()) + dest.size();

   size_type dest_unused_storage_size;
   value_type* const dest_unused_storage_addr =
      unused_storage<SequenceContainer>::get(dest, dest_unused_storage_size);
   boost::movelib::adaptive_sort
      (iraw, eraw, comp, dest_unused_storage_addr, dest_unused_storage_size);
}

template<class SequenceContainer, class Compare>
BOOST_CONTAINER_FORCEINLINE void flat_tree_container_inplace_sort_ending //is_contiguous_container == false
   (SequenceContainer& dest, typename SequenceContainer::iterator it, Compare comp , dtl::false_)
{
   boost::movelib::adaptive_sort(it, dest.end(), comp);
}

///////////////////////////////////////
//
//          flat_tree_merge
//
///////////////////////////////////////
template<class SequenceContainer, class Iterator, class Compare>
BOOST_CONTAINER_FORCEINLINE void flat_tree_merge_equal
   (SequenceContainer& dest, Iterator first, Iterator last, Compare comp, dtl::true_)
{
   flat_tree_clear_on_throw< SequenceContainer
                           , flat_tree_insertion_can_break<SequenceContainer>::value
                           > guard(dest);
   dest.merge(first, last, comp);
   guard.release();
}

template<class SequenceContainer, class Iterator, class Compare>
inline void flat_tree_merge_equal   //has_merge == false
   (SequenceContainer& dest, Iterator first, Iterator last, Compare comp, dtl::false_)
{
   if(first != last) {
      typedef typename SequenceContainer::size_type         size_type;
      size_type const old_sz = dest.size();
      BOOST_CONTAINER_TRY{
         (flat_tree_container_append)(dest, first, last);
         //The comparator can throw also in the assertion
         BOOST_ASSERT((is_sorted)(dest.begin() + typename SequenceContainer::difference_type(old_sz), dest.end(), comp));
      }
      BOOST_CONTAINER_CATCH(...){
         //Input iterators can leave some new elements at the end: erase them
         (flat_tree_container_erase_ending)(dest, old_sz);
         BOOST_CONTAINER_RETHROW
      }
      BOOST_CONTAINER_CATCH_END
      (flat_tree_container_merge_ending)(dest, old_sz, comp);
   }
}

///////////////////////////////////////
//
//       flat_tree_merge_unique
//
///////////////////////////////////////
template<class SequenceContainer, class Iterator, class Compare>
BOOST_CONTAINER_FORCEINLINE void flat_tree_merge_unique  //has_merge_unique == true
   (SequenceContainer& dest, Iterator first, Iterator last, Compare comp, dtl::true_)
{
   flat_tree_clear_on_throw< SequenceContainer
                           , flat_tree_insertion_can_break<SequenceContainer>::value
                           > guard(dest);
   dest.merge_unique(first, last, comp);
   guard.release();
}

template<class SequenceContainer, class Iterator, class Compare>
inline void flat_tree_merge_unique  //has_merge_unique == false
   (SequenceContainer& dest, Iterator first, Iterator last, Compare comp, dtl::false_)
{
   if (first != last) {
      typedef typename SequenceContainer::iterator          iterator;
      typedef typename SequenceContainer::size_type         size_type;
      typedef typename SequenceContainer::difference_type   difference_type;

      size_type const old_sz = dest.size();
      BOOST_CONTAINER_TRY{
         (flat_tree_container_append)(dest, first, last);
         iterator const first_new = dest.begin() + difference_type(old_sz);
         //We can't assert "is_sorted_and_unique" because the sequence can come from a multiset
         BOOST_ASSERT((is_sorted)(first_new, dest.end(), comp));
         const iterator e = boost::movelib::inplace_set_unique_difference(first_new, dest.end(), dest.begin(), first_new, comp);
         dest.erase(e, dest.end());
      }
      BOOST_CONTAINER_CATCH(...){
         //The new elements are not merged yet: erase them
         (flat_tree_container_erase_ending)(dest, old_sz);
         BOOST_CONTAINER_RETHROW
      }
      BOOST_CONTAINER_CATCH_END
      (flat_tree_container_merge_ending)(dest, old_sz, comp);
   }
}

///////////////////////////////////////
//
//         flat_tree_index_of
//
///////////////////////////////////////
template<class SequenceContainer, class Iterator>
BOOST_CONTAINER_FORCEINLINE typename SequenceContainer::size_type
   flat_tree_index_of   // has_index_of == true
      (SequenceContainer& cont, Iterator p, dtl::true_)
{
   return cont.index_of(p);
}

template<class SequenceContainer, class Iterator>
BOOST_CONTAINER_FORCEINLINE typename SequenceContainer::size_type
   flat_tree_index_of   // has_index_of == false
      (SequenceContainer& cont, Iterator p, dtl::false_)
{
   typedef typename SequenceContainer::size_type size_type;
   return static_cast<size_type>(p - cont.begin());
}

///////////////////////////////////////
//
//         flat_tree_nth
//
///////////////////////////////////////
template<class Iterator, class SequenceContainer>
BOOST_CONTAINER_FORCEINLINE Iterator
   flat_tree_nth  // has_nth == true
      (SequenceContainer& cont, typename SequenceContainer::size_type n, dtl::true_)
{
   return cont.nth(n);
}

template<class Iterator, class SequenceContainer>
BOOST_CONTAINER_FORCEINLINE Iterator
   flat_tree_nth  // has_nth == false
      (SequenceContainer& cont, typename SequenceContainer::size_type n, dtl::false_)
{
   return cont.begin()+ typename SequenceContainer::difference_type(n);
}

///////////////////////////////////////
//
//    flat_tree_get_stored_allocator
//
///////////////////////////////////////
template<class SequenceContainer>
BOOST_CONTAINER_FORCEINLINE typename SequenceContainer::stored_allocator_type &
   flat_tree_get_stored_allocator   // has_get_stored_allocator == true
      (SequenceContainer& cont, dtl::true_)
{
   return cont.get_stored_allocator();
}

template<class SequenceContainer>
BOOST_CONTAINER_FORCEINLINE const typename SequenceContainer::stored_allocator_type &
   flat_tree_get_stored_allocator   // has_get_stored_allocator == true
      (const SequenceContainer& cont, dtl::true_)
{
   return cont.get_stored_allocator();
}

template<class SequenceContainer>
BOOST_CONTAINER_FORCEINLINE typename SequenceContainer::allocator_type
   flat_tree_get_stored_allocator   // has_get_stored_allocator == false
      (SequenceContainer& cont, dtl::false_)
{
   return cont.get_allocator();
}

///////////////////////////////////////
//
//    flat_tree_stored_allocator_ref
//
///////////////////////////////////////

//Type of the parameter of get_stored_allocator() when the sequence has
//get_stored_allocator(): the default argument builds it.
struct flat_tree_stored_allocator_arg
{};

//Type of the parameter of get_stored_allocator() when the sequence has no
//get_stored_allocator() (e.g. std::vector, which only returns a copy of its
//allocator). The constructor is private, so the default argument can not be
//built and a call does not compile. An explicit instantiation of the container
//does not build default arguments, so it still compiles.
class sequence_has_no_get_stored_allocator
{
   sequence_has_no_get_stored_allocator();
};

template<class SequenceContainer>
BOOST_CONTAINER_FORCEINLINE typename SequenceContainer::stored_allocator_type &
   flat_tree_stored_allocator_ref   // has_get_stored_allocator == true
      (SequenceContainer& cont, dtl::true_)
{
   return cont.get_stored_allocator();
}

template<class SequenceContainer>
BOOST_CONTAINER_FORCEINLINE const typename SequenceContainer::stored_allocator_type &
   flat_tree_stored_allocator_ref   // has_get_stored_allocator == true
      (const SequenceContainer& cont, dtl::true_)
{
   return cont.get_stored_allocator();
}

//Never called: get_stored_allocator() can not be called without a stored allocator
template<class SequenceContainer>
BOOST_NORETURN typename SequenceContainer::allocator_type &
   flat_tree_stored_allocator_ref   // has_get_stored_allocator == false
      (SequenceContainer&, dtl::false_)
{
   throw_logic_error("flat_tree: the sequence container has no get_stored_allocator()");
}

template<class SequenceContainer>
BOOST_NORETURN const typename SequenceContainer::allocator_type &
   flat_tree_stored_allocator_ref   // has_get_stored_allocator == false
      (const SequenceContainer&, dtl::false_)
{
   throw_logic_error("flat_tree: the sequence container has no get_stored_allocator()");
}

///////////////////////////////////////
//
//    flat_tree_replace_sequence
//
///////////////////////////////////////
//Replaces tseq with seq, which is sorted. The assignment can move the elements one by one: if it
//throws, tseq can hold old and new elements, so clear it.
template<class SequenceContainer>
inline void flat_tree_replace_sequence(SequenceContainer &tseq, BOOST_RV_REF(SequenceContainer) seq)
{
   flat_tree_clear_on_throw<SequenceContainer, !dtl::is_nothrow_move_assignable<SequenceContainer>::value> guard(tseq);
   tseq = boost::move(seq);
   guard.release();
}

///////////////////////////////////////
//
//    flat_tree_adopt_sequence_equal
//
///////////////////////////////////////
template<class SequenceContainer, class Compare>
void flat_tree_sort_contiguous_to_adopt // is_contiguous_container == true
   (SequenceContainer &tseq, BOOST_RV_REF(SequenceContainer) seq, Compare comp)
{
   typedef typename SequenceContainer::value_type value_type;
   typedef typename SequenceContainer::size_type  size_type;

   //Clear tseq frist (to be replaced by seq) to that we can use its free capacity
   tseq.clear();
   size_type tseq_unused_storage_size, seq_unused_storage_size;
   value_type* const tseq_unused_storage_addr =
      unused_storage<SequenceContainer>::get(tseq, tseq_unused_storage_size);
   value_type* const seq_unused_storage_addr  =
      unused_storage<SequenceContainer>::get(seq,  seq_unused_storage_size);

   const bool use_tseq_storage = tseq_unused_storage_size > seq_unused_storage_size;

   value_type * const seq_beg = boost::movelib::iterator_to_raw_pointer(seq.data());

   boost::movelib::adaptive_sort
      ( seq_beg
      , seq_beg + seq.size()
      , comp
      , use_tseq_storage ? tseq_unused_storage_addr : seq_unused_storage_addr
      , use_tseq_storage ? tseq_unused_storage_size : seq_unused_storage_size);
}

template<class SequenceContainer, class Compare>
inline void flat_tree_adopt_sequence_equal // is_contiguous_container == true
   (SequenceContainer &tseq, BOOST_RV_REF(SequenceContainer) seq, Compare comp, dtl::true_)
{
   flat_tree_sort_contiguous_to_adopt(tseq, boost::move(seq), comp);
   (flat_tree_replace_sequence)(tseq, boost::move(seq));
}

template<class SequenceContainer, class Compare>
inline void flat_tree_adopt_sequence_equal // is_contiguous_container == false
   (SequenceContainer &tseq, BOOST_RV_REF(SequenceContainer) seq, Compare comp, dtl::false_)
{
   boost::movelib::adaptive_sort(seq.begin(), seq.end(), comp);
   (flat_tree_replace_sequence)(tseq, boost::move(seq));
}

///////////////////////////////////////
//
//    flat_tree_adopt_sequence_unique
//
///////////////////////////////////////
template<class SequenceContainer, class Compare>
void flat_tree_adopt_sequence_unique// is_contiguous_container == true
   (SequenceContainer &tseq, BOOST_RV_REF(SequenceContainer) seq, Compare comp, dtl::true_)
{
   typedef typename SequenceContainer::value_type value_type;
   value_type * const seq_beg = boost::movelib::iterator_to_raw_pointer(seq.data());
   boost::movelib::pdqsort
      ( seq_beg
      , seq_beg + seq.size()
      , comp);
   seq.erase(boost::movelib::unique
      (seq.begin(), seq.end(), boost::movelib::negate<Compare>(comp)), seq.cend());
   (flat_tree_replace_sequence)(tseq, boost::move(seq));
}

template<class SequenceContainer, class Compare>
void flat_tree_adopt_sequence_unique// is_contiguous_container == false
   (SequenceContainer &tseq, BOOST_RV_REF(SequenceContainer) seq, Compare comp, dtl::false_)
{
   boost::movelib::pdqsort(seq.begin(), seq.end(), comp);
   seq.erase(boost::movelib::unique
      (seq.begin(), seq.end(), boost::movelib::negate<Compare>(comp)), seq.cend());
   (flat_tree_replace_sequence)(tseq, boost::move(seq));
}

///////////////////////////////////////
//
//       flat_tree_reserve
//
///////////////////////////////////////
template<class SequenceContainer>
BOOST_CONTAINER_FORCEINLINE void // has_reserve == true
   flat_tree_reserve(SequenceContainer &tseq, typename SequenceContainer::size_type cap, dtl::true_)
{
   tseq.reserve(cap);
}

template<class SequenceContainer>
BOOST_CONTAINER_FORCEINLINE void // has_reserve == false
   flat_tree_reserve(SequenceContainer &, typename SequenceContainer::size_type, dtl::false_)
{
}

///////////////////////////////////////
//
//       flat_tree_capacity
//
///////////////////////////////////////
template<class SequenceContainer>   // has_capacity == true
inline typename SequenceContainer::size_type
   flat_tree_capacity(const SequenceContainer &tseq, dtl::true_)
{
   (void)tseq;
   return tseq.capacity();
}

template<class SequenceContainer>   // has_capacity == false
BOOST_CONTAINER_FORCEINLINE typename SequenceContainer::size_type
   flat_tree_capacity(const SequenceContainer &tseq, dtl::false_)
{
   return tseq.size();
}

///////////////////////////////////////
//
//       flat_tree binary searches
//
///////////////////////////////////////

//These searches are not members of flat_tree, so all the flat containers with the same value,
//key and comparison types share them

//If true, the binary searches do a number of steps that depends only on the size of the range,
//and the comparison only selects the next position, so there are no mispredicted branches.
//Only for scalar keys in contiguous memory: with keys that need more memory accesses, like
//strings, the speculative load of the next key after a predicted branch is faster in big ranges.
//Only for processors with a conditional move, otherwise the selection is compiled as a branch.
template<class KeyOfValue, class RanIt>
struct flat_tree_is_branchless_search
{
   BOOST_STATIC_CONSTEXPR bool value = false;
};

#if defined(BOOST_CONTAINER_HAS_CONDITIONAL_MOVE)

template<class KeyOfValue, class T>
struct flat_tree_is_branchless_search<KeyOfValue, T*>
{
   BOOST_STATIC_CONSTEXPR bool value =
      boost::move_detail::is_scalar<typename KeyOfValue::type>::value;
};

#endif   //#if defined(BOOST_CONTAINER_HAS_CONDITIONAL_MOVE)

template <class KeyOfValue, class RanIt, class K, class Compare>
typename dtl::enable_if_c<flat_tree_is_branchless_search<KeyOfValue, RanIt>::value, RanIt>::type
   flat_tree_lower_bound(RanIt first, const RanIt last, const K & key, const Compare &key_cmp)
{
   typedef typename boost::movelib::iter_size<RanIt>::type                  size_type;
   typedef typename boost::movelib::iterator_traits<RanIt>::difference_type difference_type;
   KeyOfValue key_extract;
   size_type len = static_cast<size_type>(last - first);
   if (!len)
      return first;

   while (len > 1u) {
      const size_type half = len >> 1;
      const RanIt middle = first + difference_type(half);
      //Expected to be compiled as a conditional move, not as a branch
      if (BOOST_CONTAINER_UNPREDICTABLE(key_cmp(key_extract(*middle), key)))
         first = middle;
      len -= half;
   }
   return key_cmp(key_extract(*first), key) ? first + 1 : first;
}

template <class KeyOfValue, class RanIt, class K, class Compare>
typename dtl::disable_if_c<flat_tree_is_branchless_search<KeyOfValue, RanIt>::value, RanIt>::type
   flat_tree_lower_bound(RanIt first, const RanIt last, const K & key, const Compare &key_cmp)
{
   typedef typename boost::movelib::iter_size<RanIt>::type                  size_type;
   typedef typename boost::movelib::iterator_traits<RanIt>::difference_type difference_type;
   KeyOfValue key_extract;
   size_type len = static_cast<size_type>(last - first);
   RanIt middle;

   while (len) {
      const size_type step = len >> 1;
      middle = first;
      middle += difference_type(step);

      if (key_cmp(key_extract(*middle), key)) {
         first = ++middle;
         len -= step + 1;
      }
      else{
         len = step;
      }
   }
   return first;
}

template <class KeyOfValue, class RanIt, class K, class Compare>
typename dtl::enable_if_c<flat_tree_is_branchless_search<KeyOfValue, RanIt>::value, RanIt>::type
   flat_tree_upper_bound(RanIt first, const RanIt last, const K & key, const Compare &key_cmp)
{
   typedef typename boost::movelib::iter_size<RanIt>::type                  size_type;
   typedef typename boost::movelib::iterator_traits<RanIt>::difference_type difference_type;
   KeyOfValue key_extract;
   size_type len = static_cast<size_type>(last - first);
   if (!len)
      return first;

   while (len > 1u) {
      const size_type half = len >> 1;
      const RanIt middle = first + difference_type(half);
      //Expected to be compiled as a conditional move, not as a branch
      if (BOOST_CONTAINER_UNPREDICTABLE(!key_cmp(key, key_extract(*middle))))
         first = middle;
      len -= half;
   }
   return key_cmp(key, key_extract(*first)) ? first : first + 1;
}

template <class KeyOfValue, class RanIt, class K, class Compare>
typename dtl::disable_if_c<flat_tree_is_branchless_search<KeyOfValue, RanIt>::value, RanIt>::type
   flat_tree_upper_bound(RanIt first, const RanIt last, const K & key, const Compare &key_cmp)
{
   typedef typename boost::movelib::iter_size<RanIt>::type                  size_type;
   typedef typename boost::movelib::iterator_traits<RanIt>::difference_type difference_type;
   KeyOfValue key_extract;
   size_type len = static_cast<size_type>(last - first);
   RanIt middle;

   while (len) {
      const size_type step = len >> 1;
      middle = first;
      middle += difference_type(step);

      if (key_cmp(key, key_extract(*middle))) {
         len = step;
      }
      else{
         first = ++middle;
         len -= step + 1;
      }
   }
   return first;
}

template <class KeyOfValue, class RanIt, class K, class Compare>
typename dtl::enable_if_c
   <flat_tree_is_branchless_search<KeyOfValue, RanIt>::value, std::pair<RanIt, RanIt> >::type
   flat_tree_equal_range(RanIt first, const RanIt last, const K& key, const Compare &key_cmp)
{
   typedef typename boost::movelib::iter_size<RanIt>::type                  size_type;
   typedef typename boost::movelib::iterator_traits<RanIt>::difference_type difference_type;
   KeyOfValue key_extract;
   first = dtl::flat_tree_lower_bound<KeyOfValue>(first, last, key, key_cmp);
   const RanIt first_ret = first;
   size_type len = static_cast<size_type>(last - first);

   //The number of equal elements is usually small, so skip them in blocks of 1, 2, 4...
   //elements and search the end only in the first block that has a greater element
   for (size_type step = 1u; step <= len; step <<= 1) {
      if (key_cmp(key, key_extract(*(first + difference_type(step - 1u))))) {
         len = step - 1u;
         break;
      }
      first += difference_type(step);
      len -= step;
   }
   return std::pair<RanIt, RanIt>
      (first_ret, dtl::flat_tree_upper_bound<KeyOfValue>(first, first + difference_type(len), key, key_cmp));
}

template <class KeyOfValue, class RanIt, class K, class Compare>
typename dtl::disable_if_c
   <flat_tree_is_branchless_search<KeyOfValue, RanIt>::value, std::pair<RanIt, RanIt> >::type
   flat_tree_equal_range(RanIt first, RanIt last, const K& key, const Compare &key_cmp)
{
   typedef typename boost::movelib::iter_size<RanIt>::type                  size_type;
   typedef typename boost::movelib::iterator_traits<RanIt>::difference_type difference_type;
   KeyOfValue key_extract;
   size_type len = static_cast<size_type>(last - first);
   RanIt middle;

   while (len) {
      const size_type step = len >> 1;
      middle = first;
      middle += difference_type(step);

      if (key_cmp(key_extract(*middle), key)){
         first = ++middle;
         len -= step + 1;
      }
      else if (key_cmp(key, key_extract(*middle))){
         len = step;
      }
      else {
         //Middle is equal to key
         last = first;
         last += difference_type(len);
         RanIt const first_ret = dtl::flat_tree_lower_bound<KeyOfValue>(first, middle, key, key_cmp);
         return std::pair<RanIt, RanIt>
            ( first_ret, dtl::flat_tree_upper_bound<KeyOfValue>(++middle, last, key, key_cmp));
      }
   }
   return std::pair<RanIt, RanIt>(first, first);
}

///////////////////////////////////////
//
//       flat_tree_value_compare
//
///////////////////////////////////////

template<class Compare, class Value, class KeyOfValue>
class flat_tree_value_compare
   : private boost::intrusive::detail::ebo_functor_holder<Compare>
{
   typedef boost::intrusive::detail::ebo_functor_holder<Compare> base_t;
   typedef Value              first_argument_type;
   typedef Value              second_argument_type;
   typedef bool               return_type;
   public:
   BOOST_CONTAINER_FORCEINLINE flat_tree_value_compare()
      : base_t()
   {}

   BOOST_CONTAINER_FORCEINLINE flat_tree_value_compare(const Compare &pred)
      : base_t(pred)
   {}

   inline bool operator()(const Value& lhs, const Value& rhs) const
   {
      KeyOfValue key_extract;
      return this->base_t::get()(key_extract(lhs), key_extract(rhs));
   }

   BOOST_CONTAINER_FORCEINLINE const Compare &get_comp() const
      {  return this->base_t::get();  }

   BOOST_CONTAINER_FORCEINLINE Compare &get_comp()
      {  return this->base_t::get();  }
};


///////////////////////////////////////
//
//       select_flat_tree_container_type
//
///////////////////////////////////////
template < class Value, class AllocatorOrContainer
         , bool = boost::container::dtl::is_container<AllocatorOrContainer>::value
         >
struct select_flat_tree_container_type
{
   typedef AllocatorOrContainer type;
};

template <class Value, class AllocatorOrVoid>
struct select_flat_tree_container_type<Value, AllocatorOrVoid, false>
{
   typedef boost::container::vector<Value, AllocatorOrVoid> type;
};


///////////////////////////////////////
//
//          flat_tree
//
///////////////////////////////////////
#if defined(BOOST_NO_CXX11_RVALUE_REFERENCES)
template <class Key, class T, class Compare, class AllocatorOrContainer>
class flat_map_tree_adaptor;
#endif

template <class Value, class KeyOfValue,
          class Compare, class AllocatorOrContainer>
class flat_tree
{
   #if defined(BOOST_NO_CXX11_RVALUE_REFERENCES)
   template <class, class, class, class>
   friend class flat_map_tree_adaptor;
   #endif

   public:
   typedef typename select_flat_tree_container_type<Value, AllocatorOrContainer>::type container_type;
   typedef container_type sequence_type;  //For backwards compatibility

   private:
   typedef typename container_type::allocator_type        allocator_t;
   typedef allocator_traits<allocator_t>                 allocator_traits_type;

   public:
   typedef flat_tree_value_compare<Compare, Value, KeyOfValue> value_compare;

   private:
   struct Data
      //Inherit from value_compare to do EBO
      : public value_compare
   {
      BOOST_COPYABLE_AND_MOVABLE(Data)

      public:
      BOOST_CONTAINER_FORCEINLINE Data()
         : value_compare(), m_seq()
      {}

      BOOST_CONTAINER_FORCEINLINE explicit Data(const allocator_t &alloc)
         : value_compare(), m_seq(alloc)
      {}

      BOOST_CONTAINER_FORCEINLINE explicit Data(const Compare &comp)
         : value_compare(comp), m_seq()
      {}

      BOOST_CONTAINER_FORCEINLINE Data(const Compare &comp, const allocator_t &alloc)
         : value_compare(comp), m_seq(alloc)
      {}

      BOOST_CONTAINER_FORCEINLINE explicit Data(const Data &d)
         : value_compare(static_cast<const value_compare&>(d)), m_seq(d.m_seq)
      {}

      BOOST_CONTAINER_FORCEINLINE Data(BOOST_RV_REF(Data) d)
         : value_compare(static_cast<const value_compare&>(d)), m_seq(boost::move(d.m_seq))
      {}

      BOOST_CONTAINER_FORCEINLINE Data(const Data &d, const allocator_t &a)
         : value_compare(static_cast<const value_compare&>(d)), m_seq(d.m_seq, a)
      {}

      //The guard is a temporary of the caller that clears the sequence of d after the construction
      template<bool Active>
      BOOST_CONTAINER_FORCEINLINE Data(BOOST_RV_REF(Data) d, const flat_tree_clear_on_exit<container_type, Active> &)
         : value_compare(static_cast<const value_compare&>(d)), m_seq(boost::move(d.m_seq))
      {}

      BOOST_CONTAINER_FORCEINLINE Data(BOOST_RV_REF(Data) d, const allocator_t &a, const flat_tree_clear_on_exit<container_type, true> &)
         : value_compare(static_cast<const value_compare&>(d)), m_seq(boost::move(d.m_seq), a)
      {}

      //If an exception is thrown, the elements can be unsorted for the comparator
      //(partial copy or a different comparator): clear them to keep the invariants.
      Data& operator=(BOOST_COPY_ASSIGN_REF(Data) d)
      {
         BOOST_CONTAINER_TRY{
            this->get_comp() = d.get_comp();
            m_seq = d.m_seq;
         }
         BOOST_CONTAINER_CATCH(...){
            m_seq.clear();
            BOOST_CONTAINER_RETHROW
         }
         BOOST_CONTAINER_CATCH_END
         return *this;
      }

      Data& operator=(BOOST_RV_REF(Data) d)
      {
         BOOST_CONTAINER_TRY{
            this->get_comp() = d.get_comp();
            m_seq = boost::move(d.m_seq);
         }
         BOOST_CONTAINER_CATCH(...){
            //Elements can be moved one by one: d can also hold moved-from elements
            m_seq.clear();
            d.m_seq.clear();
            BOOST_CONTAINER_RETHROW
         }
         BOOST_CONTAINER_CATCH_END
         //The sequence can also keep the moved-from elements if there is no exception
         if(BOOST_LIKELY(this != &d))
            d.m_seq.clear();
         return *this;
      }

      void swap(Data &d)
      {
         BOOST_CONTAINER_TRY{
            boost::adl_move_swap(this->get_comp(), d.get_comp());
            this->m_seq.swap(d.m_seq);
         }
         BOOST_CONTAINER_CATCH(...){
            m_seq.clear();
            d.m_seq.clear();
            BOOST_CONTAINER_RETHROW
         }
         BOOST_CONTAINER_CATCH_END
      }

      container_type m_seq;
   };

   Data m_data;
   BOOST_COPYABLE_AND_MOVABLE(flat_tree)

   //Two objects of the same empty comparator type have no state, so they order the elements
   //in the same way. Objects of other comparator types (function pointers, comparators with
   //state) can order the elements in a different way.
   template<class C2>
   struct flat_tree_same_order
   {
      static const bool value = dtl::is_same<C2, Compare>::value && dtl::is_empty<Compare>::value;
   };

   public:

   typedef typename container_type::value_type              value_type;
   typedef typename container_type::pointer                 pointer;
   typedef typename container_type::const_pointer           const_pointer;
   typedef typename container_type::reference               reference;
   typedef typename container_type::const_reference         const_reference;
   typedef typename KeyOfValue::type                        key_type;
   typedef Compare                                          key_compare;
   typedef typename container_type::allocator_type          allocator_type;
   typedef typename container_type::size_type               size_type;
   typedef typename container_type::difference_type         difference_type;
   typedef typename container_type::iterator                iterator;
   typedef typename container_type::const_iterator          const_iterator;
   typedef typename container_type::reverse_iterator        reverse_iterator;
   typedef typename container_type::const_reverse_iterator  const_reverse_iterator;

   //`allocator_type::value_type` must match container's `value type`. If this
   //assertion fails, please review your allocator definition. 
   BOOST_CONTAINER_STATIC_ASSERT((is_same<value_type, typename allocator_traits_type::value_type>::value));

   //!Standard extension
   typedef BOOST_INTRUSIVE_OBTAIN_TYPE_WITH_DEFAULT
      (boost::container::dtl::, container_type
      ,stored_allocator_type, allocator_type)               stored_allocator_type;

   BOOST_STATIC_CONSTEXPR bool has_stored_allocator_type =
      BOOST_INTRUSIVE_HAS_TYPE(boost::container::dtl::, container_type, stored_allocator_type);

   private:
   typedef allocator_traits<stored_allocator_type> stored_allocator_traits;

   public:
   typedef typename dtl::if_c
      <has_stored_allocator_type, stored_allocator_type &, allocator_type>::type get_stored_allocator_noconst_return_t;

   //Type of the parameter of get_stored_allocator(): it can not be built when the
   //sequence has no get_stored_allocator(), so then a call does not compile.
   typedef typename dtl::if_c
      < has_stored_allocator_type
      , flat_tree_stored_allocator_arg
      , sequence_has_no_get_stored_allocator>::type get_stored_allocator_arg_t;

   BOOST_CONTAINER_FORCEINLINE flat_tree()
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_default_constructible<container_type>::value &&
                        dtl::is_nothrow_default_constructible<Compare>::value)
      : m_data()
   { }

   BOOST_CONTAINER_FORCEINLINE explicit flat_tree(const Compare& comp)
      : m_data(comp)
   { }

   BOOST_CONTAINER_FORCEINLINE explicit flat_tree(const allocator_type& a)
      : m_data(a)
   { }

   BOOST_CONTAINER_FORCEINLINE flat_tree(const Compare& comp, const allocator_type& a)
      : m_data(comp, a)
   { }

   BOOST_CONTAINER_FORCEINLINE flat_tree(const flat_tree& x)
      :  m_data(x.m_data)
   { }

   BOOST_CONTAINER_FORCEINLINE flat_tree(BOOST_RV_REF(flat_tree) x)
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_copy_constructible<Compare>::value &&
                        dtl::is_nothrow_move_constructible<container_type>::value)
      :  m_data( boost::move(x.m_data)
               , flat_tree_clear_on_exit<container_type, !dtl::is_nothrow_move_constructible<container_type>::value>(x.m_data.m_seq).ref())
   { }

   BOOST_CONTAINER_FORCEINLINE flat_tree(const flat_tree& x, const BOOST_CONTAINER_DOC1ST(allocator_type, typename dtl::type_identity<allocator_type>::type) &a)
      :  m_data(x.m_data, a)
   { }

   BOOST_CONTAINER_FORCEINLINE flat_tree(BOOST_RV_REF(flat_tree) x, const BOOST_CONTAINER_DOC1ST(allocator_type, typename dtl::type_identity<allocator_type>::type) &a)
      //With unequal allocators the elements are moved one by one, so the guard is always active
      :  m_data( boost::move(x.m_data), a
               , flat_tree_clear_on_exit<container_type, true>(x.m_data.m_seq).ref())
   { }

   template <class InputIterator>
   inline
   flat_tree( ordered_range_t, InputIterator first, InputIterator last)
      : m_data()
   {
      this->m_data.m_seq.insert(this->m_data.m_seq.end(), first, last);
      BOOST_ASSERT((is_sorted)(this->m_data.m_seq.cbegin(), this->m_data.m_seq.cend(), this->priv_value_comp()));
   }

   template <class InputIterator>
   inline
   flat_tree( ordered_range_t, InputIterator first, InputIterator last, const Compare& comp)
      : m_data(comp)
   {
      this->m_data.m_seq.insert(this->m_data.m_seq.end(), first, last);
      BOOST_ASSERT((is_sorted)(this->m_data.m_seq.cbegin(), this->m_data.m_seq.cend(), this->priv_value_comp()));
   }

   template <class InputIterator>
   inline
   flat_tree( ordered_range_t, InputIterator first, InputIterator last, const Compare& comp, const allocator_type& a)
      : m_data(comp, a)
   {
      this->m_data.m_seq.insert(this->m_data.m_seq.end(), first, last);
      BOOST_ASSERT((is_sorted)(this->m_data.m_seq.cbegin(), this->m_data.m_seq.cend(), this->priv_value_comp()));
   }

   template <class InputIterator>
   inline
   flat_tree( ordered_unique_range_t, InputIterator first, InputIterator last)
      : m_data()
   {
      this->m_data.m_seq.insert(this->m_data.m_seq.end(), first, last);
      BOOST_ASSERT((is_sorted_and_unique)(this->m_data.m_seq.cbegin(), this->m_data.m_seq.cend(), this->priv_value_comp()));
   }

   template <class InputIterator>
   inline
   flat_tree( ordered_unique_range_t, InputIterator first, InputIterator last, const Compare& comp)
      : m_data(comp)
   {
      this->m_data.m_seq.insert(this->m_data.m_seq.end(), first, last);
      BOOST_ASSERT((is_sorted_and_unique)(this->m_data.m_seq.cbegin(), this->m_data.m_seq.cend(), this->priv_value_comp()));
   }

   template <class InputIterator>
   inline
   flat_tree( ordered_unique_range_t, InputIterator first, InputIterator last, const Compare& comp, const allocator_type& a)
      : m_data(comp, a)
   {
      this->m_data.m_seq.insert(this->m_data.m_seq.end(), first, last);
      BOOST_ASSERT((is_sorted_and_unique)(this->m_data.m_seq.cbegin(), this->m_data.m_seq.cend(), this->priv_value_comp()));
   }

   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_tree( bool unique_insertion, InputIterator first, InputIterator last)
      : m_data()
   {
      this->priv_range_insertion_construct(unique_insertion, first, last);
   }

   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_tree( bool unique_insertion, InputIterator first, InputIterator last
            , const Compare& comp)
      : m_data(comp)
   {
      this->priv_range_insertion_construct(unique_insertion, first, last);
   }

   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_tree( bool unique_insertion, InputIterator first, InputIterator last
            , const allocator_type& a)
      : m_data(a)
   {
      this->priv_range_insertion_construct(unique_insertion, first, last);
   }

   template <class InputIterator>
   BOOST_CONTAINER_FORCEINLINE
   flat_tree( bool unique_insertion, InputIterator first, InputIterator last
            , const Compare& comp, const allocator_type& a)
      : m_data(comp, a)
   {
      this->priv_range_insertion_construct(unique_insertion, first, last);
   }

   BOOST_CONTAINER_FORCEINLINE ~flat_tree()
   {
   }

   BOOST_CONTAINER_FORCEINLINE flat_tree&  operator=(BOOST_COPY_ASSIGN_REF(flat_tree) x)
   {  m_data = x.m_data;   return *this;  }

   BOOST_CONTAINER_FORCEINLINE flat_tree&  operator=(BOOST_RV_REF(flat_tree) x)
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_copy_assignable<Compare>::value &&
                        dtl::is_nothrow_move_assignable<container_type>::value)
   {  m_data = boost::move(x.m_data); return *this;  }

   protected:

   BOOST_CONTAINER_FORCEINLINE const value_compare &priv_value_comp() const
   { return static_cast<const value_compare &>(this->m_data); }

   BOOST_CONTAINER_FORCEINLINE value_compare &priv_value_comp()
   { return static_cast<value_compare &>(this->m_data); }

   BOOST_CONTAINER_FORCEINLINE const key_compare &priv_key_comp() const
   { return this->priv_value_comp().get_comp(); }

   BOOST_CONTAINER_FORCEINLINE key_compare &priv_key_comp()
   { return this->priv_value_comp().get_comp(); }

   struct insert_commit_data
   {
      const_iterator position;
   };

   public:
   // accessors:
   BOOST_CONTAINER_NODISCARD inline
      Compare key_comp() const
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_copy_constructible<Compare>::value)
   { return this->m_data.get_comp(); }

   BOOST_CONTAINER_NODISCARD inline
      value_compare value_comp() const
      BOOST_NOEXCEPT_IF(dtl::is_nothrow_copy_constructible<Compare>::value)
   { return this->m_data; }

   BOOST_CONTAINER_NODISCARD inline
      allocator_type get_allocator() const BOOST_NOEXCEPT_OR_NOTHROW
   { return this->m_data.m_seq.get_allocator(); }

   //get_stored_allocator() needs a sequence with get_stored_allocator(). Other
   //sequences (e.g. std::vector) only return a copy of their allocator, so a
   //reference to the stored allocator can not be returned: then the parameter
   //can not be built (see get_stored_allocator_arg_t) and a call does not compile.
   BOOST_CONTAINER_NODISCARD inline
      const stored_allocator_type &get_stored_allocator
         (get_stored_allocator_arg_t = get_stored_allocator_arg_t()) const BOOST_NOEXCEPT_OR_NOTHROW
   {
      return flat_tree_stored_allocator_ref(this->m_data.m_seq, dtl::bool_<has_stored_allocator_type>());
   }

   BOOST_CONTAINER_NODISCARD inline
      stored_allocator_type &get_stored_allocator
         (get_stored_allocator_arg_t = get_stored_allocator_arg_t()) BOOST_NOEXCEPT_OR_NOTHROW
   {
      return flat_tree_stored_allocator_ref(this->m_data.m_seq, dtl::bool_<has_stored_allocator_type>());
   }

   private:
   //The stored allocator if the sequence has one, else a copy of its allocator
   BOOST_CONTAINER_FORCEINLINE
      get_stored_allocator_noconst_return_t priv_get_stored_allocator() BOOST_NOEXCEPT_OR_NOTHROW
   {
      return flat_tree_get_stored_allocator(this->m_data.m_seq, dtl::bool_<has_stored_allocator_type>());
   }

   public:

   BOOST_CONTAINER_NODISCARD inline
      iterator begin() BOOST_NOEXCEPT_OR_NOTHROW
   { return this->m_data.m_seq.begin(); }

   BOOST_CONTAINER_NODISCARD inline
      const_iterator begin() const BOOST_NOEXCEPT_OR_NOTHROW
   { return this->cbegin(); }

   BOOST_CONTAINER_NODISCARD inline
      const_iterator cbegin() const BOOST_NOEXCEPT_OR_NOTHROW
   { return this->m_data.m_seq.begin(); }

   BOOST_CONTAINER_NODISCARD inline
      iterator end() BOOST_NOEXCEPT_OR_NOTHROW
   { return this->m_data.m_seq.end(); }

   BOOST_CONTAINER_NODISCARD inline
      const_iterator end() const BOOST_NOEXCEPT_OR_NOTHROW
   { return this->cend(); }

   BOOST_CONTAINER_NODISCARD inline
      const_iterator cend() const BOOST_NOEXCEPT_OR_NOTHROW
   { return this->m_data.m_seq.end(); }

   BOOST_CONTAINER_NODISCARD inline
      reverse_iterator rbegin() BOOST_NOEXCEPT_OR_NOTHROW
   { return reverse_iterator(this->end()); }

   BOOST_CONTAINER_NODISCARD inline
      const_reverse_iterator rbegin() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return this->crbegin();  }

   BOOST_CONTAINER_NODISCARD inline
      const_reverse_iterator crbegin() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return const_reverse_iterator(this->cend());  }

   BOOST_CONTAINER_NODISCARD inline
      reverse_iterator rend() BOOST_NOEXCEPT_OR_NOTHROW
   { return reverse_iterator(this->begin()); }

   BOOST_CONTAINER_NODISCARD inline
      const_reverse_iterator rend() const BOOST_NOEXCEPT_OR_NOTHROW
   { return this->crend(); }

   BOOST_CONTAINER_NODISCARD inline
      const_reverse_iterator crend() const BOOST_NOEXCEPT_OR_NOTHROW
   { return const_reverse_iterator(this->cbegin()); }

   BOOST_CONTAINER_NODISCARD inline
      bool empty() const BOOST_NOEXCEPT_OR_NOTHROW
   { return this->m_data.m_seq.empty(); }

   BOOST_CONTAINER_NODISCARD inline
      size_type size() const BOOST_NOEXCEPT_OR_NOTHROW
   { return this->m_data.m_seq.size(); }

   BOOST_CONTAINER_NODISCARD inline
      size_type max_size() const BOOST_NOEXCEPT_OR_NOTHROW
   { return this->m_data.m_seq.max_size(); }

   BOOST_CONTAINER_FORCEINLINE void swap(flat_tree& other)
      BOOST_NOEXCEPT_IF(  boost::container::dtl::is_nothrow_swappable<container_type>::value
                       && boost::container::dtl::is_nothrow_swappable<Compare>::value )
   {  this->m_data.swap(other.m_data);  }

   protected:
   // insert/erase
   template<class V>
   std::pair<iterator,bool> insert_unique(BOOST_FWD_REF(V) val)
   {
      std::pair<iterator,bool> ret;
      insert_commit_data data;
      const typename remove_cvref<V>::type & v = val;  //Support emulated rvalue references
      ret.second = this->priv_insert_unique_prepare(KeyOfValue()(v), data);
      ret.first = ret.second ? this->priv_insert_commit(data, boost::forward<V>(val))
                             : this->begin() + (data.position - this->cbegin());
      return ret;
   }

   template<class V>
   iterator insert_unique(const_iterator hint, BOOST_FWD_REF(V) val)
   {
      BOOST_ASSERT(this->priv_in_range_or_end(hint));
      insert_commit_data data;
      const typename remove_cvref<V>::type & v = val;  //Support emulated rvalue references
      return this->priv_insert_unique_prepare(hint, KeyOfValue()(v), data)
         ? this->priv_insert_commit(data, boost::forward<V>(val))
         : this->begin() + (data.position - this->cbegin());
   }

   template<class V>
   iterator insert_equal(BOOST_FWD_REF(V) val)
   {
      const typename remove_cvref<V>::type & v = val;  //Support emulated rvalue references
      insert_commit_data data;
      data.position = this->upper_bound(KeyOfValue()(v));
      return this->priv_insert_commit(data, boost::forward<V>(val));
   }

   template<class V>
   iterator insert_equal(const_iterator hint, BOOST_FWD_REF(V) val)
   {
      BOOST_ASSERT(this->priv_in_range_or_end(hint));
      insert_commit_data data;
      const typename remove_cvref<V>::type & v = val;  //Support emulated rvalue references
      this->priv_insert_equal_prepare(hint, KeyOfValue()(v), data);
      return this->priv_insert_commit(data, boost::forward<V>(val));
   }

   private:
   //The key is read from the arguments: search first, construct the value only if the key is new
   template<class A0>
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator,bool> priv_emplace_unique(true_, BOOST_FWD_REF(A0) a0)
   {  return this->insert_unique(boost::forward<A0>(a0));  }

   template<class A0, class A1>
   std::pair<iterator,bool> priv_emplace_unique(true_, BOOST_FWD_REF(A0) a0, BOOST_FWD_REF(A1) a1)
   {
      std::pair<iterator,bool> ret;
      insert_commit_data data;
      const typename remove_cvref<A0>::type & k0 = a0;  //Support emulated rvalue references
      ret.second = this->priv_insert_unique_prepare(k0, data);
      ret.first = ret.second ? this->priv_emplace_at(data.position, boost::forward<A0>(a0), boost::forward<A1>(a1))
                             : this->begin() + (data.position - this->cbegin());
      return ret;
   }

   template<class A0>
   BOOST_CONTAINER_FORCEINLINE iterator priv_emplace_hint_unique(true_, const_iterator hint, BOOST_FWD_REF(A0) a0)
   {  return this->insert_unique(hint, boost::forward<A0>(a0));  }

   template<class A0, class A1>
   iterator priv_emplace_hint_unique(true_, const_iterator hint, BOOST_FWD_REF(A0) a0, BOOST_FWD_REF(A1) a1)
   {
      BOOST_ASSERT(this->priv_in_range_or_end(hint));
      insert_commit_data data;
      const typename remove_cvref<A0>::type & k0 = a0;  //Support emulated rvalue references
      return this->priv_insert_unique_prepare(hint, k0, data)
         ? this->priv_emplace_at(data.position, boost::forward<A0>(a0), boost::forward<A1>(a1))
         : this->begin() + (data.position - this->cbegin());
   }

   protected:

   template <class InIt>
   void insert_unique_range(InIt first, InIt last)
   {
      container_type &seq = this->m_data.m_seq;
      const value_compare &val_cmp = this->priv_value_comp();
      const size_type old_sz = seq.size();
      BOOST_CONTAINER_TRY{
         //Step 1: put new elements in the back
         (flat_tree_container_append)(seq, first, last);
         typename container_type::iterator const it = seq.begin() + difference_type(old_sz);

         //Step 2: sort them
         boost::movelib::pdqsort(it, seq.end(), val_cmp);

         //Step 3: only left unique values from the back not already present in the original range
         typename container_type::iterator const e = boost::movelib::inplace_set_unique_difference
            (it, seq.end(), seq.begin(), it, val_cmp);
         seq.erase(e, seq.cend());
      }
      BOOST_CONTAINER_CATCH(...){
         //The new elements are not merged yet: erase them
         (flat_tree_container_erase_ending)(seq, old_sz);
         BOOST_CONTAINER_RETHROW
      }
      BOOST_CONTAINER_CATCH_END
      //Step 4: merge both ranges
      (flat_tree_container_merge_ending)(seq, old_sz, val_cmp);
   }

   template <class InIt>
   void insert_equal_range(InIt first, InIt last)
   {
      if (first != last) {
         dtl::bool_<is_contiguous_container<container_type>::value> contiguous_tag;
         container_type &seq = this->m_data.m_seq;
         const size_type old_sz = seq.size();
         BOOST_CONTAINER_TRY{
            (flat_tree_container_append)(seq, first, last);
            (flat_tree_container_inplace_sort_ending)
               (seq, seq.begin() + difference_type(old_sz), this->priv_value_comp(), contiguous_tag);
         }
         BOOST_CONTAINER_CATCH(...){
            //The new elements are not merged yet: erase them
            (flat_tree_container_erase_ending)(seq, old_sz);
            BOOST_CONTAINER_RETHROW
         }
         BOOST_CONTAINER_CATCH_END
         (flat_tree_container_merge_ending)(seq, old_sz, this->priv_value_comp());
      }
   }

   //Ordered

   template <class InIt>
   void insert_equal_range(ordered_range_t, InIt first, InIt last)
   {
      const bool value = boost::container::dtl::
         has_member_function_callable_with_merge<container_type, InIt, InIt, value_compare>::value;
      (flat_tree_merge_equal)(this->m_data.m_seq, first, last, this->priv_value_comp(), dtl::bool_<value>());
   }

   template <class InIt>
   void insert_unique_range(ordered_unique_range_t, InIt first, InIt last)
   {
      const bool value = boost::container::dtl::
         has_member_function_callable_with_merge_unique<container_type, InIt, InIt, value_compare>::value;
      (flat_tree_merge_unique)(this->m_data.m_seq, first, last, this->priv_value_comp(), dtl::bool_<value>());
   }

   #if !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

   template <class... Args>
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator, bool> emplace_unique(BOOST_FWD_REF(Args)... args)
   {
      return this->priv_emplace_unique
         (bool_<emplace_key_is_direct<KeyOfValue, Args...>::value>(), ::boost::forward<Args>(args)...);
   }

   template <class... Args>
   BOOST_CONTAINER_FORCEINLINE iterator emplace_hint_unique(const_iterator hint, BOOST_FWD_REF(Args)... args)
   {
      return this->priv_emplace_hint_unique
         (bool_<emplace_key_is_direct<KeyOfValue, Args...>::value>(), hint, ::boost::forward<Args>(args)...);
   }

   private:
   //The key needs the value: construct the value first
   template <class... Args>
   std::pair<iterator, bool> priv_emplace_unique(false_, BOOST_FWD_REF(Args)... args)
   {
      get_stored_allocator_noconst_return_t a = this->priv_get_stored_allocator();
      scoped_alloc_temporary<stored_allocator_type, value_type> v(a, ::boost::forward<Args>(args)...);
      return this->insert_unique(::boost::move(v.get()));
   }

   template <class... Args>
   iterator priv_emplace_hint_unique(false_, const_iterator hint, BOOST_FWD_REF(Args)... args)
   {
      //hint checked in insert_unique
      get_stored_allocator_noconst_return_t a = this->priv_get_stored_allocator();
      scoped_alloc_temporary<stored_allocator_type, value_type> v(a, ::boost::forward<Args>(args)...);
      return this->insert_unique(hint, ::boost::move(v.get()));
   }

   protected:

   template <class... Args>
   iterator emplace_equal(BOOST_FWD_REF(Args)... args)
   {
      get_stored_allocator_noconst_return_t a = this->priv_get_stored_allocator();
      scoped_alloc_temporary<stored_allocator_type, value_type> v(a, ::boost::forward<Args>(args)...);
      return this->insert_equal(::boost::move(v.get()));
   }

   template <class... Args>
   iterator emplace_hint_equal(const_iterator hint, BOOST_FWD_REF(Args)... args)
   {
      //hint checked in insert_equal
      get_stored_allocator_noconst_return_t a = this->priv_get_stored_allocator();
      scoped_alloc_temporary<stored_allocator_type, value_type> v(a, ::boost::forward<Args>(args)...);
      return this->insert_equal(hint, ::boost::move(v.get()));
   }

   template <class KeyType, class... Args>
   inline std::pair<iterator, bool> try_emplace
      (BOOST_FWD_REF(KeyType) key, BOOST_FWD_REF(Args)... args)
   {
      std::pair<iterator,bool> ret;
      insert_commit_data data;
      const typename remove_cvref<KeyType>::type & k = key;  //Support emulated rvalue references
      ret.second = this->priv_insert_unique_prepare(k, data);

      if(!ret.second){
         ret.first  = this->nth(size_type(data.position - this->cbegin()));
      }
      else{
         ret.first = this->emplace_key_at(data.position, ::boost::forward<KeyType>(key), ::boost::forward<Args>(args)...);
      }
      return ret;
   }

   template <class KeyType, class... Args>
   inline std::pair<iterator, bool> try_emplace
      (const_iterator hint, BOOST_FWD_REF(KeyType) key, BOOST_FWD_REF(Args)... args)
   {
      std::pair<iterator,bool> ret;
      insert_commit_data data;
      const typename remove_cvref<KeyType>::type & k = key;  //Support emulated rvalue references
      ret.second = this->priv_insert_unique_prepare(hint, k, data);

      if(!ret.second){
         ret.first  = this->nth(size_type(data.position - this->cbegin()));
      }
      else{
         ret.first = this->emplace_key_at(data.position, ::boost::forward<KeyType>(key), ::boost::forward<Args>(args)...);
      }
      return ret;
   }

   //Constructs a value with key "key" and a mapped value constructed from "args" at "position",
   //which must be the insertion position of "key". Duplicates are not checked. Only Boost.Container
   //sequences construct elements with Boost.Container's allocator_traits, which understands
   //try_emplace_t. For other sequences (e.g. std::vector) the value is constructed outside the
   //sequence and moved.
   template <class KeyType, class... Args>
   BOOST_CONTAINER_FORCEINLINE iterator emplace_key_at(const_iterator position, BOOST_FWD_REF(KeyType) key, BOOST_FWD_REF(Args)... args)
   {
      return this->priv_emplace_key_at
         ( dtl::bool_<has_stored_allocator_type>(), position
         , ::boost::forward<KeyType>(key), ::boost::forward<Args>(args)...);
   }

   private:
   template <class KeyType, class... Args>
   BOOST_CONTAINER_FORCEINLINE iterator priv_emplace_key_at
      (dtl::true_, const_iterator position, BOOST_FWD_REF(KeyType) key, BOOST_FWD_REF(Args)... args)
   {
      flat_tree_emplace_guard<container_type, try_emplace_t, KeyType, Args...> guard(this->m_data.m_seq);
      const iterator r = this->m_data.m_seq.emplace
         (position, try_emplace_t(), ::boost::forward<KeyType>(key), ::boost::forward<Args>(args)...);
      guard.release();
      return r;
   }

   template <class KeyType, class... Args>
   iterator priv_emplace_key_at
      (dtl::false_, const_iterator position, BOOST_FWD_REF(KeyType) key, BOOST_FWD_REF(Args)... args)
   {
      get_stored_allocator_noconst_return_t a = this->priv_get_stored_allocator();
      scoped_alloc_temporary<stored_allocator_type, value_type> v(a, try_emplace_t(), ::boost::forward<KeyType>(key), ::boost::forward<Args>(args)...);
      return this->priv_emplace_at(position, ::boost::move(v.get()));
   }

   protected:

   #else // !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

   #define BOOST_CONTAINER_FLAT_TREE_EMPLACE_CODE(N) \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE std::pair<iterator, bool> emplace_unique(BOOST_MOVE_UREF##N)\
   {\
      return this->priv_emplace_unique\
         (bool_<emplace_key_is_direct<KeyOfValue BOOST_MOVE_I##N BOOST_MOVE_TARG##N>::value>() BOOST_MOVE_I##N BOOST_MOVE_FWD##N);\
   }\
   \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   BOOST_CONTAINER_FORCEINLINE iterator emplace_hint_unique(const_iterator hint BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      return this->priv_emplace_hint_unique\
         (bool_<emplace_key_is_direct<KeyOfValue BOOST_MOVE_I##N BOOST_MOVE_TARG##N>::value>(), hint BOOST_MOVE_I##N BOOST_MOVE_FWD##N);\
   }\
   \
   private:\
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   std::pair<iterator, bool> priv_emplace_unique(false_ BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      get_stored_allocator_noconst_return_t a = this->priv_get_stored_allocator();\
      scoped_alloc_temporary<stored_allocator_type, value_type> v(a BOOST_MOVE_I##N BOOST_MOVE_FWD##N);\
      return this->insert_unique(::boost::move(v.get()));\
   }\
   \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   iterator priv_emplace_hint_unique(false_, const_iterator hint BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      get_stored_allocator_noconst_return_t a = this->priv_get_stored_allocator();\
      scoped_alloc_temporary<stored_allocator_type, value_type> v(a BOOST_MOVE_I##N BOOST_MOVE_FWD##N);\
      return this->insert_unique(hint, ::boost::move(v.get()));\
   }\
   \
   protected:\
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   iterator emplace_equal(BOOST_MOVE_UREF##N)\
   {\
      get_stored_allocator_noconst_return_t a = this->priv_get_stored_allocator();\
      scoped_alloc_temporary<stored_allocator_type, value_type> v(a BOOST_MOVE_I##N BOOST_MOVE_FWD##N);\
      return this->insert_equal(::boost::move(v.get()));\
   }\
   \
   BOOST_MOVE_TMPL_LT##N BOOST_MOVE_CLASS##N BOOST_MOVE_GT##N \
   iterator emplace_hint_equal(const_iterator hint BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      get_stored_allocator_noconst_return_t a = this->priv_get_stored_allocator();\
      scoped_alloc_temporary<stored_allocator_type, value_type> v(a BOOST_MOVE_I##N BOOST_MOVE_FWD##N);\
      return this->insert_equal(hint, ::boost::move(v.get()));\
   }\
   template <class KeyType BOOST_MOVE_I##N BOOST_MOVE_CLASS##N>\
   inline std::pair<iterator, bool>\
      try_emplace(BOOST_FWD_REF(KeyType) key BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      std::pair<iterator,bool> ret;\
      insert_commit_data data;\
      const typename remove_cvref<KeyType>::type & k = key;\
      ret.second = this->priv_insert_unique_prepare(k, data);\
      \
      if(!ret.second){\
         ret.first  = this->nth(size_type(data.position - this->cbegin()));\
      }\
      else{\
         ret.first = this->emplace_key_at(data.position, ::boost::forward<KeyType>(key) BOOST_MOVE_I##N BOOST_MOVE_FWD##N);\
      }\
      return ret;\
   }\
   template <class KeyType BOOST_MOVE_I##N BOOST_MOVE_CLASS##N>\
   inline std::pair<iterator, bool>\
      try_emplace(const_iterator hint, BOOST_FWD_REF(KeyType) key BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      std::pair<iterator,bool> ret;\
      insert_commit_data data;\
      const typename remove_cvref<KeyType>::type & k = key;\
      ret.second = this->priv_insert_unique_prepare(hint, k, data);\
      \
      if(!ret.second){\
         ret.first  = this->nth(size_type(data.position - this->cbegin()));\
      }\
      else{\
         ret.first = this->emplace_key_at(data.position, ::boost::forward<KeyType>(key) BOOST_MOVE_I##N BOOST_MOVE_FWD##N);\
      }\
      return ret;\
   }\
   \
   template <class KeyType BOOST_MOVE_I##N BOOST_MOVE_CLASS##N>\
   BOOST_CONTAINER_FORCEINLINE iterator emplace_key_at(const_iterator position, BOOST_FWD_REF(KeyType) key BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      return this->priv_emplace_key_at\
         ( dtl::bool_<has_stored_allocator_type>(), position\
         , ::boost::forward<KeyType>(key) BOOST_MOVE_I##N BOOST_MOVE_FWD##N);\
   }\
   \
   private:\
   template <class KeyType BOOST_MOVE_I##N BOOST_MOVE_CLASS##N>\
   BOOST_CONTAINER_FORCEINLINE iterator priv_emplace_key_at\
      (dtl::true_, const_iterator position, BOOST_FWD_REF(KeyType) key BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      flat_tree_emplace_guard<container_type, try_emplace_t, KeyType> guard(this->m_data.m_seq);\
      const iterator r = this->m_data.m_seq.emplace\
         (position, try_emplace_t(), ::boost::forward<KeyType>(key) BOOST_MOVE_I##N BOOST_MOVE_FWD##N);\
      guard.release();\
      return r;\
   }\
   \
   template <class KeyType BOOST_MOVE_I##N BOOST_MOVE_CLASS##N>\
   iterator priv_emplace_key_at\
      (dtl::false_, const_iterator position, BOOST_FWD_REF(KeyType) key BOOST_MOVE_I##N BOOST_MOVE_UREF##N)\
   {\
      /*Not scoped_alloc_temporary: it would need more arguments than its constructors have*/\
      typename dtl::aligned_storage<sizeof(value_type), dtl::alignment_of<value_type>::value>::type v;\
      get_stored_allocator_noconst_return_t a = this->priv_get_stored_allocator();\
      stored_allocator_traits::construct\
         (a, (value_type *)(&v), try_emplace_t(), ::boost::forward<KeyType>(key) BOOST_MOVE_I##N BOOST_MOVE_FWD##N);\
      value_type *pval = move_detail::launder_cast<value_type *>(&v);\
      scoped_alloc_object_destructor<stored_allocator_type, value_type> d(a, pval);\
      return this->priv_emplace_at(position, ::boost::move(*pval));\
   }\
   \
   protected:\
   //
   BOOST_MOVE_ITERATE_0TO8(BOOST_CONTAINER_FLAT_TREE_EMPLACE_CODE)
   #undef BOOST_CONTAINER_FLAT_TREE_EMPLACE_CODE

   #endif   // !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

   template<class KeyType, class M>
   std::pair<iterator, bool> insert_or_assign(BOOST_FWD_REF(KeyType) key, BOOST_FWD_REF(M) obj)
   {
      const typename remove_cvref<KeyType>::type & k = key;  //Support emulated rvalue references
      std::pair<iterator,bool> ret;
      insert_commit_data data;
      ret.second = this->priv_insert_unique_prepare(k, data);
      if(!ret.second){
         ret.first  = this->nth(size_type(data.position - this->cbegin()));
         ret.first->second = boost::forward<M>(obj);
      }
      else{
         ret.first = this->priv_emplace_at(data.position, boost::forward<KeyType>(key), boost::forward<M>(obj));
      }
      return ret;
   }

   template<class KeyType, class M>
   std::pair<iterator, bool> insert_or_assign(const_iterator hint, BOOST_FWD_REF(KeyType) key, BOOST_FWD_REF(M) obj)
   {
      const typename remove_cvref<KeyType>::type & k = key;  //Support emulated rvalue references
      std::pair<iterator,bool> ret;
      insert_commit_data data;
      ret.second = this->priv_insert_unique_prepare(hint, k, data);
      if(!ret.second){
         ret.first  = this->nth(size_type(data.position - this->cbegin()));
         ret.first->second = boost::forward<M>(obj);
      }
      else{
         ret.first = this->priv_emplace_at(data.position, boost::forward<KeyType>(key), boost::forward<M>(obj));
      }
      return ret;
   }

   public:

   inline size_type erase(const key_type& k)
   {  return this->priv_erase_key(k);  }

   protected:

   size_type erase_unique(const key_type& k)
   {
      const const_iterator i = static_cast<const flat_tree &>(*this).find(k);
      const size_type ret = static_cast<size_type>(i != this->cend());
      if (ret)
         this->erase(i);
      return ret;
   }

   public:

   template <class K>
   inline typename dtl::enable_if_transparent_key<flat_tree, K, size_type>::type
      erase(BOOST_FWD_REF(K) key)
   {
      const typename remove_cvref<K>::type & k = key;  //Support emulated rvalue references
      return this->priv_erase_key(k);
   }

   //The condition is in the exception specification and not in a static member
   //because the exception specification is instantiated only when needed: a
   //recursive container has an incomplete value_type when flat_tree is instantiated
   BOOST_CONTAINER_FORCEINLINE iterator erase(const_iterator position)
      BOOST_NOEXCEPT_IF(noexcept(boost::move_detail::declval<sequence_type&>().erase
         (boost::move_detail::declval<const_iterator>())))
   {
      flat_tree_clear_on_throw< container_type
                              , flat_tree_erase_can_break<container_type>::value
                              > guard(this->m_data.m_seq);
      const iterator r = this->m_data.m_seq.erase(position);
      guard.release();
      return r;
   }

   BOOST_CONTAINER_FORCEINLINE iterator erase(const_iterator first, const_iterator last)
      BOOST_NOEXCEPT_IF(noexcept(boost::move_detail::declval<sequence_type&>().erase
         (boost::move_detail::declval<const_iterator>(), boost::move_detail::declval<const_iterator>())))
   {
      flat_tree_clear_on_throw< container_type
                              , flat_tree_erase_can_break<container_type>::value
                              > guard(this->m_data.m_seq);
      const iterator r = this->m_data.m_seq.erase(first, last);
      guard.release();
      return r;
   }

   BOOST_CONTAINER_FORCEINLINE void clear() BOOST_NOEXCEPT_OR_NOTHROW
   {  this->m_data.m_seq.clear();  }

   //! <b>Effects</b>: Tries to deallocate the excess of memory created
   //    with previous allocations. The size of the vector is unchanged
   //!
   //! <b>Throws</b>: If memory allocation throws, or T's copy constructor throws.
   //!
   //! <b>Complexity</b>: Linear to size().
   BOOST_CONTAINER_FORCEINLINE void shrink_to_fit()
   {
      flat_tree_clear_on_throw< container_type
                              , flat_tree_reallocation_can_break<container_type>::value
                              > guard(this->m_data.m_seq);
      this->m_data.m_seq.shrink_to_fit();
      guard.release();
   }

   inline iterator nth(size_type n) BOOST_NOEXCEPT_OR_NOTHROW
   {
      const bool value = boost::container::dtl::
         has_member_function_callable_with_nth<container_type, size_type>::value;
      return flat_tree_nth<iterator>(this->m_data.m_seq, n, dtl::bool_<value>());
   }

   BOOST_CONTAINER_NODISCARD inline
      const_iterator nth(size_type n) const BOOST_NOEXCEPT_OR_NOTHROW
   {
      const bool value = boost::container::dtl::
         has_member_function_callable_with_nth<container_type, size_type>::value;
      return flat_tree_nth<const_iterator>(this->m_data.m_seq, n, dtl::bool_<value>());
   }

   BOOST_CONTAINER_NODISCARD inline
      size_type index_of(iterator p) BOOST_NOEXCEPT_OR_NOTHROW
   {
      const bool value = boost::container::dtl::
         has_member_function_callable_with_index_of<container_type, iterator>::value;
      return flat_tree_index_of(this->m_data.m_seq, p, dtl::bool_<value>());
   }

   BOOST_CONTAINER_NODISCARD inline
      size_type index_of(const_iterator p) const BOOST_NOEXCEPT_OR_NOTHROW
   {
      const bool value = boost::container::dtl::
         has_member_function_callable_with_index_of<container_type, const_iterator>::value;
      return flat_tree_index_of(this->m_data.m_seq, p, dtl::bool_<value>());
   }

   // set operations:
   BOOST_CONTAINER_NODISCARD
      iterator find(const key_type& k)
   {  return this->priv_find(this->begin(), this->end(), k);  }

   BOOST_CONTAINER_NODISCARD
   const_iterator find(const key_type& k) const
   {  return this->priv_find(this->cbegin(), this->cend(), k);  }

   template<class K>
   BOOST_CONTAINER_NODISCARD
      typename dtl::enable_if_transparent<key_compare, K, iterator>::type
      find(const K& k)
   {  return this->priv_find(this->begin(), this->end(), k);  }

   template<class K>
   BOOST_CONTAINER_NODISCARD
      typename dtl::enable_if_transparent<key_compare, K, const_iterator>::type
      find(const K& k) const
   {  return this->priv_find(this->cbegin(), this->cend(), k);  }

   BOOST_CONTAINER_NODISCARD
      size_type count(const key_type& k) const
   {
      const std::pair<const_iterator, const_iterator> p = this->equal_range(k);
      const size_type n = size_type(p.second - p.first);
      return n;
   }

   template<class K>
   BOOST_CONTAINER_NODISCARD
      typename dtl::enable_if_transparent<key_compare, K, size_type>::type
      count(const K& k) const
   {
      const std::pair<const_iterator, const_iterator> p = this->equal_range(k);
      const size_type n = size_type(p.second - p.first);
      return n;
   }

   BOOST_CONTAINER_NODISCARD inline bool contains(const key_type& x) const
   {  return this->find(x) != this->cend();  }

   template<typename K>
   BOOST_CONTAINER_NODISCARD inline
      typename dtl::enable_if_transparent<key_compare, K, bool>::type
         contains(const K& x) const
   {  return this->find(x) != this->cend();  }

   protected:

   //Moves to *this the elements of source whose key is not in *this. Of several elements of source
   //with equivalent keys (for the comparator of *this), only the first one in the order of source
   //is moved. The other elements stay in source.
   //If flat_tree_same_order<C2>, source is sorted with the comparator of *this: no sort is necessary.
   template<class C2>
   void merge_unique(flat_tree<Value, KeyOfValue, C2, AllocatorOrContainer>& source)
   {
      const bool same_order = flat_tree_same_order<C2>::value;
      container_type &sseq = source.get_sequence_ref();
      //A self-merge (only possible with the same type) is a no-op
      if (BOOST_UNLIKELY(static_cast<const void*>(&source) == static_cast<const void*>(this)) || sseq.empty())
         return;
      container_type &dseq = this->m_data.m_seq;
      const value_compare &comp = this->priv_value_comp();
      const size_type old_sz = dseq.size();
      BOOST_CONTAINER_TRY{
         //Step 1: move all the elements of source to the end of *this and sort them if
         //necessary (stable sort)
         (flat_tree_container_append)
            (dseq, boost::make_move_iterator(sseq.begin()), boost::make_move_iterator(sseq.end()));
         const iterator tail = dseq.begin() + difference_type(old_sz);
         BOOST_IF_CONSTEXPR(!same_order){
            (flat_tree_container_inplace_sort_ending)
               (dseq, tail, comp, dtl::bool_<is_contiguous_container<container_type>::value>());
         }
         //Step 2: the elements whose key is not in *this (the first of equivalent elements) stay
         //at the end of *this, the other elements go back to source (to its moved-from elements)
         const ::boost::move_detail::duo<iterator, iterator> r =
            boost::movelib::inplace_set_unique_difference_partition
               (tail, dseq.end(), dseq.begin(), tail, sseq.begin(), comp);
         sseq.erase(r.second, sseq.end());
         dseq.erase(r.first, dseq.end());
         //Step 3: sort source with its comparator if necessary (stable sort)
         BOOST_IF_CONSTEXPR(!same_order){
            (flat_tree_container_inplace_sort_ending)
               (sseq, sseq.begin(), source.value_comp(), dtl::bool_<is_contiguous_container<container_type>::value>());
         }
      }
      BOOST_CONTAINER_CATCH(...){
         //source has moved-from elements and the end of *this is not merged
         sseq.clear();
         (flat_tree_container_erase_ending)(dseq, old_sz);
         BOOST_CONTAINER_RETHROW
      }
      BOOST_CONTAINER_CATCH_END
      //Step 4: merge the moved elements
      (flat_tree_container_merge_ending)(dseq, old_sz, comp);
   }

   //Moves all the elements of source to *this.
   //If flat_tree_same_order<C2>, source is sorted with the comparator of *this: linear merge.
   template<class C2>
   void merge_equal(flat_tree<Value, KeyOfValue, C2, AllocatorOrContainer>& source)
   {
      const bool same_order = flat_tree_same_order<C2>::value;
      container_type &sseq = source.get_sequence_ref();
      //A self-merge (only possible with the same type) is a no-op
      if (BOOST_UNLIKELY(static_cast<const void*>(&source) == static_cast<const void*>(this)))
         return;
      BOOST_CONTAINER_TRY{
         BOOST_IF_CONSTEXPR(same_order){
            const bool value = boost::container::dtl::
               has_member_function_callable_with_merge<container_type, iterator, iterator, value_compare>::value;
            (flat_tree_merge_equal)
               ( this->m_data.m_seq
               , boost::make_move_iterator(sseq.begin())
               , boost::make_move_iterator(sseq.end())
               , this->priv_value_comp()
               , dtl::bool_<value>());
         }
         else{
            this->insert_equal_range( boost::make_move_iterator(sseq.begin())
                                    , boost::make_move_iterator(sseq.end()));
         }
      }
      BOOST_CONTAINER_CATCH(...){
         //Some elements of source are moved-from: source is no longer sorted
         sseq.clear();
         BOOST_CONTAINER_RETHROW
      }
      BOOST_CONTAINER_CATCH_END
      //All elements are transferred
      sseq.clear();
   }

   public:

   BOOST_CONTAINER_NODISCARD inline
      iterator lower_bound(const key_type& k)
   {  return this->priv_lower_bound(this->begin(), this->end(), k);  }

   BOOST_CONTAINER_NODISCARD inline
      const_iterator lower_bound(const key_type& k) const
   {  return this->priv_lower_bound(this->cbegin(), this->cend(), k);  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline 
      typename dtl::enable_if_transparent<key_compare, K, iterator>::type
         lower_bound(const K& k)
   {  return this->priv_lower_bound(this->begin(), this->end(), k);  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline 
      typename dtl::enable_if_transparent<key_compare, K, const_iterator>::type
         lower_bound(const K& k) const
   {  return this->priv_lower_bound(this->cbegin(), this->cend(), k);  }

   BOOST_CONTAINER_NODISCARD inline
      iterator upper_bound(const key_type& k)
   {  return this->priv_upper_bound(this->begin(), this->end(), k);  }

   BOOST_CONTAINER_NODISCARD inline 
      const_iterator upper_bound(const key_type& k) const
   {  return this->priv_upper_bound(this->cbegin(), this->cend(), k);  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline
      typename dtl::enable_if_transparent<key_compare, K,iterator>::type
   upper_bound(const K& k)
   {  return this->priv_upper_bound(this->begin(), this->end(), k);  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline
      typename dtl::enable_if_transparent<key_compare, K,const_iterator>::type
         upper_bound(const K& k) const
   {  return this->priv_upper_bound(this->cbegin(), this->cend(), k);  }

   BOOST_CONTAINER_NODISCARD inline
      std::pair<iterator,iterator> equal_range(const key_type& k)
   {  return this->priv_equal_range(this->begin(), this->end(), k);  }

   BOOST_CONTAINER_NODISCARD inline
      std::pair<const_iterator, const_iterator> equal_range(const key_type& k) const
   {  return this->priv_equal_range(this->cbegin(), this->cend(), k);  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline
      typename dtl::enable_if_transparent<key_compare, K, std::pair<iterator,iterator> >::type
         equal_range(const K& k)
   {  return this->priv_equal_range(this->begin(), this->end(), k);  }

   template<class K>
   BOOST_CONTAINER_NODISCARD inline
      typename dtl::enable_if_transparent<key_compare, K,std::pair<const_iterator,const_iterator> >::type
         equal_range(const K& k) const
   {  return this->priv_equal_range(this->cbegin(), this->cend(), k);  }

   protected:

   BOOST_CONTAINER_NODISCARD inline
      std::pair<iterator, iterator> lower_bound_range(const key_type& k)
   {  return this->priv_lower_bound_range(this->begin(), this->end(), k);  }

   BOOST_CONTAINER_NODISCARD inline
      std::pair<const_iterator, const_iterator> lower_bound_range(const key_type& k) const
   {  return this->priv_lower_bound_range(this->cbegin(), this->cend(), k);  }

   public:

   BOOST_CONTAINER_NODISCARD inline
      size_type capacity() const BOOST_NOEXCEPT_OR_NOTHROW
   {
      const bool value = boost::container::dtl::
         has_member_function_callable_with_capacity<container_type>::value;
      return (flat_tree_capacity)(this->m_data.m_seq, dtl::bool_<value>());
   }

   inline void reserve(size_type cnt)
   {
      const bool value = boost::container::dtl::
         has_member_function_callable_with_reserve<container_type, size_type>::value;
      flat_tree_clear_on_throw< container_type
                              , flat_tree_reallocation_can_break<container_type>::value
                              > guard(this->m_data.m_seq);
      (flat_tree_reserve)(this->m_data.m_seq, cnt, dtl::bool_<value>());
      guard.release();
   }

   BOOST_CONTAINER_NODISCARD inline
      container_type extract_sequence()
         BOOST_NOEXCEPT_IF(dtl::is_nothrow_move_constructible<container_type>::value)
   {
      const flat_tree_clear_on_exit
         <container_type, !dtl::is_nothrow_move_constructible<container_type>::value> guard(m_data.m_seq);
      (void)guard;
      return boost::move(m_data.m_seq);
   }

   BOOST_CONTAINER_NODISCARD inline
      container_type &get_sequence_ref()
   {  return m_data.m_seq; }

   BOOST_CONTAINER_NODISCARD inline
      const container_type &sequence() const BOOST_NOEXCEPT_OR_NOTHROW
   {  return m_data.m_seq; }

   protected:

   BOOST_CONTAINER_FORCEINLINE void adopt_sequence_equal(BOOST_RV_REF(container_type) seq)
   {
      (flat_tree_adopt_sequence_equal)( m_data.m_seq, boost::move(seq), this->priv_value_comp()
         , dtl::bool_<is_contiguous_container<container_type>::value>());
   }

   BOOST_CONTAINER_FORCEINLINE void adopt_sequence_unique(BOOST_RV_REF(container_type) seq)
   {
      (flat_tree_adopt_sequence_unique)(m_data.m_seq, boost::move(seq), this->priv_value_comp()
         , dtl::bool_<is_contiguous_container<container_type>::value>());
   }

   void adopt_sequence_equal(ordered_range_t, BOOST_RV_REF(container_type) seq)
   {
      BOOST_ASSERT((is_sorted)(seq.cbegin(), seq.cend(), this->priv_value_comp()));
      (flat_tree_replace_sequence)(m_data.m_seq, boost::move(seq));
   }

   void adopt_sequence_unique(ordered_unique_range_t, BOOST_RV_REF(container_type) seq)
   {
      BOOST_ASSERT((is_sorted_and_unique)(seq.cbegin(), seq.cend(), this->priv_value_comp()));
      (flat_tree_replace_sequence)(m_data.m_seq, boost::move(seq));
   }

   public:

   BOOST_CONTAINER_NODISCARD inline
      friend bool operator==(const flat_tree& x, const flat_tree& y)
   {
      return (flat_tree_container_equal)( x.m_data.m_seq, y.m_data.m_seq
                                        , dtl::bool_<is_contiguous_container<container_type>::value>());
   }

   BOOST_CONTAINER_NODISCARD inline
      friend bool operator<(const flat_tree& x, const flat_tree& y)
   {
      return (flat_tree_container_less)( x.m_data.m_seq, y.m_data.m_seq
                                       , dtl::bool_<is_contiguous_container<container_type>::value>());
   }

   BOOST_CONTAINER_NODISCARD inline
      friend bool operator!=(const flat_tree& x, const flat_tree& y)
      {  return !(x == y); }

   BOOST_CONTAINER_NODISCARD inline
      friend bool operator>(const flat_tree& x, const flat_tree& y)
      {  return y < x;  }

   BOOST_CONTAINER_NODISCARD inline
      friend bool operator<=(const flat_tree& x, const flat_tree& y)
      {  return !(y < x);  }

   BOOST_CONTAINER_NODISCARD inline
      friend bool operator>=(const flat_tree& x, const flat_tree& y)
      {  return !(x < y);  }

   private:

   template <class InputIterator>
   void priv_range_insertion_construct( bool unique_insertion, InputIterator first, InputIterator last)
   {
      //Use cend() as hint to achieve linear time for
      //ordered ranges as required by the standard
      //for the constructor
      //Call end() every iteration as reallocation might have invalidated iterators
      if(unique_insertion){
         this->insert_unique_range(first, last);
      }
      else{
         this->insert_equal_range(first, last);
      }
   }

   BOOST_CONTAINER_FORCEINLINE bool priv_in_range_or_end(const_iterator pos) const
   {
      return (this->begin() <= pos) && (pos <= this->end());
   }

   // insert/erase
   template<class K>
   void priv_insert_equal_prepare
      (const_iterator pos, const K& k, insert_commit_data &data)
   {
      // N1780
      //   To insert k at pos:
      //   if pos == end || k <= *pos
      //      if pos == begin || k >= *(pos-1)
      //         insert k before pos
      //      else
      //         insert k before upper_bound(k)
      //   else
      //      insert k before lower_bound(k)
      const key_compare &key_cmp = this->priv_key_comp();

      if(pos == this->cend() || !key_cmp(KeyOfValue()(*pos), k)){
         if (pos == this->cbegin() || !key_cmp(k, KeyOfValue()(pos[-1]))){
            data.position = pos;
         }
         else{
            data.position =
               this->priv_upper_bound(this->cbegin(), pos, k);
         }
      }
      else{
         data.position =
            this->priv_lower_bound(pos, this->cend(), k);
      }
   }

   template<class K>
   bool priv_insert_unique_prepare
      (const_iterator b, const_iterator e, const K& k, insert_commit_data &commit_data)
   {
      const key_compare &key_cmp  = this->priv_key_comp();
      commit_data.position = this->priv_lower_bound(b, e, k);
      return commit_data.position == e || key_cmp(k, KeyOfValue()(*commit_data.position));
   }

   template<class K>
   BOOST_CONTAINER_FORCEINLINE bool priv_insert_unique_prepare
      (const K& k, insert_commit_data &commit_data)
   {  return this->priv_insert_unique_prepare(this->cbegin(), this->cend(), k, commit_data);   }

   template<class K>
   bool priv_insert_unique_prepare
      (const_iterator pos, const K& k, insert_commit_data &commit_data)
   {
      //N1780. Props to Howard Hinnant!
      //To insert k at pos:
      //if pos == end || k <= *pos
      //   if pos == begin || k >= *(pos-1)
      //      insert k before pos
      //   else
      //      insert k before upper_bound(k)
      //else if pos+1 == end || k <= *(pos+1)
      //   insert k after pos
      //else
      //   insert k before lower_bound(k)
      const key_compare &key_cmp = this->priv_key_comp();
      const const_iterator cend_it = this->cend();
      if(pos == cend_it || key_cmp(k, KeyOfValue()(*pos))){ //Check if k should go before end
         const const_iterator cbeg = this->cbegin();
         commit_data.position = pos;
         if(pos == cbeg){  //If container is empty then insert it in the beginning
            return true;
         }
         const_iterator prev(pos);
         --prev;
         if(key_cmp(KeyOfValue()(*prev), k)){   //If previous element was less, then it should go between prev and pos
            return true;
         }
         else if(!key_cmp(k, KeyOfValue()(*prev))){   //If previous was equal then insertion should fail
            commit_data.position = prev;
            return false;
         }
         else{ //Previous was bigger so insertion hint was pointless, dispatch to hintless insertion
               //but reduce the search between beg and prev as prev is bigger than k
            return this->priv_insert_unique_prepare(cbeg, prev, k, commit_data);
         }
      }
      else{
         //The hint is before the insertion position, so insert it
         //in the remaining range [pos, end)
         return this->priv_insert_unique_prepare(pos, cend_it, k, commit_data);
      }
   }

   template<class Convertible>
   BOOST_CONTAINER_FORCEINLINE iterator priv_insert_commit
      (insert_commit_data &commit_data, BOOST_FWD_REF(Convertible) convertible)
   {
      return this->priv_emplace_at(commit_data.position, boost::forward<Convertible>(convertible));
   }

   template<class A0>
   BOOST_CONTAINER_FORCEINLINE iterator priv_emplace_at(const_iterator position, BOOST_FWD_REF(A0) a0)
   {
      flat_tree_emplace_guard<container_type, A0> guard(this->m_data.m_seq);
      const iterator r = this->m_data.m_seq.emplace(position, boost::forward<A0>(a0));
      guard.release();
      return r;
   }

   template<class A0, class A1>
   BOOST_CONTAINER_FORCEINLINE iterator priv_emplace_at(const_iterator position, BOOST_FWD_REF(A0) a0, BOOST_FWD_REF(A1) a1)
   {
      flat_tree_emplace_guard<container_type, A0, A1> guard(this->m_data.m_seq);
      const iterator r = this->m_data.m_seq.emplace(position, boost::forward<A0>(a0), boost::forward<A1>(a1));
      guard.release();
      return r;
   }

   template<class K>
   size_type priv_erase_key(const K& k)
   {
      const std::pair<iterator, iterator> itp = this->equal_range(k);
      const size_type ret = static_cast<size_type>(itp.second - itp.first);
      if (ret){
         this->erase(itp.first, itp.second);
      }
      return ret;
   }

   template <class RanIt, class K>
   RanIt priv_find(RanIt first, const RanIt last, const K& k) const
   {
      first = this->priv_lower_bound(first, last, k);
      return (first != last && this->m_data.get_comp()(k, KeyOfValue()(*first))) ? last : first;
   }

   //The searches run on const_iterator, or on a raw pointer if const_iterator is contiguous
   typedef boost::movelib::unwrap_contiguous_iterator<const_iterator> unwrap_t;

   template <class RanIt, class K>
   RanIt priv_lower_bound(const RanIt first, const RanIt last, const K & key) const
   {
      //unwrap_t::first dereferences the iterator, so the range can not be empty
      if(first == last)
         return first;
      typedef typename unwrap_t::type search_iterator;
      const search_iterator f(unwrap_t::first(first));
      return first + difference_type
         (dtl::flat_tree_lower_bound<KeyOfValue>(f, f + (last - first), key, this->m_data.get_comp()) - f);
   }

   template <class RanIt, class K>
   RanIt priv_upper_bound(const RanIt first, const RanIt last, const K & key) const
   {
      //unwrap_t::first dereferences the iterator, so the range can not be empty
      if(first == last)
         return first;
      typedef typename unwrap_t::type search_iterator;
      const search_iterator f(unwrap_t::first(first));
      return first + difference_type
         (dtl::flat_tree_upper_bound<KeyOfValue>(f, f + (last - first), key, this->m_data.get_comp()) - f);
   }

   template <class RanIt, class K>
   std::pair<RanIt, RanIt>
      priv_equal_range(const RanIt first, const RanIt last, const K& key) const
   {
      //unwrap_t::first dereferences the iterator, so the range can not be empty
      if(first == last)
         return std::pair<RanIt, RanIt>(first, first);
      typedef typename unwrap_t::type search_iterator;
      const search_iterator f(unwrap_t::first(first));
      const std::pair<search_iterator, search_iterator> r
         (dtl::flat_tree_equal_range<KeyOfValue>(f, f + (last - first), key, this->m_data.get_comp()));
      return std::pair<RanIt, RanIt>
         (first + difference_type(r.first - f), first + difference_type(r.second - f));
   }

   template<class RanIt, class K>
   std::pair<RanIt, RanIt> priv_lower_bound_range(RanIt first, RanIt last, const K& k) const
   {
      const Compare &key_cmp = this->m_data.get_comp();
      KeyOfValue key_extract;
      RanIt lb(this->priv_lower_bound(first, last, k)), ub(lb);
      if(lb != last && !key_cmp(k, key_extract(*lb))){
         ++ub;
      }
      return std::pair<RanIt, RanIt>(lb, ub);
   }
};

}  //namespace dtl {

}  //namespace container {

//!has_trivial_destructor_after_move<> == true_type
//!specialization for optimizations
template <class T, class KeyOfValue,
class Compare, class AllocatorOrContainer>
struct has_trivial_destructor_after_move<boost::container::dtl::flat_tree<T, KeyOfValue, Compare, AllocatorOrContainer> >
{
   typedef boost::container::dtl::flat_tree<T, KeyOfValue, Compare, AllocatorOrContainer> flat_tree;
   typedef typename flat_tree::container_type container_type;
   typedef typename flat_tree::key_compare key_compare;
   BOOST_STATIC_CONSTEXPR bool value = ::boost::has_trivial_destructor_after_move<container_type>::value &&
                             ::boost::has_trivial_destructor_after_move<key_compare>::value;
};

}  //namespace boost {

#include <boost/container/detail/config_end.hpp>

#endif // BOOST_CONTAINER_FLAT_TREE_HPP
