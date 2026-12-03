//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_swap_ranges.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <boost/container/deque.hpp>
#include <boost/container/options.hpp>
#include <cstddef>
#if defined(BOOST_MOVE_CONTIGUOUS_ITERATOR_TAG)
#include <vector>
#endif

using namespace boost::container;

void test_swap_ranges_full()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   boost::container::vector<int> other(9, 0);
   for(int i = 0; i < 9; ++i)
      other[static_cast<std::size_t>(i)] = (i + 1) * 10;

   boost::container::vector<int>::iterator result =
      segmented_swap_ranges(sv.begin(), sv.end(), other.begin());

   BOOST_TEST(result == other.end());

   test_detail::seg_vector<int>::iterator it = sv.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, (i + 1) * 10);

   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(other[static_cast<std::size_t>(i)], i + 1);
}

void test_swap_ranges_empty()
{
   test_detail::seg_vector<int> sv;
   boost::container::vector<int> other;
   boost::container::vector<int>::iterator result =
      segmented_swap_ranges(sv.begin(), sv.end(), other.begin());
   BOOST_TEST(result == other.begin());
}

void test_swap_ranges_single_segment()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3};
   sv.add_segment_range(a, a + 3);

   int other[] = {10, 20, 30};
   segmented_swap_ranges(sv.begin(), sv.end(), other);

   test_detail::seg_vector<int>::iterator it = sv.begin();
   BOOST_TEST_EQ(*it, 10); ++it;
   BOOST_TEST_EQ(*it, 20); ++it;
   BOOST_TEST_EQ(*it, 30);

   BOOST_TEST_EQ(other[0], 1);
   BOOST_TEST_EQ(other[1], 2);
   BOOST_TEST_EQ(other[2], 3);
}

void test_swap_ranges_non_segmented()
{
   boost::container::vector<int> v1;
   v1.push_back(1); v1.push_back(2); v1.push_back(3);
   boost::container::vector<int> v2;
   v2.push_back(10); v2.push_back(20); v2.push_back(30);

   boost::container::vector<int>::iterator result =
      segmented_swap_ranges(v1.begin(), v1.end(), v2.begin());
   BOOST_TEST(result == v2.end());

   BOOST_TEST_EQ(v1[0], 10);
   BOOST_TEST_EQ(v1[1], 20);
   BOOST_TEST_EQ(v1[2], 30);
   BOOST_TEST_EQ(v2[0], 1);
   BOOST_TEST_EQ(v2[1], 2);
   BOOST_TEST_EQ(v2[2], 3);
}

void test_swap_ranges_sentinel_segmented()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   boost::container::vector<int> other(9, 0);
   for(int i = 0; i < 9; ++i)
      other[static_cast<std::size_t>(i)] = (i + 1) * 10;

   boost::container::vector<int>::iterator result =
      segmented_swap_ranges(sv.begin(), test_detail::make_sentinel(sv.end()), other.begin());

   BOOST_TEST(result == other.end());

   test_detail::seg_vector<int>::iterator it = sv.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, (i + 1) * 10);

   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(other[static_cast<std::size_t>(i)], i + 1);
}

void test_swap_ranges_sentinel_non_segmented()
{
   boost::container::vector<int> v1;
   v1.push_back(1); v1.push_back(2); v1.push_back(3);
   boost::container::vector<int> v2;
   v2.push_back(10); v2.push_back(20); v2.push_back(30);

   boost::container::vector<int>::iterator result =
      segmented_swap_ranges(v1.begin(), test_detail::make_sentinel(v1.end()), v2.begin());
   BOOST_TEST(result == v2.end());

   BOOST_TEST_EQ(v1[0], 10);
   BOOST_TEST_EQ(v1[1], 20);
   BOOST_TEST_EQ(v1[2], 30);
   BOOST_TEST_EQ(v2[0], 1);
   BOOST_TEST_EQ(v2[1], 2);
   BOOST_TEST_EQ(v2[2], 3);
}

void test_swap_ranges_seg2()
{
   test_detail::seg2_vector<int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_range(a1, a1 + 3);
   sv2.add_flat_segment_range(a2, a2 + 2);
   sv2.add_flat_segment_range(a3, a3 + 4);

   boost::container::vector<int> other(9, 0);
   for(int i = 0; i < 9; ++i)
      other[static_cast<std::size_t>(i)] = (i + 1) * 10;

   boost::container::vector<int>::iterator result =
      segmented_swap_ranges(sv2.begin(), sv2.end(), other.begin());

   BOOST_TEST(result == other.end());

   test_detail::seg2_vector<int>::iterator it = sv2.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, (i + 1) * 10);

   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(other[static_cast<std::size_t>(i)], i + 1);
}

void test_swap_ranges_movable_seg()
{
   typedef test_detail::movable_int mi;
   test_detail::seg_vector<mi> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_from_ints(a1, a1 + 3);
   sv.add_segment_from_ints(a2, a2 + 2);
   sv.add_segment_from_ints(a3, a3 + 4);

   boost::container::vector<mi> other;
   for(int i = 0; i < 9; ++i)
      other.push_back(mi((i + 1) * 10));

   boost::container::vector<mi>::iterator result =
      segmented_swap_ranges(sv.begin(), sv.end(), other.begin());

   BOOST_TEST(result == other.end());

   test_detail::seg_vector<mi>::iterator it = sv.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(it->value(), (i + 1) * 10);

   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(other[static_cast<std::size_t>(i)].value(), i + 1);
}

void test_swap_ranges_movable_seg2()
{
   typedef test_detail::movable_int mi;
   test_detail::seg2_vector<mi> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_from_ints(a1, a1 + 3);
   sv2.add_flat_segment_from_ints(a2, a2 + 2);
   sv2.add_flat_segment_from_ints(a3, a3 + 4);

   boost::container::vector<mi> other;
   for(int i = 0; i < 9; ++i)
      other.push_back(mi((i + 1) * 10));

   boost::container::vector<mi>::iterator result =
      segmented_swap_ranges(sv2.begin(), sv2.end(), other.begin());

   BOOST_TEST(result == other.end());

   test_detail::seg2_vector<mi>::iterator it = sv2.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(it->value(), (i + 1) * 10);

   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(other[static_cast<std::size_t>(i)].value(), i + 1);
}

void test_swap_ranges_segmented_second()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   test_detail::seg_vector<int> other;
   int b1[] = {10, 20, 30, 40};
   int b2[] = {50, 60, 70};
   int b3[] = {80, 90};
   other.add_segment_range(b1, b1 + 4);
   other.add_segment_range(b2, b2 + 3);
   other.add_segment_range(b3, b3 + 2);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_swap_ranges(sv.begin(), sv.end(), other.begin());

   BOOST_TEST(result == other.end());

   iter_t it = sv.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, (i + 1) * 10);

   it = other.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
}

void test_swap_ranges_seg2_to_seg2()
{
   test_detail::seg2_vector<int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_range(a1, a1 + 3);
   sv2.add_flat_segment_range(a2, a2 + 2);
   sv2.add_flat_segment_range(a3, a3 + 4);

   test_detail::seg2_vector<int> other;
   int b1[] = {10, 20, 30, 40, 50};
   int b2[] = {60, 70, 80, 90};
   other.add_flat_segment_range(b1, b1 + 5);
   other.add_flat_segment_range(b2, b2 + 4);

   typedef test_detail::seg2_vector<int>::iterator iter_t;
   iter_t result = segmented_swap_ranges(sv2.begin(), sv2.end(), other.begin());

   BOOST_TEST(result == other.end());

   iter_t it = sv2.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, (i + 1) * 10);

   it = other.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
}

void test_swap_ranges_single_segment_interior()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   int b[] = {10, 20, 30, 40, 50, 60};
   boost::container::vector<int> other(b, b + 6);

   boost::container::vector<int>::iterator result =
      segmented_swap_ranges(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), other.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - other.begin()), 4u);

   int expected_sv[] = {1, 10, 20, 30, 40, 6};
   test_detail::seg_vector<int>::iterator it = sv.begin();
   for(int i = 0; i < 6; ++i, ++it)
      BOOST_TEST_EQ(*it, expected_sv[i]);

   int expected_other[] = {2, 3, 4, 5, 50, 60};
   for(std::size_t i = 0; i < 6; ++i)
      BOOST_TEST_EQ(other[i], expected_other[i]);
}

void test_swap_ranges_single_segment_empty_mid()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   int b[] = {10, 20, 30};
   boost::container::vector<int> other(b, b + 3);

   test_detail::seg_vector<int>::iterator mid = test_detail::iter_at(sv, 3);
   boost::container::vector<int>::iterator result = segmented_swap_ranges(mid, mid, other.begin());

   BOOST_TEST(result == other.begin());
   test_detail::seg_vector<int>::iterator it = sv.begin();
   for(int i = 0; i < 6; ++i, ++it)
      BOOST_TEST_EQ(*it, a[i]);
   for(std::size_t i = 0; i < 3; ++i)
      BOOST_TEST_EQ(other[i], b[i]);
}

void test_swap_ranges_single_segment_sentinel()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   int b[] = {10, 20, 30, 40, 50, 60};
   boost::container::vector<int> other(b, b + 6);

   boost::container::vector<int>::iterator result =
      segmented_swap_ranges(test_detail::iter_at(sv, 1),
                            test_detail::make_sentinel(test_detail::iter_at(sv, 5)), other.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - other.begin()), 4u);

   int expected_sv[] = {1, 10, 20, 30, 40, 6};
   test_detail::seg_vector<int>::iterator it = sv.begin();
   for(int i = 0; i < 6; ++i, ++it)
      BOOST_TEST_EQ(*it, expected_sv[i]);

   int expected_other[] = {2, 3, 4, 5, 50, 60};
   for(std::size_t i = 0; i < 6; ++i)
      BOOST_TEST_EQ(other[i], expected_other[i]);
}

void test_swap_ranges_single_segment_seg2_outer()
{
   test_detail::seg2_vector<int> sv2;
   test_detail::seg_vector<int> inner;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7};
   inner.add_segment_range(a1, a1 + 3);
   inner.add_segment_range(a2, a2 + 2);
   inner.add_segment_range(a3, a3 + 2);
   sv2.add_segment(inner);

   int b[] = {10, 20, 30, 40, 50, 60, 70};
   boost::container::vector<int> other(b, b + 7);

   boost::container::vector<int>::iterator result =
      segmented_swap_ranges(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 6), other.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - other.begin()), 5u);

   int expected_sv[] = {1, 10, 20, 30, 40, 50, 7};
   test_detail::seg2_vector<int>::iterator it = sv2.begin();
   for(int i = 0; i < 7; ++i, ++it)
      BOOST_TEST_EQ(*it, expected_sv[i]);

   int expected_other[] = {2, 3, 4, 5, 6, 60, 70};
   for(std::size_t i = 0; i < 7; ++i)
      BOOST_TEST_EQ(other[i], expected_other[i]);
}

void test_swap_ranges_single_segment_seg2_both()
{
   test_detail::seg2_vector<int> sv2;
   test_detail::seg_vector<int> inner;
   int a[] = {1, 2, 3, 4, 5, 6};
   inner.add_segment_range(a, a + 6);
   sv2.add_segment(inner);

   int b[] = {10, 20, 30, 40, 50, 60};
   boost::container::vector<int> other(b, b + 6);

   boost::container::vector<int>::iterator result =
      segmented_swap_ranges(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 5), other.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - other.begin()), 4u);

   int expected_sv[] = {1, 10, 20, 30, 40, 6};
   test_detail::seg2_vector<int>::iterator it = sv2.begin();
   for(int i = 0; i < 6; ++i, ++it)
      BOOST_TEST_EQ(*it, expected_sv[i]);

   int expected_other[] = {2, 3, 4, 5, 50, 60};
   for(std::size_t i = 0; i < 6; ++i)
      BOOST_TEST_EQ(other[i], expected_other[i]);
}

void test_swap_ranges_single_segment_first_multi_second()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6, 7};
   sv.add_segment_range(a, a + 7);

   test_detail::seg_vector<int> other;
   int b1[] = {10, 20};
   int b2[] = {30, 40, 50};
   int b3[] = {60, 70, 80};
   other.add_segment_range(b1, b1 + 2);
   other.add_segment_range(b2, b2 + 3);
   other.add_segment_range(b3, b3 + 3);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_swap_ranges(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 6), other.begin());

   BOOST_TEST(result == test_detail::iter_at(other, 5));

   int expected_sv[] = {1, 10, 20, 30, 40, 50, 7};
   iter_t it = sv.begin();
   for(int i = 0; i < 7; ++i, ++it)
      BOOST_TEST_EQ(*it, expected_sv[i]);

   int expected_other[] = {2, 3, 4, 5, 6, 60, 70, 80};
   it = other.begin();
   for(int i = 0; i < 8; ++i, ++it)
      BOOST_TEST_EQ(*it, expected_other[i]);
}

void test_swap_ranges_single_segment_first_and_second()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   test_detail::seg_vector<int> other;
   int b[] = {10, 20, 30, 40, 50, 60};
   other.add_segment_range(b, b + 6);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_swap_ranges(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), other.begin());

   BOOST_TEST(result == test_detail::iter_at(other, 4));

   int expected_sv[] = {1, 10, 20, 30, 40, 6};
   iter_t it = sv.begin();
   for(int i = 0; i < 6; ++i, ++it)
      BOOST_TEST_EQ(*it, expected_sv[i]);

   int expected_other[] = {2, 3, 4, 5, 50, 60};
   it = other.begin();
   for(int i = 0; i < 6; ++i, ++it)
      BOOST_TEST_EQ(*it, expected_other[i]);
}

void test_swap_ranges_single_segment_second_from_flat()
{
   boost::container::vector<int> v;
   v.push_back(1); v.push_back(2); v.push_back(3); v.push_back(4);

   test_detail::seg_vector<int> other;
   int b[] = {10, 20, 30, 40, 50, 60};
   other.add_segment_range(b, b + 6);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_swap_ranges(v.begin(), v.end(), other.begin());

   BOOST_TEST(result == test_detail::iter_at(other, 4));

   for(std::size_t i = 0; i < 4; ++i)
      BOOST_TEST_EQ(v[i], static_cast<int>(i + 1) * 10);

   iter_t it = other.begin();
   for(int i = 0; i < 4; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
   BOOST_TEST_EQ(*it, 50); ++it;
   BOOST_TEST_EQ(*it, 60);
}

//////////////////////////////////////////////////////////////////////////////
// Shape matrix.
//
// for_each_shape2_all_bidir_and_better walks the six branch specs of the first range against
// the six of the second, so the two segmentations vary independently: 36
// pairs per size pair, over both segmentation depths.
//
// segmented_swap_ranges writes into both ranges, so both are checked after
// every call: the first range must hold the second range's prefix, the second
// range must hold the first range's contents followed by its own untouched
// tail, and neither guard may be disturbed.  A stale range shared across the
// inner loop would show up here as the previous combination's leftovers.
//
// The two ranges hold disjoint value sets so that a swap that moved the wrong
// way, or did not happen at all, cannot look correct.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range

const int shape_first_vals[]  = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};
const int shape_second_vals[] = {50, 60, 70, 80, 90, 100, 110, 120, 130, 140, 150, 160};

struct swap_ranges_shape_check
{
   template<class C1, class C2>
   void operator()(C1& c1, std::size_t n1, const char* s1,
                   C2& c2, std::size_t n2, const char* s2) const
   {
      typedef typename C2::iterator iter2_t;

      const boost::container::vector<int> ref1 = test_detail::flatten_n_ints(c1, n1);
      const boost::container::vector<int> ref2 = test_detail::flatten_n_ints(c2, n2);

      const iter2_t r = segmented_swap_ranges
         (c1.begin(), test_detail::iter_at(c1, n1), c2.begin());

      BOOST_TEST(r == test_detail::iter_at(c2, n1));
      BOOST_TEST(test_detail::filler_intact(c1, n1, shape_filler));
      BOOST_TEST(test_detail::filler_intact(c2, n2, shape_filler));

      const boost::container::vector<int> got1 = test_detail::flatten_n_ints(c1, n1);
      const boost::container::vector<int> got2 = test_detail::flatten_n_ints(c2, n2);
      BOOST_TEST_EQ(got1.size(), n1);
      BOOST_TEST_EQ(got2.size(), n2);

      for(std::size_t i = 0; i != n1; ++i)
         BOOST_TEST_EQ(got1[i], ref2[i]);
      for(std::size_t i = 0; i != n2; ++i)
         BOOST_TEST_EQ(got2[i], i < n1 ? ref1[i] : ref2[i]);

      BOOST_TEST(s1 != 0 && s2 != 0);
   }
};

void test_swap_ranges_shape_matrix()
{
   static const std::size_t sizes[][2] =
      { {0, 0}, {1, 1}, {1, 3}, {2, 2}, {3, 3}, {3, 6}, {5, 5}, {6, 10} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i)
      test_detail::for_each_shape2_all_fwd_and_better<int, int>
         (shape_first_vals, sizes[i][0], shape_second_vals, sizes[i][1],
          shape_filler, swap_ranges_shape_check());
}

//////////////////////////////////////////////////////////////////////////////
// Swap count.
//
// [alg.swap] mandates "Exactly last1 - first1 swaps", so a pair swapped twice
// at a segment boundary is a conformance failure -- and, unlike a re-read, it
// would also put the values back where they started.
//////////////////////////////////////////////////////////////////////////////

struct swap_ranges_count_check
{
   template<class C1, class C2>
   void operator()(C1& c1, std::size_t n1, const char* s1,
                   C2& c2, std::size_t n2, const char* s2) const
   {
      test_detail::counted_int_ops().reset();
      segmented_swap_ranges(c1.begin(), test_detail::iter_at(c1, n1), c2.begin());
      const std::size_t applied = test_detail::counted_int_ops().swp;

      BOOST_TEST_EQ(applied, n1);
      BOOST_TEST(s1 != 0 && s2 != 0 && n2 >= n1);
   }
};

void test_swap_ranges_swap_count()
{
   static const std::size_t sizes[][2] =
      { {0, 0}, {1, 1}, {1, 3}, {2, 2}, {3, 3}, {3, 6}, {5, 5}, {6, 10} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i)
      test_detail::for_each_shape2_all_fwd_and_better<test_detail::counted_int, test_detail::counted_int>
         (shape_first_vals, sizes[i][0], shape_second_vals, sizes[i][1],
          shape_filler, swap_ranges_count_check());
}

//////////////////////////////////////////////////////////////////////////////
// Restrict swap. With contiguous iterators (raw pointers, vector iterators
// and the local iterators of deque), elements with trivial move operations,
// a trivial destructor and no swap function found by ADL are swapped with a
// loop on restrict raw pointers. The sizes test ranges shorter and longer
// than the vector width of the loop, and element sizes of 3, 4 and 12 bytes.
//////////////////////////////////////////////////////////////////////////////

namespace sa7_test {

struct three_bytes
{
   unsigned char b[3];
};

struct twelve_bytes
{
   int a, b, c;
};

//Trivially copyable, with a swap function found by ADL
struct adl_swapped
{
   int v;
   static unsigned swaps;

   friend void swap(adl_swapped &x, adl_swapped &y)
   {
      ++swaps;
      const int t = x.v;
      x.v = y.v;
      y.v = t;
   }
};

unsigned adl_swapped::swaps = 0;

inline void set_value(int &d, int v)               {  d = v;  }
inline bool has_value(const int &d, int v)         {  return d == v;  }

inline void set_value(three_bytes &d, int v)
{
   d.b[0] = (unsigned char)(v);
   d.b[1] = (unsigned char)(v >> 8);
   d.b[2] = (unsigned char)(v >> 16);
}

inline bool has_value(const three_bytes &d, int v)
{
   return d.b[0] == (unsigned char)(v) && d.b[1] == (unsigned char)(v >> 8)
       && d.b[2] == (unsigned char)(v >> 16);
}

inline void set_value(twelve_bytes &d, int v)       {  d.a = v; d.b = -v; d.c = v + 1;  }
inline bool has_value(const twelve_bytes &d, int v) {  return d.a == v && d.b == -v && d.c == v + 1;  }

inline void set_value(adl_swapped &d, int v)        {  d.v = v;  }
inline bool has_value(const adl_swapped &d, int v)  {  return d.v == v;  }

#if !defined(BOOST_NO_CXX11_RVALUE_REFERENCES) && !defined(BOOST_NO_CXX11_DELETED_FUNCTIONS) &&     !defined(BOOST_NO_CXX11_DEFAULTED_FUNCTIONS)
#define BOOST_CONTAINER_TEST_MOVE_ONLY_TRIVIAL

//Trivial move operations and no copy operations: the loop must move
struct move_only_trivial
{
   move_only_trivial() = default;
   move_only_trivial(const move_only_trivial &) = delete;
   move_only_trivial(move_only_trivial &&) = default;
   move_only_trivial &operator=(const move_only_trivial &) = delete;
   move_only_trivial &operator=(move_only_trivial &&) = default;
   int v;
};

inline void set_value(move_only_trivial &d, int v)       {  d.v = v;  }
inline bool has_value(const move_only_trivial &d, int v) {  return d.v == v;  }

#endif

}  //namespace sa7_test

//Swaps the first n elements of two containers of n + 1 elements
template<class C1, class C2>
void test_restrict_swap_pair(std::size_t n)
{
   using sa7_test::set_value;
   using sa7_test::has_value;
   C1 c1(n + 1);
   C2 c2(n + 1);
   for(std::size_t i = 0; i != n + 1; ++i) {
      set_value(c1[i], int(i) + 1);
      set_value(c2[i], 50000 + int(i));
   }
   const typename C2::iterator r = segmented_swap_ranges
      (c1.begin(), c1.begin() + std::ptrdiff_t(n), c2.begin());
   BOOST_TEST(r == c2.begin() + std::ptrdiff_t(n));
   for(std::size_t i = 0; i != n; ++i) {
      BOOST_TEST(has_value(c1[i], 50000 + int(i)));
      BOOST_TEST(has_value(c2[i], int(i) + 1));
   }
   //The elements after the ranges are not changed
   BOOST_TEST(has_value(c1[n], int(n) + 1));
   BOOST_TEST(has_value(c2[n], 50000 + int(n)));
}

template<class T>
void test_restrict_swap_type()
{
   typedef deque_options< block_size<5u> >::type small_blocks_t;
   typedef deque<T, void, small_blocks_t> small_deque_t;
   typedef deque<T>                       deque_t;
   typedef boost::container::vector<T>    vector_t;
   static const std::size_t sizes[] = {0, 1, 7, 255, 256, 257, 1000, 3000};
   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      const std::size_t n = sizes[i];
      test_restrict_swap_pair<small_deque_t, vector_t>(n);
      test_restrict_swap_pair<vector_t, small_deque_t>(n);
      test_restrict_swap_pair<small_deque_t, deque_t>(n);
      test_restrict_swap_pair<deque_t, deque_t>(n);
      test_restrict_swap_pair<vector_t, vector_t>(n);
      #if defined(BOOST_MOVE_CONTIGUOUS_ITERATOR_TAG)
      test_restrict_swap_pair<std::vector<T>, deque_t>(n);
      test_restrict_swap_pair<deque_t, std::vector<T> >(n);
      #endif

      //Raw pointers
      vector_t v1(n + 1), v2(n + 1);
      for(std::size_t j = 0; j != n + 1; ++j) {
         sa7_test::set_value(v1[j], int(j));
         sa7_test::set_value(v2[j], 50000 + int(j));
      }
      T *const r = segmented_swap_ranges(v1.data(), v1.data() + n, v2.data());
      BOOST_TEST(r == v2.data() + n);
      for(std::size_t j = 0; j != n; ++j) {
         BOOST_TEST(sa7_test::has_value(v1[j], 50000 + int(j)));
         BOOST_TEST(sa7_test::has_value(v2[j], int(j)));
      }
      BOOST_TEST(sa7_test::has_value(v1[n], int(n)));
      BOOST_TEST(sa7_test::has_value(v2[n], 50000 + int(n)));
   }
}

void test_swap_ranges_restrict_swap_trait()
{
   using detail_algo::seg_is_restrict_swappable;
   typedef detail_algo::seg_adl_swap_t swap_t;
   typedef detail_algo::seg_move_swap_t move_t;
   typedef sa7_test::adl_swapped adl_t;
   typedef sa7_test::three_bytes three_t;
   typedef test_detail::counted_int counted_t;

   BOOST_TEST((seg_is_restrict_swappable<int*, int*, swap_t>::value));
   BOOST_TEST((seg_is_restrict_swappable<boost::container::vector<int>::iterator, int*, swap_t>::value));
   BOOST_TEST((!seg_is_restrict_swappable<deque<int>::iterator, int*, swap_t>::value));
   BOOST_TEST((!seg_is_restrict_swappable<long*, int*, swap_t>::value));
   //A type with its own swap function: only when the algorithm needs moves
   BOOST_TEST((!seg_is_restrict_swappable<adl_t*, adl_t*, swap_t>::value));
   BOOST_TEST((seg_is_restrict_swappable<adl_t*, adl_t*, move_t>::value));
   //Copy operations that are not trivial
   BOOST_TEST((!seg_is_restrict_swappable<counted_t*, counted_t*, move_t>::value));
   BOOST_TEST((seg_is_restrict_swappable<three_t*, three_t*, swap_t>::value));
   BOOST_TEST((seg_is_restrict_swappable<three_t*, three_t*, move_t>::value));
   #if defined(BOOST_MOVE_CONTIGUOUS_ITERATOR_TAG)
   BOOST_TEST((seg_is_restrict_swappable<std::vector<int>::iterator, int*, swap_t>::value));
   #endif
}

//The swap function of the type is called once for each pair
void test_swap_ranges_adl_swap()
{
   typedef sa7_test::adl_swapped value_t;
   typedef deque_options< block_size<5u> >::type small_blocks_t;
   static const std::size_t sizes[] = {1, 7, 300, 1000};
   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      const std::size_t n = sizes[i];
      sa7_test::adl_swapped::swaps = 0;
      test_restrict_swap_pair<deque<value_t, void, small_blocks_t>, boost::container::vector<value_t> >(n);
      BOOST_TEST_EQ(sa7_test::adl_swapped::swaps, unsigned(n));
      sa7_test::adl_swapped::swaps = 0;
      test_restrict_swap_pair<boost::container::vector<value_t>, boost::container::vector<value_t> >(n);
      BOOST_TEST_EQ(sa7_test::adl_swapped::swaps, unsigned(n));
   }
}

void test_swap_ranges_restrict_swap()
{
   test_swap_ranges_restrict_swap_trait();
   test_restrict_swap_type<int>();
   test_restrict_swap_type<sa7_test::three_bytes>();
   test_restrict_swap_type<sa7_test::twelve_bytes>();
   #if defined(BOOST_CONTAINER_TEST_MOVE_ONLY_TRIVIAL)
   BOOST_TEST((detail_algo::seg_is_restrict_swappable
      <sa7_test::move_only_trivial*, sa7_test::move_only_trivial*, detail_algo::seg_adl_swap_t>::value));
   test_restrict_swap_type<sa7_test::move_only_trivial>();
   #endif
   test_swap_ranges_adl_swap();
}

//////////////////////////////////////////////////////////////////////////////
// Bounded second range: segmented_swap_ranges(first1, last1, first2, last2)
// swaps min(n1, n2) pairs and returns the end of the swapped elements in
// both ranges. The sizes have a shorter first range, a shorter second range
// and ranges of the same length.
//////////////////////////////////////////////////////////////////////////////

static const std::size_t bounded_sizes[][2] =
   { {0, 0}, {0, 3}, {3, 0}, {1, 1}, {1, 3}, {3, 1}, {3, 3}, {3, 6}, {6, 3}, {5, 5}, {6, 10}, {10, 6}, {10, 12} };

struct swap_ranges_bounded_check
{
   template<class C1, class C2>
   void operator()(C1& c1, std::size_t n1, const char* s1,
                   C2& c2, std::size_t n2, const char* s2) const
   {
      typedef typename C1::iterator iter1_t;
      typedef typename C2::iterator iter2_t;

      const boost::container::vector<int> ref1 = test_detail::flatten_n_ints(c1, n1);
      const boost::container::vector<int> ref2 = test_detail::flatten_n_ints(c2, n2);
      const std::size_t n = n1 < n2 ? n1 : n2;

      const std::pair<iter1_t, iter2_t> r = segmented_swap_ranges
         (c1.begin(), test_detail::iter_at(c1, n1), c2.begin(), test_detail::iter_at(c2, n2));

      BOOST_TEST(r.first == test_detail::iter_at(c1, n));
      BOOST_TEST(r.second == test_detail::iter_at(c2, n));
      BOOST_TEST(test_detail::filler_intact(c1, n1, shape_filler));
      BOOST_TEST(test_detail::filler_intact(c2, n2, shape_filler));

      const boost::container::vector<int> got1 = test_detail::flatten_n_ints(c1, n1);
      const boost::container::vector<int> got2 = test_detail::flatten_n_ints(c2, n2);
      BOOST_TEST_EQ(got1.size(), n1);
      BOOST_TEST_EQ(got2.size(), n2);
      for(std::size_t i = 0; i != n1; ++i)
         BOOST_TEST_EQ(got1[i], i < n ? ref2[i] : ref1[i]);
      for(std::size_t i = 0; i != n2; ++i)
         BOOST_TEST_EQ(got2[i], i < n ? ref1[i] : ref2[i]);

      BOOST_TEST(s1 != 0 && s2 != 0);
   }
};

struct swap_ranges_bounded_count_check
{
   template<class C1, class C2>
   void operator()(C1& c1, std::size_t n1, const char* s1,
                   C2& c2, std::size_t n2, const char* s2) const
   {
      test_detail::counted_int_ops().reset();
      segmented_swap_ranges
         (c1.begin(), test_detail::iter_at(c1, n1), c2.begin(), test_detail::iter_at(c2, n2));
      BOOST_TEST_EQ(test_detail::counted_int_ops().swp, n1 < n2 ? n1 : n2);
      BOOST_TEST(s1 != 0 && s2 != 0);
   }
};

void test_swap_ranges_bounded_shape_matrix()
{
   for(std::size_t i = 0; i != sizeof(bounded_sizes)/sizeof(bounded_sizes[0]); ++i) {
      test_detail::for_each_shape2_all_fwd_and_better<int, int>
         (shape_first_vals, bounded_sizes[i][0], shape_second_vals, bounded_sizes[i][1],
          shape_filler, swap_ranges_bounded_check());
      test_detail::for_each_shape2_all_fwd_and_better<test_detail::counted_int, test_detail::counted_int>
         (shape_first_vals, bounded_sizes[i][0], shape_second_vals, bounded_sizes[i][1],
          shape_filler, swap_ranges_bounded_count_check());
   }
}

//Containers of n1 + 1 and n2 + 1 elements: the first n1 and n2 elements are
//the ranges, the last element must not change
template<class C1, class C2>
void test_restrict_swap_bounded_pair(std::size_t n1, std::size_t n2)
{
   using sa7_test::set_value;
   using sa7_test::has_value;
   C1 c1(n1 + 1);
   C2 c2(n2 + 1);
   for(std::size_t i = 0; i != n1 + 1; ++i)
      set_value(c1[i], int(i) + 1);
   for(std::size_t i = 0; i != n2 + 1; ++i)
      set_value(c2[i], 50000 + int(i));
   const std::size_t n = n1 < n2 ? n1 : n2;
   const std::pair<typename C1::iterator, typename C2::iterator> r = segmented_swap_ranges
      ( c1.begin(), c1.begin() + std::ptrdiff_t(n1)
      , c2.begin(), c2.begin() + std::ptrdiff_t(n2));
   BOOST_TEST(r.first == c1.begin() + std::ptrdiff_t(n));
   BOOST_TEST(r.second == c2.begin() + std::ptrdiff_t(n));
   for(std::size_t i = 0; i != n1 + 1; ++i)
      BOOST_TEST(has_value(c1[i], i < n ? 50000 + int(i) : int(i) + 1));
   for(std::size_t i = 0; i != n2 + 1; ++i)
      BOOST_TEST(has_value(c2[i], i < n ? int(i) + 1 : 50000 + int(i)));
}

template<class T>
void test_restrict_swap_bounded_type()
{
   typedef deque_options< block_size<5u> >::type small_blocks_t;
   typedef deque<T, void, small_blocks_t> small_deque_t;
   typedef deque<T>                       deque_t;
   typedef boost::container::vector<T>    vector_t;
   static const std::size_t sizes[][2] =
      { {0, 0}, {0, 7}, {7, 0}, {7, 7}, {255, 1000}, {1000, 255}, {3000, 2999}, {2999, 3000} };
   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      const std::size_t n1 = sizes[i][0], n2 = sizes[i][1];
      test_restrict_swap_bounded_pair<small_deque_t, vector_t>(n1, n2);
      test_restrict_swap_bounded_pair<vector_t, small_deque_t>(n1, n2);
      test_restrict_swap_bounded_pair<small_deque_t, deque_t>(n1, n2);
      test_restrict_swap_bounded_pair<vector_t, vector_t>(n1, n2);
      #if defined(BOOST_MOVE_CONTIGUOUS_ITERATOR_TAG)
      test_restrict_swap_bounded_pair<std::vector<T>, deque_t>(n1, n2);
      test_restrict_swap_bounded_pair<deque_t, std::vector<T> >(n1, n2);
      #endif

      //Raw pointers
      vector_t v1(n1 + 1), v2(n2 + 1);
      for(std::size_t j = 0; j != n1 + 1; ++j)
         sa7_test::set_value(v1[j], int(j));
      for(std::size_t j = 0; j != n2 + 1; ++j)
         sa7_test::set_value(v2[j], 50000 + int(j));
      const std::size_t n = n1 < n2 ? n1 : n2;
      const std::pair<T*, T*> r = segmented_swap_ranges
         (v1.data(), v1.data() + n1, v2.data(), v2.data() + n2);
      BOOST_TEST(r.first == v1.data() + n);
      BOOST_TEST(r.second == v2.data() + n);
      for(std::size_t j = 0; j != n1 + 1; ++j)
         BOOST_TEST(sa7_test::has_value(v1[j], j < n ? 50000 + int(j) : int(j)));
      for(std::size_t j = 0; j != n2 + 1; ++j)
         BOOST_TEST(sa7_test::has_value(v2[j], j < n ? int(j) : 50000 + int(j)));
   }
}

//A sentinel for the end of the first range
void test_swap_ranges_bounded_sentinel()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);

   boost::container::vector<int> other(3, 0);
   for(int i = 0; i < 3; ++i)
      other[std::size_t(i)] = (i + 1) * 10;

   typedef test_detail::seg_vector<int>::iterator   iter1_t;
   typedef boost::container::vector<int>::iterator iter2_t;
   const std::pair<iter1_t, iter2_t> r = segmented_swap_ranges
      (sv.begin(), test_detail::make_sentinel(sv.end()), other.begin(), other.end());
   BOOST_TEST(r.first == test_detail::iter_at(sv, 3));
   BOOST_TEST(r.second == other.end());
   const int expected1[] = {10, 20, 30, 4, 5};
   iter1_t it = sv.begin();
   for(std::size_t i = 0; i != 5; ++i, ++it)
      BOOST_TEST_EQ(*it, expected1[i]);
   for(int i = 0; i < 3; ++i)
      BOOST_TEST_EQ(other[std::size_t(i)], i + 1);
}

void test_swap_ranges_bounded()
{
   test_swap_ranges_bounded_shape_matrix();
   test_restrict_swap_bounded_type<int>();
   test_restrict_swap_bounded_type<sa7_test::three_bytes>();
   test_swap_ranges_bounded_sentinel();
}

int main()
{
   test_swap_ranges_full();
   test_swap_ranges_empty();
   test_swap_ranges_single_segment();
   test_swap_ranges_single_segment_interior();
   test_swap_ranges_single_segment_empty_mid();
   test_swap_ranges_single_segment_sentinel();
   test_swap_ranges_single_segment_seg2_outer();
   test_swap_ranges_single_segment_seg2_both();
   test_swap_ranges_non_segmented();
   test_swap_ranges_sentinel_segmented();
   test_swap_ranges_sentinel_non_segmented();
   test_swap_ranges_seg2();
   test_swap_ranges_movable_seg();
   test_swap_ranges_movable_seg2();
   test_swap_ranges_segmented_second();
   test_swap_ranges_seg2_to_seg2();
   test_swap_ranges_single_segment_first_multi_second();
   test_swap_ranges_single_segment_first_and_second();
   test_swap_ranges_single_segment_second_from_flat();

   test_swap_ranges_shape_matrix();
   test_swap_ranges_swap_count();
   test_swap_ranges_restrict_swap();
   test_swap_ranges_bounded();
   return boost::report_errors();
}
