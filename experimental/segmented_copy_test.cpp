//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_copy.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <utility>

using namespace boost::container;

void test_copy_full_range()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(9, 0);
   boost::container::vector<int>::iterator result = segmented_copy(sv.begin(), sv.end(), out.begin());

   BOOST_TEST(result == out.end());
   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i + 1);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(9, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(sv.begin(), sv.end(), out2.begin(), out2.begin() + 4);
      BOOST_TEST(r.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(r.second == out2.begin() + 4);
      for(int i = 0; i < 4; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[4], 0);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(11, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(sv.begin(), sv.end(), out2.begin(), out2.end());
      BOOST_TEST(r.first == sv.end());
      BOOST_TEST(r.second == out2.begin() + 9);
      for(int i = 0; i < 9; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[9], 0);
   }
}

void test_copy_empty()
{
   test_detail::seg_vector<int> sv;
   boost::container::vector<int> out;
   boost::container::vector<int>::iterator result = segmented_copy(sv.begin(), sv.end(), out.begin());
   BOOST_TEST(result == out.begin());

   //Bounded destination
   {
      boost::container::vector<int> out2(2, 7);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(sv.begin(), sv.end(), out2.begin(), out2.end());
      BOOST_TEST(r.first == sv.end());
      BOOST_TEST(r.second == out2.begin());
      BOOST_TEST_EQ(out2[0], 7);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r2 =
         segmented_copy(sv.begin(), sv.end(), out.begin(), out.end());
      BOOST_TEST(r2.first == sv.end());
      BOOST_TEST(r2.second == out.begin());
   }
}

void test_copy_single_segment()
{
   test_detail::seg_vector<int> sv;
   int a[] = {10, 20, 30};
   sv.add_segment_range(a, a + 3);

   boost::container::vector<int> out(3, 0);
   segmented_copy(sv.begin(), sv.end(), out.begin());

   BOOST_TEST_EQ(out[0], 10);
   BOOST_TEST_EQ(out[1], 20);
   BOOST_TEST_EQ(out[2], 30);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(3, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(sv.begin(), sv.end(), out2.begin(), out2.begin() + 2);
      BOOST_TEST(r.first == test_detail::iter_at(sv, 2));
      BOOST_TEST(r.second == out2.begin() + 2);
      BOOST_TEST_EQ(out2[0], 10);
      BOOST_TEST_EQ(out2[1], 20);
      BOOST_TEST_EQ(out2[2], 0);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(5, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(sv.begin(), sv.end(), out2.begin(), out2.end());
      BOOST_TEST(r.first == sv.end());
      BOOST_TEST(r.second == out2.begin() + 3);
      BOOST_TEST_EQ(out2[0], 10);
      BOOST_TEST_EQ(out2[1], 20);
      BOOST_TEST_EQ(out2[2], 30);
      BOOST_TEST_EQ(out2[3], 0);
   }
}

void test_copy_non_segmented()
{
   boost::container::vector<int> in;
   in.push_back(1);
   in.push_back(2);
   in.push_back(3);

   boost::container::vector<int> out(3, 0);
   segmented_copy(in.begin(), in.end(), out.begin());

   BOOST_TEST_EQ(out[0], 1);
   BOOST_TEST_EQ(out[1], 2);
   BOOST_TEST_EQ(out[2], 3);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(3, 0);
      const std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(in.begin(), in.end(), out2.begin(), out2.begin() + 2);
      BOOST_TEST(r.first == in.begin() + 2);
      BOOST_TEST(r.second == out2.begin() + 2);
      for(int i = 0; i < 2; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[2], 0);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(5, 0);
      const std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(in.begin(), in.end(), out2.begin(), out2.end());
      BOOST_TEST(r.first == in.end());
      BOOST_TEST(r.second == out2.begin() + 3);
      for(int i = 0; i < 3; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[3], 0);
   }
}

void test_copy_sentinel_segmented()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(9, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy(sv.begin(), test_detail::make_sentinel(sv.end()), out.begin());

   BOOST_TEST(result == out.end());
   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i + 1);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(9, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(sv.begin(), test_detail::make_sentinel(sv.end()), out2.begin(), out2.begin() + 4);
      BOOST_TEST(r.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(r.second == out2.begin() + 4);
      for(int i = 0; i < 4; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[4], 0);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(11, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(sv.begin(), test_detail::make_sentinel(sv.end()), out2.begin(), out2.end());
      BOOST_TEST(r.first == sv.end());
      BOOST_TEST(r.second == out2.begin() + 9);
      for(int i = 0; i < 9; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[9], 0);
   }
}

void test_copy_sentinel_non_segmented()
{
   boost::container::vector<int> in;
   in.push_back(1);
   in.push_back(2);
   in.push_back(3);

   boost::container::vector<int> out(3, 0);
   segmented_copy(in.begin(), test_detail::make_sentinel(in.end()), out.begin());

   BOOST_TEST_EQ(out[0], 1);
   BOOST_TEST_EQ(out[1], 2);
   BOOST_TEST_EQ(out[2], 3);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(3, 0);
      const std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(in.begin(), test_detail::make_sentinel(in.end()), out2.begin(), out2.begin() + 2);
      BOOST_TEST(r.first == in.begin() + 2);
      BOOST_TEST(r.second == out2.begin() + 2);
      for(int i = 0; i < 2; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[2], 0);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(5, 0);
      const std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(in.begin(), test_detail::make_sentinel(in.end()), out2.begin(), out2.end());
      BOOST_TEST(r.first == in.end());
      BOOST_TEST(r.second == out2.begin() + 3);
      for(int i = 0; i < 3; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[3], 0);
   }
}

void test_copy_seg2()
{
   test_detail::seg2_vector<int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_range(a1, a1 + 3);
   sv2.add_flat_segment_range(a2, a2 + 2);
   sv2.add_flat_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(9, 0);
   boost::container::vector<int>::iterator result = segmented_copy(sv2.begin(), sv2.end(), out.begin());

   BOOST_TEST(result == out.end());
   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i + 1);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(9, 0);
      const std::pair<test_detail::seg2_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(sv2.begin(), sv2.end(), out2.begin(), out2.begin() + 4);
      BOOST_TEST(r.first == test_detail::iter_at(sv2, 4));
      BOOST_TEST(r.second == out2.begin() + 4);
      for(int i = 0; i < 4; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[4], 0);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(11, 0);
      const std::pair<test_detail::seg2_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(sv2.begin(), sv2.end(), out2.begin(), out2.end());
      BOOST_TEST(r.first == sv2.end());
      BOOST_TEST(r.second == out2.begin() + 9);
      for(int i = 0; i < 9; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[9], 0);
   }
}

void test_copy_segmented_output()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   test_detail::seg_vector<int> out;
   out.add_segment(4, 0);
   out.add_segment(3, 0);
   out.add_segment(2, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy(sv.begin(), sv.end(), out.begin());

   BOOST_TEST(result == out.end());
   iter_t it = out.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);

   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(4, 0);
      out2.add_segment(3, 0);
      out2.add_segment(2, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(sv.begin(), sv.end(), out2.begin(), test_detail::iter_at(out2, 5));
      BOOST_TEST(r.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 5));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 5; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 1);
      BOOST_TEST_EQ(*it2, 0);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(4, 0);
      out2.add_segment(3, 0);
      out2.add_segment(4, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(sv.begin(), sv.end(), out2.begin(), out2.end());
      BOOST_TEST(r.first == sv.end());
      BOOST_TEST(r.second == test_detail::iter_at(out2, 9));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 9; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 1);
      BOOST_TEST_EQ(*it2, 0);
   }
}

void test_copy_seg2_to_seg2()
{
   test_detail::seg2_vector<int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_range(a1, a1 + 3);
   sv2.add_flat_segment_range(a2, a2 + 2);
   sv2.add_flat_segment_range(a3, a3 + 4);

   test_detail::seg2_vector<int> out;
   {
      test_detail::seg_vector<int> s1; s1.add_segment(5, 0);
      test_detail::seg_vector<int> s2; s2.add_segment(4, 0);
      out.add_segment(s1);
      out.add_segment(s2);
   }

   typedef test_detail::seg2_vector<int>::iterator iter_t;
   iter_t result = segmented_copy(sv2.begin(), sv2.end(), out.begin());

   BOOST_TEST(result == out.end());
   iter_t it = out.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);

   //Bounded destination: the destination ends first
   {
      test_detail::seg2_vector<int> out2;
      {
         test_detail::seg_vector<int> s; s.add_segment(5, 0);
         out2.add_segment(s);
      }
      {
         test_detail::seg_vector<int> s; s.add_segment(4, 0);
         out2.add_segment(s);
      }
      const std::pair<test_detail::seg2_vector<int>::iterator, test_detail::seg2_vector<int>::iterator> r =
         segmented_copy(sv2.begin(), sv2.end(), out2.begin(), test_detail::iter_at(out2, 6));
      BOOST_TEST(r.first == test_detail::iter_at(sv2, 6));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 6));
      test_detail::seg2_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 6; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 1);
      BOOST_TEST_EQ(*it2, 0);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg2_vector<int> out2;
      {
         test_detail::seg_vector<int> s; s.add_segment(5, 0);
         out2.add_segment(s);
      }
      {
         test_detail::seg_vector<int> s; s.add_segment(6, 0);
         out2.add_segment(s);
      }
      const std::pair<test_detail::seg2_vector<int>::iterator, test_detail::seg2_vector<int>::iterator> r =
         segmented_copy(sv2.begin(), sv2.end(), out2.begin(), out2.end());
      BOOST_TEST(r.first == sv2.end());
      BOOST_TEST(r.second == test_detail::iter_at(out2, 9));
      test_detail::seg2_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 9; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 1);
      BOOST_TEST_EQ(*it2, 0);
   }
}

void test_copy_seg_to_seg_misaligned()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3, 4, 5};
   int a2[] = {6, 7, 8};
   sv.add_segment_range(a1, a1 + 5);
   sv.add_segment_range(a2, a2 + 3);

   test_detail::seg_vector<int> out;
   out.add_segment(2, 0);
   out.add_segment(3, 0);
   out.add_segment(3, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy(sv.begin(), sv.end(), out.begin());

   BOOST_TEST(result == out.end());
   iter_t it = out.begin();
   for(int i = 0; i < 8; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);

   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(2, 0);
      out2.add_segment(3, 0);
      out2.add_segment(3, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(sv.begin(), sv.end(), out2.begin(), test_detail::iter_at(out2, 4));
      BOOST_TEST(r.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 4));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 4; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 1);
      BOOST_TEST_EQ(*it2, 0);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(2, 0);
      out2.add_segment(3, 0);
      out2.add_segment(5, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(sv.begin(), sv.end(), out2.begin(), out2.end());
      BOOST_TEST(r.first == sv.end());
      BOOST_TEST(r.second == test_detail::iter_at(out2, 8));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 8; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 1);
      BOOST_TEST_EQ(*it2, 0);
   }
}

void test_copy_single_segment_interior()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 4u);
   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 3);
   BOOST_TEST_EQ(out[2], 4);
   BOOST_TEST_EQ(out[3], 5);
   BOOST_TEST_EQ(out[4], 0);
   BOOST_TEST_EQ(out[5], 0);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(6, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out2.begin(), out2.begin() + 2);
      BOOST_TEST(r.first == test_detail::iter_at(sv, 3));
      BOOST_TEST(r.second == out2.begin() + 2);
      for(int i = 0; i < 2; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 2);
      BOOST_TEST_EQ(out2[2], 0);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(6, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out2.begin(), out2.end());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(r.second == out2.begin() + 4);
      for(int i = 0; i < 4; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 2);
      BOOST_TEST_EQ(out2[4], 0);
   }
}

void test_copy_single_segment_forward_cat()
{
   test_detail::seg_vector<int, std::forward_iterator_tag> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 4u);
   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 3);
   BOOST_TEST_EQ(out[2], 4);
   BOOST_TEST_EQ(out[3], 5);
   BOOST_TEST_EQ(out[4], 0);
   BOOST_TEST_EQ(out[5], 0);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(6, 0);
      const std::pair<test_detail::seg_vector<int, std::forward_iterator_tag>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out2.begin(), out2.begin() + 2);
      BOOST_TEST(r.first == test_detail::iter_at(sv, 3));
      BOOST_TEST(r.second == out2.begin() + 2);
      for(int i = 0; i < 2; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 2);
      BOOST_TEST_EQ(out2[2], 0);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(6, 0);
      const std::pair<test_detail::seg_vector<int, std::forward_iterator_tag>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out2.begin(), out2.end());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(r.second == out2.begin() + 4);
      for(int i = 0; i < 4; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 2);
      BOOST_TEST_EQ(out2[4], 0);
   }
}

void test_copy_single_segment_empty_mid()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   test_detail::seg_vector<int>::iterator mid = test_detail::iter_at(sv, 3);
   boost::container::vector<int> out(3, 99);
   boost::container::vector<int>::iterator result = segmented_copy(mid, mid, out.begin());

   BOOST_TEST(result == out.begin());
   BOOST_TEST_EQ(out[0], 99);
   BOOST_TEST_EQ(out[1], 99);
   BOOST_TEST_EQ(out[2], 99);

   //Bounded destination
   {
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(mid, mid, out.begin(), out.end());
      BOOST_TEST(r.first == mid);
      BOOST_TEST(r.second == out.begin());
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r2 =
         segmented_copy(mid, mid, out.begin(), out.begin());
      BOOST_TEST(r2.first == mid);
      BOOST_TEST(r2.second == out.begin());
      BOOST_TEST_EQ(out[0], 99);
   }
}

void test_copy_single_segment_sentinel()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy(test_detail::iter_at(sv, 1),
                     test_detail::make_sentinel(test_detail::iter_at(sv, 5)), out.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 4u);
   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 3);
   BOOST_TEST_EQ(out[2], 4);
   BOOST_TEST_EQ(out[3], 5);
   BOOST_TEST_EQ(out[4], 0);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(6, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::make_sentinel(test_detail::iter_at(sv, 5)), out2.begin(), out2.begin() + 2);
      BOOST_TEST(r.first == test_detail::iter_at(sv, 3));
      BOOST_TEST(r.second == out2.begin() + 2);
      for(int i = 0; i < 2; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 2);
      BOOST_TEST_EQ(out2[2], 0);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(6, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::make_sentinel(test_detail::iter_at(sv, 5)), out2.begin(), out2.end());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(r.second == out2.begin() + 4);
      for(int i = 0; i < 4; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 2);
      BOOST_TEST_EQ(out2[4], 0);
   }
}

void test_copy_single_segment_seg2_outer()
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

   boost::container::vector<int> out(8, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 6), out.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 5u);
   for(int i = 0; i < 5; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i + 2);
   BOOST_TEST_EQ(out[5], 0);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(8, 0);
      const std::pair<test_detail::seg2_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 6), out2.begin(), out2.begin() + 3);
      BOOST_TEST(r.first == test_detail::iter_at(sv2, 4));
      BOOST_TEST(r.second == out2.begin() + 3);
      for(int i = 0; i < 3; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 2);
      BOOST_TEST_EQ(out2[3], 0);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(8, 0);
      const std::pair<test_detail::seg2_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 6), out2.begin(), out2.end());
      BOOST_TEST(r.first == test_detail::iter_at(sv2, 6));
      BOOST_TEST(r.second == out2.begin() + 5);
      for(int i = 0; i < 5; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 2);
      BOOST_TEST_EQ(out2[5], 0);
   }
}

void test_copy_single_segment_seg2_both()
{
   test_detail::seg2_vector<int> sv2;
   test_detail::seg_vector<int> inner;
   int a[] = {1, 2, 3, 4, 5, 6};
   inner.add_segment_range(a, a + 6);
   sv2.add_segment(inner);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 5), out.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 4u);
   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 3);
   BOOST_TEST_EQ(out[2], 4);
   BOOST_TEST_EQ(out[3], 5);
   BOOST_TEST_EQ(out[4], 0);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(6, 0);
      const std::pair<test_detail::seg2_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 5), out2.begin(), out2.begin() + 2);
      BOOST_TEST(r.first == test_detail::iter_at(sv2, 3));
      BOOST_TEST(r.second == out2.begin() + 2);
      for(int i = 0; i < 2; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 2);
      BOOST_TEST_EQ(out2[2], 0);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(6, 0);
      const std::pair<test_detail::seg2_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 5), out2.begin(), out2.end());
      BOOST_TEST(r.first == test_detail::iter_at(sv2, 5));
      BOOST_TEST(r.second == out2.begin() + 4);
      for(int i = 0; i < 4; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 2);
      BOOST_TEST_EQ(out2[4], 0);
   }
}

void test_copy_single_segment_src_multi_dst()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   test_detail::seg_vector<int> out;
   out.add_segment(2, 0);
   out.add_segment(2, 0);
   out.add_segment(2, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out.begin());

   BOOST_TEST(result == test_detail::iter_at(out, 4));
   iter_t it = out.begin();
   for(int i = 0; i < 4; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 2);
   BOOST_TEST_EQ(*it, 0);

   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(2, 0);
      out2.add_segment(2, 0);
      out2.add_segment(2, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out2.begin(), test_detail::iter_at(out2, 3));
      BOOST_TEST(r.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 3));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 3; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 2);
      BOOST_TEST_EQ(*it2, 0);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(2, 0);
      out2.add_segment(2, 0);
      out2.add_segment(2, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out2.begin(), out2.end());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 4));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 4; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 2);
      BOOST_TEST_EQ(*it2, 0);
   }
}

void test_copy_single_segment_src_and_dst()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   test_detail::seg_vector<int> out;
   out.add_segment(6, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out.begin());

   BOOST_TEST(result == test_detail::iter_at(out, 4));
   iter_t it = out.begin();
   for(int i = 0; i < 4; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 2);
   BOOST_TEST_EQ(*it, 0); ++it;
   BOOST_TEST_EQ(*it, 0);

   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(6, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out2.begin(), test_detail::iter_at(out2, 3));
      BOOST_TEST(r.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 3));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 3; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 2);
      BOOST_TEST_EQ(*it2, 0);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(6, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out2.begin(), out2.end());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 4));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 4; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 2);
      BOOST_TEST_EQ(*it2, 0);
   }
}

void test_copy_single_segment_src_misaligned_dst()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6, 7};
   sv.add_segment_range(a, a + 7);

   test_detail::seg_vector<int> out;
   out.add_segment(2, 0);
   out.add_segment(3, 0);
   out.add_segment(3, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 6), out.begin());

   BOOST_TEST(result == test_detail::iter_at(out, 5));
   iter_t it = out.begin();
   for(int i = 0; i < 5; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 2);
   for(int i = 0; i < 3; ++i, ++it)
      BOOST_TEST_EQ(*it, 0);

   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(2, 0);
      out2.add_segment(3, 0);
      out2.add_segment(3, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 6), out2.begin(), test_detail::iter_at(out2, 4));
      BOOST_TEST(r.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 4));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 4; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 2);
      BOOST_TEST_EQ(*it2, 0);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(2, 0);
      out2.add_segment(3, 0);
      out2.add_segment(3, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 6), out2.begin(), out2.end());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 6));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 5));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 5; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 2);
      BOOST_TEST_EQ(*it2, 0);
   }
}

void test_copy_single_segment_dst_from_flat()
{
   boost::container::vector<int> in;
   in.push_back(1); in.push_back(2); in.push_back(3); in.push_back(4);

   test_detail::seg_vector<int> out;
   out.add_segment(6, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy(in.begin(), in.end(), out.begin());

   BOOST_TEST(result == test_detail::iter_at(out, 4));
   iter_t it = out.begin();
   for(int i = 0; i < 4; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
   BOOST_TEST_EQ(*it, 0); ++it;
   BOOST_TEST_EQ(*it, 0);

   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(6, 0);
      const std::pair<boost::container::vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(in.begin(), in.end(), out2.begin(), test_detail::iter_at(out2, 2));
      BOOST_TEST(r.first == in.begin() + 2);
      BOOST_TEST(r.second == test_detail::iter_at(out2, 2));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 2; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 1);
      BOOST_TEST_EQ(*it2, 0);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(6, 0);
      const std::pair<boost::container::vector<int>::iterator, test_detail::seg_vector<int>::iterator> r =
         segmented_copy(in.begin(), in.end(), out2.begin(), out2.end());
      BOOST_TEST(r.first == in.end());
      BOOST_TEST(r.second == test_detail::iter_at(out2, 4));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int i = 0; i < 4; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 1);
      BOOST_TEST_EQ(*it2, 0);
   }
}

//////////////////////////////////////////////////////////////////////////////
// Shape matrix.
//
// for_each_shape2_all_bidir_and_better walks the six branch specs of the source range against
// the six of the destination range, so the two segmentations vary
// independently: 36 pairs per size pair, over both segmentation depths.
//
// The reference answer is flatten_n_ints over the logical source range;
// flatten_all_ints is not used, as it deliberately includes the guard.  Each
// size pair with n_dst == n_src places the destination guard immediately
// after the last slot the copy may write.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range
const int shape_fill   = -1;     // every destination slot before the call

const int shape_src_vals[] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};
const int shape_dst_vals[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

struct copy_shape_check
{
   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CDst::iterator dst_iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      const dst_iter_t r =
         segmented_copy(src.begin(), test_detail::iter_at(src, n_src), dst.begin());

      BOOST_TEST(r == test_detail::iter_at(dst, n_src));
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < n_src ? ref[i] : shape_fill);

      // The source is read-only, so it has to come back unchanged.
      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

//Bounded destination: min(n_src, n_dst) elements are copied
struct copy_bounded_shape_check
{
   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CSrc::iterator src_iter_t;
      typedef typename CDst::iterator dst_iter_t;
      const std::size_t m = n_src < n_dst ? n_src : n_dst;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      const std::pair<src_iter_t, dst_iter_t> r = segmented_copy
         (src.begin(), test_detail::iter_at(src, n_src), dst.begin(), test_detail::iter_at(dst, n_dst));

      BOOST_TEST(r.first == test_detail::iter_at(src, m));
      BOOST_TEST(r.second == test_detail::iter_at(dst, m));
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < m ? ref[i] : shape_fill);

      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

void test_copy_shape_matrix()
{
   //The sizes with n_dst < n_src are used only with a bounded destination
   static const std::size_t sizes[][2] =
      { {0, 0}, {0, 3}, {3, 0}, {1, 1}, {1, 3}, {3, 1}, {2, 2}, {3, 3}, {3, 6}
      , {6, 2}, {5, 5}, {6, 10}, {10, 6}, {9, 9} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      if(sizes[i][1] >= sizes[i][0])
         test_detail::for_each_shape2_all_fwd_and_better<int, int>
            (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
             shape_filler, copy_shape_check());
      test_detail::for_each_shape2_all_fwd_and_better<int, int>
         (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
          shape_filler, copy_bounded_shape_check());
   }
}

//A random-access source ended by unreachable_sentinel_t: the end of the
//destination stops the copy
void test_copy_unreachable_source()
{
   typedef boost::container::vector<int>::iterator iter_t;
   const int a[] = {1, 2, 3, 4, 5, 6};
   boost::container::vector<int> src(a, a + 6);
   boost::container::vector<int> out(5, 0);
   const std::pair<iter_t, iter_t> r =
      segmented_copy(src.begin(), unreachable_sentinel_t(), out.begin(), out.begin() + 4);
   BOOST_TEST(r.first == src.begin() + 4);
   BOOST_TEST(r.second == out.begin() + 4);
   {
      const int outexp[] = {1, 2, 3, 4};
      for(std::size_t i = 0; i != 4u; ++i)
         BOOST_TEST_EQ(out[i], outexp[i]);
      for(std::size_t i = 4u; i != 5u; ++i)
         BOOST_TEST_EQ(out[i], 0);
   }
}

int main()
{
   test_copy_full_range();
   test_copy_empty();
   test_copy_single_segment();
   test_copy_single_segment_interior();
   test_copy_single_segment_forward_cat();
   test_copy_single_segment_empty_mid();
   test_copy_single_segment_sentinel();
   test_copy_single_segment_seg2_outer();
   test_copy_single_segment_seg2_both();
   test_copy_non_segmented();
   test_copy_sentinel_segmented();
   test_copy_sentinel_non_segmented();
   test_copy_seg2();
   test_copy_segmented_output();
   test_copy_seg2_to_seg2();
   test_copy_seg_to_seg_misaligned();
   test_copy_single_segment_src_multi_dst();
   test_copy_single_segment_src_and_dst();
   test_copy_single_segment_src_misaligned_dst();
   test_copy_single_segment_dst_from_flat();

   test_copy_shape_matrix();
   test_copy_unreachable_source();
   return boost::report_errors();
}
