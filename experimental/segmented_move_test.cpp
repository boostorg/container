//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_move.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <boost/container/deque.hpp>
#include <utility>

using namespace boost::container;
using test_detail::movable_int;

void test_move_seg_to_flat()
{
   test_detail::seg_vector<movable_int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_from_ints(a1, a1 + 3);
   sv.add_segment_from_ints(a2, a2 + 2);
   sv.add_segment_from_ints(a3, a3 + 4);

   boost::container::vector<movable_int> out(9);
   boost::container::vector<movable_int>::iterator r = segmented_move(sv.begin(), sv.end(), out.begin());

   BOOST_TEST(r == out.end());
   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(out[std::size_t(i)].value(), i + 1);
   for(test_detail::seg_vector<movable_int>::iterator it = sv.begin(); it != sv.end(); ++it)
      BOOST_TEST_EQ(it->value(), -1);

   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<movable_int> sb;
      sb.add_segment_from_ints(a1, a1 + 3);
      sb.add_segment_from_ints(a2, a2 + 2);
      sb.add_segment_from_ints(a3, a3 + 4);
      boost::container::vector<movable_int> out2(9);
      const std::pair<test_detail::seg_vector<movable_int>::iterator, boost::container::vector<movable_int>::iterator> rb =
         segmented_move(sb.begin(), sb.end(), out2.begin(), out2.begin() + 4);
      BOOST_TEST(rb.first == test_detail::iter_at(sb, 4));
      BOOST_TEST(rb.second == out2.begin() + 4);
      for(int k = 0; k < 4; ++k)
         BOOST_TEST_EQ(out2[std::size_t(k)].value(), k + 1);
      BOOST_TEST_EQ(out2[4].value(), 0);
      test_detail::seg_vector<movable_int>::iterator its = sb.begin();
      for(int k = 0; k < 9; ++k, ++its)
         BOOST_TEST_EQ(its->value(), k < 4 ? -1 : k + 1);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<movable_int> sb;
      sb.add_segment_from_ints(a1, a1 + 3);
      sb.add_segment_from_ints(a2, a2 + 2);
      sb.add_segment_from_ints(a3, a3 + 4);
      boost::container::vector<movable_int> out2(11);
      const std::pair<test_detail::seg_vector<movable_int>::iterator, boost::container::vector<movable_int>::iterator> rb =
         segmented_move(sb.begin(), sb.end(), out2.begin(), out2.end());
      BOOST_TEST(rb.first == sb.end());
      BOOST_TEST(rb.second == out2.begin() + 9);
      for(int k = 0; k < 9; ++k)
         BOOST_TEST_EQ(out2[std::size_t(k)].value(), k + 1);
      BOOST_TEST_EQ(out2[9].value(), 0);
      test_detail::seg_vector<movable_int>::iterator its = sb.begin();
      for(int k = 0; k < 9; ++k, ++its)
         BOOST_TEST_EQ(its->value(), -1);
   }
}

void test_move_flat_to_seg()
{
   boost::container::vector<movable_int> in;
   for(int i = 0; i < 9; ++i)
      in.push_back(movable_int(i + 1));

   test_detail::seg_vector<movable_int> out;
   const int zeros[4] = {0, 0, 0, 0};
   out.add_segment_from_ints(zeros, zeros + 4);
   out.add_segment_from_ints(zeros, zeros + 3);
   out.add_segment_from_ints(zeros, zeros + 2);

   test_detail::seg_vector<movable_int>::iterator r = segmented_move(in.begin(), in.end(), out.begin());
   BOOST_TEST(r == out.end());
   int i = 1;
   for(test_detail::seg_vector<movable_int>::iterator it = out.begin(); it != out.end(); ++it, ++i)
      BOOST_TEST_EQ(it->value(), i);
   for(std::size_t j = 0; j != in.size(); ++j)
      BOOST_TEST_EQ(in[j].value(), -1);

   //Bounded destination: the destination ends first
   {
      boost::container::vector<movable_int> in2;
      for(int k = 0; k < 9; ++k)
         in2.push_back(movable_int(k + 1));
      test_detail::seg_vector<movable_int> out2;
      const int zeros2[4] = {0, 0, 0, 0};
      out2.add_segment_from_ints(zeros2, zeros2 + 4);
      out2.add_segment_from_ints(zeros2, zeros2 + 3);
      out2.add_segment_from_ints(zeros2, zeros2 + 2);
      const std::pair<boost::container::vector<movable_int>::iterator, test_detail::seg_vector<movable_int>::iterator> rb =
         segmented_move(in2.begin(), in2.end(), out2.begin(), test_detail::iter_at(out2, 5));
      BOOST_TEST(rb.first == in2.begin() + 5);
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 5));
      test_detail::seg_vector<movable_int>::iterator it2 = out2.begin();
      for(int k = 0; k < 5; ++k, ++it2)
         BOOST_TEST_EQ(it2->value(), k + 1);
      BOOST_TEST_EQ(it2->value(), 0);
      for(std::size_t j = 0; j != in2.size(); ++j)
         BOOST_TEST_EQ(in2[j].value(), j < 5u ? -1 : int(j + 1));
   }
   //Bounded destination: the source ends first
   {
      boost::container::vector<movable_int> in2;
      for(int k = 0; k < 9; ++k)
         in2.push_back(movable_int(k + 1));
      test_detail::seg_vector<movable_int> out2;
      const int zeros2[4] = {0, 0, 0, 0};
      out2.add_segment_from_ints(zeros2, zeros2 + 4);
      out2.add_segment_from_ints(zeros2, zeros2 + 3);
      out2.add_segment_from_ints(zeros2, zeros2 + 4);
      const std::pair<boost::container::vector<movable_int>::iterator, test_detail::seg_vector<movable_int>::iterator> rb =
         segmented_move(in2.begin(), in2.end(), out2.begin(), out2.end());
      BOOST_TEST(rb.first == in2.end());
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 9));
      test_detail::seg_vector<movable_int>::iterator it2 = out2.begin();
      for(int k = 0; k < 9; ++k, ++it2)
         BOOST_TEST_EQ(it2->value(), k + 1);
      BOOST_TEST_EQ(it2->value(), 0);
      for(std::size_t j = 0; j != in2.size(); ++j)
         BOOST_TEST_EQ(in2[j].value(), -1);
   }
}

void test_move_seg2()
{
   test_detail::seg2_vector<movable_int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_from_ints(a1, a1 + 3);
   sv2.add_flat_segment_from_ints(a2, a2 + 2);
   sv2.add_flat_segment_from_ints(a3, a3 + 4);

   boost::container::vector<movable_int> out(9);
   boost::container::vector<movable_int>::iterator r = segmented_move(sv2.begin(), sv2.end(), out.begin());

   BOOST_TEST(r == out.end());
   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(out[std::size_t(i)].value(), i + 1);
   for(test_detail::seg2_vector<movable_int>::iterator it = sv2.begin(); it != sv2.end(); ++it)
      BOOST_TEST_EQ(it->value(), -1);

   //Bounded destination: the destination ends first
   {
      test_detail::seg2_vector<movable_int> sb;
      sb.add_flat_segment_from_ints(a1, a1 + 3);
      sb.add_flat_segment_from_ints(a2, a2 + 2);
      sb.add_flat_segment_from_ints(a3, a3 + 4);
      boost::container::vector<movable_int> out2(9);
      const std::pair<test_detail::seg2_vector<movable_int>::iterator, boost::container::vector<movable_int>::iterator> rb =
         segmented_move(sb.begin(), sb.end(), out2.begin(), out2.begin() + 4);
      BOOST_TEST(rb.first == test_detail::iter_at(sb, 4));
      BOOST_TEST(rb.second == out2.begin() + 4);
      for(int k = 0; k < 4; ++k)
         BOOST_TEST_EQ(out2[std::size_t(k)].value(), k + 1);
      BOOST_TEST_EQ(out2[4].value(), 0);
      test_detail::seg2_vector<movable_int>::iterator its = sb.begin();
      for(int k = 0; k < 9; ++k, ++its)
         BOOST_TEST_EQ(its->value(), k < 4 ? -1 : k + 1);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg2_vector<movable_int> sb;
      sb.add_flat_segment_from_ints(a1, a1 + 3);
      sb.add_flat_segment_from_ints(a2, a2 + 2);
      sb.add_flat_segment_from_ints(a3, a3 + 4);
      boost::container::vector<movable_int> out2(11);
      const std::pair<test_detail::seg2_vector<movable_int>::iterator, boost::container::vector<movable_int>::iterator> rb =
         segmented_move(sb.begin(), sb.end(), out2.begin(), out2.end());
      BOOST_TEST(rb.first == sb.end());
      BOOST_TEST(rb.second == out2.begin() + 9);
      for(int k = 0; k < 9; ++k)
         BOOST_TEST_EQ(out2[std::size_t(k)].value(), k + 1);
      BOOST_TEST_EQ(out2[9].value(), 0);
      test_detail::seg2_vector<movable_int>::iterator its = sb.begin();
      for(int k = 0; k < 9; ++k, ++its)
         BOOST_TEST_EQ(its->value(), -1);
   }
}

void test_move_seg_to_seg_misaligned()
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
   iter_t result = segmented_move(sv.begin(), sv.end(), out.begin());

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
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> rb =
         segmented_move(sv.begin(), sv.end(), out2.begin(), test_detail::iter_at(out2, 4));
      BOOST_TEST(rb.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 4));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int k = 0; k < 4; ++k, ++it2)
         BOOST_TEST_EQ(*it2, k + 1);
      BOOST_TEST_EQ(*it2, 0);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<int> out2;
      out2.add_segment(2, 0);
      out2.add_segment(3, 0);
      out2.add_segment(5, 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> rb =
         segmented_move(sv.begin(), sv.end(), out2.begin(), out2.end());
      BOOST_TEST(rb.first == sv.end());
      BOOST_TEST(rb.second == test_detail::iter_at(out2, 8));
      test_detail::seg_vector<int>::iterator it2 = out2.begin();
      for(int k = 0; k < 8; ++k, ++it2)
         BOOST_TEST_EQ(*it2, k + 1);
      BOOST_TEST_EQ(*it2, 0);
   }
}

void test_move_single_segment_forward_cat()
{
   test_detail::seg_vector<movable_int, std::forward_iterator_tag> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_from_ints(a, a + 6);

   boost::container::vector<movable_int> out(6);
   boost::container::vector<movable_int>::iterator result =
      segmented_move(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out.begin());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 4u);
   const int expected_out[] = {2, 3, 4, 5, 0, 0};
   for(std::size_t i = 0; i != 6; ++i)
      BOOST_TEST_EQ(out[i].value(), expected_out[i]);
   const int expected_src[] = {1, -1, -1, -1, -1, 6};
   for(std::size_t i = 0; i != 6; ++i)
      BOOST_TEST_EQ(test_detail::iter_at(sv, i)->value(), expected_src[i]);

   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<movable_int, std::forward_iterator_tag> sb;
      sb.add_segment_from_ints(a, a + 6);
      boost::container::vector<movable_int> out2(6);
      const std::pair<test_detail::seg_vector<movable_int, std::forward_iterator_tag>::iterator, boost::container::vector<movable_int>::iterator> rb =
         segmented_move(test_detail::iter_at(sb, 1), test_detail::iter_at(sb, 5), out2.begin(), out2.begin() + 2);
      BOOST_TEST(rb.first == test_detail::iter_at(sb, 3));
      BOOST_TEST(rb.second == out2.begin() + 2);
      const int expected_out2[] = {2, 3, 0, 0, 0, 0};
      for(std::size_t k = 0; k != 6; ++k)
         BOOST_TEST_EQ(out2[k].value(), expected_out2[k]);
      const int expected_src2[] = {1, -1, -1, 4, 5, 6};
      for(std::size_t k = 0; k != 6; ++k)
         BOOST_TEST_EQ(test_detail::iter_at(sb, k)->value(), expected_src2[k]);
   }
   //Bounded destination: the source ends first
   {
      test_detail::seg_vector<movable_int, std::forward_iterator_tag> sb;
      sb.add_segment_from_ints(a, a + 6);
      boost::container::vector<movable_int> out2(6);
      const std::pair<test_detail::seg_vector<movable_int, std::forward_iterator_tag>::iterator, boost::container::vector<movable_int>::iterator> rb =
         segmented_move(test_detail::iter_at(sb, 1), test_detail::iter_at(sb, 5), out2.begin(), out2.end());
      BOOST_TEST(rb.first == test_detail::iter_at(sb, 5));
      BOOST_TEST(rb.second == out2.begin() + 4);
      const int expected_out2[] = {2, 3, 4, 5, 0, 0};
      for(std::size_t k = 0; k != 6; ++k)
         BOOST_TEST_EQ(out2[k].value(), expected_out2[k]);
      const int expected_src2[] = {1, -1, -1, -1, -1, 6};
      for(std::size_t k = 0; k != 6; ++k)
         BOOST_TEST_EQ(test_detail::iter_at(sb, k)->value(), expected_src2[k]);
   }
}

void test_move_empty()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3};
   sv.add_segment_range(a, a + 3);
   boost::container::vector<int> out(3, 99);
   test_detail::seg_vector<int>::iterator mid = test_detail::iter_at(sv, 1);
   BOOST_TEST(segmented_move(mid, mid, out.begin()) == out.begin());
   BOOST_TEST(segmented_move(out.end(), out.end(), out.begin()) == out.begin());
   BOOST_TEST_EQ(out[0], 99);

   //Bounded destination
   {
      const std::pair<test_detail::seg_vector<int>::iterator, boost::container::vector<int>::iterator> rb =
         segmented_move(mid, mid, out.begin(), out.end());
      BOOST_TEST(rb.first == mid);
      BOOST_TEST(rb.second == out.begin());
      const std::pair<boost::container::vector<int>::iterator, boost::container::vector<int>::iterator> r2 =
         segmented_move(out.end(), out.end(), out.begin(), out.end());
      BOOST_TEST(r2.first == out.end());
      BOOST_TEST(r2.second == out.begin());
      BOOST_TEST_EQ(out[0], 99);
   }
}

//The destination range overlaps the beginning of the source range
void test_move_overlap()
{
   test_detail::seg_vector<movable_int> sv;
   int a1[] = {1, 2, 3, 4};
   int a2[] = {5, 6, 7};
   int a3[] = {8, 9, 10};
   sv.add_segment_from_ints(a1, a1 + 4);
   sv.add_segment_from_ints(a2, a2 + 3);
   sv.add_segment_from_ints(a3, a3 + 3);

   typedef test_detail::seg_vector<movable_int>::iterator iter_t;
   iter_t result = segmented_move
      (test_detail::iter_at(sv, 3), test_detail::iter_at(sv, 9), test_detail::iter_at(sv, 1));

   BOOST_TEST(result == test_detail::iter_at(sv, 7));
   //Positions 7 and 8 are moved and not written again
   const int expected[] = {1, 4, 5, 6, 7, 8, 9, -1, -1, 10};
   iter_t it = sv.begin();
   for(std::size_t i = 0; i < 10; ++i, ++it)
      BOOST_TEST_EQ(it->value(), expected[i]);

   //Bounded destination: only 4 elements fit, positions 3 to 6 are moved to
   //positions 1 to 4
   {
      test_detail::seg_vector<movable_int> sb;
      sb.add_segment_from_ints(a1, a1 + 4);
      sb.add_segment_from_ints(a2, a2 + 3);
      sb.add_segment_from_ints(a3, a3 + 3);
      const std::pair<iter_t, iter_t> rb = segmented_move
         ( test_detail::iter_at(sb, 3), test_detail::iter_at(sb, 9)
         , test_detail::iter_at(sb, 1), test_detail::iter_at(sb, 5));
      BOOST_TEST(rb.first == test_detail::iter_at(sb, 7));
      BOOST_TEST(rb.second == test_detail::iter_at(sb, 5));
      const int expected2[] = {1, 4, 5, 6, 7, -1, -1, 8, 9, 10};
      iter_t it2 = sb.begin();
      for(std::size_t k = 0; k < 10; ++k, ++it2)
         BOOST_TEST_EQ(it2->value(), expected2[k]);
   }
}

//deque iterators: overlapping shifts across block ends
void test_move_deque()
{
   for(std::size_t off = 0; off < 40; off += 13) {
      for(std::size_t shift = 1; shift < 700; shift = shift * 3 + 1) {
         for(std::size_t n = 1; n < 3000; n = n * 2 + 1) {
            deque<int> d;
            for(std::size_t i = 0; i != off + n + shift; ++i)
               d.push_back(int(i));
            deque<int>::iterator first = d.begin() + std::ptrdiff_t(off + shift);
            deque<int>::iterator r = segmented_move(first, first + std::ptrdiff_t(n), first - std::ptrdiff_t(shift));
            BOOST_TEST(r == d.begin() + std::ptrdiff_t(off + n));
            for(std::size_t i = 0; i != d.size(); ++i) {
               const int expected = (i >= off && i < off + n) ? int(i + shift) : int(i);
               if(d[i] != expected) { BOOST_TEST_EQ(d[i], expected); break; }
            }

            //Bounded destination: only half of the elements fit
            const std::size_t b = n/2u;
            deque<int> e;
            for(std::size_t i = 0; i != off + n + shift; ++i)
               e.push_back(int(i));
            deque<int>::iterator efirst = e.begin() + std::ptrdiff_t(off + shift);
            deque<int>::iterator edst = efirst - std::ptrdiff_t(shift);
            const std::pair<deque<int>::iterator, deque<int>::iterator> rb =
               segmented_move(efirst, efirst + std::ptrdiff_t(n), edst, edst + std::ptrdiff_t(b));
            BOOST_TEST(rb.first == efirst + std::ptrdiff_t(b));
            BOOST_TEST(rb.second == e.begin() + std::ptrdiff_t(off + b));
            for(std::size_t i = 0; i != e.size(); ++i) {
               const int expected = (i >= off && i < off + b) ? int(i + shift) : int(i);
               if(e[i] != expected) { BOOST_TEST_EQ(e[i], expected); break; }
            }
         }
      }
   }
}

//////////////////////////////////////////////////////////////////////////////
// Shape matrix.
//
// for_each_shape2_all_fwd_and_better walks the branch specs of the source
// range against the ones of the destination range, so the two segmentations
// vary independently.  It runs for int (the elements are moved with memmove
// when the iterators are contiguous) and for movable_int (a moved element
// holds -1).
//
// The reference answer is flatten_n_ints over the logical source range.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range
const int shape_fill   = -1;     // every destination slot before the call

const int shape_src_vals[] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};
const int shape_dst_vals[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

struct move_shape_check
{
   //Value of a source element after the move: -1 for movable_int,
   //unchanged for int
   bool moved_from_is_minus_one;

   explicit move_shape_check(bool m) : moved_from_is_minus_one(m) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CDst::iterator dst_iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      const dst_iter_t r =
         segmented_move(src.begin(), test_detail::iter_at(src, n_src), dst.begin());

      BOOST_TEST(r == test_detail::iter_at(dst, n_src));
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < n_src ? ref[i] : shape_fill);

      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], moved_from_is_minus_one ? -1 : ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

//Bounded destination: min(n_src, n_dst) elements are moved
struct move_bounded_shape_check
{
   bool moved_from_is_minus_one;

   explicit move_bounded_shape_check(bool m) : moved_from_is_minus_one(m) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CSrc::iterator src_iter_t;
      typedef typename CDst::iterator dst_iter_t;
      const std::size_t m = n_src < n_dst ? n_src : n_dst;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      const std::pair<src_iter_t, dst_iter_t> r = segmented_move
         (src.begin(), test_detail::iter_at(src, n_src), dst.begin(), test_detail::iter_at(dst, n_dst));

      BOOST_TEST(r.first == test_detail::iter_at(src, m));
      BOOST_TEST(r.second == test_detail::iter_at(dst, m));
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < m ? ref[i] : shape_fill);

      //Only the first m source elements are moved from
      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], (moved_from_is_minus_one && i < m) ? -1 : ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

void test_move_shape_matrix()
{
   //The sizes with n_dst < n_src are used only with a bounded destination
   static const std::size_t sizes[][2] =
      { {0, 0}, {0, 3}, {3, 0}, {1, 1}, {1, 3}, {3, 1}, {2, 2}, {3, 3}, {3, 6}
      , {6, 2}, {5, 5}, {6, 10}, {10, 6}, {9, 9} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      if(sizes[i][1] >= sizes[i][0]) {
         test_detail::for_each_shape2_all_fwd_and_better<int, int>
            (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
             shape_filler, move_shape_check(false));
         test_detail::for_each_shape2_all_fwd_and_better<movable_int, movable_int>
            (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
             shape_filler, move_shape_check(true));
      }
      test_detail::for_each_shape2_all_fwd_and_better<int, int>
         (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
          shape_filler, move_bounded_shape_check(false));
      test_detail::for_each_shape2_all_fwd_and_better<movable_int, movable_int>
         (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
          shape_filler, move_bounded_shape_check(true));
   }
}

int main()
{
   test_move_seg_to_flat();
   test_move_flat_to_seg();
   test_move_seg2();
   test_move_seg_to_seg_misaligned();
   test_move_single_segment_forward_cat();
   test_move_empty();
   test_move_overlap();
   test_move_deque();
   test_move_shape_matrix();
   return boost::report_errors();
}
