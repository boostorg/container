//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2025. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#include <boost/container/uses_allocator_construction.hpp>
#include <boost/container/detail/type_traits.hpp>
#include <boost/move/core.hpp>
#include "lightweight_test.hpp"

typedef int    arg1_t;
typedef void * arg2_t;
typedef void (*arg3_t) (int);

typedef void *(*non_alloc_arg_t) (double*);
typedef int alloc_arg_t;

using namespace boost::container;

struct not_uses_allocator
{};

struct uses_allocator_and_not_convertible_arg
{
   bool allocator_called;
   unsigned args_called;
   typedef void (*allocator_type) (uses_allocator_and_not_convertible_arg);

   uses_allocator_and_not_convertible_arg()
      : allocator_called(false), args_called(0)
   {}

   explicit uses_allocator_and_not_convertible_arg(allocator_type)
      : allocator_called(true), args_called(0)
   {}

   explicit uses_allocator_and_not_convertible_arg(arg1_t, arg2_t, arg3_t, allocator_type)
      : allocator_called(true), args_called(3)
   {}

   explicit uses_allocator_and_not_convertible_arg(arg1_t, arg2_t, arg3_t)
      : allocator_called(false), args_called(3)
   {}

   explicit uses_allocator_and_not_convertible_arg(allocator_arg_t, allocator_type, arg1_t, arg2_t)
      : allocator_called(true), args_called(2)
   {}

   explicit uses_allocator_and_not_convertible_arg(arg1_t, arg2_t)
      : allocator_called(false), args_called(2)
   {}
};

struct uses_allocator_and_convertible_arg
{
   bool allocator_called;
   unsigned args_called;
   typedef long allocator_type;

   uses_allocator_and_convertible_arg()
      : allocator_called(false), args_called(0)
   {}

   explicit uses_allocator_and_convertible_arg(allocator_type)
      : allocator_called(true), args_called(0)
   {}

   explicit uses_allocator_and_convertible_arg(arg1_t, arg2_t, arg3_t, allocator_type)
      : allocator_called(true), args_called(3)
   {}

   explicit uses_allocator_and_convertible_arg(arg1_t, arg2_t, arg3_t)
      : allocator_called(false), args_called(3)
   {}

   explicit uses_allocator_and_convertible_arg(allocator_arg_t, allocator_type, arg1_t, arg2_t)
      : allocator_called(true), args_called(2)
   {}

   explicit uses_allocator_and_convertible_arg(arg1_t, arg2_t)
      : allocator_called(false), args_called(2)
   {}
};

struct uses_erased_type_allocator
{
   bool allocator_called;
   unsigned args_called;

   typedef erased_type allocator_type;
   typedef long constructible_from_int_t;

   uses_erased_type_allocator()
      : allocator_called(false), args_called(0)
   {}

   explicit uses_erased_type_allocator(int)
      : allocator_called(true), args_called(0)
   {}

   explicit uses_erased_type_allocator(arg1_t, arg2_t, arg3_t, constructible_from_int_t)
      : allocator_called(true), args_called(3)
   {}

   explicit uses_erased_type_allocator(arg1_t, arg2_t, arg3_t)
      : allocator_called(false), args_called(3)
   {}

   explicit uses_erased_type_allocator(allocator_arg_t, constructible_from_int_t, arg1_t, arg2_t)
      : allocator_called(true), args_called(2)
   {}

   explicit uses_erased_type_allocator(arg1_t, arg2_t)
      : allocator_called(false), args_called(2)
   {}
};

void test_uninitialized_construct()
{
   typedef dtl::aligned_storage<sizeof(uses_allocator_and_not_convertible_arg)>::type storage_t;

   //Make sure aligned_storage will be big enough
   BOOST_CONTAINER_STATIC_ASSERT( sizeof(storage_t) >= sizeof(uses_allocator_and_not_convertible_arg) );
   BOOST_CONTAINER_STATIC_ASSERT( sizeof(storage_t) >= sizeof(not_uses_allocator) );
   BOOST_CONTAINER_STATIC_ASSERT( sizeof(storage_t) >= sizeof(uses_allocator_and_convertible_arg) );
   BOOST_CONTAINER_STATIC_ASSERT( sizeof(storage_t) >= sizeof(uses_erased_type_allocator) );

   storage_t storage;
   void *const st_ptr = static_cast<void*>(storage.data);

   ////////////////////////////////////
   //not_uses_allocator
   ////////////////////////////////////
   not_uses_allocator *nua_ptr = reinterpret_cast<not_uses_allocator*>(st_ptr);
   nua_ptr = uninitialized_construct_using_allocator(nua_ptr, alloc_arg_t());

   ////////////////////////////////////
   //uses_allocator_and_convertible_arg
   ////////////////////////////////////
   uses_allocator_and_convertible_arg *uaci_ptr = reinterpret_cast<uses_allocator_and_convertible_arg*>(st_ptr);
   uaci_ptr = uninitialized_construct_using_allocator(uaci_ptr, alloc_arg_t());
   BOOST_TEST(uaci_ptr->allocator_called == true);
   BOOST_TEST(uaci_ptr->args_called == 0u);

   uaci_ptr = uninitialized_construct_using_allocator(uaci_ptr, alloc_arg_t(), arg1_t(), arg2_t(), arg3_t());
   BOOST_TEST(uaci_ptr->allocator_called == true);
   BOOST_TEST(uaci_ptr->args_called == 3u);

   uaci_ptr = uninitialized_construct_using_allocator(uaci_ptr, alloc_arg_t(), arg1_t(), arg2_t());
   BOOST_TEST(uaci_ptr->allocator_called == true);
   BOOST_TEST(uaci_ptr->args_called == 2u);

   ////////////////////////////////////
   //uses_allocator_and_not_convertible_arg
   ////////////////////////////////////
   uses_allocator_and_not_convertible_arg *uanci_ptr = reinterpret_cast<uses_allocator_and_not_convertible_arg*>(st_ptr);
   uanci_ptr = uninitialized_construct_using_allocator(uanci_ptr, alloc_arg_t());
   BOOST_TEST(uanci_ptr->allocator_called == false);
   BOOST_TEST(uanci_ptr->args_called == 0u);

   uanci_ptr = uninitialized_construct_using_allocator(uanci_ptr, alloc_arg_t(), arg1_t(), arg2_t(), arg3_t());
   BOOST_TEST(uanci_ptr->allocator_called == false);
   BOOST_TEST(uanci_ptr->args_called == 3u);

   uanci_ptr = uninitialized_construct_using_allocator(uanci_ptr, alloc_arg_t(), arg1_t(), arg2_t());
   BOOST_TEST(uanci_ptr->allocator_called == false);
   BOOST_TEST(uanci_ptr->args_called == 2u);

   uanci_ptr = uninitialized_construct_using_allocator(uanci_ptr, non_alloc_arg_t(), arg1_t(), arg2_t(), arg3_t());
   BOOST_TEST(uanci_ptr->allocator_called == false);
   BOOST_TEST(uanci_ptr->args_called == 3u);

   uanci_ptr = uninitialized_construct_using_allocator(uanci_ptr, non_alloc_arg_t(), arg1_t(), arg2_t());
   BOOST_TEST(uanci_ptr->allocator_called == false);
   BOOST_TEST(uanci_ptr->args_called == 2u);

   ////////////////////////////////////
   //uses_erased_type_allocator
   ////////////////////////////////////
   uses_erased_type_allocator *ueta_ptr = reinterpret_cast<uses_erased_type_allocator*>(st_ptr);
   ueta_ptr = uninitialized_construct_using_allocator(ueta_ptr, alloc_arg_t());
   BOOST_TEST(ueta_ptr->allocator_called == true);
   BOOST_TEST(ueta_ptr->args_called == 0u);

   ueta_ptr = uninitialized_construct_using_allocator(ueta_ptr, alloc_arg_t(), arg1_t(), arg2_t(), arg3_t());
   BOOST_TEST(ueta_ptr->allocator_called == true);
   BOOST_TEST(ueta_ptr->args_called == 3u);

   ueta_ptr = uninitialized_construct_using_allocator(ueta_ptr, alloc_arg_t(), arg1_t(), arg2_t());
   BOOST_TEST(ueta_ptr->allocator_called == true);
   BOOST_TEST(ueta_ptr->args_called == 2u);

   ueta_ptr = uninitialized_construct_using_allocator(ueta_ptr, non_alloc_arg_t(), arg1_t(), arg2_t());
   BOOST_TEST(ueta_ptr->allocator_called == false);
   BOOST_TEST(ueta_ptr->args_called == 2u);

   ueta_ptr = uninitialized_construct_using_allocator(ueta_ptr, non_alloc_arg_t(), arg1_t(), arg2_t(), arg3_t());
   BOOST_TEST(ueta_ptr->allocator_called == false);
   BOOST_TEST(ueta_ptr->args_called == 3u);
}

void test_make_obj()
{
   ////////////////////////////////////
   //not_uses_allocator
   ////////////////////////////////////
   not_uses_allocator d = make_obj_using_allocator<not_uses_allocator>(alloc_arg_t()); (void)d;

   ////////////////////////////////////
   //uses_allocator_and_convertible_arg
   ////////////////////////////////////
   uses_allocator_and_convertible_arg uaci =  make_obj_using_allocator<uses_allocator_and_convertible_arg>(alloc_arg_t());
   BOOST_TEST(uaci.allocator_called == true);
   BOOST_TEST(uaci.args_called == 0u);

   uaci =  make_obj_using_allocator<uses_allocator_and_convertible_arg>(alloc_arg_t(), arg1_t(), arg2_t(), arg3_t());
   BOOST_TEST(uaci.allocator_called == true);
   BOOST_TEST(uaci.args_called == 3u);

   uaci =  make_obj_using_allocator<uses_allocator_and_convertible_arg>(alloc_arg_t(), arg1_t(), arg2_t());
   BOOST_TEST(uaci.allocator_called == true);
   BOOST_TEST(uaci.args_called == 2u);

   ////////////////////////////////////
   //uses_allocator_and_not_convertible_arg
   ////////////////////////////////////
   uses_allocator_and_not_convertible_arg uanci = make_obj_using_allocator<uses_allocator_and_not_convertible_arg>(alloc_arg_t());
   BOOST_TEST(uanci.allocator_called == false);
   BOOST_TEST(uanci.args_called == 0u);

   uanci =  make_obj_using_allocator<uses_allocator_and_not_convertible_arg>(alloc_arg_t(), arg1_t(), arg2_t(), arg3_t());
   BOOST_TEST(uanci.allocator_called == false);
   BOOST_TEST(uanci.args_called == 3u);

   uanci =  make_obj_using_allocator<uses_allocator_and_not_convertible_arg>(alloc_arg_t(), arg1_t(), arg2_t());
   BOOST_TEST(uanci.allocator_called == false);
   BOOST_TEST(uanci.args_called == 2u);

   uanci =  make_obj_using_allocator<uses_allocator_and_not_convertible_arg>(non_alloc_arg_t(), arg1_t(), arg2_t(), arg3_t());
   BOOST_TEST(uanci.allocator_called == false);
   BOOST_TEST(uanci.args_called == 3u);

   uanci =  make_obj_using_allocator<uses_allocator_and_not_convertible_arg>(non_alloc_arg_t(), arg1_t(), arg2_t());
   BOOST_TEST(uanci.allocator_called == false);
   BOOST_TEST(uanci.args_called == 2u);

   ////////////////////////////////////
   //uses_erased_type_allocator
   ////////////////////////////////////
   uses_erased_type_allocator ueta =  make_obj_using_allocator<uses_erased_type_allocator>(alloc_arg_t());
   BOOST_TEST(ueta.allocator_called == true);
   BOOST_TEST(ueta.args_called == 0u);

   ueta =  make_obj_using_allocator<uses_erased_type_allocator>(alloc_arg_t(), arg1_t(), arg2_t(), arg3_t());
   BOOST_TEST(ueta.allocator_called == true);
   BOOST_TEST(ueta.args_called == 3u);

   ueta =  make_obj_using_allocator<uses_erased_type_allocator>(alloc_arg_t(), arg1_t(), arg2_t());
   BOOST_TEST(ueta.allocator_called == true);
   BOOST_TEST(ueta.args_called == 2u);

   ueta =  make_obj_using_allocator<uses_erased_type_allocator>(non_alloc_arg_t(), arg1_t(), arg2_t());
   BOOST_TEST(ueta.allocator_called == false);
   BOOST_TEST(ueta.args_called == 2u);

   ueta =  make_obj_using_allocator<uses_erased_type_allocator>(non_alloc_arg_t(), arg1_t(), arg2_t(), arg3_t());
   BOOST_TEST(ueta.allocator_called == false);
   BOOST_TEST(ueta.args_called == 3u);
}

//Uses an allocator and can not be copied
class move_only_uses_allocator
{
   BOOST_MOVABLE_BUT_NOT_COPYABLE(move_only_uses_allocator)

   public:
   typedef alloc_arg_t allocator_type;
   allocator_type alloc;

   move_only_uses_allocator(allocator_arg_t, allocator_type a)
      : alloc(a)
   {}

   move_only_uses_allocator(BOOST_RV_REF(move_only_uses_allocator) x)
      : alloc(x.alloc)
   {}

   move_only_uses_allocator& operator=(BOOST_RV_REF(move_only_uses_allocator) x)
   {  alloc = x.alloc;  return *this;  }
};

//Uses an allocator and records if it was copied
class copy_detector_uses_allocator
{
   BOOST_COPYABLE_AND_MOVABLE(copy_detector_uses_allocator)

   public:
   typedef alloc_arg_t allocator_type;
   allocator_type alloc;
   bool copied;

   copy_detector_uses_allocator(allocator_arg_t, allocator_type a)
      : alloc(a), copied(false)
   {}

   copy_detector_uses_allocator(const copy_detector_uses_allocator &x)
      : alloc(x.alloc), copied(true)
   {}

   copy_detector_uses_allocator(BOOST_RV_REF(copy_detector_uses_allocator) x)
      : alloc(x.alloc), copied(x.copied)
   {}

   copy_detector_uses_allocator& operator=(BOOST_COPY_ASSIGN_REF(copy_detector_uses_allocator) x)
   {  alloc = x.alloc;  copied = true;  return *this;  }

   copy_detector_uses_allocator& operator=(BOOST_RV_REF(copy_detector_uses_allocator) x)
   {  alloc = x.alloc;  copied = x.copied;  return *this;  }
};

//make_obj_using_allocator moves the constructed object to the result
void test_make_obj_no_copy()
{
   move_only_uses_allocator mo = make_obj_using_allocator<move_only_uses_allocator>(alloc_arg_t(3));
   BOOST_TEST(mo.alloc == 3);

   copy_detector_uses_allocator cd = make_obj_using_allocator<copy_detector_uses_allocator>(alloc_arg_t(5));
   BOOST_TEST(cd.alloc == 5);
   BOOST_TEST(!cd.copied);
}

//Allocator argument for the noexcept tests
struct test_alloc_arg
{};

struct throwing_copy
{
   throwing_copy() {}
   throwing_copy(const throwing_copy &) {}
   #if !defined(BOOST_NO_CXX11_RVALUE_REFERENCES)
   throwing_copy(throwing_copy &&) BOOST_NOEXCEPT {}
   #endif
};

struct uses_allocator_one_arg
{
   typedef test_alloc_arg allocator_type;
   uses_allocator_one_arg() {}
   uses_allocator_one_arg(const uses_allocator_one_arg &) {}
   uses_allocator_one_arg(const uses_allocator_one_arg &, const allocator_type &) {}
};

struct throwing_default
{
   throwing_default() {}
   throwing_default(int, int) BOOST_NOEXCEPT {}
   throwing_default(int, int, int) {}
};

//The traits with the allocator that uses the placement new
template<class T>
struct is_nothrow_zero_args
{
   BOOST_STATIC_CONSTEXPR bool value = dtl::is_nothrow_uses_allocator_construct
      <dtl::allocator_traits_dummy<T>, test_alloc_arg&, T>::value;
};

template<class T, class Arg>
struct is_nothrow_one_arg
{
   BOOST_STATIC_CONSTEXPR bool value = dtl::is_nothrow_uses_allocator_construct
      <dtl::allocator_traits_dummy<T>, test_alloc_arg&, T, Arg>::value;
};

//Default construction, also available without noexcept and variadic templates
void test_is_nothrow_uses_allocator_construct_zero_args()
{
   typedef std::pair<int, int>               std_ints;
   typedef dtl::pair<int, int>               dtl_ints;
   typedef std::pair<int, std_ints>          nested;
   typedef std::pair<int, throwing_default>  std_second_throws;
   typedef dtl::pair<throwing_default, int>  dtl_first_throws;
   typedef std::pair<int, std_second_throws> nested_throws;

   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_zero_args<int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_zero_args<throwing_default>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_zero_args<uses_allocator_one_arg>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_zero_args<std_ints>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_zero_args<dtl_ints>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_zero_args<nested>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_zero_args<std_second_throws>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_zero_args<dtl_first_throws>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_zero_args<nested_throws>::value));
}

//Copy and move construction, also available without noexcept and variadic templates
void test_is_nothrow_uses_allocator_construct_one_arg()
{
   typedef std::pair<int, int>            std_ints;
   typedef dtl::pair<int, int>            dtl_ints;
   typedef std::pair<int, throwing_copy>  std_throw;

   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_one_arg<int, const int &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_one_arg<int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_one_arg<std_ints, std_ints>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_one_arg<dtl_ints, dtl_ints>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_one_arg<throwing_copy, const throwing_copy &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_one_arg<uses_allocator_one_arg, const uses_allocator_one_arg &>::value));
   #if defined(BOOST_NO_CXX11_RVALUE_REFERENCES)
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_one_arg<dtl_ints, boost::rv<dtl_ints> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_one_arg<std_throw, std_throw>::value));
   #else
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_one_arg<std_ints, const std_ints &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_one_arg<std_throw, const std_throw &>::value));
   #endif
}

#if !defined(BOOST_NO_CXX11_NOEXCEPT) && !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

//In these types, the constructors with an allocator and the constructors without it have
//different noexcept, to check that the selected constructor is used.
struct nothrow_with_suffix
{
   typedef test_alloc_arg allocator_type;
   nothrow_with_suffix() {}
   explicit nothrow_with_suffix(const allocator_type &) noexcept {}
   nothrow_with_suffix(nothrow_with_suffix &&) noexcept {}
   nothrow_with_suffix(nothrow_with_suffix &&, const allocator_type &) {}
   nothrow_with_suffix(int, int) {}
   nothrow_with_suffix(int, int, const allocator_type &) noexcept {}
};

struct nothrow_with_prefix
{
   typedef test_alloc_arg allocator_type;
   nothrow_with_prefix() {}
   nothrow_with_prefix(allocator_arg_t, const allocator_type &) noexcept {}
   nothrow_with_prefix(nothrow_with_prefix &&) noexcept {}
   nothrow_with_prefix(allocator_arg_t, const allocator_type &, nothrow_with_prefix &&) {}
   nothrow_with_prefix(int) {}
   nothrow_with_prefix(allocator_arg_t, const allocator_type &, int) noexcept {}
};

//Allocators with a construct function that does not depend on the constructor of the object
template<class T, bool Nothrow>
struct construct_allocator
{
   typedef T value_type;
   T *allocate(std::size_t);
   void deallocate(T *, std::size_t);
   template<class U, class ...Args>
   void construct(U *, Args&&...) noexcept(Nothrow);
};

//The trait with the allocator that uses the placement new
template<class T, class ...Args>
struct is_nothrow_uses_allocator
{
   static const bool value = dtl::is_nothrow_uses_allocator_construct
      <dtl::allocator_traits_dummy<T>, test_alloc_arg&, T, Args...>::value;
};

void test_is_nothrow_uses_allocator_construct()
{
   //No uses-allocator construction
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<int, const int &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<throwing_copy, throwing_copy>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<throwing_copy, const throwing_copy &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<throwing_default>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<throwing_default, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<throwing_default, int, int, int>::value));

   //Allocator-extended constructors
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<nothrow_with_suffix>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<nothrow_with_suffix, nothrow_with_suffix>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<nothrow_with_suffix, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<nothrow_with_prefix>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<nothrow_with_prefix, nothrow_with_prefix>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<nothrow_with_prefix, int>::value));

   //Pairs: each member is checked
   typedef std::pair<int, int>                  std_ints;
   typedef std::pair<int, nothrow_with_suffix>  std_uses;
   typedef dtl::pair<int, nothrow_with_suffix>  dtl_uses;
   typedef std::pair<int, std_uses>             nested;
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<std_ints>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<std_ints, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<std_uses>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<std_uses, std_uses>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<std_uses, try_emplace_t, int, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<dtl_uses>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<dtl_uses, dtl_uses>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<nested>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<nested, nested>::value));

   //Pairs from a pair: the members have the reference and const of the source
   typedef std::pair<int, throwing_copy>        std_throw;
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<std_throw, std_throw>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<std_throw, std_throw &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<std_throw, const std_throw &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<std_throw, const std_throw>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uses_allocator<std_ints, const std_ints>::value));
   //An argument that is not a pair is not checked
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uses_allocator<std_ints, int>::value));

   //The construct function of the allocator that constructs the object is used
   BOOST_CONTAINER_STATIC_ASSERT((dtl::is_nothrow_uses_allocator_construct
      <construct_allocator<throwing_default, true>, test_alloc_arg&, throwing_default>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!dtl::is_nothrow_uses_allocator_construct
      <construct_allocator<int, false>, test_alloc_arg&, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!dtl::is_nothrow_uses_allocator_construct
      <construct_allocator<nothrow_with_suffix, false>, test_alloc_arg&, nothrow_with_suffix>::value));
}

//The noexcept of the function
template<class T, class ...Args>
struct is_nothrow_uninitialized_construct
{
   static const bool value = noexcept(uninitialized_construct_using_allocator
      ((T*)0, boost::move_detail::declval<test_alloc_arg&>(), boost::move_detail::declval<Args>()...));
};

void test_uninitialized_construct_noexcept()
{
   //No uses-allocator construction
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uninitialized_construct<int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uninitialized_construct<throwing_copy, throwing_copy>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uninitialized_construct<throwing_copy, const throwing_copy &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uninitialized_construct<throwing_default>::value));

   //Allocator-extended constructors
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uninitialized_construct<nothrow_with_suffix, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uninitialized_construct<nothrow_with_suffix, nothrow_with_suffix>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uninitialized_construct<nothrow_with_prefix, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uninitialized_construct<nothrow_with_prefix, nothrow_with_prefix>::value));

   //Pairs
   typedef std::pair<int, nothrow_with_suffix> std_uses;
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_uninitialized_construct<std_uses>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_uninitialized_construct<std_uses, std_uses>::value));
}

#endif

int main()
{
   //test_uninitialized_construct();
   test_make_obj();
   test_make_obj_no_copy();
   test_is_nothrow_uses_allocator_construct_one_arg();
   #if !defined(BOOST_NO_CXX11_NOEXCEPT) && !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)
   test_is_nothrow_uses_allocator_construct();
   test_uninitialized_construct_noexcept();
   #endif
   test_is_nothrow_uses_allocator_construct_zero_args();
   return boost::report_errors();
}
