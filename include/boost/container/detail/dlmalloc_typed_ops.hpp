//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_DETAIL_DLMALLOC_TYPED_OPS_HPP
#define BOOST_CONTAINER_DETAIL_DLMALLOC_TYPED_OPS_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/detail/allocation_type.hpp>
#include <boost/container/detail/dlmalloc.hpp>
#include <boost/container/detail/mpl.hpp>
#include <boost/container/detail/multiallocation_chain.hpp>
#include <boost/container/throw_exception.hpp>

#include <cstddef>

namespace boost {
namespace container {
namespace dtl {

//Array operations of the allocators that use the global dlmalloc heap. Sizes are
//numbers of elements. It depends only on the size and the alignment of the element,
//so all the types with the same size and alignment share the code.
template<std::size_t SizeOf, std::size_t AlignOf>
struct dlmalloc_sized_ops
{
   typedef std::size_t                          size_type;
   typedef basic_multiallocation_chain<void*>   multiallocation_chain;

   BOOST_STATIC_CONSTEXPR size_type max_count = size_type(-1)/(2u*SizeOf);

   //Throws bad_alloc if there is not enough memory
   static void *allocate(size_type count)
   {
      void *const ret = BOOST_UNLIKELY(count > max_count)
         ? 0 : dlmalloc_heap().allocate_aligned(AlignOf, count*SizeOf);
      if(BOOST_UNLIKELY(!ret))
         boost::container::throw_bad_alloc();
      return ret;
   }

   //Throws bad_alloc if the command fails and it does not contain nothrow_allocation
   static void *allocation_command
      (unsigned int command, size_type limit_size, size_type &prefer_in_recvd_out_size, void *&reuse)
   {
      const size_type preferred_size = prefer_in_recvd_out_size;
      void *ret = 0;
      if(BOOST_LIKELY(limit_size <= max_count && preferred_size <= max_count)){
         size_type received_bytes;
         const dlmalloc::command_ret_t r = dlmalloc_heap().allocation_command
            (command, SizeOf, AlignOf, limit_size*SizeOf, preferred_size*SizeOf, &received_bytes, reuse);
         if(!r.second)
            reuse = 0;
         prefer_in_recvd_out_size = received_bytes/SizeOf;
         ret = r.first;
      }
      if(BOOST_UNLIKELY(!ret && !(command & nothrow_allocation)))
         boost::container::throw_bad_alloc();
      return ret;
   }

   //n_arrays arrays of array_size elements
   static void allocate_many(size_type array_size, size_type n_arrays, multiallocation_chain &chain)
   {
      if(BOOST_UNLIKELY(array_size > size_type(-1)/SizeOf ||
            !dlmalloc_heap().multialloc_nodes_aligned
               (n_arrays, array_size*SizeOf, AlignOf, dlmalloc::default_contiguous, chain))){
         boost::container::throw_bad_alloc();
      }
   }

   //n_arrays arrays, each one of array_sizes[i] elements
   static void allocate_many(const size_type *array_sizes, size_type n_arrays, multiallocation_chain &chain)
   {
      if(BOOST_UNLIKELY(!dlmalloc_heap().multialloc_arrays_aligned
            (n_arrays, array_sizes, SizeOf, AlignOf, dlmalloc::default_contiguous, chain))){
         boost::container::throw_bad_alloc();
      }
   }
};

//It is a class and not a typedef, so an allocator of an incomplete type can name it
template<class T>
struct dlmalloc_typed_ops
   : dlmalloc_sized_ops<sizeof(T), dtl::alignment_of<T>::value>
{};

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#include <boost/container/detail/config_end.hpp>

#endif   //#ifndef BOOST_CONTAINER_DETAIL_DLMALLOC_TYPED_OPS_HPP
