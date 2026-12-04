//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_rotate.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <boost/move/core.hpp>
#include <cstddef>

using namespace boost::container;
using test_detail::movable_int;

//Segmented ranges with random-access iterators at every level
typedef test_detail::seg_random_access_tag segmented_random_access_tag;

//Fills c with n elements of values 0, 1, ... in segments of block elements
template<class T>
void make_blocks(test_detail::seg_vector<T, segmented_random_access_tag> &c, std::size_t n, std::size_t block)
{
   boost::container::vector<int> vals(n);
   for(std::size_t i = 0; i != n; ++i)
      vals[i] = int(i);
   for(std::size_t i = 0; i < n; i += block)
      c.add_segment_from_ints(&vals[i], &vals[0] + (i + block < n ? i + block : n));
}

void test_rotate_seg()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t r = segmented_rotate(sv.begin(), test_detail::iter_at(sv, 4), sv.end());

   BOOST_TEST(r == test_detail::iter_at(sv, 5));
   const int expected[] = {5, 6, 7, 8, 9, 1, 2, 3, 4};
   iter_t it = sv.begin();
   for(std::size_t i = 0; i != 9; ++i, ++it)
      BOOST_TEST_EQ(*it, expected[i]);
}

void test_rotate_empty_parts()
{
   boost::container::vector<int> v;
   for(int i = 0; i != 5; ++i)
      v.push_back(i);
   //middle == first: nothing moves and the result is last
   BOOST_TEST(segmented_rotate(v.begin(), v.begin(), v.end()) == v.end());
   //middle == last: nothing moves and the result is first
   BOOST_TEST(segmented_rotate(v.begin(), v.end(), v.end()) == v.begin());
   //Empty range
   BOOST_TEST(segmented_rotate(v.begin() + 2, v.begin() + 2, v.begin() + 2) == v.begin() + 2);
   for(int i = 0; i != 5; ++i)
      BOOST_TEST_EQ(v[std::size_t(i)], i);
}

void test_rotate_non_segmented()
{
   boost::container::vector<int> v;
   for(int i = 0; i != 7; ++i)
      v.push_back(i);
   BOOST_TEST(segmented_rotate(v.begin(), v.begin() + 2, v.end()) == v.begin() + 5);
   const int expected[] = {2, 3, 4, 5, 6, 0, 1};
   for(std::size_t i = 0; i != 7; ++i)
      BOOST_TEST_EQ(v[i], expected[i]);
}

//Segmented random-access iterators: block swaps across the ends of the
//segments, for all the positions of middle
template<class T>
void test_rotate_segmented_random_access_impl(std::size_t block)
{
   typedef test_detail::seg_vector<T, segmented_random_access_tag> cont_t;
   typedef typename cont_t::iterator iter_t;
   static const std::size_t sizes[] = {1, 2, 3, 7, 8, 9, 31, 64, 100};
   for(std::size_t off = 0; off < 10; off += 3) {
      for(std::size_t s = 0; s != sizeof(sizes)/sizeof(sizes[0]); ++s) {
         const std::size_t n = sizes[s];
         for(std::size_t mid = 0; mid <= n; ++mid) {
            cont_t c;
            make_blocks(c, off + n + 2, block);
            const iter_t first = c.begin() + std::ptrdiff_t(off);
            const iter_t r = segmented_rotate
               (first, first + std::ptrdiff_t(mid), first + std::ptrdiff_t(n));
            BOOST_TEST(r == first + std::ptrdiff_t(n - mid));
            iter_t it = c.begin();
            for(std::size_t i = 0; i != off + n + 2; ++i, ++it) {
               const int expected = (i >= off && i < off + n)
                  ? int(off + (i - off + mid) % n) : int(i);
               if(test_detail::seg_value_of(*it) != expected) {
                  BOOST_TEST_EQ(test_detail::seg_value_of(*it), expected);
                  return;
               }
            }
         }
      }
   }
}

//Parts longer than the stack buffer (256 ints with 64-bit pointers, 128 with
//32-bit pointers), so the block swaps run before the buffered step
void test_rotate_segmented_random_access_large()
{
   typedef test_detail::seg_vector<int, segmented_random_access_tag> cont_t;
   typedef cont_t::iterator iter_t;
   static const std::size_t sizes[] = {600, 1100};
   for(std::size_t s = 0; s != sizeof(sizes)/sizeof(sizes[0]); ++s) {
      const std::size_t n = sizes[s];
      const std::size_t mids[] =
         { 1, 127, 128, 129, 255, 256, 257, 300, n/2
         , n - 300, n - 257, n - 256, n - 255, n - 129, n - 128, n - 127, n - 1};
      for(std::size_t k = 0; k != sizeof(mids)/sizeof(mids[0]); ++k) {
         const std::size_t mid = mids[k];
         cont_t c;
         make_blocks(c, n + 5, 128u);
         const iter_t first = c.begin() + 3;
         const iter_t r = segmented_rotate
            (first, first + std::ptrdiff_t(mid), first + std::ptrdiff_t(n));
         BOOST_TEST(r == first + std::ptrdiff_t(n - mid));
         iter_t it = c.begin();
         for(std::size_t i = 0; i != n + 5; ++i, ++it) {
            const int expected = (i >= 3 && i < 3 + n) ? int(3 + (i - 3 + mid) % n) : int(i);
            if(*it != expected) {
               BOOST_TEST_EQ(*it, expected);
               return;
            }
         }
      }
   }
}

void test_rotate_segmented_random_access()
{
   test_rotate_segmented_random_access_impl<int>(4u);
   test_rotate_segmented_random_access_impl<int>(128u);
   test_rotate_segmented_random_access_impl<movable_int>(4u);
}

//////////////////////////////////////////////////////////////////////////////
// Shape matrix.
//
// for_each_shape_all_fwd_and_better walks the branch specs of the range.  The
// position of middle is a second axis: every position from first to last.
// It runs for int and for movable_int (the elements are swapped, so no value
// is lost).
//
// The reference answer is flatten_n_ints over the logical range before the
// call.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range

const int shape_vals[] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};

struct rotate_shape_check
{
   std::size_t mid;

   explicit rotate_shape_check(std::size_t m) : mid(m) {}

   template<class Cont>
   void operator()(Cont& c, std::size_t n, const char* spec) const
   {
      typedef typename Cont::iterator iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(c, n);

      const iter_t r = segmented_rotate
         (c.begin(), test_detail::iter_at(c, mid), test_detail::iter_at(c, n));

      BOOST_TEST(r == test_detail::iter_at(c, n - mid));
      BOOST_TEST(test_detail::filler_intact(c, n, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(c, n);
      BOOST_TEST_EQ(got.size(), n);
      for(std::size_t i = 0; i != n; ++i)
         BOOST_TEST_EQ(got[i], ref[(i + mid) % n]);

      BOOST_TEST(spec != 0);
   }
};

void test_rotate_shape_matrix()
{
   static const std::size_t sizes[] = {0, 1, 2, 3, 5, 6, 10};

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      const std::size_t n = sizes[i];
      for(std::size_t mid = 0; mid <= n; ++mid) {
         test_detail::for_each_shape_all_fwd_and_better<int>
            (shape_vals, n, shape_filler, rotate_shape_check(mid));
         test_detail::for_each_shape_all_fwd_and_better<movable_int>
            (shape_vals, n, shape_filler, rotate_shape_check(mid));
         test_detail::for_each_shape_all_cat<int, segmented_random_access_tag>
            (shape_vals, n, shape_filler, rotate_shape_check(mid));
         test_detail::for_each_shape_all_cat<movable_int, segmented_random_access_tag>
            (shape_vals, n, shape_filler, rotate_shape_check(mid));
      }
   }
}

//////////////////////////////////////////////////////////////////////////////
// Elements of 404 bytes (1 or 2 elements fit in the stack buffer) and of 1204
// bytes (none fits): the rotation uses block swaps until the shorter part
// fits, or only block swaps.
//////////////////////////////////////////////////////////////////////////////

template<std::size_t N>
struct fat_value
{
   fat_value() : v(0) {}
   explicit fat_value(int i) : v(i) {  pad[0] = pad[N - 1] = i;  }
   int v;
   int pad[N];
};

template<std::size_t N>
void test_rotate_fat_values_impl()
{
   typedef fat_value<N> value_t;
   typedef test_detail::seg_vector<value_t, segmented_random_access_tag> cont_t;
   typedef typename cont_t::iterator iter_t;
   for(std::size_t n = 1; n != 12; ++n) {
      for(std::size_t mid = 0; mid <= n; ++mid) {
         cont_t c;
         make_blocks(c, n + 1, 3u);
         const iter_t d = c.begin();
         const iter_t r = segmented_rotate(d, d + std::ptrdiff_t(mid), d + std::ptrdiff_t(n));
         BOOST_TEST(r == d + std::ptrdiff_t(n - mid));
         for(std::size_t i = 0; i != n; ++i) {
            const int expected = int((i + mid) % n);
            BOOST_TEST_EQ(d[std::ptrdiff_t(i)].v, expected);
            BOOST_TEST_EQ(d[std::ptrdiff_t(i)].pad[0], expected);
            BOOST_TEST_EQ(d[std::ptrdiff_t(i)].pad[N - 1], expected);
         }
         BOOST_TEST_EQ(d[std::ptrdiff_t(n)].v, int(n));
      }
   }
}

void test_rotate_fat_values()
{
   test_rotate_fat_values_impl<100u>();
   test_rotate_fat_values_impl<300u>();
}

#ifndef BOOST_NO_EXCEPTIONS

//////////////////////////////////////////////////////////////////////////////
// Exceptions. The move constructor and the move assignment throw at the
// move number throw_at, so every move of a rotation can throw. A moved-from
// object has value -1. After the exception:
// - the objects alive are the elements of the sequence: the objects of the
//   stack buffer were destroyed and no element was destroyed or leaked.
// - each value is in the sequence at most once (-1 excepted): the values that
//   were in the buffer are lost, but no value is duplicated.
//////////////////////////////////////////////////////////////////////////////

class throwing_move_value
{
   BOOST_MOVABLE_BUT_NOT_COPYABLE(throwing_move_value)

   static void count_move()
   {
      if(++moves == throw_at)
         throw int(1);
   }

   public:
   explicit throwing_move_value(int v = 0) : v_(v) {  ++alive;  }

   throwing_move_value(BOOST_RV_REF(throwing_move_value) o) : v_(o.v_)
   {
      count_move();
      o.v_ = -1;
      ++alive;
   }

   throwing_move_value &operator=(BOOST_RV_REF(throwing_move_value) o)
   {
      count_move();
      v_ = o.v_;
      o.v_ = -1;
      return *this;
   }

   ~throwing_move_value()
   {  --alive;  }

   int value() const {  return v_;  }

   static int alive;
   static unsigned moves;
   static unsigned throw_at;   //0: never throws

   private:
   int v_;
};

int throwing_move_value::alive = 0;
unsigned throwing_move_value::moves = 0;
unsigned throwing_move_value::throw_at = 0;

typedef test_detail::seg_vector<throwing_move_value, segmented_random_access_tag> throwing_cont_t;

//Number of objects alive in c: its elements and the element of the sentinel
//segment
std::size_t alive_in(const throwing_cont_t &c)
{  return c.total_size() + 1u;  }

//Fills c with n + 2 elements in segments of 4 elements and rotates [0, n) at
//mid. The move number throw_at throws (0: none). Returns true if a move threw.
bool rotate_throwing(throwing_cont_t &c, std::size_t n, std::size_t mid, unsigned throw_at)
{
   throwing_move_value::throw_at = 0;
   make_blocks(c, n + 2, 4u);
   throwing_move_value::moves = 0;
   throwing_move_value::throw_at = throw_at;
   bool thrown = false;
   try {
      const throwing_cont_t::iterator d = c.begin();
      segmented_rotate(d, d + std::ptrdiff_t(mid), d + std::ptrdiff_t(n));
   }
   catch(int) {
      thrown = true;
   }
   throwing_move_value::throw_at = 0;
   return thrown;
}

void test_rotate_exceptions()
{
   //n = 600: block swaps run before the buffered step. The other sizes
   //use only the stack buffer.
   static const std::size_t sizes[] = {2, 5, 9, 600};
   for(std::size_t s = 0; s != sizeof(sizes)/sizeof(sizes[0]); ++s) {
      const std::size_t n = sizes[s];
      const std::size_t mids[] = {1, n/3, n/2, n - 1};
      for(std::size_t k = 0; k != sizeof(mids)/sizeof(mids[0]); ++k) {
         const std::size_t mid = mids[k];
         if(mid == 0u)
            continue;
         //Number of moves of the rotation
         unsigned total;
         {
            throwing_cont_t c;
            BOOST_TEST(!rotate_throwing(c, n, mid, 0u));
            total = throwing_move_value::moves;
            const throwing_cont_t::iterator d = c.begin();
            for(std::size_t i = 0; i != n; ++i)
               BOOST_TEST_EQ(d[std::ptrdiff_t(i)].value(), int((i + mid) % n));
         }
         BOOST_TEST(total > 0u);
         BOOST_TEST_EQ(throwing_move_value::alive, 0);

         //A throw at each move (at 64 moves spread over the rotation for n = 600)
         const unsigned step = total > 64u ? total/64u : 1u;
         for(unsigned t = 1; t <= total; t += step) {
            {
               throwing_cont_t c;
               BOOST_TEST(rotate_throwing(c, n, mid, t));
               BOOST_TEST_EQ(std::size_t(throwing_move_value::alive), alive_in(c));
               const throwing_cont_t::iterator d = c.begin();
               boost::container::vector<bool> seen(n + 2, false);
               for(std::size_t i = 0; i != c.total_size(); ++i) {
                  const int v = d[std::ptrdiff_t(i)].value();
                  if(v == -1)
                     continue;
                  if(v < 0 || std::size_t(v) >= n + 2 || seen[std::size_t(v)]) {
                     BOOST_TEST(false);
                     return;
                  }
                  seen[std::size_t(v)] = true;
               }
               //The elements after the range are not touched
               BOOST_TEST_EQ(d[std::ptrdiff_t(n)].value(), int(n));
               BOOST_TEST_EQ(d[std::ptrdiff_t(n + 1)].value(), int(n + 1));
            }
            BOOST_TEST_EQ(throwing_move_value::alive, 0);
         }
      }
   }
}

#else

void test_rotate_exceptions() {}

#endif   //BOOST_NO_EXCEPTIONS

//////////////////////////////////////////////////////////////////////////////
// The rotation needs only moves: the block swaps use the restrict loop for a
// trivially copyable type also if it has a swap function of its own.
// rotate(600, 300) does one block swap of 300 elements (1200 bytes, more than
// the stack buffer).
//////////////////////////////////////////////////////////////////////////////

struct rotate_adl_swapped
{
   rotate_adl_swapped() : v(0) {}
   explicit rotate_adl_swapped(int i) : v(i) {}

   int v;
   static unsigned swaps;

   friend void swap(rotate_adl_swapped &x, rotate_adl_swapped &y)
   {
      ++swaps;
      const int t = x.v;
      x.v = y.v;
      y.v = t;
   }
};

unsigned rotate_adl_swapped::swaps = 0;

void test_rotate_restrict_swap()
{
   typedef test_detail::seg_vector<rotate_adl_swapped, segmented_random_access_tag> cont_t;
   static const std::size_t mids[] = {1, 299, 300, 301, 599};
   const std::size_t n = 600;
   for(std::size_t k = 0; k != sizeof(mids)/sizeof(mids[0]); ++k) {
      const std::size_t mid = mids[k];
      cont_t c;
      make_blocks(c, n + 1, 7u);
      rotate_adl_swapped::swaps = 0;
      const cont_t::iterator d = c.begin();
      const cont_t::iterator r = segmented_rotate
         (d, d + std::ptrdiff_t(mid), d + std::ptrdiff_t(n));
      BOOST_TEST(r == d + std::ptrdiff_t(n - mid));
      BOOST_TEST_EQ(rotate_adl_swapped::swaps, 0u);
      for(std::size_t i = 0; i != n; ++i)
         BOOST_TEST_EQ(d[std::ptrdiff_t(i)].v, int((i + mid) % n));
      BOOST_TEST_EQ(d[std::ptrdiff_t(n)].v, int(n));
   }
}

int main()
{
   test_rotate_seg();
   test_rotate_empty_parts();
   test_rotate_non_segmented();
   test_rotate_segmented_random_access();
   test_rotate_segmented_random_access_large();
   test_rotate_shape_matrix();
   test_rotate_fat_values();
   test_rotate_exceptions();
   test_rotate_restrict_swap();
   return boost::report_errors();
}
