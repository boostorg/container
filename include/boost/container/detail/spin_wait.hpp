//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Peter Dimov 2008.
// (C) Copyright Ion Gaztanaga 2005-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////
//
// The processor hint of a spin loop (BOOST_CONTAINER_SMT_PAUSE) and spin_wait,
// the back-off of a spin loop. Boost.Interprocess uses them too. They come
// from Boost.Interprocess (sync/spin/wait.hpp), that took parts of
// boost/smart_ptr/detail/yield_k.hpp. Many thanks to Peter Dimov.
//
//////////////////////////////////////////////////////////////////////////////

#ifndef BOOST_CONTAINER_DETAIL_SPIN_WAIT_HPP
#define BOOST_CONTAINER_DETAIL_SPIN_WAIT_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/move/detail/nsec_clock.hpp>   //nsec_clock
#include <boost/cstdint.hpp>

//////////////////////////////////////////////////////////////////////////////
//
//                   BOOST_CONTAINER_SMT_PAUSE
//
// Emits the processor hint that marks a spin loop. It saves power and, on
// simultaneous multithreading processors, hands the shared execution resources
// over to the sibling hardware threads, which is what lets the thread holding
// the lock make progress.
//
// Always defined: on processors with no such hint it expands to nothing, so
// spin_wait needs no conditional code.
//
//////////////////////////////////////////////////////////////////////////////

//Detect the portable x86 pause builtin (Clang, GCC 10 and later). Excluded on
//MSVC ARM targets, where the x86 spellings of the architecture macros are also
//defined but the builtin is not available.
#if defined(__has_builtin) && !defined(_M_ARM64EC) && !defined(_M_ARM64) && !defined(_M_ARM)
#  if __has_builtin(__builtin_ia32_pause) && !defined(__INTEL_COMPILER)
#     define BOOST_CONTAINER_HAS_BUILTIN_IA32_PAUSE
#  endif
#endif

//MSVC intrinsics: __yield or _mm_pause
#if defined(_MSC_VER)
#  include <intrin.h>
#endif

#if defined(BOOST_CONTAINER_HAS_BUILTIN_IA32_PAUSE)

//x86/x86-64 PAUSE, without inline assembly
#define BOOST_CONTAINER_SMT_PAUSE   __builtin_ia32_pause();

#elif defined(_MSC_VER) && ( defined(_M_ARM64EC) || defined(_M_ARM64) || defined(_M_ARM) )

#define BOOST_CONTAINER_SMT_PAUSE __yield();

#elif defined(_MSC_VER) && ( defined(_M_IX86) || defined(_M_X64) || defined(_M_AMD64) )

#define BOOST_CONTAINER_SMT_PAUSE _mm_pause();

#elif defined(__GNUC__) && ( defined(__i386__) || defined(__x86_64__) ) && !defined(_CRAYC)

#define BOOST_CONTAINER_SMT_PAUSE   __asm__ __volatile__("rep; nop" : : : "memory");

#elif defined(__GNUC__) &&\
      (  defined(__aarch64__) || defined(__ARM_ARCH_8A__)\
      || (defined(__ARM_ARCH) && __ARM_ARCH >= 7)\
      || defined(__ARM_ARCH_7__)   || defined(__ARM_ARCH_7A__)  || defined(__ARM_ARCH_7R__)\
      || defined(__ARM_ARCH_7M__)  || defined(__ARM_ARCH_7EM__) || defined(__ARM_ARCH_7S__)\
      || defined(__ARM_ARCH_6K__)  || defined(__ARM_ARCH_6KZ__) || defined(__ARM_ARCH_6ZK__) )

//YIELD, available on AArch64 and on 32 bit ARM since ARMv6K/ARMv7. Older ARM
//processors have no such hint, and the instruction does not even assemble.
#define BOOST_CONTAINER_SMT_PAUSE   __asm__ __volatile__("yield" : : : "memory");

#elif defined(__GNUC__) &&\
      ( defined(__powerpc__) || defined(__powerpc64__) || defined(__ppc__)\
     || defined(__ppc64__)   || defined(__PPC__)       || defined(__PPC64__) || defined(_ARCH_PPC) )

//Drop this thread's program priority to low while spinning and restore it to
//medium right afterwards, which is how a POWER processor is told to give its
//shared resources to the sibling threads. Both are "or rX,rX,rX" forms, which
//are plain no-ops on processors that don't implement the priority hints, so
//they are safe everywhere.
#define BOOST_CONTAINER_SMT_PAUSE   __asm__ __volatile__("or 1,1,1\n\tor 2,2,2" : : : "memory");

#elif defined(__GNUC__) && defined(__riscv)

//PAUSE (Zihintpause extension). It's encoded in the FENCE space and defined as
//a no-op on processors that don't implement it, so it's always safe to emit.
//It's written as an encoding rather than as the "pause" mnemonic because
//assemblers without Zihintpause support reject the mnemonic, notably on 32 bit
//RISC-V.
#define BOOST_CONTAINER_SMT_PAUSE   __asm__ __volatile__(".insn i 0x0F, 0, x0, x0, 0x010" : : : "memory");

#endif

#if !defined(BOOST_CONTAINER_SMT_PAUSE)

//No spin loop hint is known for this processor.
#define BOOST_CONTAINER_SMT_PAUSE

#endif

//////////////////////////////////////////////////////////////////////////////
//
//    Yield, sleep and core count
//
//////////////////////////////////////////////////////////////////////////////

//Windows: SwitchToThread, Sleep and GetSystemInfo. POSIX: sched_yield,
//nanosleep and sysconf.
#if !defined(__CYGWIN__) && (defined(_WIN32) || defined(__WIN32__) || defined(WIN32))
#  define BOOST_CONTAINER_SPIN_WAIT_WINDOWS
#  include <boost/container/detail/winapi.hpp>
#else
#  define BOOST_CONTAINER_SPIN_WAIT_POSIX
#  include <sched.h>     //sched_yield
#  include <time.h>      //nanosleep
#  if defined(BOOST_HAS_UNISTD_H)
#     include <unistd.h> //sysconf
#  endif
#endif

namespace boost {
namespace container {
namespace dtl {

//Gives the processor to another thread that is ready to run, if there is one.
inline void spin_thread_yield()
{
   #if defined(BOOST_CONTAINER_SPIN_WAIT_WINDOWS)
   //SwitchToThread only gives the processor to a thread of the same processor.
   //If there is none, Sleep(0) tries the threads of the other processors.
   if(!SwitchToThread()){
      Sleep(0);
   }
   #elif defined(BOOST_CONTAINER_SPIN_WAIT_POSIX)
   (void)::sched_yield();
   #endif
}

//Sleeps for the shortest time that the system gives: about 1 ms on POSIX
//systems. On Windows Sleep(1) waits until the next timer interrupt, usually
//15.6 ms, unless the process asks for a higher timer resolution.
inline void spin_thread_sleep_tick()
{
   #if defined(BOOST_CONTAINER_SPIN_WAIT_WINDOWS)
   Sleep(1);
   #elif defined(BOOST_CONTAINER_SPIN_WAIT_POSIX)
   struct timespec ts;
   ts.tv_sec  = 0;
   ts.tv_nsec = 1000000;   //1 ms
   (void)::nanosleep(&ts, 0);
   #endif
}

//Returns the number of processors, or 0 if it is not known.
inline unsigned int spin_num_cores()
{
   #if defined(BOOST_CONTAINER_SPIN_WAIT_WINDOWS)
   winapi::system_info si;
   GetSystemInfo(reinterpret_cast< ::_SYSTEM_INFO *>(&si));
   return static_cast<unsigned int>(si.dwNumberOfProcessors);
   #elif defined(BOOST_CONTAINER_SPIN_WAIT_POSIX) && defined(_SC_NPROCESSORS_ONLN)
   const long n = ::sysconf(_SC_NPROCESSORS_ONLN);
   return n > 0 ? static_cast<unsigned int>(n) : 0u;
   #else
   return 0u;
   #endif
}

//Only "one core or more" is used: with one core, spinning can't succeed,
//because the thread that holds the lock does not run. The value is read once,
//when the program starts. If the number of cores is not known, more than one
//core is supposed.
template<int Dummy = 0>
struct spin_multicore_holder
{
   static const bool value;
};

template<int Dummy>
const bool spin_multicore_holder<Dummy>::value = spin_num_cores() != 1u;

//////////////////////////////////////////////////////////////////////////////
//
//    spin_wait
//
//////////////////////////////////////////////////////////////////////////////

//! Waits in steps: each call to yield() is one step.
//!
//! 1. The busy steps: the first quarter do no operation, for a lock that is
//!    about to be released, and the rest do a CPU pause (BOOST_CONTAINER_SMT_PAUSE).
//! 2. The yield steps, for yield_nsec nanoseconds: each gives the processor to
//!    another thread that is ready to run.
//! 3. The sleep steps: each sleeps for the shortest time the system gives.
//!
//! In a system with one core there are no busy steps, as the thread that
//! this thread waits for can't run while it spins.
//!
//! To spin for a short time before blocking on an operating system object,
//! call busy_yield() instead of yield(): it does only the busy steps.
//!
//! No clock is read in the busy steps. The yield steps end after a time, not
//! after a number of steps, because the time of a yield depends on the processor,
//! the system and the virtualization. The clock is read once every
//! yield_clock_steps yield steps. A sleep step waits for the next timer
//! interrupt (usually 15.6 ms on Windows) and no other thread wakes the sleeping
//! thread. If the lock is given back within the yield steps, as is usual when
//! many threads take it, the thread does not sleep.
class spin_wait
{
   public:

   //! The number of busy steps of a default constructed spin_wait
   static const unsigned int nop_pause_limit = 32u;

   //! The time of the yield steps, in nanoseconds. With a short time (16
   //! yields take about 7 us) the waiters of a contended lock often sleep,
   //! and on Windows each sleep delays them about 15 ms.
   static const boost::uint32_t yield_nsec = 1000000u;

   //! The clock is read once every yield_clock_steps yield steps
   static const unsigned int yield_clock_steps = 32u;

   spin_wait()
      : m_k(0u), m_busy_limit(nop_pause_limit), m_sleep(false), m_yield_start(0u)
   {}

   //! Constructs a spin_wait with busy_lim busy steps. The first quarter
   //! of them do no operation, the rest do a CPU pause.
   explicit spin_wait(unsigned int busy_lim)
      : m_k(0u), m_busy_limit(busy_lim), m_sleep(false), m_yield_start(0u)
   {}

   //! Returns the number of steps done since the construction or the last reset()
   unsigned int count() const
   {  return m_k;  }

   //! Returns the number of busy steps
   unsigned int busy_limit() const
   {  return m_busy_limit;  }

   //! Does one busy step, the same as yield() does in that step, and returns
   //! true. If the busy steps are exhausted, or the system has one core,
   //! returns false and does nothing: then the caller must block, or call
   //! yield() to yield or sleep.
   bool busy_yield()
   {
      this->init();
      if(m_k >= m_busy_limit){
         return false;
      }
      //The first quarter of the busy steps do no operation
      if(m_k >= (m_busy_limit >> 2u)){
         BOOST_CONTAINER_SMT_PAUSE
      }
      ++m_k;
      return true;
   }

   //! Does one step: a busy step, a yield or a sleep.
   void yield()
   {
      this->init();
      //Busy steps with no operation
      if(m_k < (m_busy_limit >> 2u)){
      }
      //Busy steps with a CPU pause
      else if(m_k < m_busy_limit){
         BOOST_CONTAINER_SMT_PAUSE
      }
      //Yield steps: the first one reads the start time, and then the clock
      //is read once every yield_clock_steps steps
      else if(!m_sleep){
         const unsigned int yields = m_k - m_busy_limit;
         if(!yields){
            m_yield_start = boost::move_detail::nsec_clock();
         }
         else if(!(yields % yield_clock_steps)){
            m_sleep = (boost::move_detail::nsec_clock() - m_yield_start) >= yield_nsec;
         }
         spin_thread_yield();
      }
      //Sleep steps
      else{
         spin_thread_sleep_tick();
      }
      //After many sleep steps, do not let the counter go back to zero
      if(m_k != ~0u){
         ++m_k;
      }
   }

   //! Starts again with the busy steps
   void reset()
   {
      m_k = 0u;
      m_sleep = false;
   }

   private:

   //Before the first step: with one core, skip the busy steps
   void init()
   {
      if(!m_k && !spin_multicore_holder<>::value){
         m_k = m_busy_limit;
      }
   }

   unsigned int m_k;
   const unsigned int m_busy_limit;
   bool m_sleep;
   boost::uint64_t m_yield_start;
};

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#include <boost/container/detail/config_end.hpp>

#endif   //BOOST_CONTAINER_DETAIL_SPIN_WAIT_HPP
