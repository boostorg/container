//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_reverse.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>

using namespace boost::container;

void test_reverse_segmented()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   segmented_reverse(sv.begin(), sv.end());

   int expected[] = {9, 8, 7, 6, 5, 4, 3, 2, 1};
   test_detail::seg_vector<int>::iterator it = sv.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, expected[i]);
}

void test_reverse_empty()
{
   test_detail::seg_vector<int> sv;
   segmented_reverse(sv.begin(), sv.end());
   BOOST_TEST_EQ(sv.total_size(), 0u);
}

void test_reverse_even_count()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2};
   int a2[] = {3, 4};
   sv.add_segment_range(a1, a1 + 2);
   sv.add_segment_range(a2, a2 + 2);

   segmented_reverse(sv.begin(), sv.end());

   int expected[] = {4, 3, 2, 1};
   test_detail::seg_vector<int>::iterator it = sv.begin();
   for(int i = 0; i < 4; ++i, ++it)
      BOOST_TEST_EQ(*it, expected[i]);
}

void test_reverse_non_segmented()
{
   boost::container::vector<int> v;
   v.push_back(1); v.push_back(2); v.push_back(3); v.push_back(4); v.push_back(5);

   segmented_reverse(v.begin(), v.end());

   BOOST_TEST_EQ(v[0], 5);
   BOOST_TEST_EQ(v[1], 4);
   BOOST_TEST_EQ(v[2], 3);
   BOOST_TEST_EQ(v[3], 2);
   BOOST_TEST_EQ(v[4], 1);
}

void test_reverse_seg2()
{
   test_detail::seg2_vector<int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_range(a1, a1 + 3);
   sv2.add_flat_segment_range(a2, a2 + 2);
   sv2.add_flat_segment_range(a3, a3 + 4);

   segmented_reverse(sv2.begin(), sv2.end());

   int expected[] = {9, 8, 7, 6, 5, 4, 3, 2, 1};
   test_detail::seg2_vector<int>::iterator it = sv2.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, expected[i]);
}

void test_special_segment_conditions()
{
   {  //Test consuming both segments at the same time with no middle segment
      test_detail::seg2_vector<int> sv2;
      int a1[] = { 1, 2, 3 };
      int a2[] = { 4, 5, 6 };
      int a3[] = { 7, 8, 9 };
      int a4[] = { 10, 11, 12 };
      sv2.add_flat_segment_range(a1, a1 + 3);
      sv2.add_flat_segment_range(a2, a2 + 3);
      sv2.add_flat_segment_range(a3, a3 + 3);
      sv2.add_flat_segment_range(a4, a4 + 3);

      segmented_reverse(sv2.begin(), sv2.end());

      int expected[] = { 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
      test_detail::seg2_vector<int>::iterator it = sv2.begin();
      for (int i = 0; i < 9; ++i, ++it)
         BOOST_TEST_EQ(*it, expected[i]);
   }

   {  //Test consuming both segments with a single in the middle
      test_detail::seg2_vector<int> sv2;
      int a1[] = { 1, 2, 3 };
      int a2[] = { 4, 5, 6 };
      int a3[] = { 7, 8, 9 };
      sv2.add_flat_segment_range(a1, a1 + 3);
      sv2.add_flat_segment_range(a2, a2 + 3);
      sv2.add_flat_segment_range(a3, a3 + 3);

      segmented_reverse(sv2.begin(), sv2.end());

      int expected[] = { 9, 8, 7, 6, 5, 4, 3, 2, 1 };
      test_detail::seg2_vector<int>::iterator it = sv2.begin();
      for (int i = 0; i < 9; ++i, ++it)
         BOOST_TEST_EQ(*it, expected[i]);
   }
   {  //Asymetric comsumption of segments
      test_detail::seg2_vector<int> sv2;
      int a1[] = { 1, 2, 3, 4 };
      int a2[] = { 5, 6, 7, 8 };
      int a3[] = { 9, 10, 11 };
      int a4[] = { 12, 13 };
      int a5[] = { 14, 15,16 };
      sv2.add_flat_segment_range(a1, a1 + 4);
      sv2.add_flat_segment_range(a2, a2 + 4);
      sv2.add_flat_segment_range(a3, a3 + 3);
      sv2.add_flat_segment_range(a4, a4 + 2);
      sv2.add_flat_segment_range(a5, a5 + 3);

      segmented_reverse(sv2.begin(), sv2.end());

      int expected[] = { 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
      test_detail::seg2_vector<int>::iterator it = sv2.begin();
      for (int i = 0; i < 9; ++i, ++it)
         BOOST_TEST_EQ(*it, expected[i]);
   }
}


void test_reverse_movable_seg()
{
   typedef test_detail::movable_int mi;
   test_detail::seg_vector<mi> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_from_ints(a1, a1 + 3);
   sv.add_segment_from_ints(a2, a2 + 2);
   sv.add_segment_from_ints(a3, a3 + 4);

   segmented_reverse(sv.begin(), sv.end());

   int expected[] = {9, 8, 7, 6, 5, 4, 3, 2, 1};
   test_detail::seg_vector<mi>::iterator it = sv.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(it->value(), expected[i]);
}

void test_reverse_movable_seg2()
{
   typedef test_detail::movable_int mi;
   test_detail::seg2_vector<mi> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_from_ints(a1, a1 + 3);
   sv2.add_flat_segment_from_ints(a2, a2 + 2);
   sv2.add_flat_segment_from_ints(a3, a3 + 4);

   segmented_reverse(sv2.begin(), sv2.end());

   int expected[] = {9, 8, 7, 6, 5, 4, 3, 2, 1};
   test_detail::seg2_vector<mi>::iterator it = sv2.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(it->value(), expected[i]);
}

// Reverses a sub-range whose segmentation shape is dictated by a branch spec,
// so that every level of the recursive dispatch is exercised on its
// single-segment path and on its multi-segment path.  The whole resulting
// sequence is compared against the reversal of a flat copy taken beforehand,
// and the guard element just past the end must survive untouched: reverse
// writes, so an overrun corrupts the range rather than merely misreading it.
struct reverse_shape_check
{
   template<class Cont>
   void operator()(Cont& c, std::size_t n, const char* spec) const
   {
      typedef typename Cont::iterator iter_t;
      const iter_t first = c.begin();
      const iter_t last  = test_detail::iter_at(c, n);

      const boost::container::vector<int> before = test_detail::flatten_n_ints(c, n);

      segmented_reverse(first, last);

      const boost::container::vector<int> after = test_detail::flatten_n_ints(c, n);
      BOOST_TEST_EQ(after.size(), before.size());
      for(std::size_t i = 0; i != after.size(); ++i)
         BOOST_TEST_EQ(after[i], before[before.size() - 1u - i]);

      BOOST_TEST(test_detail::filler_intact(c, n, -999));
      BOOST_TEST(spec != 0);
   }
};

void test_reverse_shape_matrix()
{
   int vals[16];
   for(int i = 0; i != 16; ++i)
      vals[i] = i + 1;

   //Both odd and even element counts: they differ in whether the two walking
   //ends meet on an element or between two of them.
   const std::size_t sizes[] = { 0u, 1u, 2u, 3u, 4u, 5u, 8u, 11u, 12u };
   for(std::size_t s = 0; s != sizeof(sizes)/sizeof(sizes[0]); ++s)
      test_detail::for_each_shape_all_bidir_and_better<int>(vals, sizes[s], -999, reverse_shape_check());
}

//////////////////////////////////////////////////////////////////////////////
// Swap count.
//
// [alg.reverse] mandates "Exactly (last - first)/2 swaps", so a pair swapped
// twice where the two walking ends cross a segment boundary is a conformance
// failure -- and would also put the pair back where it started.
//////////////////////////////////////////////////////////////////////////////

struct reverse_swap_count_check
{
   template<class Cont>
   void operator()(Cont& c, std::size_t n, const char* spec) const
   {
      test_detail::counted_int_ops().reset();
      segmented_reverse(c.begin(), test_detail::iter_at(c, n));
      const std::size_t applied = test_detail::counted_int_ops().swp;

      BOOST_TEST_EQ(applied, n/2u);
      BOOST_TEST(spec != 0);
   }
};

void test_reverse_swap_count()
{
   int vals[16];
   for(int i = 0; i != 16; ++i)
      vals[i] = i + 1;

   const std::size_t sizes[] = { 0u, 1u, 2u, 3u, 4u, 5u, 8u, 11u, 12u };
   for(std::size_t s = 0; s != sizeof(sizes)/sizeof(sizes[0]); ++s)
      test_detail::for_each_shape_all_bidir_and_better<test_detail::counted_int>
         (vals, sizes[s], -999, reverse_swap_count_check());
}

//////////////////////////////////////////////////////////////////////////////
// Contiguous leaves. Trivially swappable types use a loop on restrict
// pointers. The segments have different sizes, so the two sides cross the
// segment ends at different positions. A trivial type with a swap function
// found by ADL uses that function.
//////////////////////////////////////////////////////////////////////////////

struct reverse_adl_swapped
{
   int v;
   static std::size_t swaps;
   reverse_adl_swapped() : v(0) {}
   reverse_adl_swapped(int i) : v(i) {}
   friend void swap(reverse_adl_swapped &a, reverse_adl_swapped &b)
   {
      ++swaps;
      const int t = a.v;
      a.v = b.v;
      b.v = t;
   }
};

std::size_t reverse_adl_swapped::swaps = 0u;

inline int reverse_value_of(int i)                         { return i; }
inline int reverse_value_of(const reverse_adl_swapped &x)  { return x.v; }

//Fills c with the values 0, 1, ... n - 1 in segments of sizes 1, 2, ... block,
//1, 2, ...
template<class T>
void make_growing_blocks(test_detail::seg_vector<T> &c, std::size_t n, std::size_t block)
{
   boost::container::vector<int> vals(n + 1u);
   for(std::size_t i = 0; i != n; ++i)
      vals[i] = int(i);
   std::size_t sz = 1u;
   for(std::size_t i = 0; i < n; i += sz, sz = sz % block + 1u)
      c.add_segment_from_ints(&vals[i], &vals[0] + (i + sz < n ? i + sz : n));
}

template<class T>
void test_reverse_contiguous_impl()
{
   const std::size_t sizes[] = { 0u, 1u, 2u, 3u, 16u, 17u, 100u, 1000u, 1001u };
   const std::size_t blocks[] = { 1u, 7u, 64u };
   for(std::size_t s = 0; s != sizeof(sizes)/sizeof(sizes[0]); ++s) {
      const std::size_t n = sizes[s];
      for(std::size_t b = 0; b != sizeof(blocks)/sizeof(blocks[0]); ++b) {
         test_detail::seg_vector<T> c;
         make_growing_blocks(c, n, blocks[b]);
         segmented_reverse(c.begin(), c.end());
         typename test_detail::seg_vector<T>::iterator it = c.begin();
         for(std::size_t i = 0; i != n; ++i, ++it)
            BOOST_TEST_EQ(reverse_value_of(*it), int(n - 1u - i));
      }
      boost::container::vector<T> v;
      for(std::size_t i = 0; i != n; ++i)
         v.push_back(T(int(i)));
      segmented_reverse(v.begin(), v.end());
      for(std::size_t i = 0; i != n; ++i)
         BOOST_TEST_EQ(reverse_value_of(v[i]), int(n - 1u - i));
   }
}

void test_reverse_contiguous()
{
   test_reverse_contiguous_impl<int>();

   reverse_adl_swapped::swaps = 0u;
   test_reverse_contiguous_impl<reverse_adl_swapped>();
   //Each reverse of n elements calls swap n/2 times: 3 segmented reverses and
   //one flat reverse for each size
   BOOST_TEST_EQ(reverse_adl_swapped::swaps, 4u*(0u + 0u + 1u + 1u + 8u + 8u + 50u + 500u + 500u));
}

int main()
{
   test_reverse_shape_matrix();
   test_reverse_segmented();
   test_reverse_empty();
   test_reverse_even_count();
   test_reverse_non_segmented();
   test_reverse_seg2();
   test_special_segment_conditions();
   test_reverse_movable_seg();
   test_reverse_movable_seg2();
   test_reverse_swap_count();
   test_reverse_contiguous();
   return boost::report_errors();
}
