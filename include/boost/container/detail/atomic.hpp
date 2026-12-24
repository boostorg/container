//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
#ifndef BOOST_CONTAINER_DETAIL_ATOMIC_HPP
#define BOOST_CONTAINER_DETAIL_ATOMIC_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/workaround.hpp>   //BOOST_CONTAINER_FORCEINLINE
#include <boost/cstdint.hpp>
#include <cstddef>   //std::size_t

//////////////////////////////////////////////////////////////////////////////
//
//    Atomic operations for C++03
//
//////////////////////////////////////////////////////////////////////////////
//
// Free functions that do atomic operations on a plain object, as the
// functions of C++11 <atomic> do on an atomic object. They exist because this
// library (and Boost.Interprocess, that uses them) must compile as C++03,
// where <atomic> does not exist.
//
// Types:
//
//    boost::uint32_t, boost::uint64_t (if BOOST_CONTAINER_HAS_ATOMIC64 is
//    defined) and any pointer type T*. The object must be aligned to its size.
//    On 32-bit x86 a 64-bit object is not always aligned to 8: MSVC can put a
//    local variable on a 4-byte boundary, and the System V ABI aligns a
//    64-bit member to 4. Declare it with BOOST_ALIGNMENT(8).
//
// Memory orders:
//
//    Each operation takes the order as a tag object: mo_relaxed, mo_consume,
//    mo_acquire, mo_release, mo_acq_rel or mo_seq_cst. A tag is a type, so the
//    order is always a constant and selects the code at compile time. An order
//    that C++11 does not allow for an operation (for example, an acquire
//    store) does not compile.
//
// Operations (p is a pointer to a volatile object of the type):
//
//    T    atomic_load(p, order)               relaxed, consume, acquire, seq_cst
//    void atomic_store(p, v, order)           relaxed, release, seq_cst
//    T    atomic_exchange(p, v, order)        all orders
//    bool atomic_cas(p, expected, desired, success[, failure])
//    bool atomic_cas_weak(p, expected, desired, success[, failure])
//    T    atomic_fetch_add(p, v, order)       integers only, all orders
//    T    atomic_fetch_sub(p, v, order)       integers only, all orders
//    void atomic_thread_fence(order)
//    void atomic_signal_fence(order)
//
//    atomic_cas and atomic_cas_weak are compare_exchange_strong and
//    compare_exchange_weak of C++11: if *p equals "expected", they store
//    "desired" and return true. If not, they write the value of *p to
//    "expected" and return false. atomic_cas_weak can fail even if the values
//    are equal, so use it only in a loop. If the failure order is not given,
//    it is the success order without its release part, as in C++11.
//
// Loads never write:
//
//    A load is never a read-modify-write operation, so it can read memory that
//    is mapped read-only (Boost.Interprocess does that). For example, the
//    64-bit load on 32-bit x86 is one SSE or x87 8-byte load, not a
//    cmpxchg8b.
//
// Consume:
//
//    A consume load is a relaxed load followed by a compiler-only fence. The
//    address dependency of the code that uses the value orders the accesses
//    through it, on all supported processors. The compiler's own consume
//    order is not used: GCC and Clang make it an acquire load. The caller must
//    use the value only to reach the object that it points to: if the code
//    compares the pointer with other known pointers, the compiler can remove
//    the dependency. Under ThreadSanitizer a consume load is an acquire load,
//    because the tool can't follow dependencies.
//
// Back ends (one is selected):
//
//    - GNU: the __atomic builtins (GCC 4.7 and later, Clang, clang-cl).
//    - MSVC: the interlocked intrinsics and, for loads and stores,
//      __iso_volatile_load/store, __ldar/__stlr (ARM64), __ldrexd (ARM 64-bit
//      loads) and barriers (__dmb, _ReadWriteBarrier).
//    - GNU_SYNC: the legacy __sync builtins (GCC 4.1 to 4.6). Every
//      read-modify-write operation is a full barrier.
//    - Other compilers: #error.
//
//////////////////////////////////////////////////////////////////////////////

#if defined(__SANITIZE_THREAD__)
#  define BOOST_CONTAINER_ATOMIC_TSAN
#elif defined(__has_feature)
#  if __has_feature(thread_sanitizer)
#     define BOOST_CONTAINER_ATOMIC_TSAN
#  endif
#endif

#if defined(__ATOMIC_SEQ_CST)
   //GCC 4.7 and later, Clang, clang-cl. The test does not use __GNUC__, so
   //that clang-cl, that doesn't define it, also uses the builtins
#  define BOOST_CONTAINER_ATOMIC_GNU
   //2: a 64-bit object is always lock-free. 1: it is lock-free only on some
   //processors of the target (for example, ARMv6), and the compiler can call
   //libatomic, so 64-bit atomics are not offered. clang-cl defines only the
   //__CLANG_ form
#  if defined(__GCC_ATOMIC_LLONG_LOCK_FREE) && (__GCC_ATOMIC_LLONG_LOCK_FREE == 2)
#     define BOOST_CONTAINER_HAS_ATOMIC64
#  elif defined(__CLANG_ATOMIC_LLONG_LOCK_FREE) && (__CLANG_ATOMIC_LLONG_LOCK_FREE == 2)
#     define BOOST_CONTAINER_HAS_ATOMIC64
#  endif
#elif defined(_MSC_VER)
#  include <intrin.h>
#  define BOOST_CONTAINER_ATOMIC_MSVC
   //All MSVC targets have 64-bit interlocked operations: cmpxchg8b on x86 and
   //ldrexd/strexd on ARM
#  define BOOST_CONTAINER_HAS_ATOMIC64
#  if defined(_M_ARM64) || defined(_M_ARM64EC)
      //ARM64EC also defines _M_X64, so test it first
#     define BOOST_CONTAINER_ATOMIC_MSVC_ARM64
#  elif defined(_M_ARM)
#     define BOOST_CONTAINER_ATOMIC_MSVC_ARM
#  elif defined(_M_IX86) || defined(_M_X64)
#     define BOOST_CONTAINER_ATOMIC_MSVC_X86
#  else
#     error "Boost.Container: unknown MSVC target for atomic operations"
#  endif
#elif defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 1))
#  define BOOST_CONTAINER_ATOMIC_GNU_SYNC
   //A plain 64-bit load or store is atomic only on 64-bit targets
#  if defined(__LP64__) || defined(_WIN64)
#     define BOOST_CONTAINER_HAS_ATOMIC64
#  endif
#else
#  error "Boost.Container: no atomic operations are known for this compiler"
#endif

namespace boost {
namespace container {
namespace dtl {

//////////////////////////////////////////////////////////////////////////////
//
//    Memory order tags
//
//////////////////////////////////////////////////////////////////////////////

struct mo_relaxed_t {};
struct mo_consume_t {};
struct mo_acquire_t {};
struct mo_release_t {};
struct mo_acq_rel_t {};
struct mo_seq_cst_t {};

static const mo_relaxed_t mo_relaxed = mo_relaxed_t();
static const mo_consume_t mo_consume = mo_consume_t();
static const mo_acquire_t mo_acquire = mo_acquire_t();
static const mo_release_t mo_release = mo_release_t();
static const mo_acq_rel_t mo_acq_rel = mo_acq_rel_t();
static const mo_seq_cst_t mo_seq_cst = mo_seq_cst_t();

//Only the specializations for true are defined: sizeof(atomic_check<false>)
//doesn't compile
//The value parameters don't take part in template argument deduction: the
//type comes from the pointer, so atomic_store(p, 1, o) works for any integer p
template<class T> struct atomic_nd { typedef T type; };

template<bool> struct atomic_check;
template<> struct atomic_check<true> {};

//The orders that each kind of operation allows
template<class O> struct mo_is_load  { static const bool value = false; };
template<> struct mo_is_load<mo_relaxed_t>  { static const bool value = true; };
template<> struct mo_is_load<mo_consume_t>  { static const bool value = true; };
template<> struct mo_is_load<mo_acquire_t>  { static const bool value = true; };
template<> struct mo_is_load<mo_seq_cst_t>  { static const bool value = true; };

template<class O> struct mo_is_store { static const bool value = false; };
template<> struct mo_is_store<mo_relaxed_t> { static const bool value = true; };
template<> struct mo_is_store<mo_release_t> { static const bool value = true; };
template<> struct mo_is_store<mo_seq_cst_t> { static const bool value = true; };

template<class O> struct mo_is_order { static const bool value = false; };
template<> struct mo_is_order<mo_relaxed_t> { static const bool value = true; };
template<> struct mo_is_order<mo_consume_t> { static const bool value = true; };
template<> struct mo_is_order<mo_acquire_t> { static const bool value = true; };
template<> struct mo_is_order<mo_release_t> { static const bool value = true; };
template<> struct mo_is_order<mo_acq_rel_t> { static const bool value = true; };
template<> struct mo_is_order<mo_seq_cst_t> { static const bool value = true; };

//The failure order of a compare-and-swap when only the success order is
//given: the success order without its release part
template<class O> struct mo_cas_failure { typedef O type; };
template<> struct mo_cas_failure<mo_release_t> { typedef mo_relaxed_t type; };
template<> struct mo_cas_failure<mo_acq_rel_t> { typedef mo_acquire_t type; };

//////////////////////////////////////////////////////////////////////////////
//
//    Supported types
//
//////////////////////////////////////////////////////////////////////////////

//The unsigned integer type of each size. A pointer is always lock-free, so
//the type of a pointer's size is also when BOOST_CONTAINER_HAS_ATOMIC64 is not
//defined
template<std::size_t Size> struct atomic_uint;
template<> struct atomic_uint<4> { typedef boost::uint32_t type; };
template<> struct atomic_uint<8> { typedef boost::uint64_t type; };

//Only the supported types have a specialization. "rep" is the unsigned
//integer type of the same size, that the MSVC and GNU_SYNC back ends use.
template<class T> struct atomic_type;

template<> struct atomic_type<boost::uint32_t>
{
   static const bool is_integer = true;
   typedef boost::uint32_t rep;
   static rep to_rep(boost::uint32_t v) {  return v;  }
   static boost::uint32_t from_rep(rep v) {  return v;  }
};

#if defined(BOOST_CONTAINER_HAS_ATOMIC64)
template<> struct atomic_type<boost::uint64_t>
{
   static const bool is_integer = true;
   typedef boost::uint64_t rep;
   static rep to_rep(boost::uint64_t v) {  return v;  }
   static boost::uint64_t from_rep(rep v) {  return v;  }
};
#endif

template<class T> struct atomic_type<T*>
{
   static const bool is_integer = false;
   typedef typename atomic_uint<sizeof(T*)>::type rep;
   static rep to_rep(T *v) {  return static_cast<rep>(reinterpret_cast<std::size_t>(v));  }
   static T *from_rep(rep v) {  return reinterpret_cast<T*>(static_cast<std::size_t>(v));  }
};

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#if defined(BOOST_CONTAINER_ATOMIC_GNU)
//////////////////////////////////////////////////////////////////////////////
//
//    GNU back end: __atomic builtins
//
//////////////////////////////////////////////////////////////////////////////

namespace boost {
namespace container {
namespace dtl {

template<class O> struct atomic_gnu_order;
template<> struct atomic_gnu_order<mo_relaxed_t> { static const int value = __ATOMIC_RELAXED; };
template<> struct atomic_gnu_order<mo_acquire_t> { static const int value = __ATOMIC_ACQUIRE; };
template<> struct atomic_gnu_order<mo_release_t> { static const int value = __ATOMIC_RELEASE; };
template<> struct atomic_gnu_order<mo_acq_rel_t> { static const int value = __ATOMIC_ACQ_REL; };
template<> struct atomic_gnu_order<mo_seq_cst_t> { static const int value = __ATOMIC_SEQ_CST; };
//Consume is done without the compiler's consume order (see the header comment),
//except in compare-and-swap and read-modify-write operations, where it is
//acquire, as the compilers do
template<> struct atomic_gnu_order<mo_consume_t> { static const int value = __ATOMIC_ACQUIRE; };

//The builtins see the object through a type aligned to its size. Some ABIs
//(32-bit x86 System V) align a 64-bit integer to 4 bytes: without this, Clang
//calls libatomic, because it can't know that the object is aligned to 8.
//
//The attribute must not be applied to a type that depends on a template
//parameter: if T is const, some GCC versions add the attribute to "const T"
//itself, so all uses of that type in the translation unit get it
template<class T>
struct atomic_gnu_object
{
   typedef T type;
};

#if defined(BOOST_CONTAINER_HAS_ATOMIC64)
typedef boost::uint64_t atomic_gnu_uint64_t __attribute__((__aligned__(8)));

template<>
struct atomic_gnu_object<boost::uint64_t>
{
   typedef atomic_gnu_uint64_t type;
};
#endif

template<class T>
BOOST_CONTAINER_FORCEINLINE volatile typename atomic_gnu_object<T>::type *atomic_gnu_ptr(volatile T *p)
{  return reinterpret_cast<volatile typename atomic_gnu_object<T>::type *>(p);  }

template<class T>
BOOST_CONTAINER_FORCEINLINE const volatile typename atomic_gnu_object<T>::type *atomic_gnu_ptr(const volatile T *p)
{  return reinterpret_cast<const volatile typename atomic_gnu_object<T>::type *>(p);  }

template<class O>
BOOST_CONTAINER_FORCEINLINE void atomic_thread_fence(O)
{
   (void)sizeof(atomic_check<mo_is_order<O>::value>);
   __atomic_thread_fence(atomic_gnu_order<O>::value);
}

BOOST_CONTAINER_FORCEINLINE void atomic_thread_fence(mo_relaxed_t)
{}

template<class O>
BOOST_CONTAINER_FORCEINLINE void atomic_signal_fence(O)
{
   (void)sizeof(atomic_check<mo_is_order<O>::value>);
   __atomic_signal_fence(atomic_gnu_order<O>::value);
}

BOOST_CONTAINER_FORCEINLINE void atomic_signal_fence(mo_relaxed_t)
{}

template<class T, class O>
BOOST_CONTAINER_FORCEINLINE T atomic_load(const volatile T *p, O)
{
   (void)sizeof(atomic_type<T>);
   (void)sizeof(atomic_check<mo_is_load<O>::value>);
   return __atomic_load_n(atomic_gnu_ptr(p), atomic_gnu_order<O>::value);
}

template<class T>
BOOST_CONTAINER_FORCEINLINE T atomic_load(const volatile T *p, mo_consume_t)
{
   (void)sizeof(atomic_type<T>);
   #if defined(BOOST_CONTAINER_ATOMIC_TSAN)
   return __atomic_load_n(atomic_gnu_ptr(p), __ATOMIC_ACQUIRE);
   #else
   //The same plain load as a volatile access, but one that is part of the
   //memory model. The fence emits no instruction
   const T v = __atomic_load_n(atomic_gnu_ptr(p), __ATOMIC_RELAXED);
   __atomic_signal_fence(__ATOMIC_ACQUIRE);
   return v;
   #endif
}

template<class T, class O>
BOOST_CONTAINER_FORCEINLINE void atomic_store(volatile T *p, typename atomic_nd<T>::type v, O)
{
   (void)sizeof(atomic_type<T>);
   (void)sizeof(atomic_check<mo_is_store<O>::value>);
   __atomic_store_n(atomic_gnu_ptr(p), v, atomic_gnu_order<O>::value);
}

template<class T, class O>
BOOST_CONTAINER_FORCEINLINE T atomic_exchange(volatile T *p, typename atomic_nd<T>::type v, O)
{
   (void)sizeof(atomic_type<T>);
   (void)sizeof(atomic_check<mo_is_order<O>::value>);
   return __atomic_exchange_n(atomic_gnu_ptr(p), v, atomic_gnu_order<O>::value);
}

template<class T, class S, class F>
BOOST_CONTAINER_FORCEINLINE bool atomic_cas(volatile T *p, T &expected, typename atomic_nd<T>::type desired, S, F)
{
   (void)sizeof(atomic_type<T>);
   (void)sizeof(atomic_check<mo_is_order<S>::value && mo_is_load<F>::value>);
   return __atomic_compare_exchange_n
      (atomic_gnu_ptr(p), &expected, desired, false, atomic_gnu_order<S>::value, atomic_gnu_order<F>::value);
}

template<class T, class S, class F>
BOOST_CONTAINER_FORCEINLINE bool atomic_cas_weak(volatile T *p, T &expected, typename atomic_nd<T>::type desired, S, F)
{
   (void)sizeof(atomic_type<T>);
   (void)sizeof(atomic_check<mo_is_order<S>::value && mo_is_load<F>::value>);
   return __atomic_compare_exchange_n
      (atomic_gnu_ptr(p), &expected, desired, true, atomic_gnu_order<S>::value, atomic_gnu_order<F>::value);
}

template<class T, class O>
BOOST_CONTAINER_FORCEINLINE T atomic_fetch_add(volatile T *p, typename atomic_nd<T>::type v, O)
{
   (void)sizeof(atomic_check<atomic_type<T>::is_integer>);
   (void)sizeof(atomic_check<mo_is_order<O>::value>);
   return __atomic_fetch_add(atomic_gnu_ptr(p), v, atomic_gnu_order<O>::value);
}

template<class T, class O>
BOOST_CONTAINER_FORCEINLINE T atomic_fetch_sub(volatile T *p, typename atomic_nd<T>::type v, O)
{
   (void)sizeof(atomic_check<atomic_type<T>::is_integer>);
   (void)sizeof(atomic_check<mo_is_order<O>::value>);
   return __atomic_fetch_sub(atomic_gnu_ptr(p), v, atomic_gnu_order<O>::value);
}

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#else    //!defined(BOOST_CONTAINER_ATOMIC_GNU)

#if defined(BOOST_CONTAINER_ATOMIC_MSVC)
//////////////////////////////////////////////////////////////////////////////
//
//    MSVC back end: interlocked intrinsics
//
//////////////////////////////////////////////////////////////////////////////
//
// All functions work on boost::uint32_t and boost::uint64_t ("rep" types).
// The interlocked intrinsics take long and __int64: the casts are in this
// section only. MSVC doesn't use type-based alias analysis, so accessing a
// pointer object through an integer type of the same size is safe.
//
// Read-modify-write operations: on x86/x64 every interlocked instruction is a
// full barrier, so all orders use the same intrinsic. On ARM the suffix
// selects the order: _nf (relaxed), _acq, _rel, and no suffix (full barrier)
// for acq_rel and seq_cst.
//
// Loads and stores use __iso_volatile_load/store: unlike a volatile access,
// they have no barrier under /volatile:ms and are never split. Before Visual
// Studio 2019 they are declared only for ARM: on x86/x64 a volatile access is
// used, and a 64-bit access on 32-bit x86 uses inline assembly.

//_ReadWriteBarrier is a compiler-only fence. <intrin.h> marks it deprecated
#define BOOST_CONTAINER_ATOMIC_COMPILER_FENCE \
   __pragma(warning(push)) __pragma(warning(disable:4996)) _ReadWriteBarrier(); __pragma(warning(pop))

#if defined(BOOST_CONTAINER_ATOMIC_MSVC_X86) && (_MSC_VER < 1920)
#  define BOOST_CONTAINER_ATOMIC_MSVC_NO_ISO_VOLATILE
#endif

#if defined(BOOST_CONTAINER_ATOMIC_MSVC_ARM64)
#  define BOOST_CONTAINER_ATOMIC_HW_FENCE __dmb(_ARM64_BARRIER_ISH);
#elif defined(BOOST_CONTAINER_ATOMIC_MSVC_ARM)
#  define BOOST_CONTAINER_ATOMIC_HW_FENCE __dmb(_ARM_BARRIER_ISH);
#endif

namespace boost {
namespace container {
namespace dtl {
namespace atomic_msvc {

typedef boost::uint32_t u32;
typedef boost::uint64_t u64;

BOOST_CONTAINER_FORCEINLINE volatile long *l32(volatile u32 *p)
{  return reinterpret_cast<volatile long*>(p);  }

BOOST_CONTAINER_FORCEINLINE volatile __int64 *l64(volatile u64 *p)
{  return reinterpret_cast<volatile __int64*>(p);  }

//////////////////////////////////////////
//    Fences
//////////////////////////////////////////

BOOST_CONTAINER_FORCEINLINE void full_fence()
{
   #if defined(BOOST_CONTAINER_ATOMIC_MSVC_X86)
   #if defined(_M_X64)
   //A locked instruction on the stack, cheaper than mfence
   __faststorefence();
   #else
   //A locked instruction on a local object is a full barrier, and it doesn't
   //need SSE2 (mfence)
   long guard = 0;
   (void)_InterlockedIncrement(&guard);
   #endif
   #else
   BOOST_CONTAINER_ATOMIC_HW_FENCE
   #endif
}

//Acquire, release and acq_rel fences
BOOST_CONTAINER_FORCEINLINE void acq_rel_fence()
{
   #if defined(BOOST_CONTAINER_ATOMIC_MSVC_X86)
   //x86/x64 doesn't reorder a load with later accesses, nor a store with
   //earlier accesses
   BOOST_CONTAINER_ATOMIC_COMPILER_FENCE
   #else
   BOOST_CONTAINER_ATOMIC_HW_FENCE
   #endif
}

//The intrinsics take one order, so a compare-and-swap uses an order that
//includes both the success and the failure orders
template<class S, class F> struct cas_order { typedef mo_seq_cst_t type; };
template<class S> struct cas_order<S, mo_relaxed_t> { typedef S type; };
template<> struct cas_order<mo_relaxed_t, mo_consume_t> { typedef mo_acquire_t type; };
template<> struct cas_order<mo_relaxed_t, mo_acquire_t> { typedef mo_acquire_t type; };
template<> struct cas_order<mo_consume_t, mo_consume_t> { typedef mo_acquire_t type; };
template<> struct cas_order<mo_consume_t, mo_acquire_t> { typedef mo_acquire_t type; };
template<> struct cas_order<mo_acquire_t, mo_consume_t> { typedef mo_acquire_t type; };
template<> struct cas_order<mo_acquire_t, mo_acquire_t> { typedef mo_acquire_t type; };
template<> struct cas_order<mo_acq_rel_t, mo_consume_t> { typedef mo_acq_rel_t type; };
template<> struct cas_order<mo_acq_rel_t, mo_acquire_t> { typedef mo_acq_rel_t type; };

#if defined(BOOST_CONTAINER_ATOMIC_MSVC_NO_ISO_VOLATILE) && defined(_M_IX86)

//One 8-byte load or store, that is atomic if the address is aligned: SSE2
//movq, or x87 fild/fistp, that convert any 64-bit integer exactly. A
//volatile 64-bit access would be two 4-byte accesses. The functions are not
//BOOST_CONTAINER_FORCEINLINE: a function with inline assembly is inlined only
//in optimized builds.
inline u64 load64_x86(const volatile u64 *p)
{
   u64 v;
   #if defined(_M_IX86_FP) && (_M_IX86_FP >= 2)
   __asm{
      mov  edx, p
      movq xmm4, qword ptr [edx]
      movq v, xmm4
   }
   #else
   __asm{
      mov   edx, p
      fild  qword ptr [edx]
      fistp v
   }
   #endif
   return v;
}

inline void store64_x86(volatile u64 *p, u64 v)
{
   #if defined(_M_IX86_FP) && (_M_IX86_FP >= 2)
   __asm{
      mov  edx, p
      movq xmm4, v
      movq qword ptr [edx], xmm4
   }
   #else
   __asm{
      mov   edx, p
      fild  v
      fistp qword ptr [edx]
   }
   #endif
}

#endif

//////////////////////////////////////////
//    Loads
//////////////////////////////////////////

BOOST_CONTAINER_FORCEINLINE u32 load_relaxed(const volatile u32 *p)
{
   #if defined(BOOST_CONTAINER_ATOMIC_MSVC_NO_ISO_VOLATILE)
   //An aligned 4-byte load is atomic
   return *p;
   #else
   return static_cast<u32>(__iso_volatile_load32(reinterpret_cast<const volatile __int32*>(p)));
   #endif
}

BOOST_CONTAINER_FORCEINLINE u64 load_relaxed(const volatile u64 *p)
{
   #if defined(BOOST_CONTAINER_ATOMIC_MSVC_ARM)
   //ldrd is not single-copy atomic on all ARMv7 processors, ldrexd is
   return static_cast<u64>(__ldrexd(reinterpret_cast<const volatile __int64*>(p)));
   #elif defined(BOOST_CONTAINER_ATOMIC_MSVC_NO_ISO_VOLATILE) && defined(_M_IX86)
   return load64_x86(p);
   #elif defined(BOOST_CONTAINER_ATOMIC_MSVC_NO_ISO_VOLATILE)
   //x64: an aligned 8-byte load is atomic
   return *p;
   #else
   //On 32-bit x86 this is one 8-byte SSE or x87 load, that is atomic
   return static_cast<u64>(__iso_volatile_load64(reinterpret_cast<const volatile __int64*>(p)));
   #endif
}

template<class U>
BOOST_CONTAINER_FORCEINLINE U load(const volatile U *p, mo_relaxed_t)
{  return load_relaxed(p);  }

template<class U>
BOOST_CONTAINER_FORCEINLINE U load(const volatile U *p, mo_consume_t)
{
   //The address dependency orders the accesses through the value, on x86 and
   //on ARM, so only the compiler must be kept in place
   const U v = load_relaxed(p);
   BOOST_CONTAINER_ATOMIC_COMPILER_FENCE
   return v;
}

#if defined(BOOST_CONTAINER_ATOMIC_MSVC_ARM64)

//ldar: a load-acquire. With stlr stores, it is also sequentially consistent
BOOST_CONTAINER_FORCEINLINE u32 load_acquire(const volatile u32 *p)
{  return static_cast<u32>(__ldar32(const_cast<unsigned __int32 volatile*>(reinterpret_cast<const volatile unsigned __int32*>(p))));  }

BOOST_CONTAINER_FORCEINLINE u64 load_acquire(const volatile u64 *p)
{  return static_cast<u64>(__ldar64(const_cast<unsigned __int64 volatile*>(reinterpret_cast<const volatile unsigned __int64*>(p))));  }

#else

//x86/x64: a load is not reordered with later accesses, so only the compiler
//must be kept in place. ARM: a barrier after the load
template<class U>
BOOST_CONTAINER_FORCEINLINE U load_acquire(const volatile U *p)
{
   const U v = load_relaxed(p);
   #if defined(BOOST_CONTAINER_ATOMIC_MSVC_X86)
   BOOST_CONTAINER_ATOMIC_COMPILER_FENCE
   #else
   BOOST_CONTAINER_ATOMIC_HW_FENCE
   #endif
   return v;
}

#endif

template<class U>
BOOST_CONTAINER_FORCEINLINE U load(const volatile U *p, mo_acquire_t)
{  return load_acquire(p);  }

//x86/x64: a seq_cst store is a locked exchange, so a plain load is enough.
//ARM64: ldar after stlr is sequentially consistent. ARMv7: the seq_cst store
//has a barrier after it, so a barrier after the load is enough
template<class U>
BOOST_CONTAINER_FORCEINLINE U load(const volatile U *p, mo_seq_cst_t)
{  return load_acquire(p);  }

//////////////////////////////////////////
//    Read-modify-write operations
//////////////////////////////////////////

#if defined(BOOST_CONTAINER_ATOMIC_MSVC_X86)

template<class O>
BOOST_CONTAINER_FORCEINLINE u32 exchange(volatile u32 *p, u32 v, O)
{  return static_cast<u32>(_InterlockedExchange(l32(p), static_cast<long>(v)));  }

template<class O>
BOOST_CONTAINER_FORCEINLINE u32 fetch_add(volatile u32 *p, u32 v, O)
{  return static_cast<u32>(_InterlockedExchangeAdd(l32(p), static_cast<long>(v)));  }

template<class O>
BOOST_CONTAINER_FORCEINLINE u32 cas(volatile u32 *p, u32 expected, u32 desired, O)
{  return static_cast<u32>(_InterlockedCompareExchange(l32(p), static_cast<long>(desired), static_cast<long>(expected)));  }

template<class O>
BOOST_CONTAINER_FORCEINLINE u64 cas(volatile u64 *p, u64 expected, u64 desired, O)
{  return static_cast<u64>(_InterlockedCompareExchange64(l64(p), static_cast<__int64>(desired), static_cast<__int64>(expected)));  }

#  if defined(_M_X64)

template<class O>
BOOST_CONTAINER_FORCEINLINE u64 exchange(volatile u64 *p, u64 v, O)
{  return static_cast<u64>(_InterlockedExchange64(l64(p), static_cast<__int64>(v)));  }

template<class O>
BOOST_CONTAINER_FORCEINLINE u64 fetch_add(volatile u64 *p, u64 v, O)
{  return static_cast<u64>(_InterlockedExchangeAdd64(l64(p), static_cast<__int64>(v)));  }

#  else //32-bit x86: only the 64-bit compare-and-swap (cmpxchg8b) exists

template<class O>
BOOST_CONTAINER_FORCEINLINE u64 exchange(volatile u64 *p, u64 v, O o)
{
   u64 old = load_relaxed(p);
   for(;;){
      const u64 prev = cas(p, old, v, o);
      if(prev == old){
         return prev;
      }
      old = prev;
   }
}

template<class O>
BOOST_CONTAINER_FORCEINLINE u64 fetch_add(volatile u64 *p, u64 v, O o)
{
   u64 old = load_relaxed(p);
   for(;;){
      const u64 prev = cas(p, old, old + v, o);
      if(prev == old){
         return prev;
      }
      old = prev;
   }
}

#  endif

#else //ARM and ARM64: the suffix of the intrinsic selects the order

#define BOOST_CONTAINER_ATOMIC_MSVC_RMW(ORDER, SUFFIX) \
   BOOST_CONTAINER_FORCEINLINE u32 exchange(volatile u32 *p, u32 v, ORDER) \
   {  return static_cast<u32>(_InterlockedExchange##SUFFIX(l32(p), static_cast<long>(v)));  } \
   BOOST_CONTAINER_FORCEINLINE u32 fetch_add(volatile u32 *p, u32 v, ORDER) \
   {  return static_cast<u32>(_InterlockedExchangeAdd##SUFFIX(l32(p), static_cast<long>(v)));  } \
   BOOST_CONTAINER_FORCEINLINE u32 cas(volatile u32 *p, u32 expected, u32 desired, ORDER) \
   {  return static_cast<u32>(_InterlockedCompareExchange##SUFFIX(l32(p), static_cast<long>(desired), static_cast<long>(expected)));  } \
   BOOST_CONTAINER_FORCEINLINE u64 exchange(volatile u64 *p, u64 v, ORDER) \
   {  return static_cast<u64>(_InterlockedExchange64##SUFFIX(l64(p), static_cast<__int64>(v)));  } \
   BOOST_CONTAINER_FORCEINLINE u64 fetch_add(volatile u64 *p, u64 v, ORDER) \
   {  return static_cast<u64>(_InterlockedExchangeAdd64##SUFFIX(l64(p), static_cast<__int64>(v)));  } \
   BOOST_CONTAINER_FORCEINLINE u64 cas(volatile u64 *p, u64 expected, u64 desired, ORDER) \
   {  return static_cast<u64>(_InterlockedCompareExchange64##SUFFIX(l64(p), static_cast<__int64>(desired), static_cast<__int64>(expected)));  } \
//

BOOST_CONTAINER_ATOMIC_MSVC_RMW(mo_relaxed_t, _nf)
BOOST_CONTAINER_ATOMIC_MSVC_RMW(mo_consume_t, _acq)
BOOST_CONTAINER_ATOMIC_MSVC_RMW(mo_acquire_t, _acq)
BOOST_CONTAINER_ATOMIC_MSVC_RMW(mo_release_t, _rel)
BOOST_CONTAINER_ATOMIC_MSVC_RMW(mo_acq_rel_t, )
BOOST_CONTAINER_ATOMIC_MSVC_RMW(mo_seq_cst_t, )

#undef BOOST_CONTAINER_ATOMIC_MSVC_RMW

#endif

//////////////////////////////////////////
//    Stores
//////////////////////////////////////////

BOOST_CONTAINER_FORCEINLINE void store_relaxed(volatile u32 *p, u32 v)
{
   #if defined(BOOST_CONTAINER_ATOMIC_MSVC_NO_ISO_VOLATILE)
   //An aligned 4-byte store is atomic
   *p = v;
   #else
   __iso_volatile_store32(reinterpret_cast<volatile __int32*>(p), static_cast<__int32>(v));
   #endif
}

BOOST_CONTAINER_FORCEINLINE void store_relaxed(volatile u64 *p, u64 v)
{
   #if defined(BOOST_CONTAINER_ATOMIC_MSVC_ARM)
   //strd is not single-copy atomic on all ARMv7 processors
   (void)exchange(p, v, mo_relaxed_t());
   #elif defined(BOOST_CONTAINER_ATOMIC_MSVC_NO_ISO_VOLATILE) && defined(_M_IX86)
   store64_x86(p, v);
   #elif defined(BOOST_CONTAINER_ATOMIC_MSVC_NO_ISO_VOLATILE)
   //x64: an aligned 8-byte store is atomic
   *p = v;
   #else
   //On 32-bit x86 this is one 8-byte SSE or x87 store, that is atomic
   __iso_volatile_store64(reinterpret_cast<volatile __int64*>(p), static_cast<__int64>(v));
   #endif
}

template<class U>
BOOST_CONTAINER_FORCEINLINE void store(volatile U *p, U v, mo_relaxed_t)
{  store_relaxed(p, v);  }

#if defined(BOOST_CONTAINER_ATOMIC_MSVC_ARM64)

//stlr: a store-release, that is also sequentially consistent with ldar
BOOST_CONTAINER_FORCEINLINE void store_release(volatile u32 *p, u32 v)
{  __stlr32(reinterpret_cast<volatile unsigned __int32*>(p), static_cast<unsigned __int32>(v));  }

BOOST_CONTAINER_FORCEINLINE void store_release(volatile u64 *p, u64 v)
{  __stlr64(reinterpret_cast<volatile unsigned __int64*>(p), static_cast<unsigned __int64>(v));  }

template<class U>
BOOST_CONTAINER_FORCEINLINE void store(volatile U *p, U v, mo_release_t)
{  store_release(p, v);  }

template<class U>
BOOST_CONTAINER_FORCEINLINE void store(volatile U *p, U v, mo_seq_cst_t)
{  store_release(p, v);  }

#elif defined(BOOST_CONTAINER_ATOMIC_MSVC_ARM)

template<class U>
BOOST_CONTAINER_FORCEINLINE void store(volatile U *p, U v, mo_release_t)
{
   BOOST_CONTAINER_ATOMIC_HW_FENCE
   store_relaxed(p, v);
}

template<class U>
BOOST_CONTAINER_FORCEINLINE void store(volatile U *p, U v, mo_seq_cst_t)
{
   BOOST_CONTAINER_ATOMIC_HW_FENCE
   store_relaxed(p, v);
   BOOST_CONTAINER_ATOMIC_HW_FENCE
}

#else //x86/x64

template<class U>
BOOST_CONTAINER_FORCEINLINE void store(volatile U *p, U v, mo_release_t)
{
   //A store is not reordered with earlier accesses
   BOOST_CONTAINER_ATOMIC_COMPILER_FENCE
   store_relaxed(p, v);
}

template<class U>
BOOST_CONTAINER_FORCEINLINE void store(volatile U *p, U v, mo_seq_cst_t)
{
   //The locked exchange is a full barrier, that a seq_cst store needs
   (void)exchange(p, v, mo_seq_cst_t());
}

#endif

}  //namespace atomic_msvc {

namespace atomic_backend = atomic_msvc;

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#elif defined(BOOST_CONTAINER_ATOMIC_GNU_SYNC)
//////////////////////////////////////////////////////////////////////////////
//
//    GNU_SYNC back end: __sync builtins (GCC 4.1 to 4.6)
//
//////////////////////////////////////////////////////////////////////////////
//
// Every __sync operation is a full barrier, so the order is ignored. Exchange
// is a compare-and-swap loop: __sync_lock_test_and_set can store only the
// value 1 on some targets.

#define BOOST_CONTAINER_ATOMIC_COMPILER_FENCE __asm__ __volatile__("" ::: "memory");

namespace boost {
namespace container {
namespace dtl {
namespace atomic_sync {

BOOST_CONTAINER_FORCEINLINE void full_fence()
{  __sync_synchronize();  }

BOOST_CONTAINER_FORCEINLINE void acq_rel_fence()
{  __sync_synchronize();  }

template<class U, class O>
BOOST_CONTAINER_FORCEINLINE U cas(volatile U *p, U expected, U desired, O)
{  return __sync_val_compare_and_swap(const_cast<U*>(p), expected, desired);  }

template<class U, class O>
BOOST_CONTAINER_FORCEINLINE U fetch_add(volatile U *p, U v, O)
{  return __sync_fetch_and_add(const_cast<U*>(p), v);  }

template<class U, class O>
BOOST_CONTAINER_FORCEINLINE U exchange(volatile U *p, U v, O)
{
   U old = *p;
   for(;;){
      const U prev = __sync_val_compare_and_swap(const_cast<U*>(p), old, v);
      if(prev == old){
         return prev;
      }
      old = prev;
   }
}

template<class U>
BOOST_CONTAINER_FORCEINLINE U load(const volatile U *p, mo_relaxed_t)
{  return *p;  }

template<class U>
BOOST_CONTAINER_FORCEINLINE U load(const volatile U *p, mo_consume_t)
{
   const U v = *p;
   BOOST_CONTAINER_ATOMIC_COMPILER_FENCE
   return v;
}

template<class U>
BOOST_CONTAINER_FORCEINLINE U load(const volatile U *p, mo_acquire_t)
{
   const U v = *p;
   __sync_synchronize();
   return v;
}

template<class U>
BOOST_CONTAINER_FORCEINLINE U load(const volatile U *p, mo_seq_cst_t)
{
   const U v = *p;
   __sync_synchronize();
   return v;
}

template<class U>
BOOST_CONTAINER_FORCEINLINE void store(volatile U *p, U v, mo_relaxed_t)
{  *p = v;  }

template<class U>
BOOST_CONTAINER_FORCEINLINE void store(volatile U *p, U v, mo_release_t)
{
   __sync_synchronize();
   *p = v;
}

template<class U>
BOOST_CONTAINER_FORCEINLINE void store(volatile U *p, U v, mo_seq_cst_t)
{
   //The second barrier orders the store before later loads
   __sync_synchronize();
   *p = v;
   __sync_synchronize();
}

}  //namespace atomic_sync {

namespace atomic_backend = atomic_sync;

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#endif   //BOOST_CONTAINER_ATOMIC_MSVC / BOOST_CONTAINER_ATOMIC_GNU_SYNC

//////////////////////////////////////////////////////////////////////////////
//
//    Public functions of the MSVC and GNU_SYNC back ends
//
//////////////////////////////////////////////////////////////////////////////

namespace boost {
namespace container {
namespace dtl {

template<class O>
BOOST_CONTAINER_FORCEINLINE void atomic_thread_fence(O)
{
   (void)sizeof(atomic_check<mo_is_order<O>::value>);
   atomic_backend::acq_rel_fence();
}

BOOST_CONTAINER_FORCEINLINE void atomic_thread_fence(mo_relaxed_t)
{}

BOOST_CONTAINER_FORCEINLINE void atomic_thread_fence(mo_seq_cst_t)
{  atomic_backend::full_fence();  }

template<class O>
BOOST_CONTAINER_FORCEINLINE void atomic_signal_fence(O)
{
   (void)sizeof(atomic_check<mo_is_order<O>::value>);
   BOOST_CONTAINER_ATOMIC_COMPILER_FENCE
}

BOOST_CONTAINER_FORCEINLINE void atomic_signal_fence(mo_relaxed_t)
{}

template<class T, class O>
BOOST_CONTAINER_FORCEINLINE T atomic_load(const volatile T *p, O o)
{
   typedef atomic_type<T> traits;
   (void)sizeof(atomic_check<mo_is_load<O>::value>);
   return traits::from_rep(atomic_backend::load(reinterpret_cast<const volatile typename traits::rep*>(p), o));
}

template<class T, class O>
BOOST_CONTAINER_FORCEINLINE void atomic_store(volatile T *p, typename atomic_nd<T>::type v, O o)
{
   typedef atomic_type<T> traits;
   (void)sizeof(atomic_check<mo_is_store<O>::value>);
   atomic_backend::store(reinterpret_cast<volatile typename traits::rep*>(p), traits::to_rep(v), o);
}

template<class T, class O>
BOOST_CONTAINER_FORCEINLINE T atomic_exchange(volatile T *p, typename atomic_nd<T>::type v, O o)
{
   typedef atomic_type<T> traits;
   (void)sizeof(atomic_check<mo_is_order<O>::value>);
   return traits::from_rep(atomic_backend::exchange(reinterpret_cast<volatile typename traits::rep*>(p), traits::to_rep(v), o));
}

template<class T, class S, class F>
BOOST_CONTAINER_FORCEINLINE bool atomic_cas(volatile T *p, T &expected, typename atomic_nd<T>::type desired, S, F)
{
   typedef atomic_type<T> traits;
   typedef typename traits::rep rep;
   (void)sizeof(atomic_check<mo_is_order<S>::value && mo_is_load<F>::value>);
   #if defined(BOOST_CONTAINER_ATOMIC_MSVC)
   typedef typename atomic_msvc::cas_order<S, F>::type order;
   #else
   typedef S order;
   #endif
   const rep e = traits::to_rep(expected);
   const rep prev = atomic_backend::cas
      (reinterpret_cast<volatile rep*>(p), e, traits::to_rep(desired), order());
   expected = traits::from_rep(prev);
   return prev == e;
}

//The back ends have no weak compare-and-swap: the strong one is also a valid
//weak one
template<class T, class S, class F>
BOOST_CONTAINER_FORCEINLINE bool atomic_cas_weak(volatile T *p, T &expected, typename atomic_nd<T>::type desired, S s, F f)
{  return dtl::atomic_cas(p, expected, desired, s, f);  }

template<class T, class O>
BOOST_CONTAINER_FORCEINLINE T atomic_fetch_add(volatile T *p, typename atomic_nd<T>::type v, O o)
{
   typedef atomic_type<T> traits;
   (void)sizeof(atomic_check<traits::is_integer>);
   (void)sizeof(atomic_check<mo_is_order<O>::value>);
   return atomic_backend::fetch_add(reinterpret_cast<volatile typename traits::rep*>(p), v, o);
}

template<class T, class O>
BOOST_CONTAINER_FORCEINLINE T atomic_fetch_sub(volatile T *p, typename atomic_nd<T>::type v, O o)
{
   //Subtracting is adding the two's complement: the operation is modulo 2^N
   return dtl::atomic_fetch_add(p, T(T(0) - v), o);
}

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#endif   //!defined(BOOST_CONTAINER_ATOMIC_GNU)

//////////////////////////////////////////////////////////////////////////////
//
//    Functions common to all back ends
//
//////////////////////////////////////////////////////////////////////////////

namespace boost {
namespace container {
namespace dtl {

//Compare-and-swap with the failure order derived from the success order
template<class T, class O>
BOOST_CONTAINER_FORCEINLINE bool atomic_cas(volatile T *p, T &expected, typename atomic_nd<T>::type desired, O o)
{  return dtl::atomic_cas(p, expected, desired, o, typename mo_cas_failure<O>::type());  }

template<class T, class O>
BOOST_CONTAINER_FORCEINLINE bool atomic_cas_weak(volatile T *p, T &expected, typename atomic_nd<T>::type desired, O o)
{  return dtl::atomic_cas_weak(p, expected, desired, o, typename mo_cas_failure<O>::type());  }

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#endif   //BOOST_CONTAINER_DETAIL_ATOMIC_HPP
