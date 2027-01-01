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
// A spin mutex with an adaptive back-off, ported from Boost.Interprocess
// (sync/spin/mutex.hpp and sync/spin/wait.hpp, the latter deriving in turn
// from boost/smart_ptr/detail/yield_k.hpp - many thanks to Peter Dimov).
//
// It exists because the spin lock dlmalloc ships with, and the one
// detail/mutex.hpp copied from it, back off by counting raw iterations and
// calling sched_yield()/SleepEx(50) every 64 of them. That has two problems:
// it never emits the processor's spin-loop hint, so on a simultaneous
// multithreading core the spinning thread keeps the execution resources the
// lock holder needs to make progress; and it jumps straight from a tight loop
// to a syscall, which is far too abrupt for the very short critical sections
// an allocator has.
//
// The back-off is spin_wait (detail/spin_wait.hpp), in four phases:
//    1. a few plain re-reads, for a lock that is about to be released,
//    2. re-reads separated by the architecture's pause/yield hint,
//    3. a few yields, giving the core to a thread that is ready to run,
//    4. sleeping for the shortest time the system gives, for a lock held
//       a long time.
//
// Two types are provided:
//    - spin_mutex_t, a POD holding one 32-bit word, plus free functions. Zero
//      is the unlocked state, so zero-initialized memory is a valid unlocked
//      mutex. This is the type dlmalloc uses through MLOCK_T, where it has to
//      live inside C structs.
//    - spin_mutex, the ordinary C++ class wrapping it.
//
//////////////////////////////////////////////////////////////////////////////

#ifndef BOOST_CONTAINER_DETAIL_SPIN_MUTEX_HPP
#define BOOST_CONTAINER_DETAIL_SPIN_MUTEX_HPP

#ifndef BOOST_CONFIG_HPP
#  include <boost/config.hpp>
#endif

#if defined(BOOST_HAS_PRAGMA_ONCE)
#  pragma once
#endif

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/detail/atomic.hpp>
#include <boost/container/detail/spin_wait.hpp>
#include <boost/cstdint.hpp>

//This mutex is always a real lock. There is no single-threaded degradation
//and no way to ask for one: it guards, among other things, the dlmalloc heap,
//which is process-wide and shared between the modules of a process, so a
//variant that locks nothing would be a silent data race rather than an
//optimization. atomic.hpp stops the compilation if the compiler has no atomic
//operations.

namespace boost {
namespace container {
namespace dtl {

//////////////////////////////////////////////////////////////////////////////
//
//    spin_mutex_t: a POD mutex, for use inside C structures
//
//////////////////////////////////////////////////////////////////////////////

//Zero is the unlocked state, so zero-initialized storage is an unlocked mutex.
struct spin_mutex_t
{
   volatile boost::uint32_t m_s;
};

BOOST_CONTAINER_FORCEINLINE void spin_mutex_init(spin_mutex_t *m)
{  m->m_s = 0u;  }

//Returns true when this thread took the mutex.
BOOST_CONTAINER_FORCEINLINE bool spin_mutex_try_lock(spin_mutex_t *m)
{
   //Taking the mutex must be an acquire, so that everything the previous owner
   //did before releasing it is visible here. Nothing has to be ordered when the
   //mutex is already taken and the swap fails: writing 1 over a 1 changes
   //nothing, which is why an unconditional exchange is enough here and the
   //compare-and-swap Interprocess uses is not needed.
   const boost::uint32_t prev = atomic_exchange(&m->m_s, 1u, mo_acquire);
   //A zero previous value means this thread performed the swap and owns the
   //mutex. Re-reading m_s would add nothing: no other thread can change it
   //while it is owned here.
   return prev == 0u;
}

//The back-off loop is kept out of line so that taking a free lock is just the
//exchange and a branch, which is the shape of dlmalloc's own
//"CAS_LOCK(sl)? spin_acquire_lock(sl) : 0" macro. Inlining the spin loop into
//every call site measurably costs the uncontended path, which every program
//pays whether or not it has threads.
//A function template rather than a plain function: templates already have
//vague linkage, so this needs no "inline" keyword - and EDG-based front ends
//(nvc++) warn when a routine is marked both "inline" and "noinline".
template<int Dummy>
BOOST_NOINLINE void spin_mutex_lock_slow(spin_mutex_t *m)
{
   spin_wait swait;
   do{
      //Re-read before trying again: an exchange on a word another core owns
      //costs an exclusive cache line each time, while a read only needs a
      //shared one. Only attempt the swap once the lock looks free.
      while(atomic_load(&m->m_s, mo_relaxed) != 0u){
         swait.yield();
      }
   } while(!spin_mutex_try_lock(m));
}

BOOST_CONTAINER_FORCEINLINE void spin_mutex_lock(spin_mutex_t *m)
{
   if(!spin_mutex_try_lock(m))
      spin_mutex_lock_slow<0>(m);
}

BOOST_CONTAINER_FORCEINLINE void spin_mutex_unlock(spin_mutex_t *m)
{
   //Only the owner unlocks, and no other thread can change m_s while it is
   //owned, so nothing has to be compared: a store is enough. It must be a
   //release, so that everything done inside the critical section is visible to
   //the next thread that takes the mutex.
   atomic_store(&m->m_s, 0u, mo_release);
}

//////////////////////////////////////////////////////////////////////////////
//
//    spin_mutex: the C++ wrapper
//
//////////////////////////////////////////////////////////////////////////////

class spin_mutex
{
   spin_mutex(const spin_mutex &);
   spin_mutex &operator=(const spin_mutex &);

   public:
   spin_mutex()
   {  spin_mutex_init(&m_lock);  }

   void lock()
   {  spin_mutex_lock(&m_lock);  }

   bool try_lock()
   {  return spin_mutex_try_lock(&m_lock);  }

   void unlock()
   {  spin_mutex_unlock(&m_lock);  }

   private:
   spin_mutex_t m_lock;
};

}  //namespace dtl {
}  //namespace container {
}  //namespace boost {

#include <boost/container/detail/config_end.hpp>

#endif   //BOOST_CONTAINER_DETAIL_SPIN_MUTEX_HPP
