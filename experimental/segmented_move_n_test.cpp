//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_move_n.hpp>
#include <boost/container/experimental/segmented_copy_n.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <boost/container/deque.hpp>
#include <boost/intrusive/detail/minimal_pair_header.hpp>

using namespace boost::container;
using test_detail::movable_int;

void test_move_n_seg_to_flat()
{
   test_detail::seg_vector<movable_int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_from_ints(a1, a1 + 3);
   sv.add_segment_from_ints(a2, a2 + 2);
   sv.add_segment_from_ints(a3, a3 + 4);

   boost::container::vector<movable_int> out(9);
   boost::container::vector<movable_int>::iterator r = segmented_move_n(sv.begin(), 9, out.begin());

   BOOST_TEST(r == out.end());
   for(int i = 0; i < 9; ++i)
      BOOST_TEST_EQ(out[std::size_t(i)].value(), i + 1);
   for(test_detail::seg_vector<movable_int>::iterator it = sv.begin(); it != sv.end(); ++it)
      BOOST_TEST_EQ(it->value(), -1);
   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<movable_int> sv2;
      sv2.add_segment_from_ints(a1, a1 + 3);
      sv2.add_segment_from_ints(a2, a2 + 2);
      sv2.add_segment_from_ints(a3, a3 + 4);
      boost::container::vector<movable_int> out2(9);
      const std::pair<test_detail::seg_vector<movable_int>::iterator, boost::container::vector<movable_int>::iterator> r2 =
         segmented_move_n(sv2.begin(), 9, out2.begin(), out2.begin() + 4);
      BOOST_TEST(r2.first == test_detail::iter_at(sv2, 4));
      BOOST_TEST(r2.second == out2.begin() + 4);
      for(int i = 0; i < 4; ++i)
         BOOST_TEST_EQ(out2[std::size_t(i)].value(), i + 1);
      int i = 0;
      for(test_detail::seg_vector<movable_int>::iterator it = sv2.begin(); it != sv2.end(); ++it, ++i)
         BOOST_TEST_EQ(it->value(), i < 4 ? -1 : i + 1);
   }
   //Bounded destination: the count ends first
   {
      test_detail::seg_vector<movable_int> sv2;
      sv2.add_segment_from_ints(a1, a1 + 3);
      sv2.add_segment_from_ints(a2, a2 + 2);
      sv2.add_segment_from_ints(a3, a3 + 4);
      boost::container::vector<movable_int> out2(11);
      const std::pair<test_detail::seg_vector<movable_int>::iterator, boost::container::vector<movable_int>::iterator> r2 =
         segmented_move_n(sv2.begin(), 9, out2.begin(), out2.end());
      BOOST_TEST(r2.first == sv2.end());
      BOOST_TEST(r2.second == out2.begin() + 9);
      for(int i = 0; i < 9; ++i)
         BOOST_TEST_EQ(out2[std::size_t(i)].value(), i + 1);
   }
}

void test_move_n_flat_to_seg()
{
   boost::container::vector<movable_int> in;
   for(int i = 0; i < 9; ++i)
      in.push_back(movable_int(i + 1));

   test_detail::seg_vector<movable_int> out;
   const int zeros[4] = {0, 0, 0, 0};
   out.add_segment_from_ints(zeros, zeros + 4);
   out.add_segment_from_ints(zeros, zeros + 3);
   out.add_segment_from_ints(zeros, zeros + 2);

   test_detail::seg_vector<movable_int>::iterator r = segmented_move_n(in.begin(), 9, out.begin());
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
      out2.add_segment_from_ints(zeros, zeros + 4);
      out2.add_segment_from_ints(zeros, zeros + 3);
      out2.add_segment_from_ints(zeros, zeros + 2);
      const std::pair<boost::container::vector<movable_int>::iterator, test_detail::seg_vector<movable_int>::iterator> r2 =
         segmented_move_n(in2.begin(), 9, out2.begin(), test_detail::iter_at(out2, 7));
      BOOST_TEST(r2.first == in2.begin() + 7);
      BOOST_TEST(r2.second == test_detail::iter_at(out2, 7));
      int k = 0;
      for(test_detail::seg_vector<movable_int>::iterator it = out2.begin(); it != out2.end(); ++it, ++k)
         BOOST_TEST_EQ(it->value(), k < 7 ? k + 1 : 0);
      for(std::size_t j = 0; j != in2.size(); ++j)
         BOOST_TEST_EQ(in2[j].value(), j < 7u ? -1 : int(j + 1u));
   }
}

//Source and destination segments end at different positions, and the ranges
//start and end inside segments
void test_move_n_seg_to_seg_misaligned()
{
   const std::size_t src_sizes[] = {5, 1, 7, 3};
   const std::size_t dst_sizes[] = {2, 6, 4, 4};
   test_detail::seg_vector<int> src, dst;
   int v = 1;
   for(std::size_t s = 0; s != 4; ++s) {
      boost::container::vector<int> seg;
      for(std::size_t j = 0; j != src_sizes[s]; ++j)
         seg.push_back(v++);
      src.add_segment_range(seg.begin(), seg.end());
      dst.add_segment(dst_sizes[s], 0);
   }
   //Total 16 elements on both sides: move 13 from src[1] to dst[2]
   test_detail::seg_vector<int>::iterator r =
      segmented_move_n(test_detail::iter_at(src, 1), 13, test_detail::iter_at(dst, 2));
   BOOST_TEST(r == test_detail::iter_at(dst, 15));

   int i = 0;
   for(test_detail::seg_vector<int>::iterator it = dst.begin(); it != dst.end(); ++it, ++i)
      BOOST_TEST_EQ(*it, (i >= 2 && i < 15) ? i : 0);
   BOOST_TEST_EQ(i, 16);
   //Bounded destination: the destination ends first
   {
      test_detail::seg_vector<int> dst2;
      for(std::size_t k = 0; k != 4; ++k)
         dst2.add_segment(dst_sizes[k], 0);
      const std::pair<test_detail::seg_vector<int>::iterator, test_detail::seg_vector<int>::iterator> r2 =
         segmented_move_n(test_detail::iter_at(src, 1), 13, test_detail::iter_at(dst2, 2), test_detail::iter_at(dst2, 10));
      BOOST_TEST(r2.first == test_detail::iter_at(src, 9));
      BOOST_TEST(r2.second == test_detail::iter_at(dst2, 10));
      int k = 0;
      for(test_detail::seg_vector<int>::iterator it = dst2.begin(); it != dst2.end(); ++it, ++k)
         BOOST_TEST_EQ(*it, (k >= 2 && k < 10) ? k : 0);
   }
}

void test_move_n_zero_and_negative()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3};
   sv.add_segment_range(a, a + 3);
   boost::container::vector<int> out(3, 99);
   BOOST_TEST(segmented_move_n(sv.begin(), 0, out.begin()) == out.begin());
   BOOST_TEST(segmented_move_n(sv.begin(), -2, out.begin()) == out.begin());
   BOOST_TEST_EQ(out[0], 99);
   //Bounded destination
   {
      typedef test_detail::seg_vector<int>::iterator iter_t;
      typedef boost::container::vector<int>::iterator viter_t;
      const std::pair<iter_t, viter_t> r1 = segmented_move_n(sv.begin(), 0, out.begin(), out.end());
      BOOST_TEST(r1.first == sv.begin());
      BOOST_TEST(r1.second == out.begin());
      const std::pair<iter_t, viter_t> r2 = segmented_move_n(sv.begin(), -2, out.begin(), out.end());
      BOOST_TEST(r2.first == sv.begin());
      BOOST_TEST(r2.second == out.begin());
      const std::pair<iter_t, viter_t> r3 = segmented_move_n(sv.begin(), 2, out.begin(), out.begin());
      BOOST_TEST(r3.first == sv.begin());
      BOOST_TEST(r3.second == out.begin());
      BOOST_TEST_EQ(out[0], 99);
   }
}

//deque iterators: the result at the end of a block is the start of the next block
void test_move_n_and_copy_n_deque()
{
   for(std::size_t off = 0; off < 40; off += 13) {
      for(std::size_t n = 0; n < 3000; n = n * 2 + 1) {
         deque<int> src, dst, exp;
         for(std::size_t i = 0; i != n + off; ++i)
            src.push_back(int(i));
         for(std::size_t i = 0; i != n + 2*off; ++i)
            dst.push_back(-1);
         exp = dst;
         for(std::size_t i = 0; i != n; ++i)
            exp[off*2 + i] = int(off + i);

         deque<int> dst2(dst);
         deque<int>::iterator r = segmented_move_n(src.begin() + std::ptrdiff_t(off), n, dst.begin() + std::ptrdiff_t(2*off));
         BOOST_TEST(r == dst.begin() + std::ptrdiff_t(2*off + n));
         BOOST_TEST(dst == exp);
         r = segmented_copy_n(src.cbegin() + std::ptrdiff_t(off), n, dst2.begin() + std::ptrdiff_t(2*off));
         BOOST_TEST(r == dst2.begin() + std::ptrdiff_t(2*off + n));
         BOOST_TEST(dst2 == exp);
         //deque to vector and back
         boost::container::vector<int> v(n + 1, -1);
         BOOST_TEST(segmented_copy_n(src.cbegin() + std::ptrdiff_t(off), n, v.begin()) == v.begin() + std::ptrdiff_t(n));
         BOOST_TEST(segmented_move_n(v.begin(), n, dst2.begin()) == dst2.begin() + std::ptrdiff_t(n));
         for(std::size_t i = 0; i != n; ++i)
            BOOST_TEST_EQ(dst2[i], int(off + i));
         //Bounded destination: the destination ends first (half of n)
         {
            const std::size_t h = n/2u;
            deque<int> dst3(n + 2*off, -1);
            const std::pair<deque<int>::const_iterator, deque<int>::iterator> r3 = segmented_copy_n
               ( src.cbegin() + std::ptrdiff_t(off), n
               , dst3.begin() + std::ptrdiff_t(2*off), dst3.begin() + std::ptrdiff_t(2*off + h));
            BOOST_TEST(r3.first == src.cbegin() + std::ptrdiff_t(off + h));
            BOOST_TEST(r3.second == dst3.begin() + std::ptrdiff_t(2*off + h));
            for(std::size_t i = 0; i != dst3.size(); ++i)
               BOOST_TEST_EQ(dst3[i], (i >= 2*off && i < 2*off + h) ? int(off + i - 2*off) : -1);
            const std::pair<deque<int>::iterator, deque<int>::iterator> r4 = segmented_move_n
               ( src.begin() + std::ptrdiff_t(off), n
               , dst3.begin() + std::ptrdiff_t(2*off), dst3.end());
            BOOST_TEST(r4.first == src.begin() + std::ptrdiff_t(off + n));
            BOOST_TEST(r4.second == dst3.begin() + std::ptrdiff_t(2*off + n));
            BOOST_TEST(dst3 == exp);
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
// segmented_move_n takes no end bound, so the count is a third axis: the
// matrix is run for a count equal to the source length, a count that stops
// short of it and a zero count.  The reference answer is flatten_n_ints over
// the logical source range.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range
const int shape_fill   = -1;     // every destination slot before the call

const int shape_src_vals[] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};
const int shape_dst_vals[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

struct move_n_shape_check
{
   std::size_t cnt;
   //Value of a source element after the move: -1 for movable_int,
   //unchanged for int
   bool moved_from_is_minus_one;

   //Calls the _source variant and checks the returned source position
   bool source_result;

   move_n_shape_check(std::size_t c, bool m, bool s)
      : cnt(c), moved_from_is_minus_one(m), source_result(s) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CDst::iterator dst_iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      if(source_result) {
         const typename CSrc::iterator rs = segmented_move_n_source
            (src.begin(), static_cast<std::ptrdiff_t>(cnt), dst.begin());
         BOOST_TEST(rs == test_detail::iter_at(src, cnt));
      }
      else {
         const dst_iter_t r = segmented_move_n
            (src.begin(), static_cast<std::ptrdiff_t>(cnt), dst.begin());
         BOOST_TEST(r == test_detail::iter_at(dst, cnt));
      }
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < cnt ? ref[i] : shape_fill);

      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], (moved_from_is_minus_one && i < cnt) ? -1 : ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

struct move_n_bounded_shape_check
{
   std::size_t cnt;
   //Value of a source element after the move: -1 for movable_int,
   //unchanged for int
   bool moved_from_is_minus_one;

   move_n_bounded_shape_check(std::size_t c, bool m)
      : cnt(c), moved_from_is_minus_one(m) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CSrc::iterator src_iter_t;
      typedef typename CDst::iterator dst_iter_t;
      const std::size_t m = cnt < n_dst ? cnt : n_dst;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      const std::pair<src_iter_t, dst_iter_t> r = segmented_move_n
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
         BOOST_TEST_EQ(src_after[i], (moved_from_is_minus_one && i < m) ? -1 : ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

void test_move_n_shape_matrix()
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
      for(std::size_t c = 0; c != 6u; ++c) {
         test_detail::for_each_shape2_all_fwd_and_better<int, int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, move_n_shape_check(counts[c % 3u], false, c >= 3u));
         test_detail::for_each_shape2_all_fwd_and_better<movable_int, movable_int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, move_n_shape_check(counts[c % 3u], true, c >= 3u));
      }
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
      for(std::size_t c = 0; c != 3u; ++c) {
         test_detail::for_each_shape2_all_fwd_and_better<int, int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, move_n_bounded_shape_check(counts[c], false));
         test_detail::for_each_shape2_all_fwd_and_better<movable_int, movable_int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, move_n_bounded_shape_check(counts[c], true));
      }
   }
}

int main()
{
   test_move_n_seg_to_flat();
   test_move_n_flat_to_seg();
   test_move_n_seg_to_seg_misaligned();
   test_move_n_zero_and_negative();
   test_move_n_and_copy_n_deque();
   test_move_n_shape_matrix();
   return boost::report_errors();
}
