//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_uninitialized_move_n.hpp>
#include <boost/container/experimental/segmented_destroy_n.hpp>
#include <boost/container/allocator_traits.hpp>
#include <boost/container/new_allocator.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include "segmented_alloc_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <boost/container/deque.hpp>

using namespace boost::container;
using test_detail::tracked;
using test_detail::tracked_cnt;
using test_detail::movable_int;

typedef new_allocator<tracked>               tracked_alloc_t;
typedef allocator_traits<tracked_alloc_t>    tracked_traits_t;
typedef test_detail::seg_vector<tracked>     tracked_segv;

//Segments of 4, 4 and 2 elements with values 1..10
static void fill_src(tracked_segv &src)
{
   const std::size_t sizes[] = {4, 4, 2};
   int v = 1;
   for(std::size_t s = 0; s != 3; ++s) {
      boost::container::vector<tracked> seg;
      for(std::size_t j = 0; j != sizes[s]; ++j)
         seg.push_back(tracked(v++));
      src.add_segment_range(seg.begin(), seg.end());
   }
}

//Segments of 2, 5 and 3 elements
static void fill_dst(tracked_segv &dst)
{
   dst.add_segment(2, tracked(0));
   dst.add_segment(5, tracked(0));
   dst.add_segment(3, tracked(0));
}

void test_uninitialized_move_n_seg_to_seg()
{
   tracked_segv src, dst;
   fill_src(src);
   fill_dst(dst);
   tracked_alloc_t a;
   const int live0 = tracked_cnt().live;
   segmented_destroy_n<tracked_traits_t>(a, dst.begin(), 10);
   BOOST_TEST_EQ(tracked_cnt().live, live0 - 10);

   tracked_segv::iterator r = segmented_uninitialized_move_n<tracked_traits_t>(a, src.begin(), 10, dst.begin());
   BOOST_TEST(r == dst.end());
   BOOST_TEST_EQ(tracked_cnt().live, live0);
   int i = 1;
   for(tracked_segv::iterator it = dst.begin(); it != dst.end(); ++it, ++i)
      BOOST_TEST_EQ(it->value(), i);
   for(tracked_segv::iterator it = src.begin(); it != src.end(); ++it)
      BOOST_TEST_EQ(it->value(), -1);

   //Bounded destination: the destination ends first
   {
      tracked_segv src2;
      fill_src(src2);
      const int blive0 = tracked_cnt().live;
      segmented_destroy_n<tracked_traits_t>(a, dst.begin(), 10);
      const std::pair<tracked_segv::iterator, tracked_segv::iterator> rb = segmented_uninitialized_move_n<tracked_traits_t>
         (a, src2.begin(), 10, dst.begin(), test_detail::iter_at(dst, 6));
      BOOST_TEST(rb.first == test_detail::iter_at(src2, 6));
      BOOST_TEST(rb.second == test_detail::iter_at(dst, 6));
      BOOST_TEST_EQ(tracked_cnt().live, blive0 - 4);
      int j = 1;
      for(tracked_segv::iterator it = dst.begin(); it != rb.second; ++it, ++j)
         BOOST_TEST_EQ(it->value(), j);
      BOOST_TEST_EQ(j, 7);
      const int bexp[] = {-1, -1, -1, -1, -1, -1, 7, 8, 9, 10};
      j = 0;
      for(tracked_segv::iterator it = src2.begin(); it != src2.end(); ++it, ++j)
         BOOST_TEST_EQ(it->value(), bexp[j]);

      //A second call constructs the remaining elements
      const std::pair<tracked_segv::iterator, tracked_segv::iterator> br = segmented_uninitialized_move_n<tracked_traits_t>
         (a, rb.first, 4, rb.second, dst.end());
      BOOST_TEST(br.first == src2.end());
      BOOST_TEST(br.second == dst.end());
      BOOST_TEST_EQ(tracked_cnt().live, blive0);
      j = 1;
      for(tracked_segv::iterator it = dst.begin(); it != dst.end(); ++it, ++j)
         BOOST_TEST_EQ(it->value(), j);
      for(tracked_segv::iterator it = src2.begin(); it != src2.end(); ++it)
         BOOST_TEST_EQ(it->value(), -1);
   }
   //Bounded destination: count ends first
   {
      tracked_segv src2;
      fill_src(src2);
      const int blive0 = tracked_cnt().live;
      segmented_destroy_n<tracked_traits_t>(a, dst.begin(), 10);
      const std::pair<tracked_segv::iterator, tracked_segv::iterator> rb = segmented_uninitialized_move_n<tracked_traits_t>
         (a, src2.begin(), 7, dst.begin(), dst.end());
      BOOST_TEST(rb.first == test_detail::iter_at(src2, 7));
      BOOST_TEST(rb.second == test_detail::iter_at(dst, 7));
      BOOST_TEST_EQ(tracked_cnt().live, blive0 - 3);
      int j = 1;
      for(tracked_segv::iterator it = dst.begin(); it != rb.second; ++it, ++j)
         BOOST_TEST_EQ(it->value(), j);
      BOOST_TEST_EQ(j, 8);
      const int bexp[] = {-1, -1, -1, -1, -1, -1, -1, 8, 9, 10};
      j = 0;
      for(tracked_segv::iterator it = src2.begin(); it != src2.end(); ++it, ++j)
         BOOST_TEST_EQ(it->value(), bexp[j]);

      //A second call constructs the remaining elements
      const std::pair<tracked_segv::iterator, tracked_segv::iterator> br = segmented_uninitialized_move_n<tracked_traits_t>
         (a, rb.first, 3, rb.second, dst.end());
      BOOST_TEST(br.first == src2.end());
      BOOST_TEST(br.second == dst.end());
      BOOST_TEST_EQ(tracked_cnt().live, blive0);
      j = 1;
      for(tracked_segv::iterator it = dst.begin(); it != dst.end(); ++it, ++j)
         BOOST_TEST_EQ(it->value(), j);
      for(tracked_segv::iterator it = src2.begin(); it != src2.end(); ++it)
         BOOST_TEST_EQ(it->value(), -1);
   }
}

#ifndef BOOST_NO_EXCEPTIONS
void test_uninitialized_move_n_throw()
{
   tracked_segv src, dst;
   fill_src(src);
   fill_dst(dst);
   tracked_alloc_t a;
   const int live0 = tracked_cnt().live;
   segmented_destroy_n<tracked_traits_t>(a, dst.begin(), 10);

   //The 9th construction throws: the 8 elements already constructed are destroyed
   tracked_cnt().throw_at = 9;
   bool caught = false;
   try {
      segmented_uninitialized_move_n<tracked_traits_t>(a, src.begin(), 10, dst.begin());
   }
   catch(int) {
      caught = true;
   }
   tracked_cnt().throw_at = 0;
   BOOST_TEST(caught);
   BOOST_TEST_EQ(tracked_cnt().live, live0 - 10);

   //Construct the elements again, so that dst can be destroyed
   segmented_uninitialized_move_n<tracked_traits_t>(a, src.begin(), 10, dst.begin());
   BOOST_TEST_EQ(tracked_cnt().live, live0);

   //Bounded destination: the destination ends first
   {
      tracked_segv src2;
      fill_src(src2);
      const int blive0 = tracked_cnt().live;
      //The two elements past d_last stay alive with other values
      *test_detail::iter_at(dst, 8) = tracked(100);
      *test_detail::iter_at(dst, 9) = tracked(101);
      segmented_destroy_n<tracked_traits_t>(a, dst.begin(), 8);
      BOOST_TEST_EQ(tracked_cnt().live, blive0 - 8);

      //The 7th construction throws: the 6 elements already constructed, in
      //two destination segments, are destroyed
      tracked_cnt().throw_at = 7;
      bool bcaught = false;
      try {
         segmented_uninitialized_move_n<tracked_traits_t>(a, src2.begin(), 10, dst.begin(), test_detail::iter_at(dst, 8));
      }
      catch(int) {
         bcaught = true;
      }
      tracked_cnt().throw_at = 0;
      BOOST_TEST(bcaught);
      BOOST_TEST_EQ(tracked_cnt().live, blive0 - 8);
      BOOST_TEST_EQ(test_detail::iter_at(dst, 8)->value(), 100);
      BOOST_TEST_EQ(test_detail::iter_at(dst, 9)->value(), 101);

      //Without a throw, the construction stops at d_last
      const std::pair<tracked_segv::iterator, tracked_segv::iterator> rb = segmented_uninitialized_move_n<tracked_traits_t>
         (a, src2.begin(), 10, dst.begin(), test_detail::iter_at(dst, 8));
      BOOST_TEST(rb.first == test_detail::iter_at(src2, 8));
      BOOST_TEST(rb.second == test_detail::iter_at(dst, 8));
      BOOST_TEST_EQ(tracked_cnt().live, blive0);
      BOOST_TEST_EQ(test_detail::iter_at(src2, 8)->value(), 9);
      BOOST_TEST_EQ(test_detail::iter_at(src2, 9)->value(), 10);
      BOOST_TEST_EQ(test_detail::iter_at(dst, 8)->value(), 100);
      BOOST_TEST_EQ(test_detail::iter_at(dst, 9)->value(), 101);
   }
   //Bounded destination: count ends first
   {
      tracked_segv src2;
      fill_src(src2);
      const int blive0 = tracked_cnt().live;
      segmented_destroy_n<tracked_traits_t>(a, dst.begin(), 10);

      //The 4th construction throws: the 3 elements already constructed, in
      //two destination segments, are destroyed
      tracked_cnt().throw_at = 4;
      bool bcaught = false;
      try {
         segmented_uninitialized_move_n<tracked_traits_t>(a, src2.begin(), 5, dst.begin(), dst.end());
      }
      catch(int) {
         bcaught = true;
      }
      tracked_cnt().throw_at = 0;
      BOOST_TEST(bcaught);
      BOOST_TEST_EQ(tracked_cnt().live, blive0 - 10);

      //Construct the elements again, so that dst can be destroyed
      const std::pair<tracked_segv::iterator, tracked_segv::iterator> rb = segmented_uninitialized_move_n<tracked_traits_t>
         (a, src2.begin(), 10, dst.begin(), dst.end());
      BOOST_TEST(rb.first == src2.end());
      BOOST_TEST(rb.second == dst.end());
      BOOST_TEST_EQ(tracked_cnt().live, blive0);
   }
}
#endif

//Move-only elements, flat source and segmented destination
void test_uninitialized_move_n_move_only()
{
   typedef new_allocator<movable_int> alloc_t;
   boost::container::vector<movable_int> in;
   for(int i = 0; i != 9; ++i)
      in.push_back(movable_int(i + 1));
   test_detail::seg_vector<movable_int> out;
   const int zeros[5] = {0, 0, 0, 0, 0};
   out.add_segment_from_ints(zeros, zeros + 4);
   out.add_segment_from_ints(zeros, zeros + 5);
   alloc_t a;
   segmented_destroy_n<allocator_traits<alloc_t> >(a, out.begin(), 9);
   BOOST_TEST(segmented_uninitialized_move_n<allocator_traits<alloc_t> >(a, in.begin(), 9, out.begin()) == out.end());
   int i = 1;
   for(test_detail::seg_vector<movable_int>::iterator it = out.begin(); it != out.end(); ++it, ++i)
      BOOST_TEST_EQ(it->value(), i);
   for(std::size_t j = 0; j != in.size(); ++j)
      BOOST_TEST_EQ(in[j].value(), -1);

   typedef boost::container::vector<movable_int>::iterator         vec_iter_t;
   typedef test_detail::seg_vector<movable_int>::iterator          seg_iter_t;
   //Bounded destination: the destination ends first
   {
      boost::container::vector<movable_int> in2;
      for(int j = 0; j != 9; ++j)
         in2.push_back(movable_int(j + 1));
      segmented_destroy_n<allocator_traits<alloc_t> >(a, out.begin(), 9);
      const std::pair<vec_iter_t, seg_iter_t> rb = segmented_uninitialized_move_n<allocator_traits<alloc_t> >
         (a, in2.begin(), 9, out.begin(), test_detail::iter_at(out, 6));
      BOOST_TEST(rb.first == in2.begin() + 6);
      BOOST_TEST(rb.second == test_detail::iter_at(out, 6));
      int j = 1;
      for(seg_iter_t it = out.begin(); it != rb.second; ++it, ++j)
         BOOST_TEST_EQ(it->value(), j);
      BOOST_TEST_EQ(j, 7);
      const int bexp[] = {-1, -1, -1, -1, -1, -1, 7, 8, 9};
      for(std::size_t k = 0; k != in2.size(); ++k)
         BOOST_TEST_EQ(in2[k].value(), bexp[k]);

      //A second call constructs the remaining elements
      const std::pair<vec_iter_t, seg_iter_t> br = segmented_uninitialized_move_n<allocator_traits<alloc_t> >
         (a, rb.first, 3, rb.second, out.end());
      BOOST_TEST(br.first == in2.end());
      BOOST_TEST(br.second == out.end());
      j = 1;
      for(seg_iter_t it = out.begin(); it != out.end(); ++it, ++j)
         BOOST_TEST_EQ(it->value(), j);
      for(std::size_t k = 0; k != in2.size(); ++k)
         BOOST_TEST_EQ(in2[k].value(), -1);
   }
   //Bounded destination: count ends first
   {
      boost::container::vector<movable_int> in2;
      for(int j = 0; j != 9; ++j)
         in2.push_back(movable_int(j + 1));
      segmented_destroy_n<allocator_traits<alloc_t> >(a, out.begin(), 9);
      const std::pair<vec_iter_t, seg_iter_t> rb = segmented_uninitialized_move_n<allocator_traits<alloc_t> >
         (a, in2.begin(), 5, out.begin(), out.end());
      BOOST_TEST(rb.first == in2.begin() + 5);
      BOOST_TEST(rb.second == test_detail::iter_at(out, 5));
      int j = 1;
      for(seg_iter_t it = out.begin(); it != rb.second; ++it, ++j)
         BOOST_TEST_EQ(it->value(), j);
      BOOST_TEST_EQ(j, 6);
      const int bexp[] = {-1, -1, -1, -1, -1, 6, 7, 8, 9};
      for(std::size_t k = 0; k != in2.size(); ++k)
         BOOST_TEST_EQ(in2[k].value(), bexp[k]);

      //A second call constructs the remaining elements
      const std::pair<vec_iter_t, seg_iter_t> br = segmented_uninitialized_move_n<allocator_traits<alloc_t> >
         (a, rb.first, 4, rb.second, out.end());
      BOOST_TEST(br.first == in2.end());
      BOOST_TEST(br.second == out.end());
      j = 1;
      for(seg_iter_t it = out.begin(); it != out.end(); ++it, ++j)
         BOOST_TEST_EQ(it->value(), j);
      for(std::size_t k = 0; k != in2.size(); ++k)
         BOOST_TEST_EQ(in2[k].value(), -1);
   }
}

//Trivially copyable elements between deques (memmove by chunks)
void test_uninitialized_move_n_deque()
{
   typedef new_allocator<int> alloc_t;
   alloc_t a;
   for(std::size_t off = 0; off < 40; off += 13) {
      for(std::size_t n = 1; n < 3000; n = n * 2 + 1) {
         deque<int> src, dst(n + 2*off, -1);
         for(std::size_t i = 0; i != n + off; ++i)
            src.push_back(int(i));
         deque<int>::iterator r = segmented_uninitialized_move_n<allocator_traits<alloc_t> >
            (a, src.begin() + std::ptrdiff_t(off), n, dst.begin() + std::ptrdiff_t(2*off));
         BOOST_TEST(r == dst.begin() + std::ptrdiff_t(2*off + n));
         for(std::size_t i = 0; i != n; ++i)
            if(dst[2*off + i] != int(off + i)) { BOOST_TEST_EQ(dst[2*off + i], int(off + i)); break; }
      }
   }

   typedef std::pair<deque<int>::iterator, deque<int>::iterator> deque_pair_t;
   //Bounded destination: the destination ends first
   for(std::size_t off = 0; off < 40; off += 13) {
      for(std::size_t n = 1; n < 3000; n = n * 2 + 1) {
         //The destination holds half of the count
         const std::size_t bn = n/2u;
         deque<int> src, dst(n + 2*off, -1);
         for(std::size_t i = 0; i != n + off; ++i)
            src.push_back(int(i));
         const deque_pair_t rb = segmented_uninitialized_move_n<allocator_traits<alloc_t> >
            ( a, src.begin() + std::ptrdiff_t(off), n
            , dst.begin() + std::ptrdiff_t(2*off), dst.begin() + std::ptrdiff_t(2*off + bn));
         BOOST_TEST(rb.first == src.begin() + std::ptrdiff_t(off + bn));
         BOOST_TEST(rb.second == dst.begin() + std::ptrdiff_t(2*off + bn));
         for(std::size_t i = 0; i != bn; ++i)
            if(dst[2*off + i] != int(off + i)) { BOOST_TEST_EQ(dst[2*off + i], int(off + i)); break; }
         BOOST_TEST_EQ(dst[2*off + bn], -1);
      }
   }
   //Bounded destination: count ends first
   for(std::size_t off = 0; off < 40; off += 13) {
      for(std::size_t n = 1; n < 3000; n = n * 2 + 1) {
         deque<int> src, dst(n + 2*off + 3, -1);
         for(std::size_t i = 0; i != n + off; ++i)
            src.push_back(int(i));
         const deque_pair_t rb = segmented_uninitialized_move_n<allocator_traits<alloc_t> >
            (a, src.begin() + std::ptrdiff_t(off), n, dst.begin() + std::ptrdiff_t(2*off), dst.end());
         BOOST_TEST(rb.first == src.end());
         BOOST_TEST(rb.second == dst.begin() + std::ptrdiff_t(2*off + n));
         for(std::size_t i = 0; i != n; ++i)
            if(dst[2*off + i] != int(off + i)) { BOOST_TEST_EQ(dst[2*off + i], int(off + i)); break; }
         BOOST_TEST_EQ(dst[2*off + n], -1);
      }
   }
}

//////////////////////////////////////////////////////////////////////////////
// Shape matrix.
//
// for_each_shape2_all_fwd_and_better walks the branch specs of the source
// range against the ones of the destination range, so the two segmentations
// vary independently.  The destination elements are trivially destructible,
// so the algorithm can construct over them.  It runs for int with allocator_traits (the elements are moved with memmove
// when the iterators are contiguous) and with simple_alloc_traits (each
// element is constructed with the construct member of the allocator), and for
// movable_int with allocator_traits (a moved element holds -1).
//
// The count is a third axis: the matrix is run for a count equal to the
// source length, a count that stops short of it and a zero count.  The
// reference answer is flatten_n_ints over the logical source range.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range
const int shape_fill   = -1;     // every destination slot before the call

const int shape_src_vals[] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};
const int shape_dst_vals[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

template<class AllocTraits>
struct uninitialized_move_n_shape_check
{
   std::size_t cnt;
   //Value of a source element after the move: -1 for movable_int,
   //unchanged for int
   bool moved_from_is_minus_one;

   //Calls the _source variant and checks the returned source position
   bool source_result;

   uninitialized_move_n_shape_check(std::size_t c, bool m, bool s)
      : cnt(c), moved_from_is_minus_one(m), source_result(s) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CDst::iterator dst_iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      typename AllocTraits::allocator_type a;
      if(source_result) {
         const typename CSrc::iterator rs = segmented_uninitialized_move_n_source<AllocTraits>
            (a, src.begin(), static_cast<std::ptrdiff_t>(cnt), dst.begin());
         BOOST_TEST(rs == test_detail::iter_at(src, cnt));
      }
      else {
         const dst_iter_t r = segmented_uninitialized_move_n<AllocTraits>
            (a, src.begin(), static_cast<std::ptrdiff_t>(cnt), dst.begin());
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

//The destination [dst.begin(), iter_at(dst, n_dst)) can be shorter than the
//count. A second call from the returned positions constructs the remaining
//elements in a new destination.
template<class AllocTraits>
struct uninitialized_move_n_bounded_shape_check
{
   std::size_t cnt;
   //Value of a source element after the move: -1 for movable_int,
   //unchanged for int
   bool moved_from_is_minus_one;

   uninitialized_move_n_bounded_shape_check(std::size_t c, bool m)
      : cnt(c), moved_from_is_minus_one(m) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CSrc::iterator src_iter_t;
      typedef typename CDst::iterator dst_iter_t;
      typedef typename AllocTraits::allocator_type::value_type value_t;
      typedef typename boost::container::vector<value_t>::iterator out2_iter_t;
      //Elements constructed by the first call
      const std::size_t m = cnt < n_dst ? cnt : n_dst;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      typename AllocTraits::allocator_type a;
      const std::pair<src_iter_t, dst_iter_t> rb = segmented_uninitialized_move_n<AllocTraits>
         (a, src.begin(), static_cast<std::ptrdiff_t>(cnt), dst.begin(), test_detail::iter_at(dst, n_dst));
      BOOST_TEST(rb.first == test_detail::iter_at(src, m));
      BOOST_TEST(rb.second == test_detail::iter_at(dst, m));
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < m ? ref[i] : shape_fill);

      const boost::container::vector<int> src_mid = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_mid[i], (moved_from_is_minus_one && i < m) ? -1 : ref[i]);

      //The remaining elements go to a new destination, followed by a guard
      const std::size_t rem = cnt - m;
      boost::container::vector<value_t> out2;
      for(std::size_t i = 0; i != rem; ++i)
         out2.push_back(value_t(shape_fill));
      out2.push_back(value_t(shape_filler));
      const out2_iter_t out2_last = out2.begin() + static_cast<std::ptrdiff_t>(rem);
      const std::pair<src_iter_t, out2_iter_t> br = segmented_uninitialized_move_n<AllocTraits>
         (a, rb.first, static_cast<std::ptrdiff_t>(rem), out2.begin(), out2_last);
      BOOST_TEST(br.first == test_detail::iter_at(src, cnt));
      BOOST_TEST(br.second == out2_last);
      for(std::size_t i = 0; i != rem; ++i)
         BOOST_TEST_EQ(test_detail::seg_value_of(out2[i]), ref[m + i]);
      BOOST_TEST_EQ(test_detail::seg_value_of(out2[rem]), shape_filler);
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));

      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], (moved_from_is_minus_one && i < cnt) ? -1 : ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

void test_uninitialized_move_n_shape_matrix()
{
   typedef allocator_traits<new_allocator<int> >                                    int_traits_t;
   typedef test_detail::simple_alloc_traits<test_detail::counting_allocator<int> >  int_simple_traits_t;
   typedef allocator_traits<new_allocator<movable_int> >                            movable_traits_t;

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
             shape_filler, uninitialized_move_n_shape_check<int_traits_t>(counts[c % 3u], false, c >= 3u));
         test_detail::for_each_shape2_all_fwd_and_better<int, int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, uninitialized_move_n_shape_check<int_simple_traits_t>(counts[c % 3u], false, c >= 3u));
         test_detail::for_each_shape2_all_fwd_and_better<movable_int, movable_int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, uninitialized_move_n_shape_check<movable_traits_t>(counts[c % 3u], true, c >= 3u));
      }
   }

   //Bounded destination: every destination length from 0 to count + 2
   static const std::size_t bsrc_sizes[] = { 0, 1, 2, 3, 5, 6 };

   for(std::size_t i = 0; i != sizeof(bsrc_sizes)/sizeof(bsrc_sizes[0]); ++i) {
      const std::size_t n_src = bsrc_sizes[i];
      std::size_t counts[3];
      counts[0] = n_src;
      counts[1] = n_src/2u;
      counts[2] = 0u;
      for(std::size_t c = 0; c != 3u; ++c) {
         for(std::size_t n_dst = 0; n_dst != counts[c] + 3u; ++n_dst) {
            test_detail::for_each_shape2_all_fwd_and_better<int, int>
               (shape_src_vals, n_src, shape_dst_vals, n_dst,
                shape_filler, uninitialized_move_n_bounded_shape_check<int_traits_t>(counts[c], false));
            test_detail::for_each_shape2_all_fwd_and_better<int, int>
               (shape_src_vals, n_src, shape_dst_vals, n_dst,
                shape_filler, uninitialized_move_n_bounded_shape_check<int_simple_traits_t>(counts[c], false));
            test_detail::for_each_shape2_all_fwd_and_better<movable_int, movable_int>
               (shape_src_vals, n_src, shape_dst_vals, n_dst,
                shape_filler, uninitialized_move_n_bounded_shape_check<movable_traits_t>(counts[c], true));
         }
      }
   }
}

int main()
{
   test_uninitialized_move_n_seg_to_seg();
   #ifndef BOOST_NO_EXCEPTIONS
   test_uninitialized_move_n_throw();
   #endif
   test_uninitialized_move_n_move_only();
   test_uninitialized_move_n_deque();
   test_uninitialized_move_n_shape_matrix();
   BOOST_TEST_EQ(tracked_cnt().live, 0);
   return boost::report_errors();
}
