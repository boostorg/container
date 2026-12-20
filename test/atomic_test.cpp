//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/detail/atomic.hpp>
#include <boost/container/detail/spin_wait.hpp>
#include <boost/cstdint.hpp>
#include <cstddef>
#include "lightweight_test.hpp"

#if !defined(BOOST_NO_CXX11_HDR_THREAD)
#include <thread>
#include <vector>
#endif

using namespace boost::container::dtl;

//////////////////////////////////////////////////////////////////////////////
//
//    Single thread tests: each operation, with each memory order it allows
//
//////////////////////////////////////////////////////////////////////////////

template<class T>
struct values;

template<>
struct values<boost::uint32_t>
{
   static boost::uint32_t a() {  return 0x01234567u;  }
   static boost::uint32_t b() {  return 0x89ABCDEFu;  }
   static boost::uint32_t c() {  return 0xFFFFFFFFu;  }
};

#if defined(BOOST_CONTAINER_HAS_ATOMIC64)
template<>
struct values<boost::uint64_t>
{
   //The high and low halves are different, so a load or store that is
   //split in two halves gives a wrong value
   static boost::uint64_t a() {  return (boost::uint64_t(0x01234567u) << 32u) | 0x89ABCDEFu;  }
   static boost::uint64_t b() {  return (boost::uint64_t(0xFEDCBA98u) << 32u) | 0x76543210u;  }
   static boost::uint64_t c() {  return ~boost::uint64_t(0);  }
};
#endif

int g_objects[3];

template<>
struct values<int*>
{
   static int *a() {  return &g_objects[0];  }
   static int *b() {  return &g_objects[1];  }
   static int *c() {  return &g_objects[2];  }
};

template<class T, class O>
void test_load_store(O o_load, O o_store)
{
   volatile T v = values<T>::a();
   BOOST_TEST(atomic_load(&v, o_load) == values<T>::a());
   atomic_store(&v, values<T>::b(), o_store);
   BOOST_TEST(atomic_load(&v, o_load) == values<T>::b());
}

template<class T, class O>
void test_load(O o)
{
   volatile T v = values<T>::c();
   //A load must not write: it is used on read-only memory
   for(int i = 0; i != 3; ++i){
      BOOST_TEST(atomic_load(&v, o) == values<T>::c());
   }
   const volatile T cv = values<T>::a();
   BOOST_TEST(atomic_load(&cv, o) == values<T>::a());
}

template<class T, class O>
void test_store(O o)
{
   volatile T v = values<T>::a();
   atomic_store(&v, values<T>::c(), o);
   BOOST_TEST(atomic_load(&v, mo_relaxed) == values<T>::c());
}

template<class T, class O>
void test_exchange(O o)
{
   volatile T v = values<T>::a();
   BOOST_TEST(atomic_exchange(&v, values<T>::b(), o) == values<T>::a());
   BOOST_TEST(atomic_exchange(&v, values<T>::c(), o) == values<T>::b());
   BOOST_TEST(atomic_load(&v, mo_relaxed) == values<T>::c());
}

template<class T, class S, class F>
void test_cas(S s, F f)
{
   volatile T v = values<T>::a();

   //Failure: no store, and "expected" gets the current value
   T expected = values<T>::b();
   BOOST_TEST(!atomic_cas(&v, expected, values<T>::c(), s, f));
   BOOST_TEST(expected == values<T>::a());
   BOOST_TEST(atomic_load(&v, mo_relaxed) == values<T>::a());

   //Success: store, and "expected" doesn't change
   BOOST_TEST(atomic_cas(&v, expected, values<T>::c(), s, f));
   BOOST_TEST(expected == values<T>::a());
   BOOST_TEST(atomic_load(&v, mo_relaxed) == values<T>::c());

   //The weak form can fail spuriously, so it is used in a loop
   expected = values<T>::c();
   while(!atomic_cas_weak(&v, expected, values<T>::b(), s, f)){
      BOOST_TEST(expected == values<T>::c());
   }
   BOOST_TEST(expected == values<T>::c());
   BOOST_TEST(atomic_load(&v, mo_relaxed) == values<T>::b());

   expected = values<T>::a();
   BOOST_TEST(!atomic_cas_weak(&v, expected, values<T>::c(), s, f));
   BOOST_TEST(expected == values<T>::b());
}

//The forms without the failure order
template<class T, class O>
void test_cas(O o)
{
   volatile T v = values<T>::a();
   T expected = values<T>::b();
   BOOST_TEST(!atomic_cas(&v, expected, values<T>::c(), o));
   BOOST_TEST(expected == values<T>::a());
   BOOST_TEST(atomic_cas(&v, expected, values<T>::c(), o));
   BOOST_TEST(atomic_load(&v, mo_relaxed) == values<T>::c());

   expected = values<T>::c();
   while(!atomic_cas_weak(&v, expected, values<T>::a(), o)){}
   BOOST_TEST(atomic_load(&v, mo_relaxed) == values<T>::a());
}

template<class T, class O>
void test_fetch_add_sub(O o)
{
   volatile T v = 0;
   BOOST_TEST(atomic_fetch_add(&v, 1, o) == 0u);
   BOOST_TEST(atomic_fetch_add(&v, 2, o) == 1u);
   BOOST_TEST(atomic_fetch_sub(&v, 1, o) == 3u);
   BOOST_TEST(atomic_load(&v, mo_relaxed) == 2u);

   //Modulo 2^N
   atomic_store(&v, values<T>::c(), mo_relaxed);
   BOOST_TEST(atomic_fetch_add(&v, 1, o) == values<T>::c());
   BOOST_TEST(atomic_load(&v, mo_relaxed) == 0u);
   BOOST_TEST(atomic_fetch_sub(&v, 1, o) == 0u);
   BOOST_TEST(atomic_load(&v, mo_relaxed) == values<T>::c());

   //A carry from the low half to the high half. The sum is not a constant,
   //because old MSVC versions warn about the wrap of a uint32 (C4307)
   T next = T(0xFFFFFFFFu);
   ++next;
   atomic_store(&v, T(0xFFFFFFFFu), mo_relaxed);
   BOOST_TEST(atomic_fetch_add(&v, 1, o) == T(0xFFFFFFFFu));
   BOOST_TEST(atomic_load(&v, mo_relaxed) == next);
   BOOST_TEST(atomic_fetch_sub(&v, 1, o) == next);
   BOOST_TEST(atomic_load(&v, mo_relaxed) == T(0xFFFFFFFFu));
}

template<class O>
void test_fences(O o)
{
   atomic_thread_fence(o);
   atomic_signal_fence(o);
}

template<class T>
void test_type()
{
   test_load<T>(mo_relaxed);
   test_load<T>(mo_consume);
   test_load<T>(mo_acquire);
   test_load<T>(mo_seq_cst);

   test_store<T>(mo_relaxed);
   test_store<T>(mo_release);
   test_store<T>(mo_seq_cst);

   test_load_store<T>(mo_relaxed, mo_relaxed);
   test_load_store<T>(mo_seq_cst, mo_seq_cst);

   test_exchange<T>(mo_relaxed);
   test_exchange<T>(mo_consume);
   test_exchange<T>(mo_acquire);
   test_exchange<T>(mo_release);
   test_exchange<T>(mo_acq_rel);
   test_exchange<T>(mo_seq_cst);

   test_cas<T>(mo_relaxed, mo_relaxed);
   test_cas<T>(mo_acquire, mo_relaxed);
   test_cas<T>(mo_acquire, mo_acquire);
   test_cas<T>(mo_release, mo_relaxed);
   test_cas<T>(mo_release, mo_acquire);
   test_cas<T>(mo_acq_rel, mo_relaxed);
   test_cas<T>(mo_acq_rel, mo_acquire);
   test_cas<T>(mo_seq_cst, mo_relaxed);
   test_cas<T>(mo_seq_cst, mo_acquire);
   test_cas<T>(mo_seq_cst, mo_seq_cst);

   test_cas<T>(mo_relaxed);
   test_cas<T>(mo_consume);
   test_cas<T>(mo_acquire);
   test_cas<T>(mo_release);
   test_cas<T>(mo_acq_rel);
   test_cas<T>(mo_seq_cst);
}

template<class T>
void test_integer_type()
{
   test_type<T>();
   test_fetch_add_sub<T>(mo_relaxed);
   test_fetch_add_sub<T>(mo_consume);
   test_fetch_add_sub<T>(mo_acquire);
   test_fetch_add_sub<T>(mo_release);
   test_fetch_add_sub<T>(mo_acq_rel);
   test_fetch_add_sub<T>(mo_seq_cst);
}

//////////////////////////////////////////////////////////////////////////////
//
//    Multithread tests
//
//////////////////////////////////////////////////////////////////////////////

#if !defined(BOOST_NO_CXX11_HDR_THREAD)

const unsigned num_threads = 4;
const unsigned num_iterations = 200000;

//fetch_add from several threads: no increment is lost
template<class T>
void test_mt_fetch_add()
{
   //A 64-bit local on 32-bit x86 is not always aligned to 8 without this
   BOOST_ALIGNMENT(8) volatile T counter = 0;
   std::vector<std::thread> threads;
   for(unsigned t = 0; t != num_threads; ++t){
      threads.push_back(std::thread([&counter]{
         for(unsigned i = 0; i != num_iterations; ++i){
            atomic_fetch_add(&counter, 1, mo_relaxed);
         }
      }));
   }
   for(unsigned t = 0; t != num_threads; ++t){
      threads[t].join();
   }
   BOOST_TEST(atomic_load(&counter, mo_relaxed) == T(num_threads*num_iterations));
}

//A compare-and-swap loop that increments by a value that changes the high
//and the low half: no increment is lost, and no value is torn
template<class T>
void test_mt_cas()
{
   const T step = T(T(values<T>::a()) | T(1u));
   //A 64-bit local on 32-bit x86 is not always aligned to 8 without this
   BOOST_ALIGNMENT(8) volatile T counter = 0;
   std::vector<std::thread> threads;
   for(unsigned t = 0; t != num_threads; ++t){
      threads.push_back(std::thread([&counter, step]{
         for(unsigned i = 0; i != num_iterations; ++i){
            T expected = atomic_load(&counter, mo_relaxed);
            while(!atomic_cas_weak(&counter, expected, T(expected + step), mo_relaxed)){}
         }
      }));
   }
   for(unsigned t = 0; t != num_threads; ++t){
      threads[t].join();
   }
   BOOST_TEST(atomic_load(&counter, mo_relaxed) == T(step*T(num_threads*num_iterations)));
}

//Loads and stores of two values: a reader sees one of them, never a mix of
//both (a torn value)
template<class T>
void test_mt_no_tearing()
{
   BOOST_ALIGNMENT(8) volatile T v = values<T>::a();
   //Precondition of the atomic operations
   BOOST_TEST(reinterpret_cast<std::size_t>(&v) % sizeof(T) == 0u);
   volatile boost::uint32_t done = 0;
   volatile boost::uint32_t torn = 0;
   std::thread writer([&]{
      for(unsigned i = 0; i != num_iterations*4; ++i){
         atomic_store(&v, (i & 1u) ? values<T>::a() : values<T>::b(), mo_relaxed);
      }
      atomic_store(&done, 1u, mo_release);
   });
   std::thread reader([&]{
      while(!atomic_load(&done, mo_acquire)){
         const T r = atomic_load(&v, mo_relaxed);
         if(r != values<T>::a() && r != values<T>::b()){
            atomic_store(&torn, 1u, mo_relaxed);
         }
      }
   });
   writer.join();
   reader.join();
   BOOST_TEST(atomic_load(&torn, mo_relaxed) == 0u);
}

//Message passing: the data that the writer stores before a release store is
//visible after the acquire (or consume) load that reads the flag
struct message
{
   boost::uint32_t data[4];
};

template<class O>
void test_mt_message_passing(O o)
{
   for(unsigned round = 0; round != 1000; ++round){
      message msg = {{0, 0, 0, 0}};
      message * volatile ptr = 0;
      std::thread writer([&]{
         msg.data[0] = round + 1; msg.data[1] = round + 2; msg.data[2] = round + 3; msg.data[3] = round + 4;
         atomic_store(&ptr, &msg, mo_release);
      });
      message *p;
      while((p = atomic_load(&ptr, o)) == 0){}
      BOOST_TEST(p->data[0] == round + 1);
      BOOST_TEST(p->data[3] == round + 4);
      writer.join();
   }
}

//A spin lock made with exchange (acquire) and store (release) protects a
//non-atomic counter
template<class T>
void test_mt_spin_lock()
{
   volatile boost::uint32_t lock = 0;
   T counter = 0;
   std::vector<std::thread> threads;
   for(unsigned t = 0; t != num_threads; ++t){
      threads.push_back(std::thread([&]{
         for(unsigned i = 0; i != num_iterations/4; ++i){
            while(atomic_exchange(&lock, 1u, mo_acquire)){}
            ++counter;
            atomic_store(&lock, 0u, mo_release);
         }
      }));
   }
   for(unsigned t = 0; t != num_threads; ++t){
      threads[t].join();
   }
   BOOST_TEST(counter == T(num_threads*(num_iterations/4)));
}

//Dekker: with seq_cst stores and loads, both threads can't read 0
void test_mt_dekker()
{
   for(unsigned round = 0; round != 2000; ++round){
      volatile boost::uint32_t x = 0, y = 0;
      boost::uint32_t rx = 1, ry = 1;
      volatile boost::uint32_t go = 0;
      std::thread t1([&]{
         while(!atomic_load(&go, mo_acquire)){}
         atomic_store(&x, 1u, mo_seq_cst);
         ry = atomic_load(&y, mo_seq_cst);
      });
      std::thread t2([&]{
         while(!atomic_load(&go, mo_acquire)){}
         atomic_store(&y, 1u, mo_seq_cst);
         rx = atomic_load(&x, mo_seq_cst);
      });
      atomic_store(&go, 1u, mo_release);
      t1.join();
      t2.join();
      BOOST_TEST(rx == 1u || ry == 1u);
   }
}

//Dekker with relaxed operations and seq_cst fences. ThreadSanitizer doesn't
//support fences
#if defined(BOOST_CONTAINER_ATOMIC_TSAN)
void test_mt_dekker_fence()
{}
#else
void test_mt_dekker_fence()
{
   for(unsigned round = 0; round != 2000; ++round){
      volatile boost::uint32_t x = 0, y = 0;
      boost::uint32_t rx = 1, ry = 1;
      volatile boost::uint32_t go = 0;
      std::thread t1([&]{
         while(!atomic_load(&go, mo_acquire)){}
         atomic_store(&x, 1u, mo_relaxed);
         atomic_thread_fence(mo_seq_cst);
         ry = atomic_load(&y, mo_relaxed);
      });
      std::thread t2([&]{
         while(!atomic_load(&go, mo_acquire)){}
         atomic_store(&y, 1u, mo_relaxed);
         atomic_thread_fence(mo_seq_cst);
         rx = atomic_load(&x, mo_relaxed);
      });
      atomic_store(&go, 1u, mo_release);
      t1.join();
      t2.join();
      BOOST_TEST(rx == 1u || ry == 1u);
   }
}

#endif   //#if defined(BOOST_CONTAINER_ATOMIC_TSAN)
#endif   //#if !defined(BOOST_NO_CXX11_HDR_THREAD)

//////////////////////////////////////////////////////////////////////////////
//
//    spin_wait: the back-off of a spin loop
//
//////////////////////////////////////////////////////////////////////////////

//busy_yield must do busy_limit steps in a system with more than one core and
//none in a system with one core. Then it must return false and do nothing.
void test_busy_yield(spin_wait &swait)
{
   const unsigned int expected =
      spin_multicore_holder<>::value ? swait.busy_limit() : 0u;

   //Count the busy steps
   unsigned int steps = 0u;
   while(swait.busy_yield()){
      ++steps;
      BOOST_TEST(steps <= swait.busy_limit());
   }
   BOOST_TEST(steps == expected);

   //The busy steps are exhausted
   BOOST_TEST(!swait.busy_yield());
   BOOST_TEST(!swait.busy_yield());

   //yield continues with the yield and sleep steps
   const unsigned int count = swait.count();
   for(unsigned int i = 0u; i != 4u; ++i){
      swait.yield();
   }
   BOOST_TEST(swait.count() == count + 4u);

   //After a reset, the busy steps start again
   swait.reset();
   steps = 0u;
   while(swait.busy_yield()){
      ++steps;
   }
   BOOST_TEST(steps == expected);
}

void test_spin_wait()
{
   //The number of cores is known on the tested systems
   BOOST_TEST(spin_num_cores() != 0u);

   //Default busy steps
   {
      spin_wait swait;
      BOOST_TEST(swait.busy_limit() == spin_wait::nop_pause_limit);
      test_busy_yield(swait);
   }

   //Other busy steps
   {
      spin_wait swait(128u);
      BOOST_TEST(swait.busy_limit() == 128u);
      test_busy_yield(swait);
   }

   //No busy steps
   {
      spin_wait swait(0u);
      BOOST_TEST(!swait.busy_yield());
      swait.yield();
      BOOST_TEST(swait.count() == 1u);
   }

   //yield must do the busy steps first, then the yield and sleep steps
   {
      spin_wait swait(8u);
      for(unsigned int i = 0u; i != 8u; ++i){
         swait.yield();
      }
      BOOST_TEST(!swait.busy_yield());
      for(unsigned int i = 0u; i != 2u*spin_wait::yield_clock_steps; ++i){
         swait.yield();
      }
      //With one core the first step skips the busy steps
      const unsigned int skipped = spin_multicore_holder<>::value ? 0u : 8u;
      BOOST_TEST(swait.count() == skipped + 8u + 2u*spin_wait::yield_clock_steps);
   }

   //The yield steps end after yield_nsec: then each step sleeps
   {
      spin_wait swait(0u);

      //Yield for two times yield_nsec
      const boost::uint64_t start = boost::move_detail::nsec_clock();
      while((boost::move_detail::nsec_clock() - start) < 2u*boost::uint64_t(spin_wait::yield_nsec)){
         swait.yield();
      }

      //The clock is read once every yield_clock_steps steps
      for(unsigned int i = 0u; i != spin_wait::yield_clock_steps; ++i){
         swait.yield();
      }

      //A sleep step takes at least 100 us
      boost::uint64_t t = boost::move_detail::nsec_clock();
      swait.yield();
      t = boost::move_detail::nsec_clock() - t;
      BOOST_TEST(t >= 100000u);

      //After reset the yield steps start again: at least one of them is short
      swait.reset();
      bool short_yield = false;
      for(unsigned int i = 0u; i != 8u && !short_yield; ++i){
         t = boost::move_detail::nsec_clock();
         swait.yield();
         short_yield = (boost::move_detail::nsec_clock() - t) < 100000u;
      }
      BOOST_TEST(short_yield);
   }
}

int main()
{
   test_integer_type<boost::uint32_t>();
   #if defined(BOOST_CONTAINER_HAS_ATOMIC64)
   test_integer_type<boost::uint64_t>();
   #endif
   test_type<int*>();

   test_fences(mo_relaxed);
   test_fences(mo_consume);
   test_fences(mo_acquire);
   test_fences(mo_release);
   test_fences(mo_acq_rel);
   test_fences(mo_seq_cst);

   test_spin_wait();

   #if !defined(BOOST_NO_CXX11_HDR_THREAD)
   test_mt_fetch_add<boost::uint32_t>();
   test_mt_cas<boost::uint32_t>();
   test_mt_spin_lock<boost::uint32_t>();
   #if defined(BOOST_CONTAINER_HAS_ATOMIC64)
   test_mt_fetch_add<boost::uint64_t>();
   test_mt_cas<boost::uint64_t>();
   test_mt_no_tearing<boost::uint64_t>();
   #endif
   test_mt_no_tearing<int*>();
   test_mt_message_passing(mo_acquire);
   test_mt_message_passing(mo_consume);
   test_mt_message_passing(mo_seq_cst);
   test_mt_dekker();
   test_mt_dekker_fence();
   #endif

   return boost::report_errors();
}
