//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_copy_backward_n.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <boost/container/deque.hpp>

using namespace boost::container;

void test_copy_backward_n_full()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(10, 0);
   boost::container::vector<int>::iterator result = segmented_copy_backward_n(sv.end(), 9, out.end());

   BOOST_TEST(result == out.begin() + 1);
   BOOST_TEST_EQ(out[0], 0);
   for(int i = 1; i < 10; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i);
   typedef std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> bpair_t;
   //Bounded destination: the destination ends first
   {
      //Stops inside the second source segment
      boost::container::vector<int> out2(10, 0);
      const bpair_t rb = segmented_copy_backward_n(sv.end(), 9, out2.begin() + 5, out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(rb.second == out2.begin() + 5);
      for(int i = 5; i < 10; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i);
      BOOST_TEST_EQ(out2[4], 0);
   }
   //Bounded destination: the destination ends at a segment boundary of the source
   {
      boost::container::vector<int> out2(10, 0);
      const bpair_t rb = segmented_copy_backward_n(sv.end(), 9, out2.begin() + 6, out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(rb.second == out2.begin() + 6);
      for(int i = 6; i < 10; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i);
      BOOST_TEST_EQ(out2[5], 0);
   }
   //Bounded destination: count ends first
   {
      boost::container::vector<int> out2(11, 0);
      const bpair_t rb = segmented_copy_backward_n(sv.end(), 9, out2.begin(), out2.end());
      BOOST_TEST(rb.first == sv.begin());
      BOOST_TEST(rb.second == out2.begin() + 2);
      for(int i = 2; i < 11; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i - 1);
      BOOST_TEST_EQ(out2[1], 0);
   }
}

void test_copy_backward_n_partial()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(9, 0);
   boost::container::vector<int>::iterator result = segmented_copy_backward_n(sv.end(), 5, out.end());

   BOOST_TEST(result == out.begin() + 4);
   for(int i = 0; i < 4; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], 0);
   for(int i = 4; i < 9; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i + 1);
   typedef std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> bpair_t;
   //Bounded destination: the destination ends first
   {
      //Stops inside the last source segment
      boost::container::vector<int> out2(9, 0);
      const bpair_t rb = segmented_copy_backward_n(sv.end(), 5, out2.begin() + 6, out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 6));
      BOOST_TEST(rb.second == out2.begin() + 6);
      for(int i = 6; i < 9; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[5], 0);
   }
   //Bounded destination: count ends first
   {
      boost::container::vector<int> out2(9, 0);
      const bpair_t rb = segmented_copy_backward_n(sv.end(), 5, out2.begin(), out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(rb.second == out2.begin() + 4);
      for(int i = 4; i < 9; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[3], 0);
   }
}

void test_copy_backward_n_zero()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3};
   sv.add_segment_range(a, a + 3);

   boost::container::vector<int> out(3, 99);
   BOOST_TEST(segmented_copy_backward_n(sv.end(), 0, out.end()) == out.end());
   BOOST_TEST_EQ(out[0], 99);
   BOOST_TEST_EQ(out[1], 99);
   BOOST_TEST_EQ(out[2], 99);
   typedef std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> bpair_t;
   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(3, 99);
      const bpair_t rb = segmented_copy_backward_n(sv.end(), 3, out2.begin() + 1, out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 1));
      BOOST_TEST(rb.second == out2.begin() + 1);
      BOOST_TEST_EQ(out2[0], 99);
      BOOST_TEST_EQ(out2[1], 2);
      BOOST_TEST_EQ(out2[2], 3);
   }
   //Bounded destination: count ends first
   {
      //A zero count writes nothing
      boost::container::vector<int> out2(3, 99);
      const bpair_t rb = segmented_copy_backward_n(sv.end(), 0, out2.begin(), out2.end());
      BOOST_TEST(rb.first == sv.end());
      BOOST_TEST(rb.second == out2.end());
      BOOST_TEST_EQ(out2[0], 99);
      BOOST_TEST_EQ(out2[1], 99);
      BOOST_TEST_EQ(out2[2], 99);
   }
}

void test_copy_backward_n_non_segmented()
{
   boost::container::vector<int> in;
   in.push_back(1);
   in.push_back(2);
   in.push_back(3);

   boost::container::vector<int> out(4, 0);
   BOOST_TEST(segmented_copy_backward_n(in.end(), 2, out.end()) == out.begin() + 2);

   BOOST_TEST_EQ(out[0], 0);
   BOOST_TEST_EQ(out[1], 0);
   BOOST_TEST_EQ(out[2], 2);
   BOOST_TEST_EQ(out[3], 3);
   typedef std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> bpair_t;
   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(4, 0);
      const bpair_t rb = segmented_copy_backward_n(in.end(), 2, out2.begin() + 3, out2.end());
      BOOST_TEST(rb.first == in.begin() + 2);
      BOOST_TEST(rb.second == out2.begin() + 3);
      BOOST_TEST_EQ(out2[2], 0);
      BOOST_TEST_EQ(out2[3], 3);
   }
   //Bounded destination: count ends first
   {
      boost::container::vector<int> out2(4, 0);
      const bpair_t rb = segmented_copy_backward_n(in.end(), 2, out2.begin(), out2.end());
      BOOST_TEST(rb.first == in.begin() + 1);
      BOOST_TEST(rb.second == out2.begin() + 2);
      BOOST_TEST_EQ(out2[1], 0);
      BOOST_TEST_EQ(out2[2], 2);
      BOOST_TEST_EQ(out2[3], 3);
   }
}

void test_copy_backward_n_seg2()
{
   test_detail::seg2_vector<int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_range(a1, a1 + 3);
   sv2.add_flat_segment_range(a2, a2 + 2);
   sv2.add_flat_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(9, 0);
   boost::container::vector<int>::iterator result = segmented_copy_backward_n(sv2.end(), 9, out.end());

   BOOST_TEST(result == out.begin());
   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], i + 1);
   typedef std::pair<test_detail::seg2_vector<int>::iterator, boost::container::vector<int>::iterator> bpair_t;
   //Bounded destination: the destination ends first
   {
      //Stops inside the first source segment
      boost::container::vector<int> out2(9, 0);
      const bpair_t rb = segmented_copy_backward_n(sv2.end(), 9, out2.begin() + 2, out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv2, 2));
      BOOST_TEST(rb.second == out2.begin() + 2);
      for(int i = 2; i < 9; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i + 1);
      BOOST_TEST_EQ(out2[1], 0);
   }
   //Bounded destination: count ends first
   {
      boost::container::vector<int> out2(10, 0);
      const bpair_t rb = segmented_copy_backward_n(sv2.end(), 9, out2.begin(), out2.end());
      BOOST_TEST(rb.first == sv2.begin());
      BOOST_TEST(rb.second == out2.begin() + 1);
      for(int i = 1; i < 10; ++i)
         BOOST_TEST_EQ(out2[static_cast<std::size_t>(i)], i);
      BOOST_TEST_EQ(out2[0], 0);
   }
}

void test_copy_backward_n_segmented_output()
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
   iter_t result = segmented_copy_backward_n(sv.end(), 9, out.end());

   BOOST_TEST(result == out.begin());
   iter_t it = out.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);
   typedef std::pair<iter_t, iter_t> bpair_t;
   //Bounded destination: the destination ends first
   {
      //The bound is a segment boundary of the destination and the
      //copy stops inside the second source segment
      test_detail::seg_vector<int> out2;
      out2.add_segment(4, 0);
      out2.add_segment(3, 0);
      out2.add_segment(2, 0);
      const bpair_t rb = segmented_copy_backward_n(sv.end(), 9, test_detail::iter_at(out2, 4), out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 4));
      const int bexp[] = {0, 0, 0, 0, 5, 6, 7, 8, 9};
      iter_t br = out2.begin();
      for(std::size_t i = 0; i != 9; ++i, ++br)
         BOOST_TEST_EQ(*br, bexp[i]);
   }
   //Bounded destination: count ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(4, 0);
      out2.add_segment(3, 0);
      out2.add_segment(2, 0);
      out2.add_segment(2, 0);
      const bpair_t rb = segmented_copy_backward_n(sv.end(), 9, out2.begin(), out2.end());
      BOOST_TEST(rb.first == sv.begin());
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 2));
      const int bexp[] = {0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
      iter_t br = out2.begin();
      for(std::size_t i = 0; i != 11; ++i, ++br)
         BOOST_TEST_EQ(*br, bexp[i]);
   }
}

void test_copy_backward_n_seg_to_seg_misaligned()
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

   //The last 6 elements of the source, to the destination range that ends at its 8th element
   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_copy_backward_n(sv.end(), 6, test_detail::iter_at(out, 8));

   BOOST_TEST(result == test_detail::iter_at(out, 2));
   const int expected[] = {0, 0, 3, 4, 5, 6, 7, 8, 0};
   iter_t it = out.begin();
   for(std::size_t i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, expected[i]);
   typedef std::pair<iter_t, iter_t> bpair_t;
   //Bounded destination: the destination ends first
   {
      //Stops inside the first source segment
      test_detail::seg_vector<int> out2;
      out2.add_segment(2, 0);
      out2.add_segment(3, 0);
      out2.add_segment(4, 0);
      const bpair_t rb = segmented_copy_backward_n
         (sv.end(), 6, test_detail::iter_at(out2, 3), test_detail::iter_at(out2, 8));
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 3));
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 3));
      const int bexp[] = {0, 0, 0, 4, 5, 6, 7, 8, 0};
      iter_t br = out2.begin();
      for(std::size_t i = 0; i < 9; ++i, ++br)
         BOOST_TEST_EQ(*br, bexp[i]);
   }
   //Bounded destination: the destination ends at a segment boundary of the source
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(2, 0);
      out2.add_segment(3, 0);
      out2.add_segment(4, 0);
      const bpair_t rb = segmented_copy_backward_n
         (sv.end(), 6, test_detail::iter_at(out2, 5), test_detail::iter_at(out2, 8));
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 5));
      const int bexp[] = {0, 0, 0, 0, 0, 6, 7, 8, 0};
      iter_t br = out2.begin();
      for(std::size_t i = 0; i < 9; ++i, ++br)
         BOOST_TEST_EQ(*br, bexp[i]);
   }
   //Bounded destination: count ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(2, 0);
      out2.add_segment(3, 0);
      out2.add_segment(4, 0);
      const bpair_t rb = segmented_copy_backward_n
         (sv.end(), 6, out2.begin(), test_detail::iter_at(out2, 8));
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 2));
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 2));
      const int bexp[] = {0, 0, 3, 4, 5, 6, 7, 8, 0};
      iter_t br = out2.begin();
      for(std::size_t i = 0; i < 9; ++i, ++br)
         BOOST_TEST_EQ(*br, bexp[i]);
   }
}

void test_copy_backward_n_single_segment_interior()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy_backward_n(test_detail::iter_at(sv, 5), 4, out.end());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 2u);
   BOOST_TEST_EQ(out[0], 0);
   BOOST_TEST_EQ(out[1], 0);
   BOOST_TEST_EQ(out[2], 2);
   BOOST_TEST_EQ(out[3], 3);
   BOOST_TEST_EQ(out[4], 4);
   BOOST_TEST_EQ(out[5], 5);
   typedef std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> bpair_t;
   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(6, 0);
      const bpair_t rb = segmented_copy_backward_n(test_detail::iter_at(sv, 5), 4, out2.begin() + 4, out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 3));
      BOOST_TEST(rb.second == out2.begin() + 4);
      const int bexp[] = {0, 0, 0, 0, 4, 5};
      for(std::size_t i = 0; i != 6; ++i)
         BOOST_TEST_EQ(out2[i], bexp[i]);
   }
   //Bounded destination: count ends first
   {
      boost::container::vector<int> out2(6, 0);
      const bpair_t rb = segmented_copy_backward_n(test_detail::iter_at(sv, 5), 4, out2.begin(), out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 1));
      BOOST_TEST(rb.second == out2.begin() + 2);
      const int bexp[] = {0, 0, 2, 3, 4, 5};
      for(std::size_t i = 0; i != 6; ++i)
         BOOST_TEST_EQ(out2[i], bexp[i]);
   }
}

void test_copy_backward_n_single_segment_bidir_cat()
{
   test_detail::seg_vector<int, std::bidirectional_iterator_tag> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_copy_backward_n(test_detail::iter_at(sv, 5), 4, out.end());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 2u);
   BOOST_TEST_EQ(out[0], 0);
   BOOST_TEST_EQ(out[1], 0);
   BOOST_TEST_EQ(out[2], 2);
   BOOST_TEST_EQ(out[3], 3);
   BOOST_TEST_EQ(out[4], 4);
   BOOST_TEST_EQ(out[5], 5);
   typedef std::pair<test_detail::seg_vector<int, std::bidirectional_iterator_tag>::iterator
                    , boost::container::vector<int>::iterator> bpair_t;
   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(6, 0);
      const bpair_t rb = segmented_copy_backward_n(test_detail::iter_at(sv, 5), 4, out2.begin() + 4, out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 3));
      BOOST_TEST(rb.second == out2.begin() + 4);
      const int bexp[] = {0, 0, 0, 0, 4, 5};
      for(std::size_t i = 0; i != 6; ++i)
         BOOST_TEST_EQ(out2[i], bexp[i]);
   }
   //Bounded destination: count ends first
   {
      boost::container::vector<int> out2(6, 0);
      const bpair_t rb = segmented_copy_backward_n(test_detail::iter_at(sv, 5), 4, out2.begin(), out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 1));
      BOOST_TEST(rb.second == out2.begin() + 2);
      const int bexp[] = {0, 0, 2, 3, 4, 5};
      for(std::size_t i = 0; i != 6; ++i)
         BOOST_TEST_EQ(out2[i], bexp[i]);
   }
}

//deque iterators: overlapping shifts across block ends
void test_copy_backward_n_deque()
{
   for(std::size_t off = 0; off < 40; off += 13) {
      for(std::size_t shift = 1; shift < 700; shift = shift * 3 + 1) {
         for(std::size_t n = 1; n < 3000; n = n * 2 + 1) {
            deque<int> d;
            for(std::size_t i = 0; i != off + n + shift; ++i)
               d.push_back(int(i));
            deque<int>::iterator last = d.begin() + std::ptrdiff_t(off + n);
            deque<int>::iterator r = segmented_copy_backward_n(last, n, last + std::ptrdiff_t(shift));
            BOOST_TEST(r == d.begin() + std::ptrdiff_t(off + shift));
            for(std::size_t i = 0; i != d.size(); ++i) {
               const int expected = (i >= off + shift && i < off + n + shift) ? int(i - shift) : int(i);
               if(d[i] != expected) { BOOST_TEST_EQ(d[i], expected); break; }
            }
         }
      }
   }
   typedef std::pair<deque<int>::iterator, deque<int>::iterator> bpair_t;
   //Bounded destination: the destination ends first
   {
      //The source [600, 1500) goes to [700, 1600)
      deque<int> d;
      for(std::size_t i = 0; i != 2000u; ++i)
         d.push_back(int(i));
      deque<int> out2(2000u, -1);
      const bpair_t rb = segmented_copy_backward_n(d.begin() + 1500, 1200, out2.begin() + 700, out2.begin() + 1600);
      BOOST_TEST(rb.first == d.begin() + 600);
      BOOST_TEST(rb.second == out2.begin() + 700);
      for(std::size_t i = 0; i != out2.size(); ++i) {
         const int bexp = (i >= 700u && i < 1600u) ? int(i - 100u) : -1;
         if(out2[i] != bexp) { BOOST_TEST_EQ(out2[i], bexp); break; }
      }
   }
   //Bounded destination: count ends first
   {
      //The source [300, 1500) goes to [400, 1600)
      deque<int> d;
      for(std::size_t i = 0; i != 2000u; ++i)
         d.push_back(int(i));
      deque<int> out2(2000u, -1);
      const bpair_t rb = segmented_copy_backward_n(d.begin() + 1500, 1200, out2.begin() + 100, out2.begin() + 1600);
      BOOST_TEST(rb.first == d.begin() + 300);
      BOOST_TEST(rb.second == out2.begin() + 400);
      for(std::size_t i = 0; i != out2.size(); ++i) {
         const int bexp = (i >= 400u && i < 1600u) ? int(i - 100u) : -1;
         if(out2[i] != bexp) { BOOST_TEST_EQ(out2[i], bexp); break; }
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
// segmented_copy_backward_n takes no begin bound, so the count is a third
// axis: the matrix is run for a count equal to the source length, a count
// that stops short of it and a zero count.  The copied elements are the last
// count elements of the logical source range and they go to the end of the
// logical destination range.  The reference answer is flatten_n_ints over
// the logical source range.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range
const int shape_fill   = -1;     // every destination slot before the call

const int shape_src_vals[] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};
const int shape_dst_vals[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

struct copy_backward_n_shape_check
{
   std::size_t cnt;

   //Calls the _source variant and checks the returned source position
   bool source_result;

   copy_backward_n_shape_check(std::size_t c, bool s) : cnt(c), source_result(s) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CDst::iterator dst_iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);
      const std::size_t off     = n_dst - cnt;
      const std::size_t src_off = n_src - cnt;

      if(source_result) {
         const typename CSrc::iterator rs = segmented_copy_backward_n_source
            (test_detail::iter_at(src, n_src), static_cast<std::ptrdiff_t>(cnt), test_detail::iter_at(dst, n_dst));
         BOOST_TEST(rs == test_detail::iter_at(src, src_off));
      }
      else {
         const dst_iter_t r = segmented_copy_backward_n
            (test_detail::iter_at(src, n_src), static_cast<std::ptrdiff_t>(cnt), test_detail::iter_at(dst, n_dst));
         BOOST_TEST(r == test_detail::iter_at(dst, off));
      }
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < off ? shape_fill : ref[src_off + (i - off)]);

      // The source is read-only, so it has to come back unchanged.
      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

//Calls the bounded overload with a destination that can be shorter than the
//count, then copies the rest from the returned source position to a new
//destination
struct copy_backward_n_bounded_shape_check
{
   std::size_t cnt;

   explicit copy_backward_n_bounded_shape_check(std::size_t c) : cnt(c) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CSrc::iterator src_iter_t;
      typedef typename CDst::iterator dst_iter_t;
      const std::size_t m   = cnt < n_dst ? cnt : n_dst;
      const std::size_t off = n_dst - m;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      const std::pair<src_iter_t, dst_iter_t> rb = segmented_copy_backward_n
         (test_detail::iter_at(src, n_src), static_cast<std::ptrdiff_t>(cnt), dst.begin(), test_detail::iter_at(dst, n_dst));
      BOOST_TEST(rb.first == test_detail::iter_at(src, n_src - m));
      BOOST_TEST(rb.second == test_detail::iter_at(dst, off));
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < off ? shape_fill : ref[n_src - m + (i - off)]);

      //The rest of the count, to a new destination with a guard element at its beginning
      const std::size_t rest = cnt - m;
      boost::container::vector<int> out2(rest + 1u, 0);
      const std::pair<src_iter_t, boost::container::vector<int>::iterator> br = segmented_copy_backward_n
         (rb.first, static_cast<std::ptrdiff_t>(rest), out2.begin(), out2.end());
      BOOST_TEST(br.first == test_detail::iter_at(src, n_src - cnt));
      BOOST_TEST(br.second == out2.begin() + 1);
      BOOST_TEST_EQ(out2[0], 0);
      for(std::size_t i = 0; i != rest; ++i)
         BOOST_TEST_EQ(out2[i + 1u], ref[n_src - cnt + i]);

      // The source is read-only, so it has to come back unchanged.
      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

void test_copy_backward_n_shape_matrix()
{
   static const std::size_t sizes[][2] =
      { {0, 0}, {1, 1}, {1, 3}, {2, 2}, {3, 3}, {3, 6}, {5, 5}, {6, 10} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      const std::size_t n_src = sizes[i][0];
      const std::size_t n_dst = sizes[i][1];
      // Whole range, a proper suffix of it and nothing at all.
      std::size_t counts[3];
      counts[0] = n_src;
      counts[1] = n_src/2u;
      counts[2] = 0u;
      //The last three passes call the _source variant
      for(std::size_t c = 0; c != 6u; ++c)
         test_detail::for_each_shape2_all_bidir_and_better<int, int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, copy_backward_n_shape_check(counts[c % 3u], c >= 3u));
      //Bounded destination: every destination size from 0 to the count + 2
      for(std::size_t c = 0; c != 3u; ++c) {
         for(std::size_t bn_dst = 0; bn_dst != counts[c] + 3u; ++bn_dst)
            test_detail::for_each_shape2_all_bidir_and_better<int, int>
               (shape_src_vals, n_src, shape_dst_vals, bn_dst,
                shape_filler, copy_backward_n_bounded_shape_check(counts[c]));
      }
   }
}

//A count that is not positive does nothing. An unsigned char count with
//segments longer than 255 elements: the segment length is not truncated to
//the count type.
void test_copy_backward_n_negative_and_narrow_count()
{
   {
      test_detail::seg_vector<int> src;
      src.add_segment(3, 1);
      src.add_segment(4, 1);
      test_detail::seg_vector<int> dst;
      dst.add_segment(3, 0);
      dst.add_segment(4, 0);
      vector<int> v(7u, 0);
      BOOST_TEST(segmented_copy_backward_n(src.end(), -1, dst.end()) == dst.end());
      BOOST_TEST(segmented_copy_backward_n(src.end(), 0, dst.end()) == dst.end());
      BOOST_TEST(segmented_copy_backward_n(src.end(), -1, v.end()) == v.end());
      BOOST_TEST(segmented_copy_backward_n(v.end(), -1, dst.end()) == dst.end());
      vector<int> s(7u, 1);
      BOOST_TEST(segmented_copy_backward_n(s.end(), -1, v.end()) == v.end());
      BOOST_TEST(segmented_copy_backward_n_source(src.end(), -1, dst.end()) == src.end());
      BOOST_TEST(segmented_copy_backward_n_source(src.end(), 0, v.end()) == src.end());
      BOOST_TEST(segmented_copy_backward_n_source(s.end(), -1, dst.end()) == s.end());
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
      const vector<int>::iterator r = segmented_copy_backward_n(src.end(), static_cast<unsigned char>(100), out.end());
      BOOST_TEST(r == out.begin() + 500);
      BOOST_TEST(segmented_copy_backward_n_source(src.end(), static_cast<unsigned char>(100), out.end())
                 == test_detail::iter_at(src, 500));
      for(std::size_t i = 0; i != out.size(); ++i)
         BOOST_TEST(out[i] == (i >= 500u ? int(i + 1u) : 0));
      //Non-segmented source, segmented destination
      test_detail::seg_vector<int> sv;
      sv.add_segment(300, 0);
      sv.add_segment(300, 0);
      test_detail::seg_vector<int>::iterator dr = segmented_copy_backward_n(out.end(), static_cast<unsigned char>(100), sv.end());
      BOOST_TEST(dr == test_detail::iter_at(sv, 500));
      std::size_t i = 0;
      for(test_detail::seg_vector<int>::iterator it = sv.begin(); it != sv.end(); ++it, ++i)
         BOOST_TEST(*it == (i >= 500u ? int(i + 1u) : 0));
      BOOST_TEST(i == 600u);
   }
   typedef std::pair<test_detail::seg_vector<int>::iterator, vector<int>::iterator> bpair_t;
   //Bounded destination: the destination ends first
   {
      //An unsigned char count: the last 50 elements of the second source segment
      test_detail::seg_vector<int> src;
      src.add_segment(300, 0);
      src.add_segment(300, 0);
      int k = 0;
      for(test_detail::seg_vector<int>::iterator it = src.begin(); it != src.end(); ++it)
         *it = ++k;
      vector<int> out2(600u, 0);
      const bpair_t rb = segmented_copy_backward_n(src.end(), static_cast<unsigned char>(100), out2.begin() + 550, out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(src, 550));
      BOOST_TEST(rb.second == out2.begin() + 550);
      for(std::size_t i = 0; i != out2.size(); ++i)
         BOOST_TEST(out2[i] == (i >= 550u ? int(i + 1u) : 0));
   }
   //Bounded destination: count ends first
   {
      //A negative count does nothing. An unsigned char count of 200 with
      //segments of 300 elements
      test_detail::seg_vector<int> src;
      src.add_segment(300, 0);
      src.add_segment(300, 0);
      int k = 0;
      for(test_detail::seg_vector<int>::iterator it = src.begin(); it != src.end(); ++it)
         *it = ++k;
      vector<int> out2(600u, 0);
      const bpair_t rn = segmented_copy_backward_n(src.end(), -1, out2.begin(), out2.end());
      BOOST_TEST(rn.first == src.end());
      BOOST_TEST(rn.second == out2.end());
      BOOST_TEST(out2 == vector<int>(600u, 0));
      const bpair_t rb = segmented_copy_backward_n(src.end(), static_cast<unsigned char>(200), out2.begin(), out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(src, 400));
      BOOST_TEST(rb.second == out2.begin() + 400);
      for(std::size_t i = 0; i != out2.size(); ++i)
         BOOST_TEST(out2[i] == (i >= 400u ? int(i + 1u) : 0));
   }
}

int main()
{
   test_copy_backward_n_full();
   test_copy_backward_n_partial();
   test_copy_backward_n_zero();
   test_copy_backward_n_non_segmented();
   test_copy_backward_n_seg2();
   test_copy_backward_n_segmented_output();
   test_copy_backward_n_seg_to_seg_misaligned();
   test_copy_backward_n_single_segment_interior();
   test_copy_backward_n_single_segment_bidir_cat();
   test_copy_backward_n_deque();
   test_copy_backward_n_shape_matrix();
   test_copy_backward_n_negative_and_narrow_count();
   return boost::report_errors();
}
