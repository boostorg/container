//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_uninitialized_copy_n.hpp>
#include <boost/container/experimental/segmented_destroy_n.hpp>
#include <boost/container/allocator_traits.hpp>
#include <boost/container/new_allocator.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include "segmented_alloc_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <algorithm>

using namespace boost::container;
using test_detail::tracked;
using test_detail::tracked_cnt;
using test_detail::alloc_cnt;
using test_detail::alloc_counters;

typedef test_detail::counting_allocator<tracked>      tracked_alloc_t;
typedef test_detail::simple_alloc_traits<tracked_alloc_t> tracked_traits_t;
typedef test_detail::seg_vector<tracked>              tracked_segv;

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

void test_uninitialized_copy_n_seg_to_seg()
{
   tracked_segv src, dst;
   fill_src(src);
   fill_dst(dst);
   tracked_alloc_t a;
   const int live0 = tracked_cnt().live;
   const alloc_counters ac0 = alloc_cnt();

   //Destroy the destination elements to get an uninitialized segmented range
   segmented_destroy_n<tracked_traits_t>(a, dst.begin(), 10);
   BOOST_TEST_EQ(tracked_cnt().live, live0 - 10);
   BOOST_TEST_EQ(alloc_cnt().destroys - ac0.destroys, 10);

   tracked_segv::iterator r = segmented_uninitialized_copy_n<tracked_traits_t>(a, src.begin(), 10, dst.begin());
   BOOST_TEST(r == dst.end());
   BOOST_TEST_EQ(tracked_cnt().live, live0);
   BOOST_TEST_EQ(alloc_cnt().constructs - ac0.constructs, 10);
   int i = 1;
   for(tracked_segv::iterator it = dst.begin(); it != dst.end(); ++it, ++i)
      BOOST_TEST_EQ(it->value(), i);
}

#ifndef BOOST_NO_EXCEPTIONS
void test_uninitialized_copy_n_throw()
{
   tracked_segv src, dst;
   fill_src(src);
   fill_dst(dst);
   tracked_alloc_t a;
   const int live0 = tracked_cnt().live;
   segmented_destroy_n<tracked_traits_t>(a, dst.begin(), 10);

   //The 7th construction throws: the 6 elements already constructed, in
   //two destination segments, are destroyed
   const int destroys0 = alloc_cnt().destroys;
   tracked_cnt().throw_at = 7;
   bool caught = false;
   try {
      segmented_uninitialized_copy_n<tracked_traits_t>(a, src.begin(), 10, dst.begin());
   }
   catch(int) {
      caught = true;
   }
   tracked_cnt().throw_at = 0;
   BOOST_TEST(caught);
   BOOST_TEST_EQ(tracked_cnt().live, live0 - 10);
   BOOST_TEST_EQ(alloc_cnt().destroys - destroys0, 6);

   //Construct the elements again, so that dst can be destroyed
   segmented_uninitialized_copy_n<tracked_traits_t>(a, src.begin(), 10, dst.begin());
   BOOST_TEST_EQ(tracked_cnt().live, live0);
}
#endif

//Segmented source, raw pointer destination, and back
void test_uninitialized_copy_n_seg_and_flat()
{
   tracked_segv src, dst;
   fill_src(src);
   fill_dst(dst);
   tracked_alloc_t a;
   const int live0 = tracked_cnt().live;
   tracked *buf = a.allocate(10);
   BOOST_TEST(segmented_uninitialized_copy_n<tracked_traits_t>(a, src.begin(), 10, buf) == buf + 10);
   BOOST_TEST_EQ(tracked_cnt().live, live0 + 10);
   for(int i = 0; i != 10; ++i)
      BOOST_TEST_EQ(buf[i].value(), i + 1);

   segmented_destroy_n<tracked_traits_t>(a, dst.begin(), 10);
   BOOST_TEST(segmented_uninitialized_copy_n<tracked_traits_t>(a, buf, 10, dst.begin()) == dst.end());
   int i = 1;
   for(tracked_segv::iterator it = dst.begin(); it != dst.end(); ++it, ++i)
      BOOST_TEST_EQ(it->value(), i);

   segmented_destroy_n<tracked_traits_t>(a, buf, 10);
   a.deallocate(buf, 10);
   BOOST_TEST_EQ(tracked_cnt().live, live0);
}

//Trivially copyable elements: memmove is used only when the allocator traits
//say that construct only does placement new
void test_uninitialized_copy_n_trivial()
{
   typedef test_detail::counting_allocator<int> alloc_t;
   test_detail::seg_vector<int> src, dst;
   int a1[] = {1, 2, 3, 4, 5};
   int a2[] = {6, 7};
   src.add_segment_range(a1, a1 + 5);
   src.add_segment_range(a2, a2 + 2);
   dst.add_segment(3, 0);
   dst.add_segment(4, 0);
   alloc_t a;

   //simple_alloc_traits: the allocator has a construct member, so it is called
   int c0 = alloc_cnt().constructs;
   int d0 = alloc_cnt().destroys;
   segmented_destroy_n<test_detail::simple_alloc_traits<alloc_t> >(a, dst.begin(), 7);
   BOOST_TEST_EQ(alloc_cnt().destroys - d0, 7);
   BOOST_TEST(segmented_uninitialized_copy_n<test_detail::simple_alloc_traits<alloc_t> >
      (a, src.begin(), 7, dst.begin()) == dst.end());
   BOOST_TEST_EQ(alloc_cnt().constructs - c0, 7);
   int i = 1;
   for(test_detail::seg_vector<int>::iterator it = dst.begin(); it != dst.end(); ++it, ++i)
      BOOST_TEST_EQ(*it, i);

   //boost::container::allocator_traits copies trivially copyable types with memmove
   std::fill(dst.segments()[0].begin(), dst.segments()[0].end(), 0);
   std::fill(dst.segments()[1].begin(), dst.segments()[1].end(), 0);
   c0 = alloc_cnt().constructs;
   BOOST_TEST(segmented_uninitialized_copy_n<allocator_traits<alloc_t> >
      (a, src.begin(), 7, dst.begin()) == dst.end());
#if BOOST_CONTAINER_SEGMENTED_ENABLE_RA_SPECIALIZATIONS
   BOOST_TEST_EQ(alloc_cnt().constructs - c0, 0);
#else
   //Without the random-access leaves, each element is constructed
   BOOST_TEST_EQ(alloc_cnt().constructs - c0, 7);
#endif
   i = 1;
   for(test_detail::seg_vector<int>::iterator it = dst.begin(); it != dst.end(); ++it, ++i)
      BOOST_TEST_EQ(*it, i);
}

void test_uninitialized_copy_n_zero()
{
   tracked_segv src, dst;
   fill_src(src);
   fill_dst(dst);
   tracked_alloc_t a;
   const alloc_counters ac0 = alloc_cnt();
   BOOST_TEST(segmented_uninitialized_copy_n<tracked_traits_t>(a, src.begin(), 0, dst.begin()) == dst.begin());
   BOOST_TEST(segmented_uninitialized_copy_n<tracked_traits_t>(a, src.begin(), -1, dst.begin()) == dst.begin());
   segmented_destroy_n<tracked_traits_t>(a, dst.begin(), 0);
   BOOST_TEST_EQ(alloc_cnt().constructs, ac0.constructs);
   BOOST_TEST_EQ(alloc_cnt().destroys, ac0.destroys);
}

//////////////////////////////////////////////////////////////////////////////
// Shape matrix.
//
// for_each_shape2_all_fwd_and_better walks the branch specs of the source
// range against the ones of the destination range, so the two segmentations
// vary independently.  The destination elements are trivially destructible,
// so the algorithm can construct over them.  It runs with allocator_traits (the elements are copied with memmove when
// the iterators are contiguous) and with simple_alloc_traits (each element is
// constructed with the construct member of the allocator).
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
struct uninitialized_copy_n_shape_check
{
   std::size_t cnt;

   //Calls the _source variant and checks the returned source position
   bool source_result;

   uninitialized_copy_n_shape_check(std::size_t c, bool s) : cnt(c), source_result(s) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CDst::iterator dst_iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      typename AllocTraits::allocator_type a;
      if(source_result) {
         const typename CSrc::iterator rs = segmented_uninitialized_copy_n_source<AllocTraits>
            (a, src.begin(), static_cast<std::ptrdiff_t>(cnt), dst.begin());
         BOOST_TEST(rs == test_detail::iter_at(src, cnt));
      }
      else {
         const dst_iter_t r = segmented_uninitialized_copy_n<AllocTraits>
            (a, src.begin(), static_cast<std::ptrdiff_t>(cnt), dst.begin());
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

void test_uninitialized_copy_n_shape_matrix()
{
   typedef allocator_traits<new_allocator<int> >                                    int_traits_t;
   typedef test_detail::simple_alloc_traits<test_detail::counting_allocator<int> >  int_simple_traits_t;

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
             shape_filler, uninitialized_copy_n_shape_check<int_traits_t>(counts[c % 3u], c >= 3u));
         test_detail::for_each_shape2_all_fwd_and_better<int, int>
            (shape_src_vals, n_src, shape_dst_vals, n_dst,
             shape_filler, uninitialized_copy_n_shape_check<int_simple_traits_t>(counts[c % 3u], c >= 3u));
      }
   }
}

int main()
{
   test_uninitialized_copy_n_seg_to_seg();
   #ifndef BOOST_NO_EXCEPTIONS
   test_uninitialized_copy_n_throw();
   #endif
   test_uninitialized_copy_n_seg_and_flat();
   test_uninitialized_copy_n_trivial();
   test_uninitialized_copy_n_zero();
   test_uninitialized_copy_n_shape_matrix();
   BOOST_TEST_EQ(tracked_cnt().live, 0);
   return boost::report_errors();
}
