//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_copy_backward.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <boost/container/deque.hpp>

using namespace boost::container;

void test_copy_backward_full_range()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(10, 0);
   boost::container::vector<int>::iterator result = segmented_copy_backward(sv.begin(), sv.end(), out.end());

   BOOST_TEST(result == out.begin() + 1);
   BOOST_TEST_EQ(out[0], 0);
   for(int i = 1; i < 10; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i);
}

void test_copy_backward_empty()
{
   test_detail::seg_vector<int> sv;
   boost::container::vector<int> out(2, 99);
   boost::container::vector<int>::iterator result = segmented_copy_backward(sv.begin(), sv.end(), out.end());
   BOOST_TEST(result == out.end());
   BOOST_TEST_EQ(out[0], 99);
   BOOST_TEST_EQ(out[1], 99);
}

void test_copy_backward_single_segment()
{
   test_detail::seg_vector<int> sv;
   int a[] = {10, 20, 30};
   sv.add_segment_range(a, a + 3);

   boost::container::vector<int> out(3, 0);
   BOOST_TEST(segmented_copy_backward(sv.begin(), sv.end(), out.end()) == out.begin());

   BOOST_TEST_EQ(out[0], 10);
   BOOST_TEST_EQ(out[1], 20);
   BOOST_TEST_EQ(out[2], 30);
}

void test_copy_backward_non_segmented()
{
   boost::container::vector<int> in;
   in.push_back(1);
   in.push_back(2);
   in.push_back(3);

   boost::container::vector<int> out(4, 0);
   BOOST_TEST(segmented_copy_backward(in.begin(), in.end(), out.end()) == out.begin() + 1);

   BOOST_TEST_EQ(out[0], 0);
   BOOST_TEST_EQ(out[1], 1);
   BOOST_TEST_EQ(out[2], 2);
   BOOST_TEST_EQ(out[3], 3);
}

void test_copy_backward_seg2()
{
   test_detail::seg2_vector<int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_range(a1, a1 + 3);
   sv2.add_flat_segment_range(a2, a2 + 2);
   sv2.add_flat_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(9, 0);
   boost::container::vector<int>::iterator result = segmented_copy_backward(sv2.begin(), sv2.end(), out.end());

   BOOST_TEST(result == out.begin());
   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i + 1);
}

void test_copy_backward_segmented_output()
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
   iter_t result = segmented_copy_backward(sv.begin(), sv.end(), out.end());

   BOOST_TEST(result == out.begin());
   iter_t it = out.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
}

void test_copy_backward_seg2_to_seg2()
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
   iter_t result = segmented_copy_backward(sv2.begin(), sv2.end(), out.end());

   BOOST_TEST(result == out.begin());
   iter_t it = out.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
}

void test_copy_backward_seg_to_seg_misaligned()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3, 4, 5};
   int a2[] = {6, 7, 8};
   sv.add_segment_range(a1, a1 + 5);
   sv.add_segment_range(a2, a2 + 3);

   test_detail::seg_vector<int> out;
   out.add_segment(2, 0);
   out.add_segment(3, 0);
   out.add_segment(4, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy_backward(sv.begin(), sv.end(), out.end());

   BOOST_TEST(result == test_detail::iter_at(out, 1));
   iter_t it = out.begin();
   BOOST_TEST_EQ(*it, 0); ++it;
   for(int i = 0; i < 8; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
}

void test_copy_backward_single_segment_interior()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy_backward(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out.end());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 2u);
   BOOST_TEST_EQ(out[0], 0);
   BOOST_TEST_EQ(out[1], 0);
   BOOST_TEST_EQ(out[2], 2);
   BOOST_TEST_EQ(out[3], 3);
   BOOST_TEST_EQ(out[4], 4);
   BOOST_TEST_EQ(out[5], 5);
}

void test_copy_backward_single_segment_bidir_cat()
{
   test_detail::seg_vector<int, std::bidirectional_iterator_tag> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy_backward(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out.end());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 2u);
   BOOST_TEST_EQ(out[0], 0);
   BOOST_TEST_EQ(out[1], 0);
   BOOST_TEST_EQ(out[2], 2);
   BOOST_TEST_EQ(out[3], 3);
   BOOST_TEST_EQ(out[4], 4);
   BOOST_TEST_EQ(out[5], 5);
}

void test_copy_backward_single_segment_empty_mid()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   test_detail::seg_vector<int>::iterator mid = test_detail::iter_at(sv, 3);
   boost::container::vector<int> out(3, 99);
   boost::container::vector<int>::iterator result = segmented_copy_backward(mid, mid, out.end());

   BOOST_TEST(result == out.end());
   BOOST_TEST_EQ(out[0], 99);
   BOOST_TEST_EQ(out[1], 99);
   BOOST_TEST_EQ(out[2], 99);
}

void test_copy_backward_single_segment_dst_from_flat()
{
   boost::container::vector<int> in;
   in.push_back(1); in.push_back(2); in.push_back(3); in.push_back(4);

   test_detail::seg_vector<int> out;
   out.add_segment(6, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy_backward(in.begin(), in.end(), test_detail::iter_at(out, 5));

   BOOST_TEST(result == test_detail::iter_at(out, 1));
   iter_t it = out.begin();
   BOOST_TEST_EQ(*it, 0); ++it;
   for(int i = 0; i < 4; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
   BOOST_TEST_EQ(*it, 0);
}

//The destination range overlaps the end of the source range
void test_copy_backward_overlap()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3, 4};
   int a2[] = {5, 6, 7};
   int a3[] = {8, 9, 10};
   sv.add_segment_range(a1, a1 + 4);
   sv.add_segment_range(a2, a2 + 3);
   sv.add_segment_range(a3, a3 + 3);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy_backward
      (test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 7), test_detail::iter_at(sv, 9));

   BOOST_TEST(result == test_detail::iter_at(sv, 3));
   const int expected[] = {1, 2, 3, 2, 3, 4, 5, 6, 7, 10};
   iter_t it = sv.begin();
   for(std::size_t i = 0; i < 10; ++i, ++it)
      BOOST_TEST_EQ(*it, expected[i]);
}

//deque iterators: overlapping shifts across block ends
void test_copy_backward_deque()
{
   for(std::size_t off = 0; off < 40; off += 13) {
      for(std::size_t shift = 1; shift < 700; shift = shift * 3 + 1) {
         for(std::size_t n = 1; n < 3000; n = n * 2 + 1) {
            deque<int> d;
            for(std::size_t i = 0; i != off + n + shift; ++i)
               d.push_back(int(i));
            deque<int>::iterator first = d.begin() + std::ptrdiff_t(off);
            deque<int>::iterator last  = first + std::ptrdiff_t(n);
            deque<int>::iterator r = segmented_copy_backward(first, last, last + std::ptrdiff_t(shift));
            BOOST_TEST(r == first + std::ptrdiff_t(shift));
            for(std::size_t i = 0; i != d.size(); ++i) {
               const int expected = (i >= off + shift && i < off + n + shift) ? int(i - shift) : int(i);
               if(d[i] != expected) { BOOST_TEST_EQ(d[i], expected); break; }
            }
         }
      }
   }
}

//////////////////////////////////////////////////////////////////////////////
// Shape matrix.
//
// for_each_shape2_all_bidir_and_better walks the branch specs of the source
// range against the ones of the destination range, so the two segmentations
// vary independently.
//
// The copied range ends at the end of the logical destination range, so the
// destination slots before it keep shape_fill.  The reference answer is
// flatten_n_ints over the logical source range.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range
const int shape_fill   = -1;     // every destination slot before the call

const int shape_src_vals[] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};
const int shape_dst_vals[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

struct copy_backward_shape_check
{
   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CDst::iterator dst_iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);
      const std::size_t off = n_dst - n_src;

      const dst_iter_t r = segmented_copy_backward
         (src.begin(), test_detail::iter_at(src, n_src), test_detail::iter_at(dst, n_dst));

      BOOST_TEST(r == test_detail::iter_at(dst, off));
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < off ? shape_fill : ref[i - off]);

      // The source is read-only, so it has to come back unchanged.
      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

void test_copy_backward_shape_matrix()
{
   static const std::size_t sizes[][2] =
      { {0, 0}, {1, 1}, {1, 3}, {2, 2}, {3, 3}, {3, 6}, {5, 5}, {6, 10} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i)
      test_detail::for_each_shape2_all_bidir_and_better<int, int>
         (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
          shape_filler, copy_backward_shape_check());
}

int main()
{
   test_copy_backward_full_range();
   test_copy_backward_empty();
   test_copy_backward_single_segment();
   test_copy_backward_non_segmented();
   test_copy_backward_seg2();
   test_copy_backward_segmented_output();
   test_copy_backward_seg2_to_seg2();
   test_copy_backward_seg_to_seg_misaligned();
   test_copy_backward_single_segment_interior();
   test_copy_backward_single_segment_bidir_cat();
   test_copy_backward_single_segment_empty_mid();
   test_copy_backward_single_segment_dst_from_flat();
   test_copy_backward_overlap();
   test_copy_backward_deque();
   test_copy_backward_shape_matrix();
   return boost::report_errors();
}
