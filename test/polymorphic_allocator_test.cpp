//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2015-2015. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#include <boost/container/pmr/polymorphic_allocator.hpp>
#include <boost/container/pmr/global_resource.hpp>
#include <boost/container/vector.hpp>
#include "lightweight_test.hpp"
#include "allocator_test.hpp"

#include "derived_from_memory_resource.hpp"
#include "propagation_test_allocator.hpp"

using namespace boost::container::pmr;
using namespace boost::container;

void test_default_constructor()
{
   polymorphic_allocator<int> a;
   BOOST_TEST(a.resource() == get_default_resource());
}

void test_resource_constructor()
{
   derived_from_memory_resource d;
   polymorphic_allocator<int> b(&d);
   BOOST_TEST(&d == b.resource());
}

void test_copy_constructor()
{
   derived_from_memory_resource d;
   polymorphic_allocator<int> b(&d);
   polymorphic_allocator<int> c(b);
   BOOST_TEST(b.resource() == c.resource());
}

void test_copy_assignment()
{
   derived_from_memory_resource d;
   polymorphic_allocator<int> b(&d);
   polymorphic_allocator<int> c;
   BOOST_TEST(c.resource() == get_default_resource());
   c = b;
   BOOST_TEST(c.resource() == b.resource());
}

void test_allocate()
{
   int dummy;
   derived_from_memory_resource d;
   polymorphic_allocator<int> p(&d);
   d.reset();
   d.do_allocate_return = &dummy;
   int *const ptr = p.allocate(2);
   BOOST_TEST(d.do_allocate_called == true);
   BOOST_TEST(d.do_allocate_return == &dummy);
   //It shall allocate 2*sizeof(int), alignment_of<int>
   BOOST_TEST(d.do_allocate_bytes == 2*sizeof(int));
   BOOST_TEST(d.do_allocate_alignment == dtl::alignment_of<int>::value);
   p.deallocate(ptr, 2);   //To make [[nodiscard]] happy
}

//n * sizeof(T) overflows: throw bad_alloc and do not call the resource
void test_allocate_overflow()
{
   #ifndef BOOST_NO_EXCEPTIONS
   derived_from_memory_resource d;
   polymorphic_allocator<long long> p(&d);
   d.reset();
   const std::size_t max_n = std::size_t(-1)/sizeof(long long);
   BOOST_TEST_THROWS((void)p.allocate(max_n + 1u), boost::container::bad_alloc_t);
   BOOST_TEST_THROWS((void)p.allocate(std::size_t(-1)), boost::container::bad_alloc_t);
   BOOST_TEST(d.do_allocate_called == false);
   //The biggest n that does not overflow is passed to the resource
   long long dummy;
   d.do_allocate_return = &dummy;
   long long *const ptr = p.allocate(max_n);
   BOOST_TEST(d.do_allocate_called == true);
   BOOST_TEST(d.do_allocate_bytes == max_n*sizeof(long long));
   p.deallocate(ptr, max_n);
   #endif
}

void test_deallocate()
{
   int dummy;
   derived_from_memory_resource d;
   polymorphic_allocator<int> p(&d);
   d.reset();
   p.deallocate(&dummy, 3);
   BOOST_TEST(d.do_deallocate_called == true);
   //It shall deallocate 2*sizeof(int), alignment_of<int>
   BOOST_TEST(d.do_deallocate_p == &dummy);
   BOOST_TEST(d.do_deallocate_bytes == 3*sizeof(int));
   BOOST_TEST(d.do_deallocate_alignment == dtl::alignment_of<int>::value);
}

void test_construct()
{
   //0 arg
   {
      typedef allocator_argument_tester<NotUsesAllocator, 0> value_type;
      value_type value;
      value.~value_type();
      polymorphic_allocator<int> pa;
      pa.construct(&value);
      BOOST_TEST(value.construction_type == NotUsesAllocator);
      BOOST_TEST(value.value == 0);
      value.~value_type();
   }
   {
      typedef allocator_argument_tester<ErasedTypePrefix, 0> value_type;
      value_type value;
      value.~value_type();
      polymorphic_allocator<int> pa;
      pa.construct(&value);
      BOOST_TEST(value.construction_type == ConstructiblePrefix);
      BOOST_TEST(value.value == 0);
      value.~value_type();
   }
   {
      typedef allocator_argument_tester<ErasedTypeSuffix, 0> value_type;
      value_type value;
      value.~value_type();
      polymorphic_allocator<int> pa;
      pa.construct(&value);
      BOOST_TEST(value.construction_type == ConstructibleSuffix);
      BOOST_TEST(value.value == 0);
      value.~value_type();
   }
   //1 arg
   {
      typedef allocator_argument_tester<NotUsesAllocator, 0> value_type;
      value_type value;
      value.~value_type();
      polymorphic_allocator<int> pa;
      pa.construct(&value, 2);
      BOOST_TEST(value.construction_type == NotUsesAllocator);
      BOOST_TEST(value.value == 2);
      value.~value_type();
   }
   {
      typedef allocator_argument_tester<ErasedTypePrefix, 0> value_type;
      value_type value;
      value.~value_type();
      polymorphic_allocator<int> pa;
      pa.construct(&value, 3);
      BOOST_TEST(value.construction_type == ConstructiblePrefix);
      BOOST_TEST(value.value == 3);
      value.~value_type();
   }
   {
      typedef allocator_argument_tester<ErasedTypeSuffix, 0> value_type;
      value_type value;
      value.~value_type();
      polymorphic_allocator<int> pa;
      pa.construct(&value, 4);
      BOOST_TEST(value.construction_type == ConstructibleSuffix);
      BOOST_TEST(value.value == 4);
      value.~value_type();
   }
}

struct char_holder
{
   char m_char;
   ~char_holder()
   {  destructor_called = true;  }
   static bool destructor_called;
};

bool char_holder::destructor_called = false;

void test_destroy()
{
   char_holder ch;
   polymorphic_allocator<int> p;
   BOOST_TEST(char_holder::destructor_called == false);
   //polymorphic_allocator has no destroy member (LWG 3036): allocator_traits calls the destructor
   allocator_traits< polymorphic_allocator<int> >::destroy(p, &ch);
   BOOST_TEST(char_holder::destructor_called == true);
}

void test_select_on_container_copy_construction()
{
   //select_on_container_copy_construction shall return
   //a default constructed polymorphic_allocator
   //which uses the default resource.
   derived_from_memory_resource d;
   polymorphic_allocator<int> p(&d);
   BOOST_TEST(get_default_resource() == p.select_on_container_copy_construction().resource());
}

void test_resource()
{
   derived_from_memory_resource d;
   polymorphic_allocator<int> p(&d);
   BOOST_TEST(&d == p.resource());
}

#if !defined(BOOST_NO_CXX11_NOEXCEPT) && !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

struct throwing_copy
{
   throwing_copy() {}
   throwing_copy(const throwing_copy &) {}
   throwing_copy(throwing_copy &&) noexcept {}
};

//The constructors with an allocator and the constructors without it have different noexcept,
//to check that the selected constructor is used.
struct uses_suffix
{
   typedef polymorphic_allocator<char> allocator_type;
   uses_suffix() {}
   explicit uses_suffix(const allocator_type &) noexcept {}
   uses_suffix(uses_suffix &&) noexcept {}
   uses_suffix(uses_suffix &&, const allocator_type &) {}
   uses_suffix(int, int) {}
   uses_suffix(int, int, const allocator_type &) noexcept {}
};

struct uses_prefix
{
   typedef polymorphic_allocator<char> allocator_type;
   uses_prefix() {}
   uses_prefix(allocator_arg_t, const allocator_type &) noexcept {}
   uses_prefix(uses_prefix &&) noexcept {}
   uses_prefix(allocator_arg_t, const allocator_type &, uses_prefix &&) {}
   uses_prefix(int) {}
   uses_prefix(allocator_arg_t, const allocator_type &, int) noexcept {}
};

struct throwing_default
{
   throwing_default() {}
   throwing_default(int, int) noexcept {}
   throwing_default(int, int, int) {}
};

template<class T, class ...Args>
struct is_nothrow_construct
{
   static const bool value = noexcept
      (boost::move_detail::declval<polymorphic_allocator<T>&>().construct((T*)0, boost::move_detail::declval<Args>()...));
};

void test_construct_noexcept()
{
   //No uses-allocator construction
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<int, const int &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<throwing_copy, throwing_copy>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<throwing_copy, const throwing_copy &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<throwing_default>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<throwing_default, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<throwing_default, int, int, int>::value));

   //Allocator-extended constructors
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<uses_suffix>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<uses_suffix, uses_suffix>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<uses_suffix, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<uses_prefix>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<uses_prefix, uses_prefix>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<uses_prefix, int>::value));

   //A container: only the default construction does not throw
   typedef vector<int, polymorphic_allocator<int> > pmr_vector;
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<pmr_vector>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<pmr_vector, pmr_vector>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<pmr_vector, const pmr_vector &>::value));

   //Pairs
   typedef std::pair<int, int>           std_ints;
   typedef std::pair<int, uses_suffix>   std_uses;
   typedef dtl::pair<int, int>           dtl_ints;
   typedef dtl::pair<int, uses_suffix>   dtl_uses;
   typedef std::pair<int, std_uses>      nested;
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<std_ints>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<std_ints, std_ints>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<std_ints, std_ints &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<std_ints, const std_ints &>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<std_ints, dtl_ints>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<std_ints, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<std_uses>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<std_uses, std_uses>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<std_uses, int, uses_suffix>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<std_uses, try_emplace_t, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<std_uses, try_emplace_t, int, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<std_uses, try_emplace_t, int, uses_suffix>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<dtl_ints, dtl_ints>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<dtl_uses, dtl_uses>::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_nothrow_construct<nested>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_construct<nested, nested>::value));
}

#endif

int main()
{
   test_default_constructor();
   test_resource_constructor();
   test_copy_constructor();
   test_copy_assignment();
   test_allocate();
   test_allocate_overflow();
   test_deallocate();
   test_construct();
   test_destroy();
   test_select_on_container_copy_construction();
   test_resource();
   BOOST_TEST((test::test_rebound_comparison< polymorphic_allocator<int>, polymorphic_allocator<long> >()));
   BOOST_TEST((test::test_rebound_comparison< polymorphic_allocator<int>, polymorphic_allocator<void> >()));
   #if !defined(BOOST_NO_CXX11_NOEXCEPT) && !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)
   test_construct_noexcept();
   #endif
   return ::boost::report_errors();
}
