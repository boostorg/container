//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_move_backward_n.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <boost/container/deque.hpp>

using namespace boost::container;
using test_detail::movable_int;

void test_move_backward_n_seg_to_flat()
{
   test_detail::seg_vector<movable_int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_from_ints(a1, a1 + 3);
   sv.add_segment_from_ints(a2, a2 + 2);
   sv.add_segment_from_ints(a3, a3 + 4);

   boost::container::vector<movable_int> out(10);
   boost::container::vector<movable_int>::iterator r = segmented_move_backward_n(sv.end(), 9, out.end());

   BOOST_TEST(r == out.begin() + 1);
   BOOST_TEST_EQ(out[0].value(), 0);
   for(int i = 1; i < 10; ++i)
      BOOST_TEST_EQ(out[std::size_t(i)].value(), i);
   for(test_detail::seg_vector<movable_int>::iterator it = sv.begin(); it != sv.end(); ++it)
      BOOST_TEST_EQ(it->value(), -1);
}

void test_move_backward_n_flat_to_seg()
{
   boost::container::vector<movable_int> in;
   for(int i = 0; i < 9; ++i)
      in.push_back(movable_int(i + 1));

   test_detail::seg_vector<movable_int> out;
   const int zeros[4] = {0, 0, 0, 0};
   out.add_segment_from_ints(zeros, zeros + 4);
   out.add_segment_from_ints(zeros, zeros + 3);
   out.add_segment_from_ints(zeros, zeros + 2);

   //The last 7 elements
   test_detail::seg_vector<movable_int>::iterator r = segmented_move_backward_n(in.end(), 7, out.end());
   BOOST_TEST(r == test_detail::iter_at(out, 2));
   const int expected_out[] = {0, 0, 3, 4, 5, 6, 7, 8, 9};
   test_detail::seg_vector<movable_int>::iterator it = out.begin();
   for(std::size_t i = 0; i != 9; ++i, ++it)
      BOOST_TEST_EQ(it->value(), expected_out[i]);
   for(std::size_t j = 0; j != in.size(); ++j)
      BOOST_TEST_EQ(in[j].value(), j < 2u ? int(j + 1u) : -1);
}

//Shift right inside one segmented range: the ranges overlap and the
//segments end at different positions on both sides
void test_move_backward_n_seg_overlap()
{
   const std::size_t sizes[] = {3, 5, 2, 6, 1};
   for(std::size_t shift = 1; shift != 6; ++shift) {
      test_detail::seg_vector<int> sv;
      int v = 0;
      for(std::size_t s = 0; s != 5; ++s) {
         boost::container::vector<int> seg;
         for(std::size_t j = 0; j != sizes[s]; ++j)
            seg.push_back(v++);
         sv.add_segment_range(seg.begin(), seg.end());
      }
      //17 elements: move [1, 1 + 10) to [1 + shift, 11 + shift)
      test_detail::seg_vector<int>::iterator last = test_detail::iter_at(sv, 11);
      test_detail::seg_vector<int>::iterator r =
         segmented_move_backward_n(last, 10, test_detail::iter_at(sv, 11 + shift));
      BOOST_TEST(r == test_detail::iter_at(sv, 1 + shift));

      int i = 0;
      for(test_detail::seg_vector<int>::iterator it = sv.begin(); it != sv.end(); ++it, ++i) {
         const std::size_t ui = std::size_t(i);
         const int expected = (ui >= 1 + shift && ui < 11 + shift) ? int(ui - shift) : i;
         BOOST_TEST_EQ(*it, expected);
      }
      BOOST_TEST_EQ(i, 17);
   }
}

void test_move_backward_n_single_segment_bidir_cat()
{
   test_detail::seg_vector<movable_int, std::bidirectional_iterator_tag> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_from_ints(a, a + 6);

   boost::container::vector<movable_int> out(6);
   boost::container::vector<movable_int>::iterator result =
      segmented_move_backward_n(test_detail::iter_at(sv, 5), 4, out.end());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 2u);
   const int expected_out[] = {0, 0, 2, 3, 4, 5};
   for(std::size_t i = 0; i != 6; ++i)
      BOOST_TEST_EQ(out[i].value(), expected_out[i]);
   const int expected_src[] = {1, -1, -1, -1, -1, 6};
   for(std::size_t i = 0; i != 6; ++i)
      BOOST_TEST_EQ(test_detail::iter_at(sv, i)->value(), expected_src[i]);
}

void test_move_backward_n_zero()
{
   boost::container::vector<int> in(3, 1), out(3, 99);
   BOOST_TEST(segmented_move_backward_n(in.end(), 0, out.end()) == out.end());
   BOOST_TEST_EQ(out[2], 99);
}

//deque iterators: overlapping shifts across block ends
void test_move_backward_n_deque()
{
   for(std::size_t off = 0; off < 40; off += 13) {
      for(std::size_t shift = 1; shift < 700; shift = shift * 3 + 1) {
         for(std::size_t n = 1; n < 3000; n = n * 2 + 1) {
            deque<int> d;
            for(std::size_t i = 0; i != off + n + shift; ++i)
               d.push_back(int(i));
            deque<int>::iterator last = d.begin() + std::ptrdiff_t(off + n);
            deque<int>::iterator r = segmented_move_backward_n(last, n, last + std::ptrdiff_t(shift));
            BOOST_TEST(r == d.begin() + std::ptrdiff_t(off + shift));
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
// vary independently.  It runs for int (the elements are moved with memmove
// when the iterators are contiguous) and for movable_int (a moved element
// holds -1).
//
// segmented_move_backward_n takes no begin bound, so the count is a third
// axis: the matrix is run for a count equal to the source length, a count
// that stops short of it and a zero count.  The moved elements are the last
// count elements of the logical source range and they go to the end of the
// logical destination range.  The reference answer is flatten_n_ints over
// the logical source range.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range
const int shape_fill   = -1;     // every destination slot before the call

const int shape_src_vals[] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};
const int shape_dst_vals[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

struct move_backward_n_shape_check
{
   std::size_t cnt;
   //Value of a source element after the move: -1 for movable_int,
   //unchanged for int
   bool moved_from_is_minus_one;

   //Calls the _source variant and checks the returned source position
   bool source_result;

   move_backward_n_shape_check(std::size_t c, bool m, bool s)
      : cnt(c), moved_from_is_minus_one(m), source_result(s) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CDst::iterator dst_iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);
      const std::size_t off     = n_dst - cnt;
      const std::size_t src_off = n_src - cnt;

      if(source_result) {
         const typename CSrc::iterator rs = segmented_move_backward_n_source
            (test_detail::iter_at(src, n_src), static_cast<std::ptrdiff_t>(cnt), test_detail::iter_at(dst, n_dst));
         BOOST_TEST(rs == test_detail::iter_at(src, src_off));
      }
      else {
         const dst_iter_t r = segmented_move_backward_n
            (test_detail::iter_at(src, n_src), static_cast<std::ptrdiff_t>(cnt), test_detail::iter_at(dst, n_dst));
         BOOST_TEST(r == test_detail::iter_at(dst, off));
      }
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < off ? shape_fill : ref[src_off + (i - off)]);

      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], (moved_from_is_minus_one && i >= src_off) ? -1 : ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

void test_move_backward_n_shape_matrix()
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
      for(std::size_t c = 0; c != 6u; ++c) {
         test_detail::for_each_shape2_all_bidir_and_better<int, int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, move_backward_n_shape_check(counts[c % 3u], false, c >= 3u));
         test_detail::for_each_shape2_all_bidir_and_better<movable_int, movable_int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, move_backward_n_shape_check(counts[c % 3u], true, c >= 3u));
      }
   }
}

//A count that is not positive does nothing. An unsigned char count with
//segments longer than 255 elements: the segment length is not truncated to
//the count type.
void test_move_backward_n_negative_and_narrow_count()
{
   {
      test_detail::seg_vector<int> src;
      src.add_segment(3, 1);
      src.add_segment(4, 1);
      test_detail::seg_vector<int> dst;
      dst.add_segment(3, 0);
      dst.add_segment(4, 0);
      vector<int> v(7u, 0);
      BOOST_TEST(segmented_move_backward_n(src.end(), -1, dst.end()) == dst.end());
      BOOST_TEST(segmented_move_backward_n(src.end(), -1, v.end()) == v.end());
      BOOST_TEST(segmented_move_backward_n(v.end(), -1, dst.end()) == dst.end());
      for(test_detail::seg_vector<int>::iterator it = dst.begin(); it != dst.end(); ++it)
         BOOST_TEST(*it == 0);
      BOOST_TEST(v == vector<int>(7u, 0));
   }
   {
      test_detail::seg_vector<int> src;
      src.add_segment(300, 0);
      src.add_segment(300, 0);
      int k = 0;
      for(test_detail::seg_vector<int>::iterator it = src.begin(); it != src.end(); ++it)
         *it = ++k;
      vector<int> out(600u, 0);
      const vector<int>::iterator r = segmented_move_backward_n(src.end(), static_cast<unsigned char>(100), out.end());
      BOOST_TEST(r == out.begin() + 500);
      for(std::size_t i = 0; i != out.size(); ++i)
         BOOST_TEST(out[i] == (i >= 500u ? int(i + 1u) : 0));
   }
}

int main()
{
   test_move_backward_n_seg_to_flat();
   test_move_backward_n_flat_to_seg();
   test_move_backward_n_seg_overlap();
   test_move_backward_n_single_segment_bidir_cat();
   test_move_backward_n_zero();
   test_move_backward_n_deque();
   test_move_backward_n_shape_matrix();
   test_move_backward_n_negative_and_narrow_count();
   return boost::report_errors();
}
