//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_transform.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <boost/container/deque.hpp>
#include <boost/intrusive/detail/minimal_pair_header.hpp>

using namespace boost::container;

struct times_two
{
   int operator()(int x) const { return x * 2; }
};

struct negate_val
{
   int operator()(int x) const { return -x; }
};

void test_transform_full_range()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);

   boost::container::vector<int> out(5, 0);
   boost::container::vector<int>::iterator result =
      segmented_transform(sv.begin(), sv.end(), out.begin(), times_two());

   BOOST_TEST(result == out.end());
   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 4);
   BOOST_TEST_EQ(out[2], 6);
   BOOST_TEST_EQ(out[3], 8);
   BOOST_TEST_EQ(out[4], 10);
}

void test_transform_empty()
{
   test_detail::seg_vector<int> sv;
   boost::container::vector<int> out;
   boost::container::vector<int>::iterator result =
      segmented_transform(sv.begin(), sv.end(), out.begin(), times_two());
   BOOST_TEST(result == out.begin());
}

void test_transform_single_segment()
{
   test_detail::seg_vector<int> sv;
   int a[] = {10, 20, 30};
   sv.add_segment_range(a, a + 3);

   boost::container::vector<int> out(3, 0);
   segmented_transform(sv.begin(), sv.end(), out.begin(), negate_val());

   BOOST_TEST_EQ(out[0], -10);
   BOOST_TEST_EQ(out[1], -20);
   BOOST_TEST_EQ(out[2], -30);
}

void test_transform_non_segmented()
{
   boost::container::vector<int> in;
   in.push_back(1);
   in.push_back(2);
   in.push_back(3);

   boost::container::vector<int> out(3, 0);
   segmented_transform(in.begin(), in.end(), out.begin(), times_two());

   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 4);
   BOOST_TEST_EQ(out[2], 6);
}

void test_transform_sentinel_segmented()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);

   boost::container::vector<int> out(5, 0);
   boost::container::vector<int>::iterator result =
      segmented_transform(sv.begin(), test_detail::make_sentinel(sv.end()), out.begin(), times_two());

   BOOST_TEST(result == out.end());
   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 4);
   BOOST_TEST_EQ(out[2], 6);
   BOOST_TEST_EQ(out[3], 8);
   BOOST_TEST_EQ(out[4], 10);
}

void test_transform_sentinel_non_segmented()
{
   boost::container::vector<int> in;
   in.push_back(1);
   in.push_back(2);
   in.push_back(3);

   boost::container::vector<int> out(3, 0);
   segmented_transform(in.begin(), test_detail::make_sentinel(in.end()), out.begin(), times_two());

   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 4);
   BOOST_TEST_EQ(out[2], 6);
}

void test_transform_seg2()
{
   test_detail::seg2_vector<int> sv2;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv2.add_flat_segment_range(a1, a1 + 3);
   sv2.add_flat_segment_range(a2, a2 + 2);
   sv2.add_flat_segment_range(a3, a3 + 4);

   boost::container::vector<int> out(9, 0);
   boost::container::vector<int>::iterator result =
      segmented_transform(sv2.begin(), sv2.end(), out.begin(), times_two());

   BOOST_TEST(result == out.end());
   BOOST_TEST_EQ(out[0], 2);
   BOOST_TEST_EQ(out[1], 4);
   BOOST_TEST_EQ(out[2], 6);
   BOOST_TEST_EQ(out[3], 8);
   BOOST_TEST_EQ(out[4], 10);
   BOOST_TEST_EQ(out[5], 12);
   BOOST_TEST_EQ(out[6], 14);
   BOOST_TEST_EQ(out[7], 16);
   BOOST_TEST_EQ(out[8], 18);
}

void test_transform_segmented_output()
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
   iter_t result = segmented_transform(sv.begin(), sv.end(), out.begin(), times_two());

   BOOST_TEST(result == out.end());
   iter_t it = out.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, (i + 1) * 2);
}

void test_transform_seg2_to_seg2()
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
   iter_t result = segmented_transform(sv2.begin(), sv2.end(), out.begin(), times_two());

   BOOST_TEST(result == out.end());
   iter_t it = out.begin();
   for(int i = 0; i < 9; ++i, ++it)
      BOOST_TEST_EQ(*it, (i + 1) * 2);
}

void test_transform_seg_to_seg_misaligned()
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
   iter_t result = segmented_transform(sv.begin(), sv.end(), out.begin(), negate_val());

   BOOST_TEST(result == out.end());
   iter_t it = out.begin();
   for(int i = 0; i < 8; ++i, ++it)
      BOOST_TEST_EQ(*it, -(i + 1));
}

void test_transform_single_segment_interior()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_transform(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out.begin(), times_two());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 4u);
   BOOST_TEST_EQ(out[0], 4);
   BOOST_TEST_EQ(out[1], 6);
   BOOST_TEST_EQ(out[2], 8);
   BOOST_TEST_EQ(out[3], 10);
   BOOST_TEST_EQ(out[4], 0);
   BOOST_TEST_EQ(out[5], 0);
}

void test_transform_single_segment_empty_mid()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   test_detail::seg_vector<int>::iterator mid = test_detail::iter_at(sv, 3);
   boost::container::vector<int> out(3, 99);
   boost::container::vector<int>::iterator result = segmented_transform(mid, mid, out.begin(), negate_val());

   BOOST_TEST(result == out.begin());
   BOOST_TEST_EQ(out[0], 99);
   BOOST_TEST_EQ(out[1], 99);
   BOOST_TEST_EQ(out[2], 99);
}

void test_transform_single_segment_sentinel()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_transform(test_detail::iter_at(sv, 1),
                          test_detail::make_sentinel(test_detail::iter_at(sv, 5)), out.begin(), negate_val());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 4u);
   BOOST_TEST_EQ(out[0], -2);
   BOOST_TEST_EQ(out[1], -3);
   BOOST_TEST_EQ(out[2], -4);
   BOOST_TEST_EQ(out[3], -5);
   BOOST_TEST_EQ(out[4], 0);
}

void test_transform_single_segment_seg2_outer()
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
      segmented_transform(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 6), out.begin(), times_two());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 5u);
   for(int i = 0; i < 5; ++i)
      BOOST_TEST_EQ(out[static_cast<std::size_t>(i)], (i + 2) * 2);
   BOOST_TEST_EQ(out[5], 0);
}

void test_transform_single_segment_seg2_both()
{
   test_detail::seg2_vector<int> sv2;
   test_detail::seg_vector<int> inner;
   int a[] = {1, 2, 3, 4, 5, 6};
   inner.add_segment_range(a, a + 6);
   sv2.add_segment(inner);

   boost::container::vector<int> out(6, 0);
   boost::container::vector<int>::iterator result =
      segmented_transform(test_detail::iter_at(sv2, 1), test_detail::iter_at(sv2, 5), out.begin(), times_two());

   BOOST_TEST_EQ(static_cast<std::size_t>(result - out.begin()), 4u);
   BOOST_TEST_EQ(out[0], 4);
   BOOST_TEST_EQ(out[1], 6);
   BOOST_TEST_EQ(out[2], 8);
   BOOST_TEST_EQ(out[3], 10);
   BOOST_TEST_EQ(out[4], 0);
}

void test_transform_single_segment_src_multi_dst()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6, 7};
   sv.add_segment_range(a, a + 7);

   test_detail::seg_vector<int> out;
   out.add_segment(2, 0);
   out.add_segment(3, 0);
   out.add_segment(3, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_transform(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 6), out.begin(), times_two());

   BOOST_TEST(result == test_detail::iter_at(out, 5));
   iter_t it = out.begin();
   for(int i = 0; i < 5; ++i, ++it)
      BOOST_TEST_EQ(*it, (i + 2) * 2);
   for(int i = 0; i < 3; ++i, ++it)
      BOOST_TEST_EQ(*it, 0);
}

void test_transform_single_segment_src_and_dst()
{
   test_detail::seg_vector<int> sv;
   int a[] = {1, 2, 3, 4, 5, 6};
   sv.add_segment_range(a, a + 6);

   test_detail::seg_vector<int> out;
   out.add_segment(6, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_transform(test_detail::iter_at(sv, 1), test_detail::iter_at(sv, 5), out.begin(), negate_val());

   BOOST_TEST(result == test_detail::iter_at(out, 4));
   iter_t it = out.begin();
   for(int i = 0; i < 4; ++i, ++it)
      BOOST_TEST_EQ(*it, -(i + 2));
   BOOST_TEST_EQ(*it, 0); ++it;
   BOOST_TEST_EQ(*it, 0);
}

void test_transform_single_segment_dst_from_flat()
{
   boost::container::vector<int> in;
   in.push_back(1); in.push_back(2); in.push_back(3); in.push_back(4);

   test_detail::seg_vector<int> out;
   out.add_segment(6, 0);

   typedef test_detail::seg_vector<int>::iterator iter_t;
   iter_t result = segmented_transform(in.begin(), in.end(), out.begin(), times_two());

   BOOST_TEST(result == test_detail::iter_at(out, 4));
   iter_t it = out.begin();
   for(int i = 0; i < 4; ++i, ++it)
      BOOST_TEST_EQ(*it, (i + 1) * 2);
   BOOST_TEST_EQ(*it, 0); ++it;
   BOOST_TEST_EQ(*it, 0);
}

//////////////////////////////////////////////////////////////////////////////
// Shape matrix.
//
// for_each_shape2_all_bidir_and_better walks the six branch specs of the source range against
// the six of the destination range, so the two segmentations vary
// independently: 36 pairs per size pair, over both segmentation depths.
//
// The reference answer is the unary operation applied to flatten_n_ints over
// the logical source range; flatten_all_ints is not used, as it deliberately
// includes the guard.  Size pairs with n_dst == n_src place the destination
// guard immediately after the last slot the transform may write.
//////////////////////////////////////////////////////////////////////////////

const int shape_filler = -999;   // guard just past the end of every range
const int shape_fill   = -1;     // every destination slot before the call

const int shape_src_vals[] = {5, 3, 9, 1, 7, 2, 8, 4, 6, 11};
const int shape_dst_vals[] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

template<class Op>
struct transform_shape_check
{
   Op op;

   explicit transform_shape_check(Op o) : op(o) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CDst::iterator dst_iter_t;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      const dst_iter_t r = segmented_transform
         (src.begin(), test_detail::iter_at(src, n_src), dst.begin(), op);

      BOOST_TEST(r == test_detail::iter_at(dst, n_src));
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < n_src ? op(ref[i]) : shape_fill);

      // The source is read-only, so it has to come back unchanged.
      const boost::container::vector<int> src_after = test_detail::flatten_n_ints(src, n_src);
      for(std::size_t i = 0; i != n_src; ++i)
         BOOST_TEST_EQ(src_after[i], ref[i]);

      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

void test_transform_shape_matrix()
{
   static const std::size_t sizes[][2] =
      { {0, 0}, {1, 1}, {1, 3}, {2, 2}, {3, 3}, {3, 6}, {5, 5}, {6, 10} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      test_detail::for_each_shape2_all_fwd_and_better<int, int>
         (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
          shape_filler, transform_shape_check<times_two>(times_two()));
      test_detail::for_each_shape2_all_fwd_and_better<int, int>
         (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
          shape_filler, transform_shape_check<negate_val>(negate_val()));
   }
}

//////////////////////////////////////////////////////////////////////////////
// Operation application count.
//
// [alg.transform] mandates "Exactly last1 - first1 applications of op",
// whatever the segmentation of either range, so an element handed to op again
// after the destination walker steps to the next segment is caught here.
//////////////////////////////////////////////////////////////////////////////

struct transform_count_check
{
   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      test_detail::op_counter calls;
      segmented_transform(src.begin(), test_detail::iter_at(src, n_src), dst.begin(),
                          test_detail::counting_fun<times_two, int>(calls, times_two()));

      BOOST_TEST_EQ(calls.n, n_src);
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));
      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

void test_transform_operation_count()
{
   static const std::size_t sizes[][2] =
      { {0, 0}, {1, 1}, {1, 3}, {2, 2}, {3, 3}, {3, 6}, {5, 5}, {6, 10} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i)
      test_detail::for_each_shape2_all_fwd_and_better<int, int>
         (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
          shape_filler, transform_count_check());

   // Destination segments of a handful of elements each, so that boundary
   // crossings dominate rather than being a single mid-range event.
   static const std::size_t blocks[] = {1u, 2u, 3u, 8u, 16u};
   const std::size_t n = 64u;
   boost::container::vector<int> in;
   in.reserve(n);
   for(std::size_t i = 0; i != n; ++i)
      in.push_back(static_cast<int>(i) + 1);

   for(std::size_t b = 0; b != sizeof(blocks)/sizeof(blocks[0]); ++b) {
      test_detail::seg_vector<int> out;
      for(std::size_t room = 0; room < n; room += blocks[b])
         out.add_segment(blocks[b], 0);

      test_detail::op_counter calls;
      segmented_transform(in.begin(), in.end(), out.begin(),
                          test_detail::counting_fun<times_two, int>(calls, times_two()));
      BOOST_TEST_EQ(calls.n, n);
   }
}

//////////////////////////////////////////////////////////////////////////////
// Contiguous leaves. Contiguous ranges with a destination type that has
// trivial assignments use a loop on restrict pointers. An in-place call
// (destination == source) uses a loop without restrict. The source and
// destination segments have different sizes, so the leaves cross the segment
// ends at different positions. A type with a user copy assignment and move
// iterators use the element loop.
//////////////////////////////////////////////////////////////////////////////

struct user_copy_int
{
   int v;
   user_copy_int() : v(0) {}
   user_copy_int(int i) : v(i) {}
   user_copy_int(const user_copy_int &o) : v(o.v) {}
   user_copy_int &operator=(const user_copy_int &o) { v = o.v; return *this; }
};

inline int value_of(int i)                    { return i; }
inline int value_of(long l)                   { return int(l); }
inline int value_of(const user_copy_int &u)   { return u.v; }

template<class R>
struct add_seven
{
   template<class T>
   R operator()(const T &x) const { return R(value_of(x) + 7); }
};

//Checks that the n values from it are first, first + 1, ...
template<class It>
void check_ascending(It it, std::size_t n, int first)
{
   for(std::size_t i = 0; i != n; ++i, ++it)
      BOOST_TEST_EQ(value_of(*it), first + int(i));
}

template<class S, class D>
void test_transform_contiguous_impl()
{
   typedef test_detail::seg_vector<D> seg_t;
   typedef typename seg_t::iterator seg_it;
   typedef typename boost::container::vector<D>::iterator vec_it;
   const std::size_t n = 1000u;

   test_detail::seg_vector<S> ssrc;
   test_detail::make_blocks(ssrc, n, 7u);
   boost::container::vector<S> vsrc;
   for(std::size_t i = 0; i != n; ++i)
      vsrc.push_back(S(int(i)));

   //Segmented to segmented, the destination starts inside a segment
   {
      seg_t out;
      test_detail::make_blocks(out, n + 3u, 5u, -1000000);
      seg_it d = out.begin();
      ++d; ++d; ++d;
      const seg_it r = segmented_transform(ssrc.begin(), ssrc.end(), d, add_seven<D>());
      BOOST_TEST(r == out.end());
      check_ascending(out.begin(), 3u, -1000000);
      check_ascending(d, n, 7);
   }
   //Segmented to flat
   {
      boost::container::vector<D> out(n, D(-1));
      const vec_it r = segmented_transform(ssrc.begin(), ssrc.end(), out.begin(), add_seven<D>());
      BOOST_TEST(r == out.end());
      check_ascending(out.begin(), n, 7);
   }
   //Flat to segmented, part of the source
   {
      seg_t out;
      test_detail::make_blocks(out, n, 5u, -1000000);
      const seg_it r = segmented_transform(vsrc.begin() + 1, vsrc.end() - 1, out.begin(), add_seven<D>());
      check_ascending(out.begin(), n - 2u, 8);
      seg_it it = out.begin();
      for(std::size_t i = 0; i != n - 2u; ++i)
         ++it;
      BOOST_TEST(r == it);
      check_ascending(it, 2u, -1000000 + int(n) - 2);
   }
   //Flat to flat, const source
   {
      const boost::container::vector<S> &cvsrc = vsrc;
      boost::container::vector<D> out(n, D(-1));
      const vec_it r = segmented_transform(cvsrc.begin(), cvsrc.end(), out.begin(), add_seven<D>());
      BOOST_TEST(r == out.end());
      check_ascending(out.begin(), n, 7);
   }
   //Empty source: the destination is not changed
   {
      boost::container::vector<D> out(2u, D(-1));
      const vec_it r = segmented_transform(vsrc.begin(), vsrc.begin(), out.begin(), add_seven<D>());
      BOOST_TEST(r == out.begin());
      BOOST_TEST_EQ(value_of(out[0]), -1);
   }
}

template<class T>
void test_transform_contiguous_inplace_impl()
{
   typedef test_detail::seg_vector<T> seg_t;
   typedef typename boost::container::vector<T>::iterator vec_it;
   const std::size_t n = 1000u;

   //Flat, in place
   {
      boost::container::vector<T> v;
      for(std::size_t i = 0; i != n; ++i)
         v.push_back(T(int(i)));
      const vec_it r = segmented_transform(v.begin(), v.end(), v.begin(), add_seven<T>());
      BOOST_TEST(r == v.end());
      check_ascending(v.begin(), n, 7);
   }
   //Segmented, in place
   {
      seg_t c;
      test_detail::make_blocks(c, n, 7u);
      const typename seg_t::iterator r = segmented_transform(c.begin(), c.end(), c.begin(), add_seven<T>());
      BOOST_TEST(r == c.end());
      check_ascending(c.begin(), n, 7);
   }
   //Move iterators, flat to flat
   {
      boost::container::vector<T> v;
      for(std::size_t i = 0; i != n; ++i)
         v.push_back(T(int(i)));
      boost::container::vector<T> out(n, T(-1));
      const vec_it r = segmented_transform
         (boost::make_move_iterator(v.begin()), boost::make_move_iterator(v.end()), out.begin(), add_seven<T>());
      BOOST_TEST(r == out.end());
      check_ascending(out.begin(), n, 7);
   }
}

void test_transform_contiguous()
{
   test_transform_contiguous_impl<int, int>();
   test_transform_contiguous_impl<int, long>();
   test_transform_contiguous_impl<user_copy_int, user_copy_int>();
   test_transform_contiguous_inplace_impl<int>();
   test_transform_contiguous_inplace_impl<user_copy_int>();
}

//////////////////////////////////////////////////////////////////////////////
// Bounded unary transform: the input or the output ends first.
//////////////////////////////////////////////////////////////////////////////

void test_transform_bounded_seg_to_flat()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);
   sv.add_segment_range(a3, a3 + 4);
   typedef test_detail::seg_vector<int>::iterator siter_t;
   typedef boost::container::vector<int>::iterator viter_t;

   //The output ends first, inside the second segment
   {
      boost::container::vector<int> out(6, 0);
      const std::pair<siter_t, viter_t> r =
         segmented_transform(sv.begin(), sv.end(), out.begin(), out.begin() + 4, times_two());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 4));
      BOOST_TEST(r.second == out.begin() + 4);
      BOOST_TEST_EQ(out[0], 2);
      BOOST_TEST_EQ(out[1], 4);
      BOOST_TEST_EQ(out[2], 6);
      BOOST_TEST_EQ(out[3], 8);
      BOOST_TEST_EQ(out[4], 0);
      BOOST_TEST_EQ(out[5], 0);
   }
   //The output ends first, at the end of a segment
   {
      boost::container::vector<int> out(5, 0);
      const std::pair<siter_t, viter_t> r =
         segmented_transform(sv.begin(), sv.end(), out.begin(), out.end(), times_two());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(r.second == out.end());
      for(std::size_t i = 0; i != 5; ++i)
         BOOST_TEST_EQ(out[i], int(2*(i + 1)));
   }
   //The input ends first
   {
      boost::container::vector<int> out(11, 0);
      const std::pair<siter_t, viter_t> r =
         segmented_transform(sv.begin(), sv.end(), out.begin(), out.end(), negate_val());
      BOOST_TEST(r.first == sv.end());
      BOOST_TEST(r.second == out.begin() + 9);
      for(std::size_t i = 0; i != 11; ++i)
         BOOST_TEST_EQ(out[i], i < 9 ? -int(i + 1) : 0);
   }
   //Sentinel input
   {
      boost::container::vector<int> out(3, 0);
      const std::pair<siter_t, viter_t> r = segmented_transform
         (sv.begin(), test_detail::make_sentinel(sv.end()), out.begin(), out.end(), times_two());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 3));
      BOOST_TEST(r.second == out.end());
      BOOST_TEST_EQ(out[0], 2);
      BOOST_TEST_EQ(out[1], 4);
      BOOST_TEST_EQ(out[2], 6);
   }
   //Empty output
   {
      boost::container::vector<int> out(2, 0);
      const std::pair<siter_t, viter_t> r =
         segmented_transform(sv.begin(), sv.end(), out.begin(), out.begin(), times_two());
      BOOST_TEST(r.first == sv.begin());
      BOOST_TEST(r.second == out.begin());
      BOOST_TEST_EQ(out[0], 0);
   }
}

void test_transform_bounded_to_seg()
{
   typedef test_detail::seg_vector<int>::iterator siter_t;
   typedef boost::container::vector<int>::iterator viter_t;

   //Non-segmented input, segmented output that ends first
   {
      boost::container::vector<int> in;
      for(int i = 1; i <= 9; ++i)
         in.push_back(i);
      test_detail::seg_vector<int> out;
      out.add_segment(2, 0);
      out.add_segment(3, 0);
      out.add_segment(4, 0);
      const std::pair<viter_t, siter_t> r = segmented_transform
         (in.begin(), in.end(), test_detail::iter_at(out, 1), test_detail::iter_at(out, 7), times_two());
      BOOST_TEST(r.first == in.begin() + 6);
      BOOST_TEST(r.second == test_detail::iter_at(out, 7));
      int k = 0;
      for(siter_t it = out.begin(); it != out.end(); ++it, ++k)
         BOOST_TEST_EQ(*it, (k >= 1 && k < 7) ? 2*k : 0);
   }
   //Segmented input and output, misaligned: the input ends first
   {
      test_detail::seg_vector<int> sv;
      int a1[] = {1, 2, 3, 4, 5};
      int a2[] = {6, 7, 8};
      sv.add_segment_range(a1, a1 + 5);
      sv.add_segment_range(a2, a2 + 3);
      test_detail::seg_vector<int> out;
      out.add_segment(2, 0);
      out.add_segment(3, 0);
      out.add_segment(5, 0);
      const std::pair<siter_t, siter_t> r =
         segmented_transform(sv.begin(), sv.end(), out.begin(), out.end(), negate_val());
      BOOST_TEST(r.first == sv.end());
      BOOST_TEST(r.second == test_detail::iter_at(out, 8));
      int k = 0;
      for(siter_t it = out.begin(); it != out.end(); ++it, ++k)
         BOOST_TEST_EQ(*it, k < 8 ? -(k + 1) : 0);
   }
   //Segmented input and output, misaligned: the output ends first
   {
      test_detail::seg_vector<int> sv;
      int a1[] = {1, 2, 3, 4, 5};
      int a2[] = {6, 7, 8};
      sv.add_segment_range(a1, a1 + 5);
      sv.add_segment_range(a2, a2 + 3);
      test_detail::seg_vector<int> out;
      out.add_segment(2, 0);
      out.add_segment(4, 0);
      const std::pair<siter_t, siter_t> r =
         segmented_transform(sv.begin(), sv.end(), out.begin(), out.end(), negate_val());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 6));
      BOOST_TEST(r.second == out.end());
      int k = 0;
      for(siter_t it = out.begin(); it != out.end(); ++it, ++k)
         BOOST_TEST_EQ(*it, -(k + 1));
   }
   //Two-level segmented output
   {
      test_detail::seg_vector<int> sv;
      int a1[] = {1, 2, 3, 4, 5};
      int a2[] = {6, 7, 8};
      sv.add_segment_range(a1, a1 + 5);
      sv.add_segment_range(a2, a2 + 3);
      test_detail::seg2_vector<int> out;
      {
         test_detail::seg_vector<int> s1; s1.add_segment(2, 0); s1.add_segment(1, 0);
         test_detail::seg_vector<int> s2; s2.add_segment(4, 0);
         out.add_segment(s1);
         out.add_segment(s2);
      }
      typedef test_detail::seg2_vector<int>::iterator s2iter_t;
      const std::pair<siter_t, s2iter_t> r = segmented_transform
         (sv.begin(), sv.end(), out.begin(), test_detail::iter_at(out, 5), times_two());
      BOOST_TEST(r.first == test_detail::iter_at(sv, 5));
      BOOST_TEST(r.second == test_detail::iter_at(out, 5));
      int k = 0;
      for(s2iter_t it = out.begin(); it != out.end(); ++it, ++k)
         BOOST_TEST_EQ(*it, k < 5 ? 2*(k + 1) : 0);
   }
}

void test_transform_bounded_deque()
{
   static const std::size_t sizes[] = {1u, 7u, 100u, 1000u};
   for(std::size_t k = 0; k != sizeof(sizes)/sizeof(sizes[0]); ++k) {
      const std::size_t n = sizes[k];
      const std::size_t h = n/2u;
      deque<int> src, dst(n + 3, -1);
      for(std::size_t i = 0; i != n + 1; ++i)
         src.push_back(int(i));
      //The output ends first
      const std::pair<deque<int>::const_iterator, deque<int>::iterator> r = segmented_transform
         ( src.cbegin() + 1, src.cend(), dst.begin() + 2, dst.begin() + std::ptrdiff_t(2 + h), times_two());
      BOOST_TEST(r.first == src.cbegin() + std::ptrdiff_t(1 + h));
      BOOST_TEST(r.second == dst.begin() + std::ptrdiff_t(2 + h));
      for(std::size_t i = 0; i != dst.size(); ++i)
         BOOST_TEST_EQ(dst[i], (i >= 2 && i < 2 + h) ? int(2*(i - 1)) : -1);
      //Output to the input range: the input ends first
      const std::pair<deque<int>::iterator, deque<int>::iterator> r2 = segmented_transform
         ( src.begin() + 1, src.end(), src.begin() + 1, src.end(), times_two());
      BOOST_TEST(r2.first == src.end());
      BOOST_TEST(r2.second == src.end());
      for(std::size_t i = 0; i != src.size(); ++i)
         BOOST_TEST_EQ(src[i], int(i ? 2*i : 0));
   }
   //Empty ranges: the segment of the end() of an empty deque is not read
   {
      deque<int> d1, d2;
      const std::pair<deque<int>::iterator, deque<int>::iterator> r =
         segmented_transform(d1.begin(), d1.end(), d2.begin(), d2.end(), times_two());
      BOOST_TEST(r.first == d1.end());
      BOOST_TEST(r.second == d2.end());
      boost::container::vector<int> v(3, 1);
      const std::pair<boost::container::vector<int>::iterator, deque<int>::iterator> r2 =
         segmented_transform(v.begin(), v.end(), d2.begin(), d2.end(), times_two());
      BOOST_TEST(r2.first == v.begin());
      BOOST_TEST(r2.second == d2.end());
   }
}

//Bounded unary shape check: min(n_src, n_dst) elements are written
template<class Op>
struct transform_bounded_shape_check
{
   Op op;

   explicit transform_bounded_shape_check(Op o) : op(o) {}

   template<class CSrc, class CDst>
   void operator()(CSrc& src, std::size_t n_src, const char* src_spec,
                   CDst& dst, std::size_t n_dst, const char* dst_spec) const
   {
      typedef typename CSrc::iterator src_iter_t;
      typedef typename CDst::iterator dst_iter_t;
      const std::size_t m = n_src < n_dst ? n_src : n_dst;

      const boost::container::vector<int> ref = test_detail::flatten_n_ints(src, n_src);

      test_detail::op_counter calls;
      const std::pair<src_iter_t, dst_iter_t> r = segmented_transform
         ( src.begin(), test_detail::iter_at(src, n_src), dst.begin(), test_detail::iter_at(dst, n_dst)
         , test_detail::counting_fun<Op, int>(calls, op));

      BOOST_TEST(r.first == test_detail::iter_at(src, m));
      BOOST_TEST(r.second == test_detail::iter_at(dst, m));
      BOOST_TEST_EQ(calls.n, m);
      BOOST_TEST(test_detail::filler_intact(src, n_src, shape_filler));
      BOOST_TEST(test_detail::filler_intact(dst, n_dst, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(dst, n_dst);
      BOOST_TEST_EQ(got.size(), n_dst);
      for(std::size_t i = 0; i != n_dst; ++i)
         BOOST_TEST_EQ(got[i], i < m ? op(ref[i]) : shape_fill);

      BOOST_TEST(test_detail::flatten_n_ints(src, n_src) == ref);
      BOOST_TEST(src_spec != 0 && dst_spec != 0);
   }
};

void test_transform_bounded_shape_matrix()
{
   static const std::size_t sizes[][2] =
      { {0, 0}, {3, 0}, {0, 3}, {1, 1}, {3, 1}, {3, 3}, {6, 2}, {5, 5}, {10, 6}, {6, 10} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i)
      test_detail::for_each_shape2_all_fwd_and_better<int, int>
         (shape_src_vals, sizes[i][0], shape_dst_vals, sizes[i][1],
          shape_filler, transform_bounded_shape_check<times_two>(times_two()));
}

//////////////////////////////////////////////////////////////////////////////
// Binary transform: op(*first1, *first2) is written to the output. The
// operation is not symmetric, so an exchange of the two inputs is detected.
//////////////////////////////////////////////////////////////////////////////

struct minus_vals
{
   int operator()(int x, int y) const { return x - y; }
};

void test_transform2_seg_seg_to_flat()
{
   test_detail::seg_vector<int> sv1;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   sv1.add_segment_range(a1, a1 + 3);
   sv1.add_segment_range(a2, a2 + 2);

   test_detail::seg_vector<int> sv2;
   int b1[] = {10, 20};
   int b2[] = {30, 40, 50};
   sv2.add_segment_range(b1, b1 + 2);
   sv2.add_segment_range(b2, b2 + 3);

   typedef test_detail::seg_vector<int>::iterator siter_t;
   typedef boost::container::vector<int>::iterator viter_t;
   boost::container::vector<int> out(5, 0);
   const segtrio<siter_t, siter_t, viter_t> r =
      segmented_transform(sv1.begin(), sv1.end(), sv2.begin(), sv2.end(), out.begin(), minus_vals());

   BOOST_TEST(r.first == sv1.end());
   BOOST_TEST(r.second == sv2.end());
   BOOST_TEST(r.third == out.end());
   BOOST_TEST_EQ(out[0], -9);
   BOOST_TEST_EQ(out[1], -18);
   BOOST_TEST_EQ(out[2], -27);
   BOOST_TEST_EQ(out[3], -36);
   BOOST_TEST_EQ(out[4], -45);
}

void test_transform2_flat_seg_to_seg()
{
   boost::container::vector<int> in1;
   for(int i = 1; i <= 6; ++i)
      in1.push_back(i);

   //The second range is longer than the first one: the last element is not read
   test_detail::seg_vector<int> sv2;
   int b1[] = {10, 20, 30};
   int b2[] = {40};
   int b3[] = {50, 60, 70};
   sv2.add_segment_range(b1, b1 + 3);
   sv2.add_segment_range(b2, b2 + 1);
   sv2.add_segment_range(b3, b3 + 3);

   test_detail::seg_vector<int> out;
   out.add_segment(2, 0);
   out.add_segment(4, 0);

   typedef test_detail::seg_vector<int>::iterator siter_t;
   typedef boost::container::vector<int>::iterator viter_t;
   const segtrio<viter_t, siter_t, siter_t> r = segmented_transform
      (in1.begin(), in1.end(), sv2.begin(), sv2.end(), out.begin(), minus_vals());

   BOOST_TEST(r.first == in1.end());
   BOOST_TEST(r.second == test_detail::iter_at(sv2, 6));
   BOOST_TEST(r.third == out.end());
   siter_t it = out.begin();
   for(int i = 1; i <= 6; ++i, ++it)
      BOOST_TEST_EQ(*it, -9*i);
}

void test_transform2_flat_flat_to_seg()
{
   boost::container::vector<int> in1;
   boost::container::vector<int> in2;
   for(int i = 1; i <= 7; ++i) {
      in1.push_back(i);
      in2.push_back(100*i);
   }

   test_detail::seg_vector<int> out;
   out.add_segment(3, 0);
   out.add_segment(1, 0);
   out.add_segment(3, 0);

   typedef test_detail::seg_vector<int>::iterator siter_t;
   typedef boost::container::vector<int>::iterator viter_t;
   const segtrio<viter_t, viter_t, siter_t> r = segmented_transform
      (in1.begin(), in1.end(), in2.begin(), in2.end(), out.begin(), minus_vals());

   BOOST_TEST(r.first == in1.end());
   BOOST_TEST(r.second == in2.end());
   BOOST_TEST(r.third == out.end());
   siter_t it = out.begin();
   for(int i = 1; i <= 7; ++i, ++it)
      BOOST_TEST_EQ(*it, -99*i);
}

void test_transform2_non_segmented()
{
   boost::container::vector<int> in1;
   boost::container::vector<int> in2;
   in1.push_back(5);
   in1.push_back(7);
   in1.push_back(9);
   in2.push_back(1);
   in2.push_back(2);
   in2.push_back(3);
   in2.push_back(4);

   typedef boost::container::vector<int>::iterator viter_t;
   boost::container::vector<int> out(4, 0);
   const segtrio<viter_t, viter_t, viter_t> r = segmented_transform
      (in1.begin(), in1.end(), in2.begin(), in2.end(), out.begin(), minus_vals());

   BOOST_TEST(r.first == in1.end());
   BOOST_TEST(r.second == in2.begin() + 3);
   BOOST_TEST(r.third == out.begin() + 3);
   BOOST_TEST_EQ(out[0], 4);
   BOOST_TEST_EQ(out[1], 5);
   BOOST_TEST_EQ(out[2], 6);
   BOOST_TEST_EQ(out[3], 0);
}

void test_transform2_second_ends_first()
{
   test_detail::seg_vector<int> sv1;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5, 6, 7};
   sv1.add_segment_range(a1, a1 + 3);
   sv1.add_segment_range(a2, a2 + 4);

   test_detail::seg_vector<int> sv2;
   int b1[] = {10, 20};
   int b2[] = {30, 40};
   sv2.add_segment_range(b1, b1 + 2);
   sv2.add_segment_range(b2, b2 + 2);

   typedef test_detail::seg_vector<int>::iterator siter_t;
   typedef boost::container::vector<int>::iterator viter_t;

   //Segmented ranges
   {
      boost::container::vector<int> out(7, 0);
      const segtrio<siter_t, siter_t, viter_t> r = segmented_transform
         (sv1.begin(), sv1.end(), sv2.begin(), sv2.end(), out.begin(), minus_vals());
      BOOST_TEST(r.first == test_detail::iter_at(sv1, 4));
      BOOST_TEST(r.second == sv2.end());
      BOOST_TEST(r.third == out.begin() + 4);
      for(std::size_t i = 0; i != 7; ++i)
         BOOST_TEST_EQ(out[i], i < 4 ? -9*int(i + 1) : 0);
   }
   //Non-segmented first range, segmented second range
   {
      boost::container::vector<int> in1;
      for(int i = 1; i <= 7; ++i)
         in1.push_back(i);
      boost::container::vector<int> out(7, 0);
      const segtrio<viter_t, siter_t, viter_t> r = segmented_transform
         (in1.begin(), in1.end(), sv2.begin(), test_detail::iter_at(sv2, 3), out.begin(), minus_vals());
      BOOST_TEST(r.first == in1.begin() + 3);
      BOOST_TEST(r.second == test_detail::iter_at(sv2, 3));
      BOOST_TEST(r.third == out.begin() + 3);
      for(std::size_t i = 0; i != 7; ++i)
         BOOST_TEST_EQ(out[i], i < 3 ? -9*int(i + 1) : 0);
   }
   //Sentinel for the second range
   {
      boost::container::vector<int> out(7, 0);
      const segtrio<siter_t, siter_t, viter_t> r = segmented_transform
         (sv1.begin(), sv1.end(), sv2.begin(), test_detail::make_sentinel(sv2.end()), out.begin(), minus_vals());
      BOOST_TEST(r.first == test_detail::iter_at(sv1, 4));
      BOOST_TEST(r.second == sv2.end());
      BOOST_TEST(r.third == out.begin() + 4);
      for(std::size_t i = 0; i != 7; ++i)
         BOOST_TEST_EQ(out[i], i < 4 ? -9*int(i + 1) : 0);
   }
}

void test_transform2_sentinel()
{
   test_detail::seg_vector<int> sv1;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   sv1.add_segment_range(a1, a1 + 3);
   sv1.add_segment_range(a2, a2 + 2);

   test_detail::seg_vector<int> sv2;
   int b1[] = {10};
   int b2[] = {20, 30, 40, 50};
   sv2.add_segment_range(b1, b1 + 1);
   sv2.add_segment_range(b2, b2 + 4);

   typedef test_detail::seg_vector<int>::iterator siter_t;
   typedef boost::container::vector<int>::iterator viter_t;

   //Segmented first range with a sentinel
   {
      test_detail::seg_vector<int> out;
      out.add_segment(4, 0);
      out.add_segment(1, 0);
      const segtrio<siter_t, siter_t, siter_t> r = segmented_transform
         (sv1.begin(), test_detail::make_sentinel(sv1.end()), sv2.begin(), sv2.end(), out.begin(), minus_vals());
      BOOST_TEST(r.first == sv1.end());
      BOOST_TEST(r.second == sv2.end());
      BOOST_TEST(r.third == out.end());
      siter_t it = out.begin();
      for(int i = 1; i <= 5; ++i, ++it)
         BOOST_TEST_EQ(*it, -9*i);
   }
   //Non-segmented first range with a sentinel
   {
      boost::container::vector<int> in1;
      in1.push_back(3);
      in1.push_back(4);
      in1.push_back(5);
      boost::container::vector<int> out(3, 0);
      const segtrio<viter_t, siter_t, viter_t> r = segmented_transform
         (in1.begin(), test_detail::make_sentinel(in1.end()), sv2.begin(), sv2.end(), out.begin(), minus_vals());
      BOOST_TEST(r.first == in1.end());
      BOOST_TEST(r.second == test_detail::iter_at(sv2, 3));
      BOOST_TEST(r.third == out.end());
      BOOST_TEST_EQ(out[0], -7);
      BOOST_TEST_EQ(out[1], -16);
      BOOST_TEST_EQ(out[2], -25);
   }
}

void test_transform2_seg2()
{
   test_detail::seg2_vector<int> sv1;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   int a3[] = {6, 7, 8, 9};
   sv1.add_flat_segment_range(a1, a1 + 3);
   sv1.add_flat_segment_range(a2, a2 + 2);
   sv1.add_flat_segment_range(a3, a3 + 4);

   test_detail::seg_vector<int> sv2;
   int b1[] = {10, 20, 30, 40};
   int b2[] = {50, 60, 70, 80, 90};
   sv2.add_segment_range(b1, b1 + 4);
   sv2.add_segment_range(b2, b2 + 5);

   test_detail::seg2_vector<int> out;
   {
      test_detail::seg_vector<int> s1; s1.add_segment(5, 0);
      test_detail::seg_vector<int> s2; s2.add_segment(1, 0); s2.add_segment(3, 0);
      out.add_segment(s1);
      out.add_segment(s2);
   }

   typedef test_detail::seg2_vector<int>::iterator s2iter_t;
   typedef test_detail::seg_vector<int>::iterator siter_t;
   typedef boost::container::vector<int>::iterator viter_t;
   const segtrio<s2iter_t, siter_t, s2iter_t> r = segmented_transform
      (sv1.begin(), sv1.end(), sv2.begin(), sv2.end(), out.begin(), minus_vals());

   BOOST_TEST(r.first == sv1.end());
   BOOST_TEST(r.second == sv2.end());
   BOOST_TEST(r.third == out.end());
   s2iter_t it = out.begin();
   for(int i = 1; i <= 9; ++i, ++it)
      BOOST_TEST_EQ(*it, -9*i);

   //Two-level second range, non-segmented first range and output
   {
      boost::container::vector<int> in1;
      for(int i = 1; i <= 9; ++i)
         in1.push_back(100*i);
      boost::container::vector<int> out2(9, 0);
      const segtrio<viter_t, s2iter_t, viter_t> r2 = segmented_transform
         (in1.begin(), in1.end(), sv1.begin(), sv1.end(), out2.begin(), minus_vals());
      BOOST_TEST(r2.first == in1.end());
      BOOST_TEST(r2.second == sv1.end());
      BOOST_TEST(r2.third == out2.end());
      for(int i = 1; i <= 9; ++i)
         BOOST_TEST_EQ(out2[std::size_t(i - 1)], 99*i);
   }
}

void test_transform2_empty()
{
   typedef deque<int>::iterator diter_t;
   typedef boost::container::vector<int>::iterator viter_t;

   //Empty ranges: the segment of the end() of an empty deque is not read
   deque<int> d1, d2, d3;
   const segtrio<diter_t, diter_t, diter_t> r1 = segmented_transform
      (d1.begin(), d1.end(), d2.begin(), d2.end(), d3.begin(), minus_vals());
   BOOST_TEST(r1.third == d3.begin());

   boost::container::vector<int> v1;
   const segtrio<viter_t, diter_t, diter_t> r2 = segmented_transform
      (v1.begin(), v1.end(), d2.begin(), d2.end(), d3.begin(), minus_vals());
   BOOST_TEST(r2.third == d3.begin());

   boost::container::vector<int> v2;
   const segtrio<viter_t, viter_t, diter_t> r3 = segmented_transform
      (v1.begin(), v1.end(), v2.begin(), v2.end(), d3.begin(), minus_vals());
   BOOST_TEST(r3.third == d3.begin());

   //Empty second range, first range not empty
   boost::container::vector<int> v3(3, 1);
   const segtrio<viter_t, diter_t, diter_t> r4 = segmented_transform
      (v3.begin(), v3.end(), d2.begin(), d2.end(), d3.begin(), minus_vals());
   BOOST_TEST(r4.first == v3.begin());
   BOOST_TEST(r4.second == d2.end());
   BOOST_TEST(r4.third == d3.begin());

   //Empty output, input ranges not empty
   const segtrio<viter_t, viter_t, diter_t> r5 = segmented_transform
      (v3.begin(), v3.end(), v3.begin(), v3.end(), d3.begin(), d3.end(), minus_vals());
   BOOST_TEST(r5.first == v3.begin());
   BOOST_TEST(r5.second == v3.begin());
   BOOST_TEST(r5.third == d3.end());

   test_detail::seg_vector<int> sv;
   boost::container::vector<int> out;
   typedef test_detail::seg_vector<int>::iterator siter_t;
   const segtrio<siter_t, siter_t, viter_t> r6 = segmented_transform
      (sv.begin(), sv.end(), sv.begin(), sv.end(), out.begin(), minus_vals());
   BOOST_TEST(r6.third == out.begin());
}

void test_transform2_in_place()
{
   int a1[] = {11, 12, 13};
   int a2[] = {14, 15};
   int b1[] = {1};
   int b2[] = {2, 3, 4, 5};
   typedef test_detail::seg_vector<int>::iterator siter_t;

   //The output is the first range
   {
      test_detail::seg_vector<int> sv1;
      sv1.add_segment_range(a1, a1 + 3);
      sv1.add_segment_range(a2, a2 + 2);
      test_detail::seg_vector<int> sv2;
      sv2.add_segment_range(b1, b1 + 1);
      sv2.add_segment_range(b2, b2 + 4);
      const segtrio<siter_t, siter_t, siter_t> r = segmented_transform
         (sv1.begin(), sv1.end(), sv2.begin(), sv2.end(), sv1.begin(), minus_vals());
      BOOST_TEST(r.third == sv1.end());
      siter_t it = sv1.begin();
      for(int i = 0; i < 5; ++i, ++it)
         BOOST_TEST_EQ(*it, 10);
   }
   //The output is the second range
   {
      test_detail::seg_vector<int> sv1;
      sv1.add_segment_range(a1, a1 + 3);
      sv1.add_segment_range(a2, a2 + 2);
      test_detail::seg_vector<int> sv2;
      sv2.add_segment_range(b1, b1 + 1);
      sv2.add_segment_range(b2, b2 + 4);
      const segtrio<siter_t, siter_t, siter_t> r = segmented_transform
         (sv1.begin(), sv1.end(), sv2.begin(), sv2.end(), sv2.begin(), minus_vals());
      BOOST_TEST(r.third == sv2.end());
      siter_t it = sv2.begin();
      for(int i = 0; i < 5; ++i, ++it)
         BOOST_TEST_EQ(*it, 10);
   }
   //Contiguous ranges: the output is the first range, then the second range
   {
      boost::container::vector<int> v1;
      boost::container::vector<int> v2;
      for(int i = 0; i < 8; ++i) {
         v1.push_back(3*i);
         v2.push_back(i);
      }
      segmented_transform(v1.begin(), v1.end(), v2.begin(), v2.end(), v1.begin(), minus_vals());
      for(std::size_t i = 0; i != 8; ++i)
         BOOST_TEST_EQ(v1[i], int(2*i));
      segmented_transform(v1.begin(), v1.end(), v2.begin(), v2.end(), v2.begin(), v2.end(), minus_vals());
      for(std::size_t i = 0; i != 8; ++i)
         BOOST_TEST_EQ(v2[i], int(i));
   }
}

void test_transform2_bounded()
{
   test_detail::seg_vector<int> sv1;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5, 6, 7};
   sv1.add_segment_range(a1, a1 + 3);
   sv1.add_segment_range(a2, a2 + 4);

   test_detail::seg_vector<int> sv2;
   int b1[] = {10, 20};
   int b2[] = {30, 40, 50, 60, 70, 80};
   sv2.add_segment_range(b1, b1 + 2);
   sv2.add_segment_range(b2, b2 + 6);

   typedef test_detail::seg_vector<int>::iterator siter_t;
   typedef boost::container::vector<int>::iterator viter_t;

   //The output ends first, inside a segment of each input range
   {
      test_detail::seg_vector<int> out;
      out.add_segment(1, 0);
      out.add_segment(4, 0);
      const segtrio<siter_t, siter_t, siter_t> r = segmented_transform
         ( sv1.begin(), sv1.end(), sv2.begin(), sv2.end()
         , out.begin(), test_detail::iter_at(out, 4), minus_vals());
      BOOST_TEST(r.first == test_detail::iter_at(sv1, 4));
      BOOST_TEST(r.second == test_detail::iter_at(sv2, 4));
      BOOST_TEST(r.third == test_detail::iter_at(out, 4));
      int k = 0;
      for(siter_t it = out.begin(); it != out.end(); ++it, ++k)
         BOOST_TEST_EQ(*it, k < 4 ? -9*(k + 1) : 0);
   }
   //The first range ends first
   {
      boost::container::vector<int> out(9, 0);
      const segtrio<siter_t, siter_t, viter_t> r = segmented_transform
         (sv1.begin(), sv1.end(), sv2.begin(), sv2.end(), out.begin(), out.end(), minus_vals());
      BOOST_TEST(r.first == sv1.end());
      BOOST_TEST(r.second == test_detail::iter_at(sv2, 7));
      BOOST_TEST(r.third == out.begin() + 7);
      for(std::size_t i = 0; i != 9; ++i)
         BOOST_TEST_EQ(out[i], i < 7 ? -9*int(i + 1) : 0);
   }
   //The second range ends first
   {
      boost::container::vector<int> out(9, 0);
      const segtrio<siter_t, siter_t, viter_t> r = segmented_transform
         ( sv1.begin(), sv1.end(), sv2.begin(), test_detail::iter_at(sv2, 5)
         , out.begin(), out.end(), minus_vals());
      BOOST_TEST(r.first == test_detail::iter_at(sv1, 5));
      BOOST_TEST(r.second == test_detail::iter_at(sv2, 5));
      BOOST_TEST(r.third == out.begin() + 5);
      for(std::size_t i = 0; i != 9; ++i)
         BOOST_TEST_EQ(out[i], i < 5 ? -9*int(i + 1) : 0);
   }
   //Non-segmented input ranges, segmented output that ends first
   {
      boost::container::vector<int> in1;
      boost::container::vector<int> in2;
      for(int i = 1; i <= 8; ++i) {
         in1.push_back(i);
         in2.push_back(10*i);
      }
      test_detail::seg_vector<int> out;
      out.add_segment(2, 0);
      out.add_segment(2, 0);
      out.add_segment(3, 0);
      const segtrio<viter_t, viter_t, siter_t> r = segmented_transform
         ( in1.begin(), in1.end(), in2.begin(), in2.end()
         , test_detail::iter_at(out, 1), test_detail::iter_at(out, 6), minus_vals());
      BOOST_TEST(r.first == in1.begin() + 5);
      BOOST_TEST(r.second == in2.begin() + 5);
      BOOST_TEST(r.third == test_detail::iter_at(out, 6));
      int k = 0;
      for(siter_t it = out.begin(); it != out.end(); ++it, ++k)
         BOOST_TEST_EQ(*it, (k >= 1 && k < 6) ? -9*k : 0);
   }
}

void test_transform2_deque()
{
   //The three ranges begin at different offsets, so they cross the segment
   //ends at different positions
   typedef deque<int>::iterator diter_t;
   typedef deque<int>::const_iterator dciter_t;
   typedef boost::container::vector<int>::iterator viter_t;
   static const std::size_t sizes[] = {1u, 7u, 100u, 1000u};
   for(std::size_t k = 0; k != sizeof(sizes)/sizeof(sizes[0]); ++k) {
      const std::size_t n = sizes[k];
      deque<int> d1, d2, d3;
      for(std::size_t i = 0; i != n + 3; ++i) {
         d1.push_back(int(10*i));
         d2.push_back(int(i));
         d3.push_back(-1);
      }
      const segtrio<dciter_t, dciter_t, diter_t> r = segmented_transform
         ( d1.cbegin() + 1, d1.cbegin() + std::ptrdiff_t(n + 1)
         , d2.cbegin() + 3, d2.cend(), d3.begin() + 2, minus_vals());
      BOOST_TEST(r.first == d1.cbegin() + std::ptrdiff_t(n + 1));
      BOOST_TEST(r.second == d2.cend());
      BOOST_TEST(r.third == d3.begin() + std::ptrdiff_t(n + 2));
      for(std::size_t i = 0; i != d3.size(); ++i)
         BOOST_TEST_EQ(d3[i], (i >= 2 && i < n + 2) ? int(10*(i - 1) - (i + 1)) : -1);

      //Bounded output that ends first
      const std::size_t h = n/2u;
      deque<int> d4(n, -1);
      const segtrio<dciter_t, dciter_t, diter_t> r4 = segmented_transform
         ( d1.cbegin() + 1, d1.cbegin() + std::ptrdiff_t(n + 1)
         , d2.cbegin() + 3, d2.cend(), d4.begin(), d4.begin() + std::ptrdiff_t(h), minus_vals());
      BOOST_TEST(r4.first == d1.cbegin() + std::ptrdiff_t(1 + h));
      BOOST_TEST(r4.second == d2.cbegin() + std::ptrdiff_t(3 + h));
      BOOST_TEST(r4.third == d4.begin() + std::ptrdiff_t(h));
      for(std::size_t i = 0; i != d4.size(); ++i)
         BOOST_TEST_EQ(d4[i], i < h ? int(10*(i + 1) - (i + 3)) : -1);

      //Output to the first range
      boost::container::vector<int> v2(n, 1);
      const segtrio<diter_t, viter_t, diter_t> r2 = segmented_transform
         ( d1.begin() + 1, d1.begin() + std::ptrdiff_t(n + 1), v2.begin(), v2.end()
         , d1.begin() + 1, minus_vals());
      BOOST_TEST(r2.third == d1.begin() + std::ptrdiff_t(n + 1));
      for(std::size_t i = 0; i != d1.size(); ++i)
         BOOST_TEST_EQ(d1[i], (i >= 1 && i < n + 1) ? int(10*i - 1) : int(10*i));
   }
}

//Shape check: range 1 and range 2 are the inputs, range 3 the output.
//min(n1, n2) elements are written with an output that has no end, and
//min(n1, n2, n3) with a bounded output.
struct transform2_shape_check
{
   bool bounded;

   explicit transform2_shape_check(bool b) : bounded(b) {}

   template<class C1, class C2, class C3>
   void operator()(C1& c1, std::size_t n1, const char* s1,
                   C2& c2, std::size_t n2, const char* s2,
                   C3& c3, std::size_t n3, const char* s3) const
   {
      typedef typename C1::iterator iter1_t;
      typedef typename C2::iterator iter2_t;
      typedef typename C3::iterator iter3_t;
      typedef test_detail::counting_fun<minus_vals, int> op_t;

      std::size_t m = n1 < n2 ? n1 : n2;
      if(bounded && n3 < m)
         m = n3;
      //With no end, the output must have room for min(n1, n2) elements
      if(!bounded && n3 < m)
         return;

      const boost::container::vector<int> f1 = test_detail::flatten_n_ints(c1, n1);
      const boost::container::vector<int> f2 = test_detail::flatten_n_ints(c2, n2);

      test_detail::op_counter calls;
      const segtrio<iter1_t, iter2_t, iter3_t> r = bounded
         ? segmented_transform
            ( c1.begin(), test_detail::iter_at(c1, n1), c2.begin(), test_detail::iter_at(c2, n2)
            , c3.begin(), test_detail::iter_at(c3, n3), op_t(calls, minus_vals()))
         : segmented_transform
            ( c1.begin(), test_detail::iter_at(c1, n1), c2.begin(), test_detail::iter_at(c2, n2)
            , c3.begin(), op_t(calls, minus_vals()));

      BOOST_TEST(r.first == test_detail::iter_at(c1, m));
      BOOST_TEST(r.second == test_detail::iter_at(c2, m));
      BOOST_TEST(r.third == test_detail::iter_at(c3, m));
      BOOST_TEST_EQ(calls.n, m);
      BOOST_TEST(test_detail::filler_intact(c1, n1, shape_filler));
      BOOST_TEST(test_detail::filler_intact(c2, n2, shape_filler));
      BOOST_TEST(test_detail::filler_intact(c3, n3, shape_filler));

      const boost::container::vector<int> got = test_detail::flatten_n_ints(c3, n3);
      BOOST_TEST_EQ(got.size(), n3);
      for(std::size_t i = 0; i != n3; ++i)
         BOOST_TEST_EQ(got[i], i < m ? f1[i] - f2[i] : shape_fill);

      //The inputs are read-only
      BOOST_TEST(test_detail::flatten_n_ints(c1, n1) == f1);
      BOOST_TEST(test_detail::flatten_n_ints(c2, n2) == f2);

      BOOST_TEST(s1 != 0 && s2 != 0 && s3 != 0);
   }
};

const int shape_src2_vals[] = {40, 10, 30, 70, 20, 60, 50, 90, 80, 0};

void test_transform2_shape_matrix()
{
   static const std::size_t sizes[][3] =
      { {0, 0, 0}, {1, 1, 1}, {1, 3, 2}, {3, 1, 2}, {2, 2, 2}, {3, 3, 3}, {3, 5, 6}
      , {5, 3, 4}, {5, 5, 5}, {5, 6, 7}, {5, 6, 2}, {6, 5, 0} };

   for(std::size_t i = 0; i != sizeof(sizes)/sizeof(sizes[0]); ++i) {
      test_detail::for_each_shape3_all_fwd_and_better<int, int, int>
         ( shape_src_vals, sizes[i][0], shape_src2_vals, sizes[i][1]
         , shape_dst_vals, sizes[i][2], shape_filler, transform2_shape_check(false));
      test_detail::for_each_shape3_all_fwd_and_better<int, int, int>
         ( shape_src_vals, sizes[i][0], shape_src2_vals, sizes[i][1]
         , shape_dst_vals, sizes[i][2], shape_filler, transform2_shape_check(true));
   }
}

//Contiguous binary leaf: the input ranges can be the same range, and the
//output can be one or both input ranges
void test_transform2_contiguous_aliasing()
{
   typedef boost::container::vector<int>::iterator viter_t;
   boost::container::vector<int> v;
   for(int i = 0; i < 10; ++i)
      v.push_back(i);
   //Same input range, separate output
   {
      boost::container::vector<int> out(10, 0);
      const segtrio<viter_t, viter_t, viter_t> r = segmented_transform
         (v.begin(), v.end(), v.begin(), v.end(), out.begin(), minus_vals());
      BOOST_TEST(r.third == out.end());
      for(std::size_t i = 0; i != 10; ++i)
         BOOST_TEST_EQ(out[i], 0);
   }
   //Same input range, and the output is that range
   {
      boost::container::vector<int> w(v);
      segmented_transform(w.begin(), w.end(), w.begin(), w.end(), w.begin(), minus_vals());
      for(std::size_t i = 0; i != 10; ++i)
         BOOST_TEST_EQ(w[i], 0);
   }
   //Input const_iterator and output iterator of the same range
   {
      boost::container::vector<int> w(v);
      const boost::container::vector<int> &cw = w;
      segmented_transform(cw.begin(), cw.end(), w.begin(), times_two());
      for(std::size_t i = 0; i != 10; ++i)
         BOOST_TEST_EQ(w[i], int(2*i));
      segmented_transform(cw.begin(), cw.end(), v.begin(), v.end(), w.begin(), minus_vals());
      for(std::size_t i = 0; i != 10; ++i)
         BOOST_TEST_EQ(w[i], int(i));
   }
   //Deque segments: separate input ranges, output to the second one
   {
      deque<int> d1, d2;
      for(int i = 0; i < 1000; ++i) {
         d1.push_back(3*i);
         d2.push_back(i);
      }
      const segtrio<deque<int>::iterator, deque<int>::iterator, deque<int>::iterator> r = segmented_transform
         (d1.begin() + 1, d1.end(), d2.begin() + 1, d2.end(), d2.begin() + 1, minus_vals());
      BOOST_TEST(r.third == d2.end());
      BOOST_TEST_EQ(d2[0], 0);
      for(std::size_t i = 1; i != 1000; ++i)
         BOOST_TEST_EQ(d2[i], int(2*i));
   }
}

struct add_unreachable_op
{
   int operator()(int a, int b) const { return a + b; }
};

//A random-access range ended by unreachable_sentinel_t: the end of the other
//range or of the destination stops the transform
void test_transform2_unreachable_range()
{
   typedef boost::container::vector<int>::iterator iter_t;
   typedef segtrio<iter_t, iter_t, iter_t> trio_t;
   const int a[] = {1, 2, 3, 4, 5, 6};
   const int b[] = {10, 20, 30};
   boost::container::vector<int> va(a, a + 6), vb(b, b + 3);
   //The first range has no end: the second range ends first
   {
      boost::container::vector<int> out(5, 0);
      const trio_t r = segmented_transform
         ( va.begin(), unreachable_sentinel_t(), vb.begin(), vb.end()
         , out.begin(), out.end(), add_unreachable_op());
      BOOST_TEST(r.first == va.begin() + 3);
      BOOST_TEST(r.second == vb.end());
      BOOST_TEST(r.third == out.begin() + 3);
      const int outexp[] = {11, 22, 33};
      for(std::size_t i = 0; i != 3u; ++i)
         BOOST_TEST_EQ(out[i], outexp[i]);
      for(std::size_t i = 3u; i != 5u; ++i)
         BOOST_TEST_EQ(out[i], 0);
   }
   //The second range has no end: the destination ends first
   {
      boost::container::vector<int> out(5, 0);
      const trio_t r = segmented_transform
         ( va.begin(), va.end(), vb.begin(), unreachable_sentinel_t()
         , out.begin(), out.begin() + 2, add_unreachable_op());
      BOOST_TEST(r.first == va.begin() + 2);
      BOOST_TEST(r.second == vb.begin() + 2);
      BOOST_TEST(r.third == out.begin() + 2);
      const int outexp[] = {11, 22};
      for(std::size_t i = 0; i != 2u; ++i)
         BOOST_TEST_EQ(out[i], outexp[i]);
      for(std::size_t i = 2u; i != 5u; ++i)
         BOOST_TEST_EQ(out[i], 0);
   }
}

//The output overlaps the input: the result must be the result of a simple loop
template<class Cont>
void test_transform_overlap_impl(std::size_t in, std::size_t out)
{
   const std::size_t n = 64u, count = 60u;
   Cont c1, c2, c3;
   for(std::size_t i = 0; i != n; ++i) {
      const int v = int(i*i); //Not consecutive, so a wrong read is detected
      c1.push_back(v);
      c2.push_back(v);
      c3.push_back(v);
   }
   const Cont other(c1);
   typedef typename Cont::difference_type diff_t;
   const diff_t din = diff_t(in), dout = diff_t(out), dcount = diff_t(count);

   segmented_transform(c1.begin() + din, c1.begin() + din + dcount, c1.begin() + dout, negate_val());
   segmented_transform(c2.begin() + din, c2.begin() + din + dcount, other.begin(), other.end(), c2.begin() + dout, minus_vals());
   segmented_transform(other.begin(), other.end(), c3.begin() + din, c3.begin() + din + dcount, c3.begin() + dout, minus_vals());

   Cont e1(other), e2(other), e3(other);
   for(std::size_t i = 0; i != count; ++i) {
      e1[out + i] = -e1[in + i];
      e2[out + i] = e2[in + i] - other[i];
      e3[out + i] = other[i] - e3[in + i];
   }
   BOOST_TEST(c1 == e1);
   BOOST_TEST(c2 == e2);
   BOOST_TEST(c3 == e3);
}

void test_transform_overlap()
{
   test_transform_overlap_impl< boost::container::vector<int> >(0u, 1u);
   test_transform_overlap_impl< boost::container::vector<int> >(1u, 0u);
   test_transform_overlap_impl< deque<int> >(0u, 1u);
   test_transform_overlap_impl< deque<int> >(1u, 0u);
}

int main()
{
   test_transform_full_range();
   test_transform_empty();
   test_transform_single_segment();
   test_transform_single_segment_interior();
   test_transform_single_segment_empty_mid();
   test_transform_single_segment_sentinel();
   test_transform_single_segment_seg2_outer();
   test_transform_single_segment_seg2_both();
   test_transform_non_segmented();
   test_transform_sentinel_segmented();
   test_transform_sentinel_non_segmented();
   test_transform_seg2();
   test_transform_segmented_output();
   test_transform_seg2_to_seg2();
   test_transform_seg_to_seg_misaligned();
   test_transform_single_segment_src_multi_dst();
   test_transform_single_segment_src_and_dst();
   test_transform_single_segment_dst_from_flat();

   test_transform_shape_matrix();
   test_transform_operation_count();
   test_transform_contiguous();
   test_transform2_seg_seg_to_flat();
   test_transform2_flat_seg_to_seg();
   test_transform2_flat_flat_to_seg();
   test_transform2_non_segmented();
   test_transform2_sentinel();
   test_transform2_seg2();
   test_transform2_empty();
   test_transform2_in_place();
   test_transform2_deque();
   test_transform2_shape_matrix();
   test_transform_bounded_seg_to_flat();
   test_transform_bounded_to_seg();
   test_transform_bounded_deque();
   test_transform_bounded_shape_matrix();
   test_transform2_second_ends_first();
   test_transform2_bounded();
   test_transform2_contiguous_aliasing();
   test_transform2_unreachable_range();
   test_transform_overlap();
   return boost::report_errors();
}
