//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_partition_copy.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/deque.hpp>
#include <boost/container/vector.hpp>
#include <utility>

using namespace boost::container;

struct is_even
{
   bool operator()(int x) const { return x % 2 == 0; }
};

void test_partition_copy_segmented()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5, 6};
   int a3[] = {7};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 3);
   sv.add_segment_range(a3, a3 + 1);

   boost::container::vector<int> evens(7, 0);
   boost::container::vector<int> odds(7, 0);

   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(sv.begin(), sv.end(), evens.begin(), odds.begin(), is_even());

   std::size_t ne = static_cast<std::size_t>(r.first  - evens.begin());
   std::size_t no = static_cast<std::size_t>(r.second - odds.begin());
   BOOST_TEST_EQ(ne, 3u);
   BOOST_TEST_EQ(no, 4u);

   BOOST_TEST_EQ(evens[0], 2);
   BOOST_TEST_EQ(evens[1], 4);
   BOOST_TEST_EQ(evens[2], 6);

   BOOST_TEST_EQ(odds[0], 1);
   BOOST_TEST_EQ(odds[1], 3);
   BOOST_TEST_EQ(odds[2], 5);
   BOOST_TEST_EQ(odds[3], 7);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The true output is full first: the stop is at 6, inside the second source segment
      boost::container::vector<int> evens2(7, 0), odds2(7, 0);
      const trio_t rb = segmented_partition_copy
         (sv.begin(), sv.end(), evens2.begin(), evens2.begin() + 2, odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 5));
      BOOST_TEST(rb.second == evens2.begin() + 2);
      BOOST_TEST(rb.third  == odds2.begin() + 3);
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 4);
      BOOST_TEST_EQ(evens2[2], 0);
      BOOST_TEST_EQ(odds2[0], 1);
      BOOST_TEST_EQ(odds2[1], 3);
      BOOST_TEST_EQ(odds2[2], 5);
      BOOST_TEST_EQ(odds2[3], 0);

      //The false output is full first: the stop is at 3, although the true output has room
      boost::container::vector<int> out2(7, 0), odds3(7, 0);
      const trio_t br = segmented_partition_copy
         (sv.begin(), sv.end(), out2.begin(), out2.end(), odds3.begin(), odds3.begin() + 1, is_even());
      BOOST_TEST(br.first  == test_detail::iter_at(sv, 2));
      BOOST_TEST(br.second == out2.begin() + 1);
      BOOST_TEST(br.third  == odds3.begin() + 1);
      BOOST_TEST_EQ(out2[0], 2);
      BOOST_TEST_EQ(out2[1], 0);
      BOOST_TEST_EQ(odds3[0], 1);
      BOOST_TEST_EQ(odds3[1], 0);

      //A second call from br.first continues the copy
      const trio_t rb2 = segmented_partition_copy
         (br.first, sv.end(), br.second, out2.end(), br.third, odds3.end(), is_even());
      BOOST_TEST(rb2.first  == sv.end());
      BOOST_TEST(rb2.second == out2.begin() + 3);
      BOOST_TEST(rb2.third  == odds3.begin() + 4);
      const int bexp_t[] = {2, 4, 6, 0};
      const int bexp_f[] = {1, 3, 5, 7, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(out2[i], bexp_t[i]);
      for(std::size_t i = 0; i < 5u; ++i)
         BOOST_TEST_EQ(odds3[i], bexp_f[i]);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //Both outputs are full after the last element
      boost::container::vector<int> evens2(4, 0), odds2(5, 0);
      const trio_t rb = segmented_partition_copy
         (sv.begin(), sv.end(), evens2.begin(), evens2.begin() + 3, odds2.begin(), odds2.begin() + 4, is_even());
      BOOST_TEST(rb.first  == sv.end());
      BOOST_TEST(rb.second == evens2.begin() + 3);
      BOOST_TEST(rb.third  == odds2.begin() + 4);
      const int bexp_t[] = {2, 4, 6, 0};
      const int bexp_f[] = {1, 3, 5, 7, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp_t[i]);
      for(std::size_t i = 0; i < 5u; ++i)
         BOOST_TEST_EQ(odds2[i], bexp_f[i]);
   }
}

void test_partition_copy_empty()
{
   test_detail::seg_vector<int> sv;
   boost::container::vector<int> evens;
   boost::container::vector<int> odds;
   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(sv.begin(), sv.end(), evens.begin(), odds.begin(), is_even());
   BOOST_TEST(r.first  == evens.begin());
   BOOST_TEST(r.second == odds.begin());
   //Bounded outputs: an output ends first (both outputs are empty, nothing is read)
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      boost::container::vector<int> evens2(1, 9), odds2(1, 9);
      const trio_t rb = segmented_partition_copy
         (sv.begin(), sv.end(), evens2.begin(), evens2.begin(), odds2.begin(), odds2.begin(), is_even());
      BOOST_TEST(rb.first  == sv.end());
      BOOST_TEST(rb.second == evens2.begin());
      BOOST_TEST(rb.third  == odds2.begin());
      BOOST_TEST_EQ(evens2[0], 9);
      BOOST_TEST_EQ(odds2[0], 9);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      boost::container::vector<int> evens2(2, 9), odds2(2, 9);
      const trio_t rb = segmented_partition_copy
         (sv.begin(), sv.end(), evens2.begin(), evens2.end(), odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == sv.end());
      BOOST_TEST(rb.second == evens2.begin());
      BOOST_TEST(rb.third  == odds2.begin());
      BOOST_TEST_EQ(evens2[0], 9);
      BOOST_TEST_EQ(odds2[0], 9);
   }
}

void test_partition_copy_all_true()
{
   test_detail::seg_vector<int> sv;
   int a[] = {2, 4, 6};
   sv.add_segment_range(a, a + 3);

   boost::container::vector<int> evens(3, 0);
   boost::container::vector<int> odds(3, 0);
   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(sv.begin(), sv.end(), evens.begin(), odds.begin(), is_even());

   BOOST_TEST_EQ(static_cast<std::size_t>(r.first  - evens.begin()), 3u);
   BOOST_TEST_EQ(static_cast<std::size_t>(r.second - odds.begin()),  0u);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The true output is full first: the stop is at 6
      boost::container::vector<int> evens2(3, 0), odds2(1, 0);
      const trio_t rb = segmented_partition_copy
         (sv.begin(), sv.end(), evens2.begin(), evens2.begin() + 2, odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 2));
      BOOST_TEST(rb.second == evens2.begin() + 2);
      BOOST_TEST(rb.third  == odds2.begin());
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 4);
      BOOST_TEST_EQ(evens2[2], 0);
      BOOST_TEST_EQ(odds2[0], 0);

      //A zero-size true output stops at the first element, although the false output has room
      boost::container::vector<int> out2(1, 0);
      const trio_t br = segmented_partition_copy
         (sv.begin(), sv.end(), out2.begin(), out2.begin(), odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(br.first  == sv.begin());
      BOOST_TEST(br.second == out2.begin());
      BOOST_TEST(br.third  == odds2.begin());
      BOOST_TEST_EQ(out2[0], 0);
      BOOST_TEST_EQ(odds2[0], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The false output has zero size, but no element goes there
      boost::container::vector<int> evens2(4, 0), odds2(1, 0);
      const trio_t rb = segmented_partition_copy
         (sv.begin(), sv.end(), evens2.begin(), evens2.begin() + 3, odds2.begin(), odds2.begin(), is_even());
      BOOST_TEST(rb.first  == sv.end());
      BOOST_TEST(rb.second == evens2.begin() + 3);
      BOOST_TEST(rb.third  == odds2.begin());
      const int bexp[] = {2, 4, 6, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp[i]);
      BOOST_TEST_EQ(odds2[0], 0);
   }
}

void test_partition_copy_non_segmented()
{
   int src[] = {1, 2, 3, 4, 5};
   boost::container::vector<int> v(src, src + 5);
   boost::container::vector<int> evens(5, 0);
   boost::container::vector<int> odds(5, 0);

   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(v.begin(), v.end(), evens.begin(), odds.begin(), is_even());

   std::size_t ne = static_cast<std::size_t>(r.first  - evens.begin());
   std::size_t no = static_cast<std::size_t>(r.second - odds.begin());
   BOOST_TEST_EQ(ne, 2u);
   BOOST_TEST_EQ(no, 3u);
   BOOST_TEST_EQ(evens[0], 2);
   BOOST_TEST_EQ(evens[1], 4);
   BOOST_TEST_EQ(odds[0], 1);
   BOOST_TEST_EQ(odds[1], 3);
   BOOST_TEST_EQ(odds[2], 5);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<vit_t, vit_t, vit_t> trio_t;
      //The false output is full first: the stop is at 5
      boost::container::vector<int> evens2(5, 0), odds2(5, 0);
      const trio_t rb = segmented_partition_copy
         (v.begin(), v.end(), evens2.begin(), evens2.end(), odds2.begin(), odds2.begin() + 2, is_even());
      BOOST_TEST(rb.first  == v.begin() + 4);
      BOOST_TEST(rb.second == evens2.begin() + 2);
      BOOST_TEST(rb.third  == odds2.begin() + 2);
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 4);
      BOOST_TEST_EQ(evens2[2], 0);
      BOOST_TEST_EQ(odds2[0], 1);
      BOOST_TEST_EQ(odds2[1], 3);
      BOOST_TEST_EQ(odds2[2], 0);

      //The true output is full first: the stop is at 4
      boost::container::vector<int> out2(5, 0), odds3(5, 0);
      const trio_t br = segmented_partition_copy
         (v.begin(), v.end(), out2.begin(), out2.begin() + 1, odds3.begin(), odds3.end(), is_even());
      BOOST_TEST(br.first  == v.begin() + 3);
      BOOST_TEST(br.second == out2.begin() + 1);
      BOOST_TEST(br.third  == odds3.begin() + 2);
      BOOST_TEST_EQ(out2[0], 2);
      BOOST_TEST_EQ(out2[1], 0);
      BOOST_TEST_EQ(odds3[0], 1);
      BOOST_TEST_EQ(odds3[1], 3);
      BOOST_TEST_EQ(odds3[2], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<vit_t, vit_t, vit_t> trio_t;
      boost::container::vector<int> evens2(5, 0), odds2(5, 0);
      const trio_t rb = segmented_partition_copy
         (v.begin(), v.end(), evens2.begin(), evens2.end(), odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == v.end());
      BOOST_TEST(rb.second == evens2.begin() + 2);
      BOOST_TEST(rb.third  == odds2.begin() + 3);
      const int bexp_t[] = {2, 4, 0};
      const int bexp_f[] = {1, 3, 5, 0};
      for(std::size_t i = 0; i < 3u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp_t[i]);
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(odds2[i], bexp_f[i]);
   }
}

void test_partition_copy_sentinel_segmented()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5, 6};
   int a3[] = {7};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 3);
   sv.add_segment_range(a3, a3 + 1);

   boost::container::vector<int> evens(7, 0);
   boost::container::vector<int> odds(7, 0);

   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(sv.begin(), test_detail::make_sentinel(sv.end()), evens.begin(), odds.begin(), is_even());

   std::size_t ne = static_cast<std::size_t>(r.first  - evens.begin());
   std::size_t no = static_cast<std::size_t>(r.second - odds.begin());
   BOOST_TEST_EQ(ne, 3u);
   BOOST_TEST_EQ(no, 4u);

   BOOST_TEST_EQ(evens[0], 2);
   BOOST_TEST_EQ(evens[1], 4);
   BOOST_TEST_EQ(evens[2], 6);

   BOOST_TEST_EQ(odds[0], 1);
   BOOST_TEST_EQ(odds[1], 3);
   BOOST_TEST_EQ(odds[2], 5);
   BOOST_TEST_EQ(odds[3], 7);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The true output is full first: the stop is at 4, the start of the second source segment
      boost::container::vector<int> evens2(7, 0), odds2(7, 0);
      const trio_t rb = segmented_partition_copy
         ( sv.begin(), test_detail::make_sentinel(sv.end())
         , evens2.begin(), evens2.begin() + 1, odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 3));
      BOOST_TEST(rb.second == evens2.begin() + 1);
      BOOST_TEST(rb.third  == odds2.begin() + 2);
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 0);
      BOOST_TEST_EQ(odds2[0], 1);
      BOOST_TEST_EQ(odds2[1], 3);
      BOOST_TEST_EQ(odds2[2], 0);

      //The false output is full first: the stop is at 7, inside the last source segment
      boost::container::vector<int> out2(7, 0), odds3(7, 0);
      const trio_t br = segmented_partition_copy
         ( sv.begin(), test_detail::make_sentinel(sv.end())
         , out2.begin(), out2.end(), odds3.begin(), odds3.begin() + 3, is_even());
      BOOST_TEST(br.first  == test_detail::iter_at(sv, 6));
      BOOST_TEST(br.second == out2.begin() + 3);
      BOOST_TEST(br.third  == odds3.begin() + 3);
      const int bexp_t[] = {2, 4, 6, 0};
      const int bexp_f[] = {1, 3, 5, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(out2[i], bexp_t[i]);
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(odds3[i], bexp_f[i]);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      boost::container::vector<int> evens2(7, 0), odds2(7, 0);
      const trio_t rb = segmented_partition_copy
         ( sv.begin(), test_detail::make_sentinel(sv.end())
         , evens2.begin(), evens2.end(), odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == sv.end());
      BOOST_TEST(rb.second == evens2.begin() + 3);
      BOOST_TEST(rb.third  == odds2.begin() + 4);
      const int bexp_t[] = {2, 4, 6, 0};
      const int bexp_f[] = {1, 3, 5, 7, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp_t[i]);
      for(std::size_t i = 0; i < 5u; ++i)
         BOOST_TEST_EQ(odds2[i], bexp_f[i]);
   }
}

void test_partition_copy_sentinel_non_segmented()
{
   int src[] = {1, 2, 3, 4, 5};
   boost::container::vector<int> v(src, src + 5);
   boost::container::vector<int> evens(5, 0);
   boost::container::vector<int> odds(5, 0);

   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(v.begin(), test_detail::make_sentinel(v.end()), evens.begin(), odds.begin(), is_even());

   std::size_t ne = static_cast<std::size_t>(r.first  - evens.begin());
   std::size_t no = static_cast<std::size_t>(r.second - odds.begin());
   BOOST_TEST_EQ(ne, 2u);
   BOOST_TEST_EQ(no, 3u);
   BOOST_TEST_EQ(evens[0], 2);
   BOOST_TEST_EQ(evens[1], 4);
   BOOST_TEST_EQ(odds[0], 1);
   BOOST_TEST_EQ(odds[1], 3);
   BOOST_TEST_EQ(odds[2], 5);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<vit_t, vit_t, vit_t> trio_t;
      //The true output is full first: the stop is at 4
      boost::container::vector<int> evens2(5, 0), odds2(5, 0);
      const trio_t rb = segmented_partition_copy
         ( v.begin(), test_detail::make_sentinel(v.end())
         , evens2.begin(), evens2.begin() + 1, odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == v.begin() + 3);
      BOOST_TEST(rb.second == evens2.begin() + 1);
      BOOST_TEST(rb.third  == odds2.begin() + 2);
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 0);
      BOOST_TEST_EQ(odds2[0], 1);
      BOOST_TEST_EQ(odds2[1], 3);
      BOOST_TEST_EQ(odds2[2], 0);

      //A zero-size false output stops at the first element, although the true output has room
      boost::container::vector<int> out2(5, 0), odds3(1, 0);
      const trio_t br = segmented_partition_copy
         ( v.begin(), test_detail::make_sentinel(v.end())
         , out2.begin(), out2.end(), odds3.begin(), odds3.begin(), is_even());
      BOOST_TEST(br.first  == v.begin());
      BOOST_TEST(br.second == out2.begin());
      BOOST_TEST(br.third  == odds3.begin());
      BOOST_TEST_EQ(out2[0], 0);
      BOOST_TEST_EQ(odds3[0], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<vit_t, vit_t, vit_t> trio_t;
      //Both outputs are full after the last element
      boost::container::vector<int> evens2(3, 0), odds2(4, 0);
      const trio_t rb = segmented_partition_copy
         ( v.begin(), test_detail::make_sentinel(v.end())
         , evens2.begin(), evens2.begin() + 2, odds2.begin(), odds2.begin() + 3, is_even());
      BOOST_TEST(rb.first  == v.end());
      BOOST_TEST(rb.second == evens2.begin() + 2);
      BOOST_TEST(rb.third  == odds2.begin() + 3);
      const int bexp_t[] = {2, 4, 0};
      const int bexp_f[] = {1, 3, 5, 0};
      for(std::size_t i = 0; i < 3u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp_t[i]);
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(odds2[i], bexp_f[i]);
   }
}

void test_partition_copy_seg2()
{
   test_detail::seg2_vector<int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5, 6};
   sv2.add_flat_segment_range(a1, a1 + 3);
   sv2.add_flat_segment_range(a2, a2 + 3);

   boost::container::vector<int> evens(6, 0);
   boost::container::vector<int> odds(6, 0);

   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(sv2.begin(), sv2.end(), evens.begin(), odds.begin(), is_even());

   std::size_t ne = static_cast<std::size_t>(r.first  - evens.begin());
   std::size_t no = static_cast<std::size_t>(r.second - odds.begin());
   BOOST_TEST_EQ(ne, 3u);
   BOOST_TEST_EQ(no, 3u);

   BOOST_TEST_EQ(evens[0], 2);
   BOOST_TEST_EQ(evens[1], 4);
   BOOST_TEST_EQ(evens[2], 6);

   BOOST_TEST_EQ(odds[0], 1);
   BOOST_TEST_EQ(odds[1], 3);
   BOOST_TEST_EQ(odds[2], 5);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg2_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The false output is full first: the stop is at 5, inside the second source segment
      boost::container::vector<int> evens2(6, 0), odds2(6, 0);
      const trio_t rb = segmented_partition_copy
         (sv2.begin(), sv2.end(), evens2.begin(), evens2.end(), odds2.begin(), odds2.begin() + 2, is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv2, 4));
      BOOST_TEST(rb.second == evens2.begin() + 2);
      BOOST_TEST(rb.third  == odds2.begin() + 2);
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 4);
      BOOST_TEST_EQ(evens2[2], 0);
      BOOST_TEST_EQ(odds2[0], 1);
      BOOST_TEST_EQ(odds2[1], 3);
      BOOST_TEST_EQ(odds2[2], 0);

      //A second call from rb.first continues the copy
      const trio_t br = segmented_partition_copy
         (rb.first, sv2.end(), rb.second, evens2.end(), rb.third, odds2.end(), is_even());
      BOOST_TEST(br.first  == sv2.end());
      BOOST_TEST(br.second == evens2.begin() + 3);
      BOOST_TEST(br.third  == odds2.begin() + 3);
      const int bexp_t[] = {2, 4, 6, 0};
      const int bexp_f[] = {1, 3, 5, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp_t[i]);
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(odds2[i], bexp_f[i]);

      //The true output is full first: the stop is at 2, inside the first source segment
      boost::container::vector<int> out2(6, 0), odds3(6, 0);
      const trio_t rb2 = segmented_partition_copy
         (sv2.begin(), sv2.end(), out2.begin(), out2.begin(), odds3.begin(), odds3.end(), is_even());
      BOOST_TEST(rb2.first  == test_detail::iter_at(sv2, 1));
      BOOST_TEST(rb2.second == out2.begin());
      BOOST_TEST(rb2.third  == odds3.begin() + 1);
      BOOST_TEST_EQ(out2[0], 0);
      BOOST_TEST_EQ(odds3[0], 1);
      BOOST_TEST_EQ(odds3[1], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg2_vector<int>::iterator, vit_t, vit_t> trio_t;
      //Both outputs are full after the last element
      boost::container::vector<int> evens2(4, 0), odds2(4, 0);
      const trio_t rb = segmented_partition_copy
         (sv2.begin(), sv2.end(), evens2.begin(), evens2.begin() + 3, odds2.begin(), odds2.begin() + 3, is_even());
      BOOST_TEST(rb.first  == sv2.end());
      BOOST_TEST(rb.second == evens2.begin() + 3);
      BOOST_TEST(rb.third  == odds2.begin() + 3);
      const int bexp_t[] = {2, 4, 6, 0};
      const int bexp_f[] = {1, 3, 5, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp_t[i]);
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(odds2[i], bexp_f[i]);
   }
}

void test_partition_copy_single_segment_whole()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> evens(6, 0);
   boost::container::vector<int> odds(6, 0);
   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(sv.begin(), sv.end(), evens.begin(), odds.begin(), is_even());

   BOOST_TEST_EQ(static_cast<std::size_t>(r.first  - evens.begin()), 3u);
   BOOST_TEST_EQ(static_cast<std::size_t>(r.second - odds.begin()),  3u);
   BOOST_TEST_EQ(evens[0], 2);
   BOOST_TEST_EQ(evens[1], 4);
   BOOST_TEST_EQ(evens[2], 6);
   BOOST_TEST_EQ(odds[0], 1);
   BOOST_TEST_EQ(odds[1], 3);
   BOOST_TEST_EQ(odds[2], 5);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The true output is full first: the stop is at 6
      boost::container::vector<int> evens2(6, 0), odds2(6, 0);
      const trio_t rb = segmented_partition_copy
         (sv.begin(), sv.end(), evens2.begin(), evens2.begin() + 2, odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 5));
      BOOST_TEST(rb.second == evens2.begin() + 2);
      BOOST_TEST(rb.third  == odds2.begin() + 3);
      const int bexp_t[] = {2, 4, 0};
      const int bexp_f[] = {1, 3, 5, 0};
      for(std::size_t i = 0; i < 3u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp_t[i]);
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(odds2[i], bexp_f[i]);

      //The false output is full first: the stop is at 3
      boost::container::vector<int> out2(6, 0), odds3(6, 0);
      const trio_t br = segmented_partition_copy
         (sv.begin(), sv.end(), out2.begin(), out2.end(), odds3.begin(), odds3.begin() + 1, is_even());
      BOOST_TEST(br.first  == test_detail::iter_at(sv, 2));
      BOOST_TEST(br.second == out2.begin() + 1);
      BOOST_TEST(br.third  == odds3.begin() + 1);
      BOOST_TEST_EQ(out2[0], 2);
      BOOST_TEST_EQ(out2[1], 0);
      BOOST_TEST_EQ(odds3[0], 1);
      BOOST_TEST_EQ(odds3[1], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //Both outputs are full after the last element
      boost::container::vector<int> evens2(4, 0), odds2(4, 0);
      const trio_t rb = segmented_partition_copy
         (sv.begin(), sv.end(), evens2.begin(), evens2.begin() + 3, odds2.begin(), odds2.begin() + 3, is_even());
      BOOST_TEST(rb.first  == sv.end());
      BOOST_TEST(rb.second == evens2.begin() + 3);
      BOOST_TEST(rb.third  == odds2.begin() + 3);
      const int bexp_t[] = {2, 4, 6, 0};
      const int bexp_f[] = {1, 3, 5, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp_t[i]);
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(odds2[i], bexp_f[i]);
   }
}

void test_partition_copy_single_segment_interior()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> evens(6, 0);
   boost::container::vector<int> odds(6, 0);
   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5),
                               evens.begin(), odds.begin(), is_even());

   BOOST_TEST_EQ(static_cast<std::size_t>(r.first  - evens.begin()), 2u);
   BOOST_TEST_EQ(static_cast<std::size_t>(r.second - odds.begin()),  2u);
   BOOST_TEST_EQ(evens[0], 2);
   BOOST_TEST_EQ(evens[1], 4);
   BOOST_TEST_EQ(evens[2], 0);
   BOOST_TEST_EQ(odds[0], 3);
   BOOST_TEST_EQ(odds[1], 5);
   BOOST_TEST_EQ(odds[2], 0);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //A zero-size true output stops at 2, although the false output has room
      boost::container::vector<int> evens2(1, 0), odds2(6, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5)
         , evens2.begin(), evens2.begin(), odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 1));
      BOOST_TEST(rb.second == evens2.begin());
      BOOST_TEST(rb.third  == odds2.begin());
      BOOST_TEST_EQ(evens2[0], 0);
      BOOST_TEST_EQ(odds2[0], 0);

      //The false output is full first: the stop is at 5
      boost::container::vector<int> out2(6, 0), odds3(6, 0);
      const trio_t br = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5)
         , out2.begin(), out2.end(), odds3.begin(), odds3.begin() + 1, is_even());
      BOOST_TEST(br.first  == test_detail::iter_at(sv, 4));
      BOOST_TEST(br.second == out2.begin() + 2);
      BOOST_TEST(br.third  == odds3.begin() + 1);
      BOOST_TEST_EQ(out2[0], 2);
      BOOST_TEST_EQ(out2[1], 4);
      BOOST_TEST_EQ(out2[2], 0);
      BOOST_TEST_EQ(odds3[0], 3);
      BOOST_TEST_EQ(odds3[1], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      boost::container::vector<int> evens2(6, 0), odds2(6, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5)
         , evens2.begin(), evens2.end(), odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 5));
      BOOST_TEST(rb.second == evens2.begin() + 2);
      BOOST_TEST(rb.third  == odds2.begin() + 2);
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 4);
      BOOST_TEST_EQ(evens2[2], 0);
      BOOST_TEST_EQ(odds2[0], 3);
      BOOST_TEST_EQ(odds2[1], 5);
      BOOST_TEST_EQ(odds2[2], 0);
   }
}

void test_partition_copy_single_segment_all_true()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 4, 6, 8, 9};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> evens(6, 0);
   boost::container::vector<int> odds(6, 0);
   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5),
                               evens.begin(), odds.begin(), is_even());

   BOOST_TEST_EQ(static_cast<std::size_t>(r.first  - evens.begin()), 4u);
   BOOST_TEST(r.second == odds.begin());
   BOOST_TEST_EQ(evens[0], 2);
   BOOST_TEST_EQ(evens[1], 4);
   BOOST_TEST_EQ(evens[2], 6);
   BOOST_TEST_EQ(evens[3], 8);
   BOOST_TEST_EQ(evens[4], 0);
   BOOST_TEST_EQ(odds[0], 0);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The true output is full first: the stop is at 8
      boost::container::vector<int> evens2(6, 0), odds2(1, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5)
         , evens2.begin(), evens2.begin() + 3, odds2.begin(), odds2.begin(), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 4));
      BOOST_TEST(rb.second == evens2.begin() + 3);
      BOOST_TEST(rb.third  == odds2.begin());
      const int bexp[] = {2, 4, 6, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp[i]);
      BOOST_TEST_EQ(odds2[0], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The false output has zero size, but no element goes there
      boost::container::vector<int> evens2(6, 0), odds2(1, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5)
         , evens2.begin(), evens2.begin() + 4, odds2.begin(), odds2.begin(), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 5));
      BOOST_TEST(rb.second == evens2.begin() + 4);
      BOOST_TEST(rb.third  == odds2.begin());
      const int bexp[] = {2, 4, 6, 8, 0};
      for(std::size_t i = 0; i < 5u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp[i]);
      BOOST_TEST_EQ(odds2[0], 0);
   }
}

void test_partition_copy_single_segment_all_false()
{
   test_detail::seg_vector<int> sv;
   int a[] = {2, 1, 3, 5, 7, 4};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> evens(6, 0);
   boost::container::vector<int> odds(6, 0);
   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5),
                               evens.begin(), odds.begin(), is_even());

   BOOST_TEST(r.first == evens.begin());
   BOOST_TEST_EQ(static_cast<std::size_t>(r.second - odds.begin()), 4u);
   BOOST_TEST_EQ(evens[0], 0);
   BOOST_TEST_EQ(odds[0], 1);
   BOOST_TEST_EQ(odds[1], 3);
   BOOST_TEST_EQ(odds[2], 5);
   BOOST_TEST_EQ(odds[3], 7);
   BOOST_TEST_EQ(odds[4], 0);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The false output is full first: the stop is at 5
      boost::container::vector<int> evens2(1, 0), odds2(6, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5)
         , evens2.begin(), evens2.begin(), odds2.begin(), odds2.begin() + 2, is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 3));
      BOOST_TEST(rb.second == evens2.begin());
      BOOST_TEST(rb.third  == odds2.begin() + 2);
      BOOST_TEST_EQ(evens2[0], 0);
      BOOST_TEST_EQ(odds2[0], 1);
      BOOST_TEST_EQ(odds2[1], 3);
      BOOST_TEST_EQ(odds2[2], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The true output has zero size, but no element goes there
      boost::container::vector<int> evens2(1, 0), odds2(6, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5)
         , evens2.begin(), evens2.begin(), odds2.begin(), odds2.begin() + 4, is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 5));
      BOOST_TEST(rb.second == evens2.begin());
      BOOST_TEST(rb.third  == odds2.begin() + 4);
      BOOST_TEST_EQ(evens2[0], 0);
      const int bexp[] = {1, 3, 5, 7, 0};
      for(std::size_t i = 0; i < 5u; ++i)
         BOOST_TEST_EQ(odds2[i], bexp[i]);
   }
}

void test_partition_copy_single_segment_empty_mid()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   test_detail::seg_vector<int>::iterator mid = test_detail::iter_at(sv, 3);
   boost::container::vector<int> evens(3, 99);
   boost::container::vector<int> odds(3, 99);
   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(mid, mid, evens.begin(), odds.begin(), is_even());

   BOOST_TEST(r.first  == evens.begin());
   BOOST_TEST(r.second == odds.begin());
   BOOST_TEST_EQ(evens[0], 99);
   BOOST_TEST_EQ(odds[0], 99);
   //Bounded outputs: an output ends first (both outputs are empty, nothing is read)
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      boost::container::vector<int> evens2(1, 99), odds2(1, 99);
      const trio_t rb = segmented_partition_copy
         (mid, mid, evens2.begin(), evens2.begin(), odds2.begin(), odds2.begin(), is_even());
      BOOST_TEST(rb.first  == mid);
      BOOST_TEST(rb.second == evens2.begin());
      BOOST_TEST(rb.third  == odds2.begin());
      BOOST_TEST_EQ(evens2[0], 99);
      BOOST_TEST_EQ(odds2[0], 99);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      boost::container::vector<int> evens2(3, 99), odds2(3, 99);
      const trio_t rb = segmented_partition_copy
         (mid, mid, evens2.begin(), evens2.end(), odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == mid);
      BOOST_TEST(rb.second == evens2.begin());
      BOOST_TEST(rb.third  == odds2.begin());
      BOOST_TEST_EQ(evens2[0], 99);
      BOOST_TEST_EQ(odds2[0], 99);
   }
}

void test_partition_copy_single_segment_sentinel()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> evens(6, 0);
   boost::container::vector<int> odds(6, 0);
   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(test_detail::iter_at(sv, 1),
                               test_detail::make_sentinel(test_detail::iter_at(sv, 5)),
                               evens.begin(), odds.begin(), is_even());

   BOOST_TEST_EQ(static_cast<std::size_t>(r.first  - evens.begin()), 2u);
   BOOST_TEST_EQ(static_cast<std::size_t>(r.second - odds.begin()),  2u);
   BOOST_TEST_EQ(evens[0], 2);
   BOOST_TEST_EQ(evens[1], 4);
   BOOST_TEST_EQ(odds[0], 3);
   BOOST_TEST_EQ(odds[1], 5);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The true output is full first: the stop is at 4
      boost::container::vector<int> evens2(6, 0), odds2(6, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::make_sentinel(test_detail::iter_at(sv, 5))
         , evens2.begin(), evens2.begin() + 1, odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 3));
      BOOST_TEST(rb.second == evens2.begin() + 1);
      BOOST_TEST(rb.third  == odds2.begin() + 1);
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 0);
      BOOST_TEST_EQ(odds2[0], 3);
      BOOST_TEST_EQ(odds2[1], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg_vector<int>::iterator, vit_t, vit_t> trio_t;
      //Both outputs are full after the last element
      boost::container::vector<int> evens2(3, 0), odds2(3, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::make_sentinel(test_detail::iter_at(sv, 5))
         , evens2.begin(), evens2.begin() + 2, odds2.begin(), odds2.begin() + 2, is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 5));
      BOOST_TEST(rb.second == evens2.begin() + 2);
      BOOST_TEST(rb.third  == odds2.begin() + 2);
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 4);
      BOOST_TEST_EQ(evens2[2], 0);
      BOOST_TEST_EQ(odds2[0], 3);
      BOOST_TEST_EQ(odds2[1], 5);
      BOOST_TEST_EQ(odds2[2], 0);
   }
}

void test_partition_copy_single_segment_seg2_outer()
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

   boost::container::vector<int> evens(8, 0);
   boost::container::vector<int> odds(8, 0);
   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 6),
                               evens.begin(), odds.begin(), is_even());

   BOOST_TEST_EQ(static_cast<std::size_t>(r.first  - evens.begin()), 3u);
   BOOST_TEST_EQ(static_cast<std::size_t>(r.second - odds.begin()),  2u);
   BOOST_TEST_EQ(evens[0], 2);
   BOOST_TEST_EQ(evens[1], 4);
   BOOST_TEST_EQ(evens[2], 6);
   BOOST_TEST_EQ(evens[3], 0);
   BOOST_TEST_EQ(odds[0], 3);
   BOOST_TEST_EQ(odds[1], 5);
   BOOST_TEST_EQ(odds[2], 0);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg2_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The false output is full first: the stop is at 5, inside the second inner segment
      boost::container::vector<int> evens2(8, 0), odds2(8, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 6)
         , evens2.begin(), evens2.end(), odds2.begin(), odds2.begin() + 1, is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv2, 4));
      BOOST_TEST(rb.second == evens2.begin() + 2);
      BOOST_TEST(rb.third  == odds2.begin() + 1);
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 4);
      BOOST_TEST_EQ(evens2[2], 0);
      BOOST_TEST_EQ(odds2[0], 3);
      BOOST_TEST_EQ(odds2[1], 0);

      //The true output is full first: the stop is at 6, the start of the third inner segment
      boost::container::vector<int> out2(8, 0), odds3(8, 0);
      const trio_t br = segmented_partition_copy
         ( test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 6)
         , out2.begin(), out2.begin() + 2, odds3.begin(), odds3.end(), is_even());
      BOOST_TEST(br.first  == test_detail::iter_at(sv2, 5));
      BOOST_TEST(br.second == out2.begin() + 2);
      BOOST_TEST(br.third  == odds3.begin() + 2);
      BOOST_TEST_EQ(out2[0], 2);
      BOOST_TEST_EQ(out2[1], 4);
      BOOST_TEST_EQ(out2[2], 0);
      BOOST_TEST_EQ(odds3[0], 3);
      BOOST_TEST_EQ(odds3[1], 5);
      BOOST_TEST_EQ(odds3[2], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg2_vector<int>::iterator, vit_t, vit_t> trio_t;
      //Both outputs are full after the last element
      boost::container::vector<int> evens2(4, 0), odds2(3, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 6)
         , evens2.begin(), evens2.begin() + 3, odds2.begin(), odds2.begin() + 2, is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv2, 6));
      BOOST_TEST(rb.second == evens2.begin() + 3);
      BOOST_TEST(rb.third  == odds2.begin() + 2);
      const int bexp_t[] = {2, 4, 6, 0};
      const int bexp_f[] = {3, 5, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(evens2[i], bexp_t[i]);
      for(std::size_t i = 0; i < 3u; ++i)
         BOOST_TEST_EQ(odds2[i], bexp_f[i]);
   }
}

void test_partition_copy_single_segment_seg2_both()
{
   test_detail::seg2_vector<int> sv2;
   test_detail::seg_vector<int> inner;
   int a[] = {1, 2, 3, 4, 5, 6};
   inner.add_segment_range(a, a + 6);
   sv2.add_segment(inner);

   boost::container::vector<int> evens(6, 0);
   boost::container::vector<int> odds(6, 0);
   std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
      segmented_partition_copy(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 5),
                               evens.begin(), odds.begin(), is_even());

   BOOST_TEST_EQ(static_cast<std::size_t>(r.first  - evens.begin()), 2u);
   BOOST_TEST_EQ(static_cast<std::size_t>(r.second - odds.begin()),  2u);
   BOOST_TEST_EQ(evens[0], 2);
   BOOST_TEST_EQ(evens[1], 4);
   BOOST_TEST_EQ(evens[2], 0);
   BOOST_TEST_EQ(odds[0], 3);
   BOOST_TEST_EQ(odds[1], 5);
   BOOST_TEST_EQ(odds[2], 0);
   //Bounded outputs: an output ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg2_vector<int>::iterator, vit_t, vit_t> trio_t;
      //The true output is full first: the stop is at 4
      boost::container::vector<int> evens2(6, 0), odds2(6, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 5)
         , evens2.begin(), evens2.begin() + 1, odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv2, 3));
      BOOST_TEST(rb.second == evens2.begin() + 1);
      BOOST_TEST(rb.third  == odds2.begin() + 1);
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 0);
      BOOST_TEST_EQ(odds2[0], 3);
      BOOST_TEST_EQ(odds2[1], 0);

      //A zero-size false output stops at 3, although the true output has room
      boost::container::vector<int> out2(6, 0), odds3(1, 0);
      const trio_t br = segmented_partition_copy
         ( test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 5)
         , out2.begin(), out2.end(), odds3.begin(), odds3.begin(), is_even());
      BOOST_TEST(br.first  == test_detail::iter_at(sv2, 2));
      BOOST_TEST(br.second == out2.begin() + 1);
      BOOST_TEST(br.third  == odds3.begin());
      BOOST_TEST_EQ(out2[0], 2);
      BOOST_TEST_EQ(out2[1], 0);
      BOOST_TEST_EQ(odds3[0], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef boost::container::vector<int>::iterator vit_t;
      typedef segtrio<test_detail::seg2_vector<int>::iterator, vit_t, vit_t> trio_t;
      boost::container::vector<int> evens2(6, 0), odds2(6, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 5)
         , evens2.begin(), evens2.end(), odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv2, 5));
      BOOST_TEST(rb.second == evens2.begin() + 2);
      BOOST_TEST(rb.third  == odds2.begin() + 2);
      BOOST_TEST_EQ(evens2[0], 2);
      BOOST_TEST_EQ(evens2[1], 4);
      BOOST_TEST_EQ(evens2[2], 0);
      BOOST_TEST_EQ(odds2[0], 3);
      BOOST_TEST_EQ(odds2[1], 5);
      BOOST_TEST_EQ(odds2[2], 0);
   }
}

void test_partition_copy_single_segment_src_and_outs()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   test_detail::seg_vector<int> evens;
   evens.add_segment(4, 0);
   test_detail::seg_vector<int> odds;
   odds.add_segment(4, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   std::pair<iter_t, iter_t> r =
      segmented_partition_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5),
                               evens.begin(), odds.begin(), is_even());

   BOOST_TEST(r.first  == test_detail::iter_at(evens, 2));
   BOOST_TEST(r.second == test_detail::iter_at(odds, 2));

   iter_t it = evens.begin();
   BOOST_TEST_EQ(*it, 2); ++it;
   BOOST_TEST_EQ(*it, 4); ++it;
   BOOST_TEST_EQ(*it, 0); ++it;
   BOOST_TEST_EQ(*it, 0);

   it = odds.begin();
   BOOST_TEST_EQ(*it, 3); ++it;
   BOOST_TEST_EQ(*it, 5); ++it;
   BOOST_TEST_EQ(*it, 0); ++it;
   BOOST_TEST_EQ(*it, 0);
   //Bounded outputs: an output ends first
   {
      typedef segtrio<iter_t, iter_t, iter_t> trio_t;
      //The true output is full first, its bound is at the end of its first
      //segment: the stop is at 4
      test_detail::seg_vector<int> evens2;
      evens2.add_segment(1, 0);
      evens2.add_segment(3, 0);
      test_detail::seg_vector<int> odds2;
      odds2.add_segment(2, 0);
      odds2.add_segment(2, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5)
         , evens2.begin(), test_detail::iter_at(evens2, 1)
         , odds2.begin(), test_detail::iter_at(odds2, 4), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 3));
      BOOST_TEST(rb.second == test_detail::iter_at(evens2, 1));
      BOOST_TEST(rb.third  == test_detail::iter_at(odds2, 1));
      const boost::container::vector<int> t_got = test_detail::flatten_n_ints(evens2, 4);
      const boost::container::vector<int> f_got = test_detail::flatten_n_ints(odds2, 4);
      const int bexp_t[] = {2, 0, 0, 0};
      const int bexp_f[] = {3, 0, 0, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(t_got[i], bexp_t[i]);
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(f_got[i], bexp_f[i]);

      //The false output is full first: the stop is at 5
      test_detail::seg_vector<int> out2;
      out2.add_segment(4, 0);
      test_detail::seg_vector<int> odds3;
      odds3.add_segment(4, 0);
      const trio_t br = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5)
         , out2.begin(), out2.end(), odds3.begin(), test_detail::iter_at(odds3, 1), is_even());
      BOOST_TEST(br.first  == test_detail::iter_at(sv, 4));
      BOOST_TEST(br.second == test_detail::iter_at(out2, 2));
      BOOST_TEST(br.third  == test_detail::iter_at(odds3, 1));
      const boost::container::vector<int> t_got2 = test_detail::flatten_n_ints(out2, 4);
      const boost::container::vector<int> f_got2 = test_detail::flatten_n_ints(odds3, 4);
      const int bexp_t2[] = {2, 4, 0, 0};
      const int bexp_f2[] = {3, 0, 0, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(t_got2[i], bexp_t2[i]);
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(f_got2[i], bexp_f2[i]);
   }
   //Bounded outputs: the source ends first
   {
      typedef segtrio<iter_t, iter_t, iter_t> trio_t;
      //Both outputs are full after the last element, the bound of the false
      //output is at the end of its first segment
      test_detail::seg_vector<int> evens2;
      evens2.add_segment(1, 0);
      evens2.add_segment(1, 0);
      test_detail::seg_vector<int> odds2;
      odds2.add_segment(2, 0);
      odds2.add_segment(2, 0);
      const trio_t rb = segmented_partition_copy
         ( test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5)
         , evens2.begin(), evens2.end()
         , odds2.begin(), test_detail::iter_at(odds2, 2), is_even());
      BOOST_TEST(rb.first  == test_detail::iter_at(sv, 5));
      BOOST_TEST(rb.second == evens2.end());
      BOOST_TEST(rb.third  == test_detail::iter_at(odds2, 2));
      const boost::container::vector<int> t_got = test_detail::flatten_n_ints(evens2, 2);
      const boost::container::vector<int> f_got = test_detail::flatten_n_ints(odds2, 4);
      BOOST_TEST_EQ(t_got[0], 2);
      BOOST_TEST_EQ(t_got[1], 4);
      const int bexp_f[] = {3, 5, 0, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(f_got[i], bexp_f[i]);
   }
}

void test_partition_copy_single_segment_outs_from_flat()
{
   int src[] = {1, 2, 3, 4, 5};
   boost::container::vector<int> v(src, src + 5);

   test_detail::seg_vector<int> evens;
   evens.add_segment(4, 0);
   test_detail::seg_vector<int> odds;
   odds.add_segment(5, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   std::pair<iter_t, iter_t> r =
      segmented_partition_copy(v.begin(), v.end(), evens.begin(), odds.begin(), is_even());

   BOOST_TEST(r.first  == test_detail::iter_at(evens, 2));
   BOOST_TEST(r.second == test_detail::iter_at(odds, 3));

   iter_t it = evens.begin();
   BOOST_TEST_EQ(*it, 2); ++it;
   BOOST_TEST_EQ(*it, 4); ++it;
   BOOST_TEST_EQ(*it, 0); ++it;
   BOOST_TEST_EQ(*it, 0);

   it = odds.begin();
   BOOST_TEST_EQ(*it, 1); ++it;
   BOOST_TEST_EQ(*it, 3); ++it;
   BOOST_TEST_EQ(*it, 5); ++it;
   BOOST_TEST_EQ(*it, 0); ++it;
   BOOST_TEST_EQ(*it, 0);
   //Bounded outputs: an output ends first
   {
      typedef segtrio<boost::container::vector<int>::iterator, iter_t, iter_t> trio_t;
      //The false output is full first, its bound is at the end of its first
      //segment: the stop is at 3
      test_detail::seg_vector<int> evens2;
      evens2.add_segment(4, 0);
      test_detail::seg_vector<int> odds2;
      odds2.add_segment(1, 0);
      odds2.add_segment(2, 0);
      const trio_t rb = segmented_partition_copy
         ( v.begin(), v.end(), evens2.begin(), evens2.end()
         , odds2.begin(), test_detail::iter_at(odds2, 1), is_even());
      BOOST_TEST(rb.first  == v.begin() + 2);
      BOOST_TEST(rb.second == test_detail::iter_at(evens2, 1));
      BOOST_TEST(rb.third  == test_detail::iter_at(odds2, 1));
      const boost::container::vector<int> t_got = test_detail::flatten_n_ints(evens2, 4);
      const boost::container::vector<int> f_got = test_detail::flatten_n_ints(odds2, 3);
      const int bexp_t[] = {2, 0, 0, 0};
      const int bexp_f[] = {1, 0, 0};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(t_got[i], bexp_t[i]);
      for(std::size_t i = 0; i < 3u; ++i)
         BOOST_TEST_EQ(f_got[i], bexp_f[i]);

      //A zero-size true output stops at 2, although the false output has room
      test_detail::seg_vector<int> out2;
      out2.add_segment(1, 0);
      test_detail::seg_vector<int> odds3;
      odds3.add_segment(5, 0);
      const trio_t br = segmented_partition_copy
         ( v.begin(), v.end(), out2.begin(), out2.begin()
         , odds3.begin(), odds3.end(), is_even());
      BOOST_TEST(br.first  == v.begin() + 1);
      BOOST_TEST(br.second == out2.begin());
      BOOST_TEST(br.third  == test_detail::iter_at(odds3, 1));
      BOOST_TEST_EQ(*out2.begin(), 0);
      const boost::container::vector<int> f_got2 = test_detail::flatten_n_ints(odds3, 2);
      BOOST_TEST_EQ(f_got2[0], 1);
      BOOST_TEST_EQ(f_got2[1], 0);
   }
   //Bounded outputs: the source ends first
   {
      typedef segtrio<boost::container::vector<int>::iterator, iter_t, iter_t> trio_t;
      //Both outputs are full after the last element, the bound of the true
      //output is at the end of its first segment
      test_detail::seg_vector<int> evens2;
      evens2.add_segment(2, 0);
      evens2.add_segment(2, 0);
      test_detail::seg_vector<int> odds2;
      odds2.add_segment(3, 0);
      const trio_t rb = segmented_partition_copy
         ( v.begin(), v.end(), evens2.begin(), test_detail::iter_at(evens2, 2)
         , odds2.begin(), odds2.end(), is_even());
      BOOST_TEST(rb.first  == v.end());
      BOOST_TEST(rb.second == test_detail::iter_at(evens2, 2));
      BOOST_TEST(rb.third  == odds2.end());
      const boost::container::vector<int> t_got = test_detail::flatten_n_ints(evens2, 4);
      const boost::container::vector<int> f_got = test_detail::flatten_n_ints(odds2, 3);
      const int bexp_t[] = {2, 4, 0, 0};
      const int bexp_f[] = {1, 3, 5};
      for(std::size_t i = 0; i < 4u; ++i)
         BOOST_TEST_EQ(t_got[i], bexp_t[i]);
      for(std::size_t i = 0; i < 3u; ++i)
         BOOST_TEST_EQ(f_got[i], bexp_f[i]);
   }
}

//////////////////////////////////////////////////////////////////////////////
// Shape matrix.
//
// partition_copy has three ranges, so this uses for_each_shape3_all_bidir_and_better: the six
// branch specs of the source crossed with the six of each of the two
// destinations, over both segmentation depths, 216 triples per size triple.
//
// Both output lengths are data dependent, so each source is run with both
// destinations sized exactly, which puts each guard immediately after the last
// slot the algorithm may write there, and once with two spare slots on each
// side, which pins the slots it must leave alone.  Sizing exactly also gives
// the geometry the spec calls out: with a two-segment destination the matching
// elements fill an intermediate destination segment exactly.
//
// The two reference answers are filtered out of flatten_n_ints over the
// logical source range, not flatten_all_ints, which includes the guard.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -998;   // guard just past the end of every range; even
const int shape_fill   = -1;     // every destination slot before the call

const int shape_dst_vals[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

std::size_t shape_true_count(const int* v, std::size_t n)
{
   std::size_t c = 0;
   for(std::size_t i = 0; i != n; ++i)
      if(is_even()(v[i]))
         ++c;
   return c;
}

struct partition_copy_shape_check
{
   template<class CSrc, class CTrue, class CFalse>
   void operator()(CSrc& src,  std::size_t n_src, const char* src_spec,
                   CTrue& tdst, std::size_t n_t,  const char* t_spec,
                   CFalse& fdst, std::size_t n_f, const char* f_spec) const
   {
      typedef typename CTrue::iterator  t_iter_t;
      typedef typename CFalse::iterator f_iter_t;

      const boost::container::vector<int> in = test_detail::flatten_n_ints(src, n_src);
      boost::container::vector<int> t_ref, f_ref;
      for(std::size_t i = 0; i != n_src; ++i) {
         if(is_even()(in[i]))
            t_ref.push_back(in[i]);
         else
            f_ref.push_back(in[i]);
      }

      const std::pair<t_iter_t, f_iter_t> r = segmented_partition_copy
         (src.begin(), test_detail::iter_at(src, n_src), tdst.begin(), fdst.begin(), is_even());

      BOOST_TEST(r.first  == test_detail::iter_at(tdst, t_ref.size()));
      BOOST_TEST(r.second == test_detail::iter_at(fdst, f_ref.size()));
      BOOST_TEST(test_detail::filler_intact(src,  n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(tdst, n_t,   shape_filler));
      BOOST_TEST(test_detail::filler_intact(fdst, n_f,   shape_filler));

      const boost::container::vector<int> t_got = test_detail::flatten_n_ints(tdst, n_t);
      BOOST_TEST_EQ(t_got.size(), n_t);
      for(std::size_t i = 0; i != n_t; ++i)
         BOOST_TEST_EQ(t_got[i], i < t_ref.size() ? t_ref[i] : shape_fill);

      const boost::container::vector<int> f_got = test_detail::flatten_n_ints(fdst, n_f);
      BOOST_TEST_EQ(f_got.size(), n_f);
      for(std::size_t i = 0; i != n_f; ++i)
         BOOST_TEST_EQ(f_got[i], i < f_ref.size() ? f_ref[i] : shape_fill);

      // The source is read-only, so it has to come back unchanged.
      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], in[i]);

      BOOST_TEST(src_spec != 0 && t_spec != 0 && f_spec != 0);
   }
};

//Bounded outputs: every output size from 0 to the number of its elements + 1.
//The first call stops at the first element whose output is full.  A second
//call from the returned positions into new outputs must write the rest.
struct partition_copy_bounded_shape_check
{
   template<class CSrc, class CTrue, class CFalse>
   void operator()(CSrc& src,  std::size_t n_src, const char* src_spec,
                   CTrue& tdst, std::size_t n_t,  const char* t_spec,
                   CFalse& fdst, std::size_t n_f, const char* f_spec) const
   {
      typedef typename CSrc::iterator   s_iter_t;
      typedef typename CTrue::iterator  t_iter_t;
      typedef typename CFalse::iterator f_iter_t;
      typedef boost::container::vector<int>::iterator rest_iter_t;

      const boost::container::vector<int> in = test_detail::flatten_n_ints(src, n_src);
      boost::container::vector<int> t_ref, f_ref;
      std::size_t stop = n_src, wt = 0, wf = 0;
      for(std::size_t i = 0; i != n_src; ++i) {
         const bool even = is_even()(in[i]);
         if(stop == n_src) {
            if(even ? wt == n_t : wf == n_f)
               stop = i;
            else
               ++(even ? wt : wf);
         }
         if(even)
            t_ref.push_back(in[i]);
         else
            f_ref.push_back(in[i]);
      }

      const segtrio<s_iter_t, t_iter_t, f_iter_t> r = segmented_partition_copy
         ( src.begin(), test_detail::iter_at(src, n_src)
         , tdst.begin(), test_detail::iter_at(tdst, n_t)
         , fdst.begin(), test_detail::iter_at(fdst, n_f), is_even());

      BOOST_TEST(r.first  == test_detail::iter_at(src, stop));
      BOOST_TEST(r.second == test_detail::iter_at(tdst, wt));
      BOOST_TEST(r.third  == test_detail::iter_at(fdst, wf));
      BOOST_TEST(test_detail::filler_intact(src,  n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(tdst, n_t,   shape_filler));
      BOOST_TEST(test_detail::filler_intact(fdst, n_f,   shape_filler));

      const boost::container::vector<int> t_got = test_detail::flatten_n_ints(tdst, n_t);
      BOOST_TEST_EQ(t_got.size(), n_t);
      for(std::size_t i = 0; i != n_t && i != t_got.size(); ++i)
         BOOST_TEST_EQ(t_got[i], i < wt ? t_ref[i] : shape_fill);

      const boost::container::vector<int> f_got = test_detail::flatten_n_ints(fdst, n_f);
      BOOST_TEST_EQ(f_got.size(), n_f);
      for(std::size_t i = 0; i != n_f && i != f_got.size(); ++i)
         BOOST_TEST_EQ(f_got[i], i < wf ? f_ref[i] : shape_fill);

      //The last element of each rest output is a guard
      boost::container::vector<int> t_rest(t_ref.size() - wt + 1u, shape_fill);
      boost::container::vector<int> f_rest(f_ref.size() - wf + 1u, shape_fill);
      const segtrio<s_iter_t, rest_iter_t, rest_iter_t> r2 = segmented_partition_copy
         ( r.first, test_detail::iter_at(src, n_src)
         , t_rest.begin(), t_rest.end() - 1
         , f_rest.begin(), f_rest.end() - 1, is_even());
      BOOST_TEST(r2.first  == test_detail::iter_at(src, n_src));
      BOOST_TEST(r2.second == t_rest.end() - 1);
      BOOST_TEST(r2.third  == f_rest.end() - 1);
      for(std::size_t i = wt; i != t_ref.size(); ++i)
         BOOST_TEST_EQ(t_rest[i - wt], t_ref[i]);
      for(std::size_t i = wf; i != f_ref.size(); ++i)
         BOOST_TEST_EQ(f_rest[i - wf], f_ref[i]);
      BOOST_TEST_EQ(t_rest.back(), shape_fill);
      BOOST_TEST_EQ(f_rest.back(), shape_fill);

      BOOST_TEST(src_spec != 0 && t_spec != 0 && f_spec != 0);
   }
};

void test_partition_copy_shape_matrix()
{
   // Alternating, everything down the true side and everything down the false
   // side, so an empty destination is exercised against a full partner.
   static const int mixed[] = {1, 2, 3, 4, 5, 6, 7, 8};
   static const int t_only[] = {2, 4, 6, 8, 10, 12};
   static const int f_only[] = {1, 3, 5, 7, 9, 11};
   static const int* const sets[] = {mixed, t_only, f_only};
   static const std::size_t set_len[] = {8u, 6u, 6u};
   static const std::size_t sizes[] = {0u, 1u, 2u, 3u, 5u, 6u};

   for(std::size_t s = 0; s != sizeof(sets)/sizeof(sets[0]); ++s) {
      for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
         const std::size_t n = sizes[i];
         if(n > set_len[s])
            continue;
         const std::size_t nt = shape_true_count(sets[s], n);
         const std::size_t nf = n - nt;
         test_detail::for_each_shape3_all_fwd_and_better<int, int, int>
            (sets[s], n, shape_dst_vals, nt, shape_dst_vals, nf,
             shape_filler, partition_copy_shape_check());
         test_detail::for_each_shape3_all_fwd_and_better<int, int, int>
            (sets[s], n, shape_dst_vals, nt + 2u, shape_dst_vals, nf + 2u,
             shape_filler, partition_copy_shape_check());
         //Bounded outputs: every size from 0 to the number of elements + 1
         for(std::size_t bt = 0; bt <= nt + 1u; ++bt) {
            for(std::size_t bf = 0; bf <= nf + 1u; ++bf) {
               test_detail::for_each_shape3_all_fwd_and_better<int, int, int>
                  (sets[s], n, shape_dst_vals, bt, shape_dst_vals, bf,
                   shape_filler, partition_copy_bounded_shape_check());
            }
         }
      }
   }
}

//////////////////////////////////////////////////////////////////////////////
// Unrolled cleanup block coverage.
//
// partition_copy_cleanup_blocks<32> runs while both outputs have room for a
// whole block, then <8> mops up while both still have room for eight.  Both
// need a random-access source and random-access outputs.  Every other range in
// this file is far shorter than one block, so without these cases neither
// block ever runs and all the work falls to the checked leaf loop.
//
// Three routings are used: alternating, everything true and everything false.
// The all-one-side ones give the busy output room for a block from 33 elements
// up while the idle one stays empty; the alternating one only reaches the
// 32-block from around 64 up, but reaches the 8-block below that.  Together
// they stop the blocks on the source count in some cases and on output room in
// others, and hand the leaf loop both an empty and a non-empty remainder.
//////////////////////////////////////////////////////////////////////////////

//! A multi-segment spec needs one element per level to split, so an output
//! that ends up empty falls back to the single-segment spec of the same depth.
const char* shape_spec_for(const char* spec, std::size_t n)
{
   if(test_detail::shape_feasible(spec, n))
      return spec;
   return spec[1] ? "ss" : "s";
}

template<class CSrc, class CTrue, class CFalse>
void partition_copy_block_case(const char* src_spec, const char* t_spec, const char* f_spec,
                               std::size_t n, int routing)
{
   boost::container::vector<int> vals;
   vals.reserve(n);
   for(std::size_t i = 0; i != n; ++i) {
      const int k = static_cast<int>(i);
      vals.push_back(routing == 0 ? k + 1 : (routing > 0 ? 2*k + 2 : 2*k + 1));
   }

   CSrc src;
   test_detail::make_range(src, src_spec, &vals[0], n, shape_filler);

   boost::container::vector<int> t_ref, f_ref;
   for(std::size_t i = 0; i != n; ++i) {
      if(is_even()(vals[i]))
         t_ref.push_back(vals[i]);
      else
         f_ref.push_back(vals[i]);
   }

   CTrue tdst;
   CFalse fdst;
   test_detail::make_dest_range(tdst, shape_spec_for(t_spec, t_ref.size()), t_ref.size(), shape_fill, shape_filler);
   test_detail::make_dest_range(fdst, shape_spec_for(f_spec, f_ref.size()), f_ref.size(), shape_fill, shape_filler);

   typedef typename CTrue::iterator  t_iter_t;
   typedef typename CFalse::iterator f_iter_t;
   const std::pair<t_iter_t, f_iter_t> r = segmented_partition_copy
      (src.begin(), test_detail::iter_at(src, n), tdst.begin(), fdst.begin(), is_even());

   BOOST_TEST(r.first  == test_detail::iter_at(tdst, t_ref.size()));
   BOOST_TEST(r.second == test_detail::iter_at(fdst, f_ref.size()));
   BOOST_TEST(test_detail::filler_intact(src,  n,            shape_filler));
   BOOST_TEST(test_detail::filler_intact(tdst, t_ref.size(), shape_filler));
   BOOST_TEST(test_detail::filler_intact(fdst, f_ref.size(), shape_filler));

   const boost::container::vector<int> t_got = test_detail::flatten_n_ints(tdst, t_ref.size());
   BOOST_TEST_EQ(t_got.size(), t_ref.size());
   for(std::size_t i = 0; i != t_got.size(); ++i)
      BOOST_TEST_EQ(t_got[i], t_ref[i]);

   const boost::container::vector<int> f_got = test_detail::flatten_n_ints(fdst, f_ref.size());
   BOOST_TEST_EQ(f_got.size(), f_ref.size());
   for(std::size_t i = 0; i != f_got.size(); ++i)
      BOOST_TEST_EQ(f_got[i], f_ref[i]);
}

void test_partition_copy_unrolled_blocks()
{
   typedef test_detail::seg_vector<int>  s1_t;
   typedef test_detail::seg2_vector<int> s2_t;

   static const std::size_t sizes[] = {33u, 39u, 64u, 200u, 320u};
   static const int routings[] = {0, 1, -1};

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      const std::size_t n = sizes[i];
      for(std::size_t k = 0; k != sizeof(routings)/sizeof(routings[0]); ++k) {
         const int rt = routings[k];
         partition_copy_block_case<s1_t, s1_t, s1_t>("s",  "s",  "s",  n, rt);
         partition_copy_block_case<s1_t, s1_t, s1_t>("m",  "m",  "m",  n, rt);
         partition_copy_block_case<s1_t, s1_t, s2_t>("s",  "s",  "ss", n, rt);
         partition_copy_block_case<s1_t, s2_t, s1_t>("m",  "mm", "m",  n, rt);
         partition_copy_block_case<s2_t, s1_t, s1_t>("sm", "s",  "s",  n, rt);
         partition_copy_block_case<s2_t, s2_t, s2_t>("mm", "mm", "mm", n, rt);
      }
   }
}

//////////////////////////////////////////////////////////////////////////////
// Predicate application count.
//
// [alg.partitions] mandates "Exactly last - first applications of pred" for
// partition_copy, whatever the segmentation of the source and of either
// output.  A leaf that applies pred, then finds one of the two destination
// segments full and returns without consuming the element it has just tested
// hands that element back to the walker, which re-applies pred to it.
//////////////////////////////////////////////////////////////////////////////

struct partition_copy_count_check
{
   template<class CSrc, class CTrue, class CFalse>
   void operator()(CSrc& src,  std::size_t n_src, const char* src_spec,
                   CTrue& tdst, std::size_t n_t,  const char* t_spec,
                   CFalse& fdst, std::size_t n_f, const char* f_spec) const
   {
      test_detail::op_counter calls;
      segmented_partition_copy(src.begin(), test_detail::iter_at(src, n_src),
                               tdst.begin(), fdst.begin(),
                               test_detail::counting_pred(calls, is_even()));

      BOOST_TEST_EQ(calls.n, n_src);
      BOOST_TEST(test_detail::filler_intact(tdst, n_t, shape_filler));
      BOOST_TEST(test_detail::filler_intact(fdst, n_f, shape_filler));
      BOOST_TEST(src_spec != 0 && t_spec != 0 && f_spec != 0);
   }
};

void partition_copy_add_block(test_detail::seg_vector<int>& c, std::size_t block)
{  c.add_segment(block, 0);   }

void partition_copy_add_block(test_detail::seg2_vector<int>& c, std::size_t block)
{
   test_detail::seg_vector<int> inner;
   inner.add_segment(block, 0);
   c.add_segment(inner);
}

// Output segments of a handful of elements each, so that boundary crossings
// dominate: both outputs cross, and the depth-2 form multiplies the crossings.
template<class CDst>
void partition_copy_count_small_dst(std::size_t n, std::size_t block)
{
   boost::container::vector<int> src;
   src.reserve(n);
   for(std::size_t i = 0; i != n; ++i)
      src.push_back(static_cast<int>(i) + 1);

   CDst tdst, fdst;
   for(std::size_t room = 0; room < n; room += block) {
      partition_copy_add_block(tdst, block);
      partition_copy_add_block(fdst, block);
   }

   test_detail::op_counter calls;
   segmented_partition_copy(src.begin(), src.end(), tdst.begin(), fdst.begin(),
                            test_detail::counting_pred(calls, is_even()));
   BOOST_TEST_EQ(calls.n, n);
}

void test_partition_copy_predicate_count()
{
   static const int mixed[]  = {1, 2, 3, 4, 5, 6, 7, 8};
   static const int t_only[] = {2, 4, 6, 8, 10, 12};
   static const int f_only[] = {1, 3, 5, 7, 9, 11};
   static const int* const sets[] = {mixed, t_only, f_only};
   static const std::size_t set_len[] = {8u, 6u, 6u};
   static const std::size_t sizes[] = {0u, 1u, 2u, 5u};

   for(std::size_t s = 0; s != sizeof(sets)/sizeof(sets[0]); ++s) {
      for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
         const std::size_t n = sizes[i];
         if(n > set_len[s])
            continue;
         const std::size_t nt = shape_true_count(sets[s], n);
         const std::size_t nf = n - nt;
         test_detail::for_each_shape3_all_fwd_and_better<int, int, int>
            (sets[s], n, shape_dst_vals, nt, shape_dst_vals, nf,
             shape_filler, partition_copy_count_check());
         test_detail::for_each_shape3_all_fwd_and_better<int, int, int>
            (sets[s], n, shape_dst_vals, nt + 2u, shape_dst_vals, nf + 2u,
             shape_filler, partition_copy_count_check());
      }
   }

   static const std::size_t blocks[] = {1u, 2u, 3u, 8u, 16u};
   for(std::size_t b = 0; b != sizeof(blocks)/sizeof(blocks[0]); ++b) {
      partition_copy_count_small_dst<test_detail::seg_vector<int> >(64u, blocks[b]);
      partition_copy_count_small_dst<test_detail::seg2_vector<int> >(64u, blocks[b]);
   }
}

//The output is begin() of an empty deque (null segment): nothing is written,
//so the result is the same iterator
void test_partition_copy_empty_deque_output()
{
   typedef boost::container::deque<int> deque_t;
   boost::container::vector<int> v(10, 1), v2(10, 2), z;
   deque_t e, o(10, 0);
   //all elements go to the other output
   std::pair<deque_t::iterator, deque_t::iterator> r =
      boost::container::segmented_partition_copy(v.begin(), v.end(), e.begin(), o.begin(), is_even());
   BOOST_TEST(r.first == e.begin());
   BOOST_TEST(r.second == o.end());
   BOOST_TEST(o.front() == 1 && o.back() == 1);
   r = boost::container::segmented_partition_copy(v2.begin(), v2.end(), o.begin(), e.begin(), is_even());
   BOOST_TEST(r.first == o.end());
   BOOST_TEST(r.second == e.begin());
   BOOST_TEST(o.front() == 2 && o.back() == 2);
   //empty source and two empty deques
   deque_t e2;
   r = boost::container::segmented_partition_copy(z.begin(), z.end(), e.begin(), e2.begin(), is_even());
   BOOST_TEST(r.first == e.begin());
   BOOST_TEST(r.second == e2.begin());
   //Bounded outputs: an output ends first
   {
      typedef segtrio<boost::container::vector<int>::iterator, deque_t::iterator, deque_t::iterator> trio_t;
      //[e.begin(), e.end()) is the true output, the false output is full first: the stop is at 4
      deque_t out2(10, 0);
      const trio_t rb = boost::container::segmented_partition_copy
         (v.begin(), v.end(), e.begin(), e.end(), out2.begin(), out2.begin() + 3, is_even());
      BOOST_TEST(rb.first  == v.begin() + 3);
      BOOST_TEST(rb.second == e.begin());
      BOOST_TEST(rb.third  == out2.begin() + 3);
      BOOST_TEST_EQ(out2[0], 1);
      BOOST_TEST_EQ(out2[1], 1);
      BOOST_TEST_EQ(out2[2], 1);
      BOOST_TEST_EQ(out2[3], 0);
      BOOST_TEST(e.empty());
      //[e.begin(), e.end()) is the true output and is full at the first element,
      //although the false output has room
      deque_t out3(10, 0);
      const trio_t br = boost::container::segmented_partition_copy
         (v2.begin(), v2.end(), e.begin(), e.end(), out3.begin(), out3.end(), is_even());
      BOOST_TEST(br.first  == v2.begin());
      BOOST_TEST(br.second == e.begin());
      BOOST_TEST(br.third  == out3.begin());
      BOOST_TEST_EQ(out3[0], 0);
      BOOST_TEST(e.empty());
   }
   //Bounded outputs: the source ends first
   {
      typedef segtrio<boost::container::vector<int>::iterator, deque_t::iterator, deque_t::iterator> trio_t;
      //[e.begin(), e.end()) is the true output, no element goes there
      deque_t out2(11, 0);
      const trio_t rb = boost::container::segmented_partition_copy
         (v.begin(), v.end(), e.begin(), e.end(), out2.begin(), out2.begin() + 10, is_even());
      BOOST_TEST(rb.first  == v.end());
      BOOST_TEST(rb.second == e.begin());
      BOOST_TEST(rb.third  == out2.begin() + 10);
      BOOST_TEST_EQ(out2[0], 1);
      BOOST_TEST_EQ(out2[9], 1);
      BOOST_TEST_EQ(out2[10], 0);
      BOOST_TEST(e.empty());
      //[e.begin(), e.end()) is the false output, no element goes there
      deque_t out3(11, 0);
      const trio_t br = boost::container::segmented_partition_copy
         (v2.begin(), v2.end(), out3.begin(), out3.begin() + 10, e.begin(), e.end(), is_even());
      BOOST_TEST(br.first  == v2.end());
      BOOST_TEST(br.second == out3.begin() + 10);
      BOOST_TEST(br.third  == e.begin());
      BOOST_TEST_EQ(out3[0], 2);
      BOOST_TEST_EQ(out3[9], 2);
      BOOST_TEST_EQ(out3[10], 0);
      BOOST_TEST(e.empty());
      //Empty source and two empty deques
      const trio_t rb2 = boost::container::segmented_partition_copy
         (z.begin(), z.end(), e.begin(), e.end(), e2.begin(), e2.end(), is_even());
      BOOST_TEST(rb2.first  == z.end());
      BOOST_TEST(rb2.second == e.begin());
      BOOST_TEST(rb2.third  == e2.begin());
   }
}

int main()
{
   test_partition_copy_segmented();
   test_partition_copy_empty();
   test_partition_copy_all_true();
   test_partition_copy_single_segment_whole();
   test_partition_copy_single_segment_interior();
   test_partition_copy_single_segment_all_true();
   test_partition_copy_single_segment_all_false();
   test_partition_copy_single_segment_empty_mid();
   test_partition_copy_single_segment_sentinel();
   test_partition_copy_single_segment_seg2_outer();
   test_partition_copy_single_segment_seg2_both();
   test_partition_copy_non_segmented();
   test_partition_copy_sentinel_segmented();
   test_partition_copy_sentinel_non_segmented();
   test_partition_copy_seg2();
   test_partition_copy_single_segment_src_and_outs();
   test_partition_copy_single_segment_outs_from_flat();
   test_partition_copy_shape_matrix();
   test_partition_copy_unrolled_blocks();
   test_partition_copy_predicate_count();
   test_partition_copy_empty_deque_output();
   return boost::report_errors();
}
