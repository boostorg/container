//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_move_backward.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <boost/container/deque.hpp>

using namespace boost::container;
using test_detail::movable_int;

void test_move_backward_seg_to_flat()
{
   test_detail::seg_vector<movable_int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_from_ints(a1, a1 + 3);
   sv.add_segment_from_ints(a2, a2 + 2);
   sv.add_segment_from_ints(a3, a3 + 4);

   boost::container::vector<movable_int> out(10);
   boost::container::vector<movable_int>::iterator r = segmented_move_backward(sv.begin(), sv.end(), out.end());

   BOOST_TEST(r == out.begin() + 1);
   BOOST_TEST_EQ(out[0].value(), 0);
   for(int i = 1; i < 10; ++i)
      BOOST_TEST_EQ(out[std::size_t(i)].value(), i);
   for(test_detail::seg_vector<movable_int>::iterator it = sv.begin(); it != sv.end(); ++it)
      BOOST_TEST_EQ(it->value(), -1);

   typedef test_detail::seg_vector<movable_int>::iterator sv_iter_t;
   typedef boost::container::vector<movable_int>::iterator out_iter_t;
   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<movable_int> sv2;
      sv2.add_segment_from_ints(a1, a1 + 3);
      sv2.add_segment_from_ints(a2, a2 + 2);
      sv2.add_segment_from_ints(a3, a3 + 4);
      boost::container::vector<movable_int> out2(9);
      const std::pair<sv_iter_t, out_iter_t> rb =
         segmented_move_backward(sv2.begin(), sv2.end(), out2.begin() + 4, out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv2, 4));
      BOOST_TEST(rb.second == out2.begin() + 4);
      const int bexp[] = {0, 0, 0, 0, 5, 6, 7, 8, 9};
      for(std::size_t i = 0; i != 9; ++i)
         BOOST_TEST_EQ(out2[i].value(), bexp[i]);
      const int bsrc[] = {1, 2, 3, 4, -1, -1, -1, -1, -1};
      const boost::container::vector<int> got = test_detail::flatten_all_ints(sv2);
      BOOST_TEST_EQ(got.size(), 9u);
      for(std::size_t i = 0; i != 9; ++i)
         BOOST_TEST_EQ(got[i], bsrc[i]);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<movable_int> sv2;
      sv2.add_segment_from_ints(a1, a1 + 3);
      sv2.add_segment_from_ints(a2, a2 + 2);
      sv2.add_segment_from_ints(a3, a3 + 4);
      boost::container::vector<movable_int> out2(11);
      const std::pair<sv_iter_t, out_iter_t> rb =
         segmented_move_backward(sv2.begin(), sv2.end(), out2.begin(), out2.end());
      BOOST_TEST(rb.first == sv2.begin());
      BOOST_TEST(rb.second == out2.begin() + 2);
      const int bexp[] = {0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
      for(std::size_t i = 0; i != 11; ++i)
         BOOST_TEST_EQ(out2[i].value(), bexp[i]);
      for(sv_iter_t it = sv2.begin(); it != sv2.end(); ++it)
         BOOST_TEST_EQ(it->value(), -1);
   }
}

void test_move_backward_flat_to_seg()
{
   boost::container::vector<movable_int> in;
   for(int i = 0; i < 9; ++i)
      in.push_back(movable_int(i + 1));

   test_detail::seg_vector<movable_int> out;
   const int zeros[4] = {0, 0, 0, 0};
   out.add_segment_from_ints(zeros, zeros + 4);
   out.add_segment_from_ints(zeros, zeros + 3);
   out.add_segment_from_ints(zeros, zeros + 2);

   test_detail::seg_vector<movable_int>::iterator r = segmented_move_backward(in.begin(), in.end(), out.end());
   BOOST_TEST(r == out.begin());
   int i = 1;
   for(test_detail::seg_vector<movable_int>::iterator it = out.begin(); it != out.end(); ++it, ++i)
      BOOST_TEST_EQ(it->value(), i);
   for(std::size_t j = 0; j != in.size(); ++j)
      BOOST_TEST_EQ(in[j].value(), -1);

   typedef boost::container::vector<movable_int>::iterator in_iter_t;
   typedef test_detail::seg_vector<movable_int>::iterator out_iter_t;
   //Bounded destination: the destination ends first
   {
      boost::container::vector<movable_int> in2;
      for(int k = 0; k < 9; ++k)
         in2.push_back(movable_int(k + 1));
      test_detail::seg_vector<movable_int> out2;
      out2.add_segment_from_ints(zeros, zeros + 4);
      out2.add_segment_from_ints(zeros, zeros + 3);
      out2.add_segment_from_ints(zeros, zeros + 2);
      const std::pair<in_iter_t, out_iter_t> rb = segmented_move_backward
         (in2.begin(), in2.end(), test_detail::iter_at(out2, 4), out2.end());
      BOOST_TEST(rb.first == in2.begin() + 4);
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 4));
      const int bexp[] = {0, 0, 0, 0, 5, 6, 7, 8, 9};
      const boost::container::vector<int> got = test_detail::flatten_all_ints(out2);
      BOOST_TEST_EQ(got.size(), 9u);
      for(std::size_t k = 0; k != 9; ++k)
         BOOST_TEST_EQ(got[k], bexp[k]);
      const int bsrc[] = {1, 2, 3, 4, -1, -1, -1, -1, -1};
      for(std::size_t k = 0; k != 9; ++k)
         BOOST_TEST_EQ(in2[k].value(), bsrc[k]);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<movable_int> in2;
      for(int k = 0; k < 9; ++k)
         in2.push_back(movable_int(k + 1));
      test_detail::seg_vector<movable_int> out2;
      out2.add_segment_from_ints(zeros, zeros + 4);
      out2.add_segment_from_ints(zeros, zeros + 4);
      out2.add_segment_from_ints(zeros, zeros + 3);
      const std::pair<in_iter_t, out_iter_t> rb =
         segmented_move_backward(in2.begin(), in2.end(), out2.begin(), out2.end());
      BOOST_TEST(rb.first == in2.begin());
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 2));
      const int bexp[] = {0, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
      const boost::container::vector<int> got = test_detail::flatten_all_ints(out2);
      BOOST_TEST_EQ(got.size(), 11u);
      for(std::size_t k = 0; k != 11; ++k)
         BOOST_TEST_EQ(got[k], bexp[k]);
      for(std::size_t k = 0; k != 9; ++k)
         BOOST_TEST_EQ(in2[k].value(), -1);
   }
}

void test_move_backward_seg2()
{
   test_detail::seg2_vector<movable_int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_from_ints(a1, a1 + 3);
   sv2.add_flat_segment_from_ints(a2, a2 + 2);
   sv2.add_flat_segment_from_ints(a3, a3 + 4);

   boost::container::vector<movable_int> out(9);
   boost::container::vector<movable_int>::iterator r = segmented_move_backward(sv2.begin(), sv2.end(), out.end());

   BOOST_TEST(r == out.begin());
   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(out[std::size_t(i)].value(), i + 1);
   for(test_detail::seg2_vector<movable_int>::iterator it = sv2.begin(); it != sv2.end(); ++it)
      BOOST_TEST_EQ(it->value(), -1);

   typedef test_detail::seg2_vector<movable_int>::iterator sv_iter_t;
   typedef boost::container::vector<movable_int>::iterator out_iter_t;
   //Bounded destination: the destination ends first, at a segment boundary of the source
   {
      test_detail::seg2_vector<movable_int> s2;
      s2.add_flat_segment_from_ints(a1, a1 + 3);
      s2.add_flat_segment_from_ints(a2, a2 + 2);
      s2.add_flat_segment_from_ints(a3, a3 + 4);
      boost::container::vector<movable_int> out2(9);
      const std::pair<sv_iter_t, out_iter_t> rb =
         segmented_move_backward(s2.begin(), s2.end(), out2.begin() + 3, out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(s2, 3));
      BOOST_TEST(rb.second == out2.begin() + 3);
      const int bexp[] = {0, 0, 0, 4, 5, 6, 7, 8, 9};
      for(std::size_t i = 0; i != 9; ++i)
         BOOST_TEST_EQ(out2[i].value(), bexp[i]);
      const int bsrc[] = {1, 2, 3, -1, -1, -1, -1, -1, -1};
      const boost::container::vector<int> got = test_detail::flatten_all_ints(s2);
      BOOST_TEST_EQ(got.size(), 9u);
      for(std::size_t i = 0; i != 9; ++i)
         BOOST_TEST_EQ(got[i], bsrc[i]);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg2_vector<movable_int> s2;
      s2.add_flat_segment_from_ints(a1, a1 + 3);
      s2.add_flat_segment_from_ints(a2, a2 + 2);
      s2.add_flat_segment_from_ints(a3, a3 + 4);
      boost::container::vector<movable_int> out2(10);
      const std::pair<sv_iter_t, out_iter_t> rb =
         segmented_move_backward(s2.begin(), s2.end(), out2.begin(), out2.end());
      BOOST_TEST(rb.first == s2.begin());
      BOOST_TEST(rb.second == out2.begin() + 1);
      const int bexp[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
      for(std::size_t i = 0; i != 10; ++i)
         BOOST_TEST_EQ(out2[i].value(), bexp[i]);
      for(sv_iter_t it = s2.begin(); it != s2.end(); ++it)
         BOOST_TEST_EQ(it->value(), -1);
   }
}

void test_move_backward_seg_to_seg_misaligned()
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
   iter_t result = segmented_move_backward(sv.begin(), sv.end(), out.end());

   BOOST_TEST(result == test_detail::iter_at(out, 1));
   iter_t it = out.begin();
   BOOST_TEST_EQ(*it, 0); ++it;
   for(int i = 0; i < 8; ++i, ++it)
      BOOST_TEST_EQ(*it, i + 1);

   //A moved int keeps its value, so sv can be the source again
   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(2, 0);
      out2.add_segment(3, 0);
      out2.add_segment(4, 0);
      const std::pair<iter_t, iter_t> rb =
         segmented_move_backward(sv.begin(), sv.end(), test_detail::iter_at(out2, 4), out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 3));
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 4));
      const int bexp[] = {0, 0, 0, 0, 4, 5, 6, 7, 8};
      const boost::container::vector<int> got = test_detail::flatten_all_ints(out2);
      BOOST_TEST_EQ(got.size(), 9u);
      for(std::size_t i = 0; i != 9; ++i)
         BOOST_TEST_EQ(got[i], bexp[i]);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(3, 0);
      out2.add_segment(3, 0);
      out2.add_segment(4, 0);
      const std::pair<iter_t, iter_t> rb =
         segmented_move_backward(sv.begin(), sv.end(), out2.begin(), out2.end());
      BOOST_TEST(rb.first == sv.begin());
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 2));
      const int bexp[] = {0, 0, 1, 2, 3, 4, 5, 6, 7, 8};
      const boost::container::vector<int> got = test_detail::flatten_all_ints(out2);
      BOOST_TEST_EQ(got.size(), 10u);
      for(std::size_t i = 0; i != 10; ++i)
         BOOST_TEST_EQ(got[i], bexp[i]);
   }
}

void test_move_backward_single_segment_bidir_cat()
{
   test_detail::seg_vector<movable_int, std::bidirectional_iterator_tag> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_from_ints(a, a + 6);

   boost::container::vector<movable_int> out(6);
   boost::container::vector<movable_int>::iterator result =
      segmented_move_backward(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out.end());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 2u);
   const int expected_out[] = {0, 0, 2, 3, 4, 5};
   for(std::size_t i = 0; i != 6; ++i)
      BOOST_TEST_EQ(out[i].value(), expected_out[i]);
   const int expected_src[] = {1, -1, -1, -1, -1, 6};
   for(std::size_t i = 0; i != 6; ++i)
      BOOST_TEST_EQ(test_detail::iter_at(sv, i)->value(), expected_src[i]);

   typedef test_detail::seg_vector<movable_int, std::bidirectional_iterator_tag> sv_t;
   typedef sv_t::iterator sv_iter_t;
   typedef boost::container::vector<movable_int>::iterator out_iter_t;
   //Bounded destination: the destination ends first
   {
      sv_t sv2;
      sv2.add_segment_from_ints(a, a + 6);
      boost::container::vector<movable_int> out2(6);
      const std::pair<sv_iter_t, out_iter_t> rb = segmented_move_backward
         (test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 5), out2.begin() + 3, out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv2, 2));
      BOOST_TEST(rb.second == out2.begin() + 3);
      const int bexp[] = {0, 0, 0, 3, 4, 5};
      for(std::size_t i = 0; i != 6; ++i)
         BOOST_TEST_EQ(out2[i].value(), bexp[i]);
      const int bsrc[] = {1, 2, -1, -1, -1, 6};
      for(std::size_t i = 0; i != 6; ++i)
         BOOST_TEST_EQ(test_detail::iter_at(sv2, i)->value(), bsrc[i]);
   }
   //Bounded destination: the source ends first
   {
      sv_t sv2;
      sv2.add_segment_from_ints(a, a + 6);
      boost::container::vector<movable_int> out2(7);
      const std::pair<sv_iter_t, out_iter_t> rb = segmented_move_backward
         (test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 5), out2.begin(), out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sv2, 1));
      BOOST_TEST(rb.second == out2.begin() + 3);
      const int bexp[] = {0, 0, 0, 2, 3, 4, 5};
      for(std::size_t i = 0; i != 7; ++i)
         BOOST_TEST_EQ(out2[i].value(), bexp[i]);
      const int bsrc[] = {1, -1, -1, -1, -1, 6};
      for(std::size_t i = 0; i != 6; ++i)
         BOOST_TEST_EQ(test_detail::iter_at(sv2, i)->value(), bsrc[i]);
   }
}

void test_move_backward_empty()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3};
   sv.add_segment_range(a, a + 3);
   boost::container::vector<int> out(3, 99);
   test_detail::seg_vector<int>::iterator mid = test_detail::iter_at(sv, 1);
   BOOST_TEST(segmented_move_backward(mid, mid, out.end()) == out.end());
   BOOST_TEST(segmented_move_backward(out.begin(), out.begin(), out.end()) == out.end());
   BOOST_TEST_EQ(out[2], 99);

   typedef test_detail::seg_vector<int>::iterator sv_iter_t;
   typedef boost::container::vector<int>::iterator out_iter_t;
   //Bounded destination: the destination ends first
   {
      boost::container::vector<int> out2(3, 99);
      const std::pair<sv_iter_t, out_iter_t> rb =
         segmented_move_backward(sv.begin(), sv.end(), out2.begin() + 1, out2.begin() + 1);
      BOOST_TEST(rb.first == sv.end());
      BOOST_TEST(rb.second == out2.begin() + 1);
      for(std::size_t i = 0; i != 3; ++i)
         BOOST_TEST_EQ(out2[i], 99);
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<int> out2(3, 99);
      const std::pair<sv_iter_t, out_iter_t> rb =
         segmented_move_backward(mid, mid, out2.begin(), out2.end());
      BOOST_TEST(rb.first == mid);
      BOOST_TEST(rb.second == out2.end());
      for(std::size_t i = 0; i != 3; ++i)
         BOOST_TEST_EQ(out2[i], 99);
   }
}

//The destination range overlaps the end of the source range
void test_move_backward_overlap()
{
   test_detail::seg_vector<movable_int> sv;
   int a1[] = {1, 2, 3, 4};
   int a2[] = {5, 6, 7};
   int a3[] = {8, 9, 10};
   sv.add_segment_from_ints(a1, a1 + 4);
   sv.add_segment_from_ints(a2, a2 + 3);
   sv.add_segment_from_ints(a3, a3 + 3);

   typedef test_detail::seg_vector<movable_int>::iterator iter_t;
   iter_t result = segmented_move_backward
      (test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 7), test_detail::iter_at(sv, 9));

   BOOST_TEST(result == test_detail::iter_at(sv, 3));
   //Positions 1 and 2 are moved and not written again
   const int expected[] = {1, -1, -1, 2, 3, 4, 5, 6, 7, 10};
   iter_t it = sv.begin();
   for(std::size_t i = 0; i < 10; ++i, ++it)
      BOOST_TEST_EQ(it->value(), expected[i]);

   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<movable_int> sv2;
      sv2.add_segment_from_ints(a1, a1 + 4);
      sv2.add_segment_from_ints(a2, a2 + 3);
      sv2.add_segment_from_ints(a3, a3 + 3);
      const std::pair<iter_t, iter_t> rb = segmented_move_backward
         ( test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 7)
         , test_detail::iter_at(sv2, 5), test_detail::iter_at(sv2, 9));
      BOOST_TEST(rb.first == test_detail::iter_at(sv2, 3));
      BOOST_TEST(rb.second == test_detail::iter_at(sv2, 5));
      //Positions 3 and 4 are moved and not written again
      const int bexp[] = {1, 2, 3, -1, -1, 4, 5, 6, 7, 10};
      const boost::container::vector<int> got = test_detail::flatten_all_ints(sv2);
      BOOST_TEST_EQ(got.size(), 10u);
      for(std::size_t i = 0; i != 10; ++i)
         BOOST_TEST_EQ(got[i], bexp[i]);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<movable_int> sv2;
      sv2.add_segment_from_ints(a1, a1 + 4);
      sv2.add_segment_from_ints(a2, a2 + 3);
      sv2.add_segment_from_ints(a3, a3 + 3);
      const std::pair<iter_t, iter_t> rb = segmented_move_backward
         ( test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 7)
         , test_detail::iter_at(sv2, 2), test_detail::iter_at(sv2, 9));
      BOOST_TEST(rb.first == test_detail::iter_at(sv2, 1));
      BOOST_TEST(rb.second == test_detail::iter_at(sv2, 3));
      const int bexp[] = {1, -1, -1, 2, 3, 4, 5, 6, 7, 10};
      const boost::container::vector<int> got = test_detail::flatten_all_ints(sv2);
      BOOST_TEST_EQ(got.size(), 10u);
      for(std::size_t i = 0; i != 10; ++i)
         BOOST_TEST_EQ(got[i], bexp[i]);
   }
}

//deque iterators: overlapping shifts across block ends
void test_move_backward_deque()
{
   for(std::size_t off = 0; off < 40; off += 13) {
      for(std::size_t shift = 1; shift < 700; shift = shift * 3 + 1) {
         for(std::size_t n = 1; n < 3000; n = n * 2 + 1) {
            deque<int> d;
            for(std::size_t i = 0; i != off + n + shift; ++i)
               d.push_back(int(i));
            deque<int>::iterator first = d.begin() + std::ptrdiff_t(off);
            deque<int>::iterator last  = first + std::ptrdiff_t(n);
            deque<int>::iterator r = segmented_move_backward(first, last, last + std::ptrdiff_t(shift));
            BOOST_TEST(r == first + std::ptrdiff_t(shift));
            for(std::size_t i = 0; i != d.size(); ++i) {
               const int expected = (i >= off + shift && i < off + n + shift) ? int(i - shift) : int(i);
               if(d[i] != expected) { BOOST_TEST_EQ(d[i], expected); break; }
            }
         }
      }
   }

   typedef deque<int>::iterator dq_iter_t;
   //Bounded destination: the destination ends first
   {
      deque<int> d;
      for(std::size_t i = 0; i != 1000; ++i)
         d.push_back(int(i));
      //[10, 400) to [600, 900): the last 300 source elements
      const std::pair<dq_iter_t, dq_iter_t> rb = segmented_move_backward
         (d.begin() + 10, d.begin() + 400, d.begin() + 600, d.begin() + 900);
      BOOST_TEST(rb.first == d.begin() + 100);
      BOOST_TEST(rb.second == d.begin() + 600);
      for(std::size_t i = 0; i != d.size(); ++i) {
         const int bexp = (i >= 600 && i < 900) ? int(i - 500) : int(i);
         if(d[i] != bexp) { BOOST_TEST_EQ(d[i], bexp); break; }
      }
   }
   //Bounded destination: the source ends first
   {
      deque<int> d;
      for(std::size_t i = 0; i != 1000; ++i)
         d.push_back(int(i));
      //[10, 400) to [500, 1000): the 390 source elements end at 1000
      const std::pair<dq_iter_t, dq_iter_t> rb = segmented_move_backward
         (d.begin() + 10, d.begin() + 400, d.begin() + 500, d.end());
      BOOST_TEST(rb.first == d.begin() + 10);
      BOOST_TEST(rb.second == d.begin() + 610);
      for(std::size_t i = 0; i != d.size(); ++i) {
         const int bexp = (i >= 610) ? int(i - 600) : int(i);
         if(d[i] != bexp) { BOOST_TEST_EQ(d[i], bexp); break; }
      }
   }
}

//////////////////////////////////////////////////////////////////////////////
// Shape matrix.
//
// for_each_shape2_all_bidir_and_better walks the branch specs of the source
// range against the ones of the destination range, so the two segmentations
// vary independently.  It runs for int (the elements are moved with memmove
// when the iterators are contiguous) and for movable_int (a moved element
// holds -1).
//
// The moved range ends at the end of the logical destination range, so the
// destination slots before it keep shape_fill.  The reference answer is
// flatten_n_ints over the logical source range.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range
const int shape_fill   = -1;     // every destination slot before the call

const int shape_src_vals[] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};
const int shape_dst_vals[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

struct move_backward_shape_check
{
   //Value of a source element after the move: -1 for movable_int,
   //unchanged for int
   bool moved_from_is_minus_one;

   explicit move_backward_shape_check(bool m) : moved_from_is_minus_one(m) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CDst::iterator dst_iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);
      const std::size_t off = n_dst - n_src;

      const dst_iter_t r = segmented_move_backward
         (src.begin(), test_detail::iter_at(src, n_src), test_detail::iter_at(dst, n_dst));

      BOOST_TEST(r == test_detail::iter_at(dst, off));
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < off ? shape_fill : ref[i - off]);

      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], moved_from_is_minus_one ? -1 : ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

//Bounded destination: min(n_src, n_dst) elements are moved to the end of
//the destination.  A second call from the returned source position moves
//the rest to a new vector that starts with a guard element.
struct move_backward_bounded_shape_check
{
   //Value of a source element after the move: -1 for movable_int,
   //unchanged for int
   bool moved_from_is_minus_one;

   explicit move_backward_bounded_shape_check(bool m) : moved_from_is_minus_one(m) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CSrc::iterator src_iter_t;
      typedef typename CDst::iterator dst_iter_t;
      typedef typename std::iterator_traits<src_iter_t>::value_type value_t;
      typedef boost::container::vector<value_t> out_t;
      typedef typename out_t::iterator out_iter_t;

      const std::size_t m = n_src < n_dst ? n_src : n_dst;
      const std::size_t s_off = n_src - m;
      const std::size_t d_off = n_dst - m;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      const std::pair<src_iter_t, dst_iter_t> rb = segmented_move_backward
         (src.begin(), test_detail::iter_at(src, n_src), dst.begin(), test_detail::iter_at(dst, n_dst));
      BOOST_TEST(rb.first == test_detail::iter_at(src, s_off));
      BOOST_TEST(rb.second == test_detail::iter_at(dst, d_off));
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < d_off ? shape_fill : ref[s_off + (i - d_off)]);

      //Only the moved part of the source is moved from
      const boost::container::vector<int> src_mid = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_mid[i], (i >= s_off && moved_from_is_minus_one) ? -1 : ref[i]);

      //The rest of the source, to a new destination after a guard element
      out_t out2;
      out2.push_back(value_t(shape_filler));
      for(std::size_t i = 0; i != s_off; ++i)
         out2.push_back(value_t(shape_fill));
      const std::pair<src_iter_t, out_iter_t> br =
         segmented_move_backward(src.begin(), rb.first, out2.begin() + 1, out2.end());
      BOOST_TEST(br.first == src.begin());
      BOOST_TEST(br.second == out2.begin() + 1);
      const boost::container::vector<int> got2 = test_detail::flatten_ints(out2.begin(), out2.end());
      BOOST_TEST_EQ(got2.size(), s_off + 1u);
      BOOST_TEST_EQ(got2[0], shape_filler);
      for(std::size_t i = 0; i != s_off; ++i)
         BOOST_TEST_EQ(got2[i + 1u], ref[i]);
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));

      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], moved_from_is_minus_one ? -1 : ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

void test_move_backward_shape_matrix()
{
   static const std::size_t sizes[][2] =
      { {0, 0}, {1, 1}, {1, 3}, {2, 2}, {3, 3}, {3, 6}, {5, 5}, {6, 10} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      test_detail::for_each_shape2_all_bidir_and_better<int, int>
         (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
          shape_filler, move_backward_shape_check(false));
      test_detail::for_each_shape2_all_bidir_and_better<movable_int, movable_int>
         (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
          shape_filler, move_backward_shape_check(true));
   }

   //Bounded destination: every destination size from 0 to the source size + 2
   static const std::size_t bsrc_sizes[] = { 0, 1, 2, 3, 5, 6 };

   for(std::size_t i = 0; i != sizeof(bsrc_sizes)/sizeof(bsrc_sizes[0]); ++i) {
      for(std::size_t n_dst = 0; n_dst <= bsrc_sizes[i] + 2u; ++n_dst) {
         test_detail::for_each_shape2_all_bidir_and_better<int, int>
            (shape_src_vals, bsrc_sizes[i], shape_dst_vals, n_dst,
             shape_filler, move_backward_bounded_shape_check(false));
         test_detail::for_each_shape2_all_bidir_and_better<movable_int, movable_int>
            (shape_src_vals, bsrc_sizes[i], shape_dst_vals, n_dst,
             shape_filler, move_backward_bounded_shape_check(true));
      }
   }
}

int main()
{
   test_move_backward_seg_to_flat();
   test_move_backward_flat_to_seg();
   test_move_backward_seg2();
   test_move_backward_seg_to_seg_misaligned();
   test_move_backward_single_segment_bidir_cat();
   test_move_backward_empty();
   test_move_backward_overlap();
   test_move_backward_deque();
   test_move_backward_shape_matrix();
   return boost::report_errors();
}
