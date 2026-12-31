//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2011-2013. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
// the tests trigger deprecation warnings when compiled with msvc in C++17 mode
#if defined(_MSVC_LANG) && _MSVC_LANG > 201402
// warning STL4009: std::allocator<void> is deprecated in C++17
# define _SILENCE_CXX17_ALLOCATOR_VOID_DEPRECATION_WARNING
#endif

#include <cstddef>
#include <boost/container/allocator_traits.hpp>
#include <boost/container/new_allocator.hpp>
#include <boost/container/vector.hpp>
#include <boost/container/detail/type_traits.hpp>
#include <boost/container/detail/function_detector.hpp>
#include <boost/container/detail/pair.hpp>
#include <boost/move/utility_core.hpp>
#include <memory>
#include <new>
#if defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)
#include <boost/move/detail/fwd_macros.hpp>
#endif
#include "dummy_test_allocator.hpp"
#include "lightweight_test.hpp"

template<class T>
class SimpleAllocator
{
   public:
   bool allocate_called_;
   bool deallocate_called_;

   typedef boost::container::dtl::
      true_type                                 is_always_equal;

   typedef T value_type;

   template <class U>
   SimpleAllocator(SimpleAllocator<U>)
      : allocate_called_(false)
      , deallocate_called_(false)
   {}

   SimpleAllocator()
      : allocate_called_(false)
      , deallocate_called_(false)
   {}

   T* allocate(std::size_t)
   {  allocate_called_ = true; return 0;  }

   void deallocate(T*, std::size_t)
   {  deallocate_called_ = true;  }

   bool allocate_called() const
   {  return allocate_called_;  }

   bool deallocate_called() const
   {  return deallocate_called_;  }

   friend bool operator==(const SimpleAllocator &, const SimpleAllocator &)
   {  return true;  }

   friend bool operator!=(const SimpleAllocator &, const SimpleAllocator &)
   {  return false;  }
};

template<class T>
class SimpleSmartPtr
{
   void unspecified_bool_type_func() const {}
   typedef void (SimpleSmartPtr::*unspecified_bool_type)() const;

   public:

   typedef T* pointer;

   explicit SimpleSmartPtr(pointer p = 0)
    : ptr_(p)
   {}

   SimpleSmartPtr(const SimpleSmartPtr &c)
   {  this->ptr_ = c.ptr_; }

   SimpleSmartPtr & operator=(const SimpleSmartPtr &c)
   {  this->ptr_ = c.ptr_; }

   operator unspecified_bool_type() const
   {  return ptr_? &SimpleSmartPtr::unspecified_bool_type_func : 0;   }

   private:
   T *ptr_;
};

template<class T>
class ComplexAllocator
{
   public:
   bool allocate_called_;
   bool deallocate_called_;
   bool allocate_hint_called_;
   bool destroy_called_;
   mutable bool max_size_called_;
   mutable bool select_on_container_copy_construction_called_;
   bool construct_called_;
   mutable bool storage_is_unpropagable_;

   typedef T value_type;
   typedef SimpleSmartPtr<T>                    pointer;
   typedef SimpleSmartPtr<const T>              const_pointer;
   typedef typename ::boost::container::
      dtl::unvoid_ref<T>::type     reference;
   typedef typename ::boost::container::
      dtl::unvoid_ref<const T>::type     const_reference;
   typedef SimpleSmartPtr<void>                 void_pointer;
   typedef SimpleSmartPtr<const void>           const_void_pointer;
   typedef signed short                         difference_type;
   typedef unsigned short                       size_type;
   typedef boost::container::dtl::
      true_type                                 propagate_on_container_copy_assignment;
   typedef boost::container::dtl::
      true_type                                 propagate_on_container_move_assignment;
   typedef boost::container::dtl::
      true_type                                 propagate_on_container_swap;
   typedef boost::container::dtl::
      true_type                                 is_partially_propagable;

   ComplexAllocator()
      : allocate_called_(false)
      , deallocate_called_(false)
      , allocate_hint_called_(false)
      , destroy_called_(false)
      , max_size_called_(false)
      , select_on_container_copy_construction_called_(false)
      , construct_called_(false)
   {}

   pointer allocate(size_type)
   {  allocate_called_ = true; return pointer();  }

   void deallocate(pointer, size_type)
   {  deallocate_called_ = true;  }

   //optional
   ComplexAllocator select_on_container_copy_construction() const
   {  select_on_container_copy_construction_called_ = true; return *this;  }

   pointer allocate(size_type n, const const_void_pointer &)
   {  allocate_hint_called_ = true; return allocate(n);  }

   template<class U>
   void destroy(U*)
   {  destroy_called_ = true;  }

   size_type max_size() const
   {  max_size_called_ = true; return size_type(size_type(0)-1);  }

   #if defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

   #define BOOST_CONTAINER_COMPLEXALLOCATOR_CONSTRUCT_IMPL(N)\
   \
   template< class U BOOST_MOVE_I##N BOOST_MOVE_CLASS##N > \
   void construct(U *p BOOST_MOVE_I##N BOOST_MOVE_UREF##N) \
   {  construct_called_ = true;  ::new(p) U ( BOOST_MOVE_FWD##N ); }\
   //
   BOOST_MOVE_ITERATE_0TO9(BOOST_CONTAINER_COMPLEXALLOCATOR_CONSTRUCT_IMPL)
   #undef BOOST_CONTAINER_COMPLEXALLOCATOR_CONSTRUCT_IMPL
   #else

   template< class U, class ...Args>
   void construct(U *p, BOOST_FWD_REF(Args) ...args)
   {  construct_called_ = true;  ::new(p) U( ::boost::forward<Args>(args)...); }

   #endif

   template<class U>
   void construct(U *p, boost::container::default_init_t)
   {  construct_called_ = true;  ::new(p)U;   }

   bool storage_is_unpropagable(pointer p) const
   {  storage_is_unpropagable_ = true; return !p;  }

   //getters
   bool allocate_called() const
   {  return allocate_called_;  }

   bool deallocate_called() const
   {  return deallocate_called_;  }

   bool allocate_hint_called() const
   {  return allocate_hint_called_;  }

   bool destroy_called() const
   {  return destroy_called_;  }

   bool max_size_called() const
   {  return max_size_called_;  }

   bool select_on_container_copy_construction_called() const
   {  return select_on_container_copy_construction_called_;  }

   bool construct_called() const
   {  return construct_called_;  }

   bool storage_is_unpropagable_called() const
   {  return storage_is_unpropagable_;  }
};

class copymovable
{
   BOOST_COPYABLE_AND_MOVABLE(copymovable)

   public:

   bool copymoveconstructed_;
   bool moved_;

   copymovable(int, int, int)
      : copymoveconstructed_(false), moved_(false)
   {}

   copymovable()
      : copymoveconstructed_(false), moved_(false)
   {}

   copymovable(const copymovable &)
      : copymoveconstructed_(true), moved_(false)
   {}

   copymovable(BOOST_RV_REF(copymovable))
      : copymoveconstructed_(true), moved_(true)
   {}

   copymovable & operator=(BOOST_COPY_ASSIGN_REF(copymovable) ){ return *this; }
   copymovable & operator=(BOOST_RV_REF(copymovable) ){ return *this; }

   bool copymoveconstructed() const
   {  return copymoveconstructed_;  }

   bool moved() const
   {  return moved_;  }
};

//'default_init' must leave the storage uninitialized, unlike 'value_init' which
//zero-initializes it. Observing "left as-is" means reading the bytes written before
//construct(); but construct() ends the previous object's lifetime, so that read is of an
//indeterminate value and a modern optimizer may legally drop the prior store
//and fold the read to anything. Routing the pre-store and the post-read through volatile
//glvalues prevents the store from being elided and forces a real memory load, so the test
//observes the actual (untouched) bytes.
inline void test_volatile_store(int &i, int v){ *static_cast<volatile int *>(&i) = v; }
inline int  test_volatile_load (int &i){ return *static_cast<volatile int *>(&i); }

void test_void_allocator()
{
   boost::container::allocator_traits<std::allocator<void>   > stdtraits; (void)stdtraits;
   boost::container::allocator_traits<SimpleAllocator<void>  > simtraits; (void)simtraits;
   boost::container::allocator_traits<ComplexAllocator<void> > comtraits; (void)comtraits;
}

void test_real_allocator_void_value_type()
{
   using namespace boost::container;
   using namespace boost::container::dtl;

   BOOST_CONTAINER_STATIC_ASSERT((is_same<real_allocator<int, void>::type, new_allocator<int> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_same<real_allocator<int, SimpleAllocator<int> >::type, SimpleAllocator<int> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_same<real_allocator<int, SimpleAllocator<void> >::type, SimpleAllocator<int> >::value));
   BOOST_CONTAINER_STATIC_ASSERT((is_same<real_allocator<int, ComplexAllocator<void> >::type, ComplexAllocator<int> >::value));

   typedef vector<int, test::simple_allocator<void> > vector_t;
   BOOST_CONTAINER_STATIC_ASSERT((is_same<vector_t::allocator_type, test::simple_allocator<int> >::value));

   test::simple_allocator<void> a;
   vector_t v(a);
   v.push_back(1);
   v.push_back(2);
   BOOST_TEST(v.size() == 2u);
   BOOST_TEST(v[0] == 1);
   BOOST_TEST(v[1] == 2);
}

//An allocator with a noexcept destroy member that does not run the destructor
template<class T>
class NothrowDestroyAllocator
   : public SimpleAllocator<T>
{
   public:
   bool destroy_called_;

   NothrowDestroyAllocator()
      : destroy_called_(false)
   {}

   template <class U>
   NothrowDestroyAllocator(NothrowDestroyAllocator<U>)
      : destroy_called_(false)
   {}

   template<class U>
   void destroy(U*) BOOST_NOEXCEPT_OR_NOTHROW
   {  destroy_called_ = true;  }
};

//allocator_traits::destroy calls a.destroy(p) if the allocator has that member and
//p->~T() otherwise. It is always noexcept.
void test_destroy_dispatch()
{
   typedef boost::container::allocator_traits< SimpleAllocator<int> >          no_member_traits;
   typedef boost::container::allocator_traits< ComplexAllocator<int> >         member_traits;
   typedef boost::container::allocator_traits< NothrowDestroyAllocator<int> >  nothrow_member_traits;
   #if !defined(BOOST_NO_CXX11_NOEXCEPT)
   using boost::move_detail::declval;
   BOOST_CONTAINER_STATIC_ASSERT((  noexcept(no_member_traits::destroy(declval<SimpleAllocator<int>&>(), declval<int*>())) ));
   BOOST_CONTAINER_STATIC_ASSERT((  noexcept(member_traits::destroy(declval<ComplexAllocator<int>&>(), declval<int*>())) ));
   BOOST_CONTAINER_STATIC_ASSERT((  noexcept(nothrow_member_traits::destroy(declval<NothrowDestroyAllocator<int>&>(), declval<int*>())) ));
   #endif
   int i = 0;
   SimpleAllocator<int> a;
   no_member_traits::destroy(a, &i);
   NothrowDestroyAllocator<int> na;
   nothrow_member_traits::destroy(na, &i);
   BOOST_TEST(na.destroy_called_);
   (void)sizeof(member_traits);
}

//The destructor is not noexcept, but it does not throw
struct throwing_dtor
{
   static unsigned destructor_calls;

   ~throwing_dtor() BOOST_NOEXCEPT_IF(false)
   {  ++destructor_calls;  }
};

unsigned throwing_dtor::destructor_calls = 0u;

//destroy is noexcept also if the destructor of T is not noexcept. With a destroy
//member, the destructor is not called by allocator_traits.
void test_destroy_throwing_destructor()
{
   typedef boost::container::allocator_traits< SimpleAllocator<throwing_dtor> >          no_member_traits;
   typedef boost::container::allocator_traits< NothrowDestroyAllocator<throwing_dtor> >  nothrow_member_traits;
   #if !defined(BOOST_NO_CXX11_NOEXCEPT)
   using boost::move_detail::declval;
   BOOST_CONTAINER_STATIC_ASSERT(( noexcept(no_member_traits::destroy(declval<SimpleAllocator<throwing_dtor>&>(), declval<throwing_dtor*>())) ));
   BOOST_CONTAINER_STATIC_ASSERT(( noexcept(nothrow_member_traits::destroy(declval<NothrowDestroyAllocator<throwing_dtor>&>(), declval<throwing_dtor*>())) ));
   #endif

   union storage_t {  char c[sizeof(throwing_dtor)]; double d;  } storage;
   throwing_dtor *const p = ::new(static_cast<void*>(&storage)) throwing_dtor;
   throwing_dtor::destructor_calls = 0u;
   NothrowDestroyAllocator<throwing_dtor> na;
   nothrow_member_traits::destroy(na, p);
   BOOST_TEST(na.destroy_called_);
   BOOST_TEST(throwing_dtor::destructor_calls == 0u);
   SimpleAllocator<throwing_dtor> a;
   no_member_traits::destroy(a, p);
   BOOST_TEST(throwing_dtor::destructor_calls == 1u);
}

//max_size and select_on_container_copy_construction are inherited from a
//base class, and max_size does not return size_type
template<class Derived>
struct inherited_members_base
{
   unsigned max_size() const
   {  return 77u;  }

   Derived select_on_container_copy_construction() const
   {  return Derived(-1);  }
};

template<class T>
class InheritedMembersAllocator
   : public inherited_members_base< InheritedMembersAllocator<T> >
{
   public:
   typedef T value_type;

   explicit InheritedMembersAllocator(int id_) : id(id_) {}

   T* allocate(std::size_t n)
   {  return static_cast<T*>(::operator new(n*sizeof(T)));  }

   void deallocate(T* p, std::size_t)
   {  ::operator delete(p);  }

   int id;
};

void test_inherited_members()
{
   typedef boost::container::allocator_traits< InheritedMembersAllocator<int> > traits;
   const InheritedMembersAllocator<int> a(5);
   BOOST_TEST_EQ(traits::max_size(a), 77u);
   BOOST_TEST_EQ(traits::select_on_container_copy_construction(a).id, -1);
}

//An allocator with an unconstrained construct that does not know default_init_t
template<class T>
class UnconstrainedConstructAllocator
{
   public:
   typedef T value_type;

   UnconstrainedConstructAllocator() {}

   template<class U>
   UnconstrainedConstructAllocator(const UnconstrainedConstructAllocator<U> &) {}

   T* allocate(std::size_t n)
   {  return static_cast<T*>(::operator new(n*sizeof(T)));  }

   void deallocate(T* p, std::size_t)
   {  ::operator delete(p);  }

   template<class U>
   void construct(U *p)
   {  ::new((void*)p) U();  ++construct_calls;  }

   template<class U, class A0>
   void construct(U *p, const A0 &a0)
   {  ::new((void*)p) U(a0);  ++construct_calls;  }

   static unsigned construct_calls;
};

template<class T>
unsigned UnconstrainedConstructAllocator<T>::construct_calls = 0u;

template<class T, class U>
bool operator==(const UnconstrainedConstructAllocator<T> &, const UnconstrainedConstructAllocator<U> &)
{  return true;  }

template<class T, class U>
bool operator!=(const UnconstrainedConstructAllocator<T> &, const UnconstrainedConstructAllocator<U> &)
{  return false;  }

//Can be built from any argument, as std::any
struct constructible_from_any
{
   constructible_from_any() : from_arg(false) {}

   template<class X>
   explicit constructible_from_any(const X &) : from_arg(true) {}

   bool from_arg;
};

//A type with an implicit default constructor that is not trivial: 'i' is not
//initialized by the constructor
struct implicit_default_ctor
{
   int i;
   copymovable c;
};

//default_init_t is not passed to an allocator construct that does not know it.
//With an allocator without construct(p), the object is default-initialized.
//With an allocator that has construct(p), the allocator constructs the object.
void test_default_init_construct()
{
   using namespace boost::container;
   {
      typedef UnconstrainedConstructAllocator<int> alloc_t;
      typedef allocator_traits<alloc_t> traits;
      alloc_t a;
      int i;
      traits::construct(a, &i, default_init);
      vector<int, alloc_t> v(10u, default_init);
      BOOST_TEST_EQ(v.size(), 10u);
   }
   {
      typedef UnconstrainedConstructAllocator<constructible_from_any> alloc_t;
      typedef allocator_traits<alloc_t> traits;
      alloc_t a;
      boost::move_detail::aligned_storage<sizeof(constructible_from_any)>::type storage;
      constructible_from_any *const p = reinterpret_cast<constructible_from_any*>(&storage);
      alloc_t::construct_calls = 0u;
      traits::construct(a, p, default_init);
      BOOST_TEST(!p->from_arg);
      //A non-trivial type is built by the allocator
      BOOST_TEST_EQ(alloc_t::construct_calls, 1u);
      vector<constructible_from_any, alloc_t> v(3u, default_init);
      BOOST_TEST_EQ(v.size(), 3u);
      BOOST_TEST(!v[0].from_arg && !v[1].from_arg && !v[2].from_arg);
   }
   #if defined(__GNUC__)
   #pragma GCC diagnostic push
   #pragma GCC diagnostic ignored "-Wuninitialized"
   #if defined(BOOST_GCC) && (BOOST_GCC >= 40700)
   #pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
   #endif
   #endif
   {
      typedef SimpleAllocator<implicit_default_ctor> SAlloc;
      typedef boost::container::allocator_traits<SAlloc> SAllocTraits;
      SAlloc s_alloc;
      implicit_default_ctor o;
      o.i = 0;
      test_volatile_store(o.i, 7);
      SAllocTraits::destroy(s_alloc, &o);
      SAllocTraits::construct(s_alloc, &o, boost::container::default_init);
      BOOST_TEST(test_volatile_load(o.i) == 7);
   }
   {
      typedef ComplexAllocator<implicit_default_ctor> CAlloc;
      typedef boost::container::allocator_traits<CAlloc> CAllocTraits;
      CAlloc c_alloc;
      implicit_default_ctor o;
      CAllocTraits::destroy(c_alloc, &o);
      CAllocTraits::construct(c_alloc, &o, boost::container::default_init);
      BOOST_TEST(c_alloc.construct_called());
   }
   #if defined(__GNUC__)
   #pragma GCC diagnostic pop
   #endif
}

struct pointee_class {};

//destroy must compile and be noexcept when the value type is a pointer (a pseudo-destructor call),
//as in the index of stable_vector, a vector of node pointers.
void test_destroy_pointer_value_type()
{
   typedef pointee_class* ptr_t;
   typedef boost::container::allocator_traits< SimpleAllocator<ptr_t> >          no_member_traits;
   typedef boost::container::allocator_traits< NothrowDestroyAllocator<ptr_t> >  nothrow_member_traits;
   #if !defined(BOOST_NO_CXX11_NOEXCEPT)
   using boost::move_detail::declval;
   BOOST_CONTAINER_STATIC_ASSERT(( noexcept(no_member_traits::destroy(declval<SimpleAllocator<ptr_t>&>(), declval<ptr_t*>())) ));
   BOOST_CONTAINER_STATIC_ASSERT(( noexcept(nothrow_member_traits::destroy(declval<NothrowDestroyAllocator<ptr_t>&>(), declval<ptr_t*>())) ));
   #endif
   pointee_class obj;
   //destroy ends the lifetime of the pointer object and its value can not be
   //read after it (GCC warns), so use different pointer objects
   ptr_t destroyed_p = &obj;
   SimpleAllocator<ptr_t> a;
   no_member_traits::destroy(a, &destroyed_p);
   ptr_t nothrow_destroyed_p = &obj;
   NothrowDestroyAllocator<ptr_t> na;
   nothrow_member_traits::destroy(na, &nothrow_destroyed_p);
   BOOST_TEST(na.destroy_called_);
   {
      const ptr_t p = &obj;
      boost::container::vector<ptr_t> v(3u, p);
      v.erase(v.begin());
      v.pop_back();
      BOOST_TEST_EQ(v.size(), 1u);
      BOOST_TEST(v[0] == p);
   }
}

//deallocate cannot throw, also if the deallocate member of the allocator is not noexcept
void test_deallocate_noexcept()
{
   #if !defined(BOOST_NO_CXX11_NOEXCEPT)
   using boost::move_detail::declval;
   typedef boost::container::allocator_traits< SimpleAllocator<int> >   simple_traits;
   BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(declval<SimpleAllocator<int>&>().deallocate(declval<int*>(), 1u)) ));
   BOOST_CONTAINER_STATIC_ASSERT(( noexcept(simple_traits::deallocate(declval<SimpleAllocator<int>&>(), declval<int*>(), 1u)) ));
   #endif
}

#if !defined(BOOST_NO_CXX11_NOEXCEPT) && !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)

//The construct function has its own noexcept, different from the constructors
template<class T>
class NoexceptConstructAllocator
{
   public:
   typedef T value_type;
   T *allocate(std::size_t);
   void deallocate(T *, std::size_t);

   template<class U>
   void construct(U *) noexcept;
   template<class U>
   void construct(U *, int);
};

struct throwing_ctor
{
   throwing_ctor();
   throwing_ctor(int);
   throwing_ctor(int, int) noexcept;
};

template<class Allocator, class T, class ...Args>
struct is_nothrow_traits_construct
{
   static const bool value = noexcept(boost::container::allocator_traits<Allocator>::construct
      (boost::move_detail::declval<Allocator&>(), (T*)0, boost::move_detail::declval<Args>()...));
};

void test_construct_noexcept()
{
   using boost::container::try_emplace_t;
   typedef std::pair<int, throwing_ctor>              std_pair_t;
   typedef boost::container::dtl::pair<int, throwing_ctor>  dtl_pair_t;
   typedef std::pair<int, int>                        ints_t;
   //The allocator does not have construct: the constructor is checked
   typedef SimpleAllocator<int> simple_t;
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_traits_construct<simple_t, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_traits_construct<simple_t, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_traits_construct<simple_t, throwing_ctor>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_traits_construct<simple_t, throwing_ctor, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_traits_construct<simple_t, throwing_ctor, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_traits_construct<simple_t, ints_t>::value));
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_traits_construct<simple_t, ints_t, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_traits_construct<simple_t, ints_t, ints_t>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_traits_construct<simple_t, std_pair_t>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_traits_construct<simple_t, std_pair_t, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_traits_construct<simple_t, std_pair_t, try_emplace_t, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_traits_construct<simple_t, std_pair_t, try_emplace_t, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_traits_construct<simple_t, std_pair_t, try_emplace_t, int, int, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_traits_construct<simple_t, dtl_pair_t, try_emplace_t, int, int, int>::value));

   //The noexcept of the construct function is used, not the noexcept of the constructor
   typedef NoexceptConstructAllocator<int> noexcept_t;
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_traits_construct<noexcept_t, throwing_ctor>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_traits_construct<noexcept_t, int, int>::value));
   //construct can not be called with these arguments: the constructor is checked
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_traits_construct<noexcept_t, throwing_ctor, int, int>::value));
}

#endif

//Default construction, also available without noexcept and variadic templates
void test_is_nothrow_allocator_construct_zero_args()
{
   using boost::container::dtl::is_nothrow_allocator_construct;
   typedef std::pair<int, int>                                    std_ints;
   typedef boost::container::dtl::pair<int, int>                  dtl_ints;
   typedef std::pair<int, constructible_from_any>                 std_second_throws;
   typedef boost::container::dtl::pair<constructible_from_any, int>  dtl_first_throws;
   //The allocator does not have construct: the constructor is checked
   typedef SimpleAllocator<int> simple_t;
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_allocator_construct<simple_t, int>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_allocator_construct<simple_t, constructible_from_any>::value));
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_allocator_construct<simple_t, std_ints>::value));
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_allocator_construct<simple_t, dtl_ints>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_allocator_construct<simple_t, std_second_throws>::value));
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_allocator_construct<simple_t, dtl_first_throws>::value));
   //The construct function of the allocator is not noexcept
   BOOST_CONTAINER_STATIC_ASSERT((!is_nothrow_allocator_construct<ComplexAllocator<int>, int>::value));
   //The construct function of std::allocator is not called
   BOOST_CONTAINER_STATIC_ASSERT(( is_nothrow_allocator_construct<std::allocator<int>, int>::value));
}

int main()
{

   using namespace boost::container::dtl;
   //SimpleAllocator
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < SimpleAllocator<int> >::value_type, int>::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < SimpleAllocator<int> >::pointer, int*>::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < SimpleAllocator<int> >::const_pointer, const int*>::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < SimpleAllocator<int> >::void_pointer, void*>::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < SimpleAllocator<int> >::const_void_pointer, const void*>::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < SimpleAllocator<int> >::difference_type, std::ptrdiff_t>::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < SimpleAllocator<int> >::size_type, std::size_t>::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( boost::container::allocator_traits
                       < SimpleAllocator<int> >::propagate_on_container_copy_assignment::value == false ));
   BOOST_CONTAINER_STATIC_ASSERT(( boost::container::allocator_traits
                       < SimpleAllocator<int> >::propagate_on_container_move_assignment::value == false ));
   BOOST_CONTAINER_STATIC_ASSERT(( boost::container::allocator_traits
                       < SimpleAllocator<int> >::propagate_on_container_swap::value == false ));
   BOOST_CONTAINER_STATIC_ASSERT(( boost::container::allocator_traits
                       < SimpleAllocator<int> >::is_always_equal::value == true ));
   BOOST_CONTAINER_STATIC_ASSERT(( boost::container::allocator_traits
                       < SimpleAllocator<int> >::is_partially_propagable::value == false ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < SimpleAllocator<int> >::rebind_traits<double>::allocator_type
                       , SimpleAllocator<double> >::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < SimpleAllocator<int> >::rebind_alloc<double>::value_type
                       , double >::value ));

   //ComplexAllocator
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < ComplexAllocator<int> >::value_type, int>::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < ComplexAllocator<int> >::pointer,  SimpleSmartPtr<int> >::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < ComplexAllocator<int> >::const_pointer, SimpleSmartPtr<const int> >::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < ComplexAllocator<int> >::void_pointer, SimpleSmartPtr<void> >::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < ComplexAllocator<int> >::const_void_pointer, SimpleSmartPtr<const void> >::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < ComplexAllocator<int> >::difference_type, signed short>::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < ComplexAllocator<int> >::size_type, unsigned short>::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( boost::container::allocator_traits
                       < ComplexAllocator<int> >::propagate_on_container_copy_assignment::value == true ));
   BOOST_CONTAINER_STATIC_ASSERT(( boost::container::allocator_traits
                       < ComplexAllocator<int> >::propagate_on_container_move_assignment::value == true ));
   BOOST_CONTAINER_STATIC_ASSERT(( boost::container::allocator_traits
                       < ComplexAllocator<int> >::propagate_on_container_swap::value == true ));
   BOOST_CONTAINER_STATIC_ASSERT(( boost::container::allocator_traits
                       < ComplexAllocator<int> >::is_always_equal::value == false ));
   BOOST_CONTAINER_STATIC_ASSERT(( boost::container::allocator_traits
                       < ComplexAllocator<int> >::is_partially_propagable::value == true ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < ComplexAllocator<int> >::rebind_traits<double>::allocator_type
                       , ComplexAllocator<double> >::value ));
   BOOST_CONTAINER_STATIC_ASSERT(( is_same<boost::container::allocator_traits
                       < ComplexAllocator<int> >::rebind_alloc<double>::value_type
                       , double >::value ));

   typedef ComplexAllocator<int> CAlloc;
   typedef SimpleAllocator<int> SAlloc;
   typedef boost::container::allocator_traits<CAlloc> CAllocTraits;
   typedef boost::container::allocator_traits<SAlloc> SAllocTraits;
   CAlloc c_alloc;
   SAlloc s_alloc;

   //allocate/deallocate
   {
      CAllocTraits::pointer p = CAllocTraits::allocate(c_alloc, 1);
      BOOST_TEST(c_alloc.allocate_called());

      CAllocTraits::deallocate(c_alloc, p, 1);
      BOOST_TEST(c_alloc.deallocate_called());
   }
   {
      SAllocTraits::pointer p = SAllocTraits::allocate(s_alloc, 1);
      BOOST_TEST(s_alloc.allocate_called());

      SAllocTraits::deallocate(s_alloc, p, 1);
      BOOST_TEST(s_alloc.deallocate_called());
   }

   //allocate with hint
   {
      CAllocTraits::pointer p = CAllocTraits::allocate(c_alloc, 1, CAllocTraits::const_void_pointer());
      BOOST_TEST(c_alloc.allocate_hint_called());
      CAllocTraits::deallocate(c_alloc, p, 1);
      BOOST_TEST(c_alloc.deallocate_called());
   }
   {      
      s_alloc.allocate_called_ = false;
      SAllocTraits::pointer p = SAllocTraits::allocate(s_alloc, 1, SAllocTraits::const_void_pointer());
      BOOST_TEST(s_alloc.allocate_called());
      SAllocTraits::deallocate(s_alloc, p, 1);
      BOOST_TEST(s_alloc.deallocate_called());
   }

   //destroy
   float dummy;
   CAllocTraits::destroy(c_alloc, &dummy);
   BOOST_TEST(c_alloc.destroy_called());

   SAllocTraits::destroy(s_alloc, &dummy);

   //max_size
   BOOST_TEST(0 != CAllocTraits::max_size(c_alloc));
   BOOST_TEST(c_alloc.max_size_called());

   BOOST_TEST(SAllocTraits::size_type(-1)/sizeof(SAllocTraits::value_type) == SAllocTraits::max_size(s_alloc));

   //select_on_container_copy_construction
   CAllocTraits::select_on_container_copy_construction(c_alloc);
   BOOST_TEST(c_alloc.select_on_container_copy_construction_called());

   SAllocTraits::select_on_container_copy_construction(s_alloc);

   //construct
   {
      copymovable c;
      c.copymoveconstructed_ = true;
      c.copymoveconstructed_ = true;
      CAllocTraits::construct(c_alloc, &c);
      BOOST_TEST(c_alloc.construct_called() && !c.copymoveconstructed() && !c.moved());
   }
   {
      //gcc-16 considers the object uninitialized after the default-init placement-new and warns
      //on the (intentional) volatile read-back below; the warning is spurious here, so silence it.
      #if defined(__GNUC__)
      #pragma GCC diagnostic push
      #pragma GCC diagnostic ignored "-Wuninitialized"
      #endif
      int i = 0;
      test_volatile_store(i, 5);
      CAllocTraits::construct(c_alloc, &i, boost::container::default_init);
      BOOST_TEST(c_alloc.construct_called() && test_volatile_load(i) == 5);
      #if defined(__GNUC__)
      #pragma GCC diagnostic pop
      #endif
   }
   {
      copymovable c;
      copymovable c2;
      CAllocTraits::construct(c_alloc, &c, c2);
      BOOST_TEST(c_alloc.construct_called() && c.copymoveconstructed() && !c.moved());
   }
   {
      copymovable c;
      copymovable c2;
      CAllocTraits::construct(c_alloc, &c, ::boost::move(c2));
      BOOST_TEST(c_alloc.construct_called() && c.copymoveconstructed() && c.moved());
   }
   {
      copymovable c;
      c.copymoveconstructed_ = true;
      c.copymoveconstructed_ = true;
      SAllocTraits::construct(s_alloc, &c);
      BOOST_TEST(!c.copymoveconstructed() && !c.moved());
   }
   {
      #if defined(__GNUC__)
      #pragma GCC diagnostic push
      #pragma GCC diagnostic ignored "-Wuninitialized"
      #endif
      int i = 0;
      test_volatile_store(i, 4);
      SAllocTraits::construct(s_alloc, &i, boost::container::default_init);
      BOOST_TEST(test_volatile_load(i) == 4);
      #if defined(__GNUC__)
      #pragma GCC diagnostic pop
      #endif
   }
   {
      copymovable c;
      copymovable c2;
      SAllocTraits::construct(s_alloc, &c, c2);
      BOOST_TEST(c.copymoveconstructed() && !c.moved());
   }
   {
      copymovable c;
      copymovable c2;
      SAllocTraits::construct(s_alloc, &c, ::boost::move(c2));
      BOOST_TEST(c.copymoveconstructed() && c.moved());
   }
   {
      copymovable c;
      CAllocTraits::construct(c_alloc, &c, 0, 1, 2);
      BOOST_TEST(c_alloc.construct_called() && !c.copymoveconstructed() && !c.moved());
   }
   {
      copymovable c;
      copymovable c2;
      SAllocTraits::construct(s_alloc, &c, 0, 1, 2);
      BOOST_TEST(!c.copymoveconstructed() && !c.moved());
   }

   {
      boost::container::dtl::pair<copymovable, copymovable> cp;
      copymovable k(99, 100, 101);
      SAllocTraits::construct(s_alloc, &cp, boost::container::try_emplace_t(), boost::move(k), 1, 2, 3);
      BOOST_TEST(cp.first.moved() && !cp.second.copymoveconstructed() && !cp.second.moved());
   }
   {
      boost::container::dtl::pair<copymovable, copymovable> cp;
      copymovable k(99, 100, 101);
      CAllocTraits::construct(c_alloc, &cp, boost::container::try_emplace_t(), boost::move(k), 1, 2, 3);
      BOOST_TEST(cp.first.moved() && !cp.second.copymoveconstructed() && !cp.second.moved());
   }

   //storage_is_unpropagable
   {
      SAlloc s_alloc2;
      BOOST_TEST(!SAllocTraits::storage_is_unpropagable(s_alloc, SAllocTraits::pointer()));
   }
   {
      {
         CAlloc c_alloc2;
         CAlloc::value_type v;
         BOOST_TEST(!CAllocTraits::storage_is_unpropagable(c_alloc, CAllocTraits::pointer(&v)));
         BOOST_TEST(c_alloc.storage_is_unpropagable_called());
      }
      {
         CAlloc c_alloc2;
         BOOST_TEST( CAllocTraits::storage_is_unpropagable(c_alloc2, CAllocTraits::pointer()));
         BOOST_TEST(c_alloc2.storage_is_unpropagable_called());
      }

   }

   test_destroy_dispatch();
   test_destroy_throwing_destructor();
   test_inherited_members();
   test_default_init_construct();
   test_destroy_pointer_value_type();
   test_deallocate_noexcept();

   #if !defined(BOOST_NO_CXX11_NOEXCEPT) && !defined(BOOST_NO_CXX11_VARIADIC_TEMPLATES)
   test_construct_noexcept();
   #endif

   test_void_allocator();
   test_real_allocator_void_value_type();
   test_is_nothrow_allocator_construct_zero_args();

   return ::boost::report_errors();
}
