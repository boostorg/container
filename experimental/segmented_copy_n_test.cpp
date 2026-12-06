//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_copy_n.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <boost/intrusive/detail/minimal_pair_header.hpp>

using namespace boost::container;

void test_copy_n_full()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(9, 0);
   boost::container::vector<int>::iterator result = segmented_copy_n(sv.begin(), 9, out.begin());

   BOOST_TEST(result == out.end());
   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i + 1);
   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(9, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy_n(sv.begin(), 9, out2.begin(), out2.begin() + 4);
      BOOST_TEST(r.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(r.second == out2.begin() + 4);
      for(int i = 0; i < 4; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[4], 0);
   }
   //Bounded destination: the destination ends at a segment boundary of the source
   {
      boost::container::vector<int> out2(9, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy_n(sv.begin(), 9, out2.begin(), out2.begin() + 5);
      BOOST_TEST(r.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(r.second == out2.begin() + 5);
      for(int i = 0; i < 5; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[5], 0);
   }
   //Bounded destination: the count ends first
   {
      boost::container::vector<int> out2(11, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy_n(sv.begin(), 9, out2.begin(), out2.end());
      BOOST_TEST(r.first == sv.end());
      BOOST_TEST(r.second == out2.begin() + 9);
      for(int i = 0; i < 9; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[9], 0);
   }
}

void test_copy_n_partial()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(5, 0);
   boost::container::vector<int>::iterator result = segmented_copy_n(sv.begin(), 5, out.begin());

   BOOST_TEST(result == out.end());
   BOOST_TEST_EQ(out[0], 1);
   BOOST_TEST_EQ(out[1], 2);
   BOOST_TEST_EQ(out[2], 3);
   BOOST_TEST_EQ(out[3], 4);
   BOOST_TEST_EQ(out[4], 5);
}

void test_copy_n_zero()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3};
   sv.add_segment_range(a, a + 3);

   boost::container::vector<int> out(3, 99);
   boost::container::vector<int>::iterator result = segmented_copy_n(sv.begin(), 0, out.begin());

   BOOST_TEST(result == out.begin());
   BOOST_TEST_EQ(out[0], 99);
}

void test_copy_n_single_segment()
{
   test_detail::seg_vector<int> sv;
   int a[] = {10, 20, 30};
   sv.add_segment_range(a, a + 3);

   boost::container::vector<int> out(2, 0);
   boost::container::vector<int>::iterator result = segmented_copy_n(sv.begin(), 2, out.begin());

   BOOST_TEST(result == out.end());
   BOOST_TEST_EQ(out[0], 10);
   BOOST_TEST_EQ(out[1], 20);
}

void test_copy_n_non_segmented()
{
   boost::container::vector<int> in;
   in.push_back(1); in.push_back(2); in.push_back(3);

   boost::container::vector<int> out(2, 0);
   boost::container::vector<int>::iterator result = segmented_copy_n(in.begin(), 2, out.begin());

   BOOST_TEST(result == out.end());
   BOOST_TEST_EQ(out[0], 1);
   BOOST_TEST_EQ(out[1], 2);
   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(3, 0);
      const std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy_n(in.begin(), 3, out2.begin(), out2.begin() + 1);
      BOOST_TEST(r.first == in.begin() + 1);
      BOOST_TEST(r.second == out2.begin() + 1);
      BOOST_TEST_EQ(out2[0], 1);
      BOOST_TEST_EQ(out2[1], 0);
   }
   //Bounded destination: the count ends first
   {
      boost::container::vector<int> out2(3, 0);
      const std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy_n(in.begin(), 2, out2.begin(), out2.end());
      BOOST_TEST(r.first == in.begin() + 2);
      BOOST_TEST(r.second == out2.begin() + 2);
      BOOST_TEST_EQ(out2[0], 1);
      BOOST_TEST_EQ(out2[1], 2);
      BOOST_TEST_EQ(out2[2], 0);
   }
}

void test_copy_n_seg2()
{
   test_detail::seg2_vector<int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_range(a1, a1 + 3);
   sv2.add_flat_segment_range(a2, a2 + 2);
   sv2.add_flat_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(9, 0);
   boost::container::vector<int>::iterator result = segmented_copy_n(sv2.begin(), 9, out.begin());

   BOOST_TEST(result == out.end());
   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i + 1);
   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(9, 0);
      const std::pair<test_detail::seg2_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy_n(sv2.begin(), 9, out2.begin(), out2.begin() + 4);
      BOOST_TEST(r.first == test_detail::iter_at(sv2, 4));
      BOOST_TEST(r.second == out2.begin() + 4);
      for(int i = 0; i < 4; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[4], 0);
   }
   //Bounded destination: the count ends first
   {
      boost::container::vector<int> out2(10, 0);
      const std::pair<test_detail::seg2_vector<int>::iterator, boost::container::vector<int>::iterator> r =
         segmented_copy_n(sv2.begin(), 7, out2.begin(), out2.end());
      BOOST_TEST(r.first == test_detail::iter_at(sv2, 7));
      BOOST_TEST(r.second == out2.begin() + 7);
      for(int i = 0; i < 7; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[7], 0);
   }
}

void test_copy_n_segmented_output()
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
   iter_t result = segmented_copy_n(sv.begin(), 9, out.begin());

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
      const std::pair<iter_t, iter_t> r = segmented_copy_n(sv.begin(), 9, out2.begin(), test_detail::iter_at(out2, 6));
      BOOST_TEST(r.first == test_detail::iter_at(sv, 6));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 6));
      iter_t it2 = out2.begin();
      for(int i = 0; i < 6; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 1);
      BOOST_TEST_EQ(*it2, 0); ++it2;
      BOOST_TEST_EQ(*it2, 0);
   }
   //Bounded destination: the count ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(4, 0);
      out2.add_segment(3, 0);
      out2.add_segment(2, 0);
      const std::pair<iter_t, iter_t> r = segmented_copy_n(sv.begin(), 8, out2.begin(), out2.end());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 8));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 8));
      iter_t it2 = out2.begin();
      for(int i = 0; i < 8; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 1);
      BOOST_TEST_EQ(*it2, 0);
   }
}

void test_copy_n_seg2_to_seg2()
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
   iter_t result = segmented_copy_n(sv2.begin(), 9, out.begin());

   BOOST_TEST(result == out.end());
   iter_t it = out.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
}

void test_copy_n_seg_to_seg_misaligned()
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
   iter_t result = segmented_copy_n(sv.begin(), 8, out.begin());

   BOOST_TEST(result == out.end());
   iter_t it = out.begin();
   for(int i = 0; i < 8; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
}

void test_copy_n_partial_segmented_output()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   test_detail::seg_vector<int> out;
   out.add_segment(3, 0);
   out.add_segment(3, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy_n(sv.begin(), 5, out.begin());

   std::size_t count = 0;
   iter_t it = out.begin();
   for(; it != result; ++it)
      ++count;
   BOOST_TEST_EQ(count, 5u);

   it = out.begin();
   for(int i = 0; i < 5; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
}

void test_copy_n_single_segment_interior()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy_n(test_detail::iter_at(sv, 1), 4, out.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 4u);
   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 3);
   BOOST_TEST_EQ(out[2], 4);
   BOOST_TEST_EQ(out[3], 5);
   BOOST_TEST_EQ(out[4], 0);
   BOOST_TEST_EQ(out[5], 0);
}

void test_copy_n_single_segment_exact()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy_n(test_detail::iter_at(sv, 1), 5, out.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 5u);
   for(int i = 0; i < 5; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i + 2);
   BOOST_TEST_EQ(out[5], 0);
}

void test_copy_n_single_segment_zero_mid()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(3, 99);
   boost::container::vector<int>::iterator result =
      segmented_copy_n(test_detail::iter_at(sv, 3), 0, out.begin());

   BOOST_TEST(result == out.begin());
   BOOST_TEST_EQ(out[0], 99);
   BOOST_TEST_EQ(out[1], 99);
   BOOST_TEST_EQ(out[2], 99);
}

void test_copy_n_single_segment_count_beyond_segment()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5, 6};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 3);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy_n(test_detail::iter_at(sv, 1), 4, out.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 4u);
   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 3);
   BOOST_TEST_EQ(out[2], 4);
   BOOST_TEST_EQ(out[3], 5);
   BOOST_TEST_EQ(out[4], 0);
}

void test_copy_n_single_segment_seg2_outer()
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
      segmented_copy_n(test_detail::iter_at(sv2, 1), 5, out.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 5u);
   for(int i = 0; i < 5; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i + 2);
   BOOST_TEST_EQ(out[5], 0);
}

void test_copy_n_single_segment_seg2_both()
{
   test_detail::seg2_vector<int> sv2;
   test_detail::seg_vector<int> inner;
   int a[] = {1, 2, 3, 4, 5, 6};
   inner.add_segment_range(a, a + 6);
   sv2.add_segment(inner);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy_n(test_detail::iter_at(sv2, 1), 4, out.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 4u);
   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 3);
   BOOST_TEST_EQ(out[2], 4);
   BOOST_TEST_EQ(out[3], 5);
   BOOST_TEST_EQ(out[4], 0);
}

void test_copy_n_single_segment_src_multi_dst()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6, 7};
   sv.add_segment_range(a, a + 7);

   test_detail::seg_vector<int> out;
   out.add_segment(2, 0);
   out.add_segment(3, 0);
   out.add_segment(3, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy_n(test_detail::iter_at(sv, 1), 5, out.begin());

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
      const std::pair<iter_t, iter_t> r = segmented_copy_n
         (test_detail::iter_at(sv, 1), 5, out2.begin(), test_detail::iter_at(out2, 3));
      BOOST_TEST(r.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(r.second == test_detail::iter_at(out2, 3));
      iter_t it2 = out2.begin();
      for(int i = 0; i < 3; ++i, ++it2)
         BOOST_TEST_EQ(*it2, i + 2);
      for(int i = 0; i < 5; ++i, ++it2)
         BOOST_TEST_EQ(*it2, 0);
   }
}

void test_copy_n_single_segment_src_and_dst()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   test_detail::seg_vector<int> out;
   out.add_segment(6, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy_n(test_detail::iter_at(sv, 1), 4, out.begin());

   BOOST_TEST(result == test_detail::iter_at(out, 4));
   iter_t it = out.begin();
   for(int i = 0; i < 4; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 2);
   BOOST_TEST_EQ(*it, 0); ++it;
   BOOST_TEST_EQ(*it, 0);
}

void test_copy_n_single_segment_dst_from_flat()
{
   boost::container::vector<int> in;
   in.push_back(1); in.push_back(2); in.push_back(3); in.push_back(4);

   test_detail::seg_vector<int> out;
   out.add_segment(6, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy_n(in.begin(), 4, out.begin());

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
      const std::pair<boost::container::vector<int>::iterator, iter_t> r =
         segmented_copy_n(in.begin(), 4, out2.begin(), test_detail::iter_at(out2, 2));
      BOOST_TEST(r.first == in.begin() + 2);
      BOOST_TEST(r.second == test_detail::iter_at(out2, 2));
      iter_t it2 = out2.begin();
      BOOST_TEST_EQ(*it2, 1); ++it2;
      BOOST_TEST_EQ(*it2, 2); ++it2;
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
// segmented_copy_n takes no end bound, so the count is a third axis: the
// matrix is run for a count equal to the source length, a count that stops
// short of it and a zero count.  A count larger than the source range is
// undefined and is therefore never tested.  The reference answer is
// flatten_n_ints over the logical source range; flatten_all_ints is not used,
// as it deliberately includes the guard.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range
const int shape_fill   = -1;     // every destination slot before the call

const int shape_src_vals[] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};
const int shape_dst_vals[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

struct copy_n_shape_check
{
   std::size_t cnt;

   //Calls the _source variant and checks the returned source position
   bool source_result;

   copy_n_shape_check(std::size_t c, bool s) : cnt(c), source_result(s) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CDst::iterator dst_iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      if(source_result) {
         const typename CSrc::iterator rs = segmented_copy_n_source
            (src.begin(), static_cast<std::ptrdiff_t>(cnt), dst.begin());
         BOOST_TEST(rs == test_detail::iter_at(src, cnt));
      }
      else {
         const dst_iter_t r = segmented_copy_n
            (src.begin(), static_cast<std::ptrdiff_t>(cnt), dst.begin());
         BOOST_TEST(r == test_detail::iter_at(dst, cnt));
      }
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < cnt ? ref[i] : shape_fill);

      // The source is read-only, so it has to come back unchanged.
      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

struct copy_n_bounded_shape_check
{
   std::size_t cnt;

   explicit copy_n_bounded_shape_check(std::size_t c) : cnt(c) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CSrc::iterator src_iter_t;
      typedef typename CDst::iterator dst_iter_t;
      const std::size_t m = cnt < n_dst ? cnt : n_dst;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      const std::pair<src_iter_t, dst_iter_t> r = segmented_copy_n
         (src.begin(), static_cast<std::ptrdiff_t>(cnt), dst.begin(), test_detail::iter_at(dst, n_dst));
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

void test_copy_n_shape_matrix()
{
   static const std::size_t sizes[][2] =
      { {0, 0}, {1, 1}, {1, 3}, {2, 2}, {3, 3}, {3, 6}, {5, 5}, {6, 10} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      const std::size_t n_src = sizes[i][0];
      const std::size_t n_dst = sizes[i][1];
      // Whole range, a proper prefix of it and nothing at all.
      std::size_t counts[3];
      counts[0] = n_src;
      counts[1] = n_src/2u;
      counts[2] = 0u;
      //The last three passes call the _source variant
      for(std::size_t c = 0; c != 6u; ++c)
         test_detail::for_each_shape2_all_fwd_and_better<int, int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, copy_n_shape_check(counts[c % 3u], c >= 3u));
   }

   //Bounded destination: the destination can be shorter than the count
   static const std::size_t bsizes[][2] =
      { {0, 0}, {3, 0}, {1, 1}, {3, 1}, {3, 3}, {6, 2}, {5, 5}, {10, 6}, {6, 10} };

   for(std::size_t i = 0; i != sizeof(bsizes)/sizeof(bsizes[0]); ++i) {
      const std::size_t n_src = bsizes[i][0];
      const std::size_t n_dst = bsizes[i][1];
      std::size_t counts[3];
      counts[0] = n_src;
      counts[1] = n_src/2u;
      counts[2] = 0u;
      for(std::size_t c = 0; c != 3u; ++c)
         test_detail::for_each_shape2_all_fwd_and_better<int, int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, copy_n_bounded_shape_check(counts[c]));
   }
}

//A count that is not positive does nothing. An unsigned char count with
//segments longer than 255 elements: the segment length is not truncated to
//the count type.
void test_copy_n_negative_and_narrow_count()
{
   {
      test_detail::seg_vector<int> src;
      src.add_segment(3, 1);
      src.add_segment(4, 1);
      test_detail::seg_vector<int> dst;
      dst.add_segment(3, 0);
      dst.add_segment(4, 0);
      vector<int> v(7u, 0);
      BOOST_TEST(segmented_copy_n(src.begin(), -1, dst.begin()) == dst.begin());
      BOOST_TEST(segmented_copy_n(src.begin(), 0, dst.begin()) == dst.begin());
      BOOST_TEST(segmented_copy_n(src.begin(), -1, v.begin()) == v.begin());
      BOOST_TEST(segmented_copy_n(v.begin(), -1, dst.begin()) == dst.begin());
      vector<int> s(7u, 1);
      BOOST_TEST(segmented_copy_n(s.begin(), -1, v.begin()) == v.begin());
      BOOST_TEST(segmented_copy_n_source(src.begin(), -1, dst.begin()) == src.begin());
      BOOST_TEST(segmented_copy_n_source(src.begin(), 0, v.begin()) == src.begin());
      BOOST_TEST(segmented_copy_n_source(s.begin(), -1, dst.begin()) == s.begin());
      for(test_detail::seg_vector<int>::iterator it = dst.begin(); it != dst.end(); ++it)
         BOOST_TEST(*it == 0);
      BOOST_TEST(v == vector<int>(7u, 0));
   }
   {
      //Segmented source, non-segmented destination
      test_detail::seg_vector<int> src;
      src.add_segment(300, 0);
      src.add_segment(300, 0);
      int k = 0;
      for(test_detail::seg_vector<int>::iterator it = src.begin(); it != src.end(); ++it)
         *it = ++k;
      vector<int> out(600u, 0);
      const vector<int>::iterator r = segmented_copy_n(src.begin(), static_cast<unsigned char>(100), out.begin());
      BOOST_TEST(r == out.begin() + 100);
      BOOST_TEST(segmented_copy_n_source(src.begin(), static_cast<unsigned char>(100), out.begin())
                 == test_detail::iter_at(src, 100));
      for(std::size_t i = 0; i != out.size(); ++i)
         BOOST_TEST(out[i] == (i < 100u ? int(i + 1u) : 0));
      //Non-segmented source, segmented destination
      test_detail::seg_vector<int> sv;
      sv.add_segment(300, 0);
      sv.add_segment(300, 0);
      test_detail::seg_vector<int>::iterator dr = segmented_copy_n(out.begin(), static_cast<unsigned char>(100), sv.begin());
      test_detail::seg_vector<int>::iterator expected_r = sv.begin();
      for(int i = 0; i != 100; ++i) ++expected_r;
      BOOST_TEST(dr == expected_r);
   {
      std::size_t i = 0;
      for(test_detail::seg_vector<int>::iterator it = sv.begin(); it != sv.end(); ++it, ++i)
         BOOST_TEST(*it == (i < 100u ? int(i + 1u) : 0));
      BOOST_TEST(i == 600u);
   }
   }
   //Bounded destination: a count that is not positive or an empty destination does nothing
   {
      test_detail::seg_vector<int> src;
      src.add_segment(3, 1);
      src.add_segment(4, 1);
      test_detail::seg_vector<int> dst;
      dst.add_segment(3, 0);
      dst.add_segment(4, 0);
      vector<int> v(7u, 0);
      typedef test_detail::seg_vector<int>::iterator iter_t;
      typedef vector<int>::iterator viter_t;
      const std::pair<iter_t, iter_t> r1 = segmented_copy_n(src.begin(), -1, dst.begin(), dst.end());
      BOOST_TEST(r1.first == src.begin());
      BOOST_TEST(r1.second == dst.begin());
      const std::pair<iter_t, viter_t> r2 = segmented_copy_n(src.begin(), 0, v.begin(), v.end());
      BOOST_TEST(r2.first == src.begin());
      BOOST_TEST(r2.second == v.begin());
      const std::pair<iter_t, iter_t> r3 = segmented_copy_n(src.begin(), 3, dst.begin(), dst.begin());
      BOOST_TEST(r3.first == src.begin());
      BOOST_TEST(r3.second == dst.begin());
      const std::pair<viter_t, iter_t> r4 = segmented_copy_n(v.begin(), 3, dst.begin(), dst.begin());
      BOOST_TEST(r4.first == v.begin());
      BOOST_TEST(r4.second == dst.begin());
      for(iter_t it = dst.begin(); it != dst.end(); ++it)
         BOOST_TEST(*it == 0);
      BOOST_TEST(v == vector<int>(7u, 0));
   }
   //Bounded destination: an unsigned char count with segments longer than 255 elements
   {
      test_detail::seg_vector<int> src;
      src.add_segment(300, 0);
      src.add_segment(300, 0);
      int k = 0;
      for(test_detail::seg_vector<int>::iterator it = src.begin(); it != src.end(); ++it)
         *it = ++k;
      test_detail::seg_vector<int> dst;
      dst.add_segment(300, 0);
      dst.add_segment(300, 0);
      typedef test_detail::seg_vector<int>::iterator iter_t;
      const std::pair<iter_t, iter_t> r = segmented_copy_n
         (src.begin(), static_cast<unsigned char>(200), dst.begin(), dst.end());
      BOOST_TEST(r.first == test_detail::iter_at(src, 200));
      BOOST_TEST(r.second == test_detail::iter_at(dst, 200));
      std::size_t i = 0;
      for(iter_t it = dst.begin(); it != dst.end(); ++it, ++i)
         BOOST_TEST(*it == (i < 200u ? int(i + 1u) : 0));
   }
}

int main()
{
   test_copy_n_full();
   test_copy_n_partial();
   test_copy_n_zero();
   test_copy_n_single_segment();
   test_copy_n_single_segment_interior();
   test_copy_n_single_segment_exact();
   test_copy_n_single_segment_zero_mid();
   test_copy_n_single_segment_count_beyond_segment();
   test_copy_n_single_segment_seg2_outer();
   test_copy_n_single_segment_seg2_both();
   test_copy_n_non_segmented();
   test_copy_n_seg2();
   test_copy_n_segmented_output();
   test_copy_n_seg2_to_seg2();
   test_copy_n_seg_to_seg_misaligned();
   test_copy_n_partial_segmented_output();
   test_copy_n_single_segment_src_multi_dst();
   test_copy_n_single_segment_src_and_dst();
   test_copy_n_single_segment_dst_from_flat();
   test_copy_n_shape_matrix();
   test_copy_n_negative_and_narrow_count();
   return boost::report_errors();
}
