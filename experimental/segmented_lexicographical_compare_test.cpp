//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2025-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#include <boost/container/experimental/segmented_lexicographical_compare.hpp>
#include "../test/lightweight_test.hpp"
#include "segmented_test_helper.hpp"
#include <boost/container/vector.hpp>
#include <algorithm>
#include <limits>

using namespace boost::container;

struct lex_less_int
{
   bool operator()(int a, int b) const { return a < b; }
};

struct lex_greater_int
{
   bool operator()(int a, int b) const { return a > b; }
};

void test_lex_basic()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);

   int eq[]      = {1, 2, 3, 4, 5};
   int greater[] = {1, 2, 3, 4, 6};
   int less[]    = {1, 2, 3, 4, 4};
   int longer[]  = {1, 2, 3, 4, 5, 0};
   int shorter[] = {1, 2, 3, 4};

   BOOST_TEST(!segmented_lexicographical_compare(sv.begin(), sv.end(), eq, eq + 5));
   BOOST_TEST( segmented_lexicographical_compare(sv.begin(), sv.end(), greater, greater + 5));
   BOOST_TEST(!segmented_lexicographical_compare(sv.begin(), sv.end(), less, less + 5));
   BOOST_TEST( segmented_lexicographical_compare(sv.begin(), sv.end(), longer, longer + 6));
   BOOST_TEST(!segmented_lexicographical_compare(sv.begin(), sv.end(), shorter, shorter + 4));

   //Reversed argument order
   BOOST_TEST(!segmented_lexicographical_compare(eq, eq + 5, sv.begin(), sv.end()));
   BOOST_TEST(!segmented_lexicographical_compare(greater, greater + 5, sv.begin(), sv.end()));
   BOOST_TEST( segmented_lexicographical_compare(less, less + 5, sv.begin(), sv.end()));
   BOOST_TEST(!segmented_lexicographical_compare(longer, longer + 6, sv.begin(), sv.end()));
   BOOST_TEST( segmented_lexicographical_compare(shorter, shorter + 4, sv.begin(), sv.end()));
}

void test_lex_empty()
{
   test_detail::seg_vector<int> sv;
   int one[] = {1};
   BOOST_TEST(!segmented_lexicographical_compare(sv.begin(), sv.end(), one, one));
   BOOST_TEST( segmented_lexicographical_compare(sv.begin(), sv.end(), one, one + 1));
   BOOST_TEST(!segmented_lexicographical_compare(one, one + 1, sv.begin(), sv.end()));
}

void test_lex_comp_and_mixed_types()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {5, 4};
   int a2[] = {3};
   sv.add_segment_range(a1, a1 + 2);
   sv.add_segment_range(a2, a2 + 1);

   //With "greater" the order is reversed
   int r1[] = {5, 4, 2};
   int r2[] = {5, 4, 4};
   BOOST_TEST( segmented_lexicographical_compare(sv.begin(), sv.end(), r1, r1 + 3, lex_greater_int()));
   BOOST_TEST(!segmented_lexicographical_compare(sv.begin(), sv.end(), r2, r2 + 3, lex_greater_int()));

   //The default comparison works with two different element types
   long l1[] = {5L, 4L, 4L};
   long l2[] = {5L, 4L, 3L};
   BOOST_TEST( segmented_lexicographical_compare(sv.begin(), sv.end(), l1, l1 + 3));
   BOOST_TEST(!segmented_lexicographical_compare(sv.begin(), sv.end(), l2, l2 + 3));
}

//The default comparison with several element types, against
//std::lexicographical_compare. The ranges are segmented (double walk),
//mixed with plain arrays (general walk), and include NaN for double, which
//is neither less nor greater than other values but not equal to them.
enum lex_enum { lex_e0, lex_e1, lex_e2, lex_e3 };

template<class T>
void test_lex_default_paths_type(const T* v1, std::size_t n1, const T* v2, std::size_t n2)
{
   test_detail::seg_vector<T> s1, s2;
   //Different segment boundaries in the two ranges
   for(std::size_t i = 0; i < n1; i += 2)
      s1.add_segment_range(v1 + i, v1 + (i + 2 < n1 ? i + 2 : n1));
   for(std::size_t i = 0; i < n2; i += 3)
      s2.add_segment_range(v2 + i, v2 + (i + 3 < n2 ? i + 3 : n2));
   const bool expected = std::lexicographical_compare(v1, v1 + n1, v2, v2 + n2);
   BOOST_TEST(segmented_lexicographical_compare(s1.begin(), s1.end(), s2.begin(), s2.end()) == expected);
   BOOST_TEST(segmented_lexicographical_compare(v1, v1 + n1, s2.begin(), s2.end()) == expected);
   BOOST_TEST(segmented_lexicographical_compare(s1.begin(), s1.end(), v2, v2 + n2) == expected);
   BOOST_TEST(segmented_lexicographical_compare(v1, v1 + n1, v2, v2 + n2) == expected);
}

template<class T>
void test_lex_default_paths_all(const T* v, std::size_t n)
{
   //Every prefix of v against every prefix of v, and v against itself with
   //one element changed to each other value of v.
   for(std::size_t n1 = 0; n1 <= n; ++n1)
      for(std::size_t n2 = 0; n2 <= n; ++n2)
         test_lex_default_paths_type(v, n1, v, n2);
   T w[8];
   for(std::size_t pos = 0; pos != n; ++pos) {
      for(std::size_t k = 0; k != n; ++k) {
         for(std::size_t i = 0; i != n; ++i) w[i] = v[i];
         w[pos] = v[k];
         test_lex_default_paths_type(v, n, w, n);
         test_lex_default_paths_type(w, n, v, n);
      }
   }
}

void test_lex_default_paths()
{
   const int ints[] = { 3, -1, 7, 0, 7, 2 };
   test_lex_default_paths_all(ints, 6u);

   const unsigned char uchars[] = { 200, 1, 0, 255, 1, 7 };
   test_lex_default_paths_all(uchars, 6u);

   const signed char schars[] = { -100, 1, 0, 127, 1, -1 };
   test_lex_default_paths_all(schars, 6u);

   const char chars[] = { 'a', '\xC8', 0, 'z', '\x01', '\x7F' };
   test_lex_default_paths_all(chars, 6u);

   const bool bools[] = { true, false, false, true, true };
   test_lex_default_paths_all(bools, 5u);

   const lex_enum enums[] = { lex_e2, lex_e0, lex_e3, lex_e1, lex_e1 };
   test_lex_default_paths_all(enums, 5u);

   int arr[6] = {};
   int* const ptrs[] = { arr + 4, arr + 1, arr + 5, arr, arr + 1 };
   test_lex_default_paths_all(ptrs, 5u);

   const double nan = std::numeric_limits<double>::quiet_NaN();
   const double doubles[] = { 1.5, nan, -0.0, 0.0, nan, 2.0 };
   test_lex_default_paths_all(doubles, 6u);
}

//////////////////////////////////////////////////////////////////////////////
// Shape matrix: every segmentation shape of both ranges, all lengths, and a
// difference (lower or higher) at every position of the common prefix. The
// reference answer is std::lexicographical_compare on flat copies.
//
// The comparator calls are counted: lexicographical_compare permits at most
// 2 * min(N1, N2) of them. The guard element after each range holds a value
// lower than every element, so a walk past the end of a range changes the
// result.
//////////////////////////////////////////////////////////////////////////////

struct lex_shape_check
{
   void report(const char* s1, std::size_t n1, const char* s2, std::size_t n2) const
   {
      BOOST_LIGHTWEIGHT_TEST_OSTREAM
         << "   shapes \"" << s1 << "\" / \"" << s2 << "\", n1 = " << n1
         << ", n2 = " << n2 << std::endl;
   }

   template<class C1, class C2>
   void operator()(C1& c1, std::size_t n1, const char* s1,
                   C2& c2, std::size_t n2, const char* s2) const
   {
      const boost::container::vector<int> f1 = test_detail::flatten_n_ints(c1, n1);
      const boost::container::vector<int> f2 = test_detail::flatten_n_ints(c2, n2);
      const bool expected = std::lexicographical_compare(f1.begin(), f1.end(), f2.begin(), f2.end());

      test_detail::op_counter calls;
      const bool got = segmented_lexicographical_compare
         ( c1.begin(), test_detail::iter_at(c1, n1), c2.begin(), test_detail::iter_at(c2, n2)
         , test_detail::counting_pred(calls, lex_less_int()));
      if(!BOOST_TEST(got == expected))
         this->report(s1, n1, s2, n2);
      if(!BOOST_TEST(calls.n <= 2u * (n1 < n2 ? n1 : n2)))
         this->report(s1, n1, s2, n2);

      //Default comparison
      if(!BOOST_TEST(segmented_lexicographical_compare
            (c1.begin(), test_detail::iter_at(c1, n1), c2.begin(), test_detail::iter_at(c2, n2)) == expected))
         this->report(s1, n1, s2, n2);

      if(!BOOST_TEST(test_detail::filler_intact(c1, n1, -999)))
         this->report(s1, n1, s2, n2);
      if(!BOOST_TEST(test_detail::filler_intact(c2, n2, -999)))
         this->report(s1, n1, s2, n2);
   }
};

void test_lex_shape_matrix()
{
   const std::size_t sizes[] = { 0u, 1u, 2u, 5u, 9u };
   const std::size_t ns = sizeof(sizes)/sizeof(sizes[0]);

   for(std::size_t s1 = 0; s1 != ns; ++s1) {
      for(std::size_t s2 = 0; s2 != ns; ++s2) {
         const std::size_t n1 = sizes[s1];
         const std::size_t n2 = sizes[s2];
         const std::size_t common = n1 < n2 ? n1 : n2;

         int v1[10] = {};
         int v2[10] = {};
         for(std::size_t i = 0; i != n1; ++i) v1[i] = int(i) + 1;
         for(std::size_t i = 0; i != n2; ++i) v2[i] = int(i) + 1;

         //Equal common prefix
         test_detail::for_each_shape2_all_fwd_and_better<int, int>
            (v1, n1, v2, n2, -999, lex_shape_check());

         //A lower and a higher element at each position of the common prefix
         for(std::size_t bad = 0; bad != common; ++bad) {
            int w2[10];
            for(std::size_t i = 0; i != n2; ++i) w2[i] = v2[i];
            w2[bad] = v2[bad] - 1;
            test_detail::for_each_shape2_all_fwd_and_better<int, int>
               (v1, n1, w2, n2, -999, lex_shape_check());
            w2[bad] = v2[bad] + 1;
            test_detail::for_each_shape2_all_fwd_and_better<int, int>
               (v1, n1, w2, n2, -999, lex_shape_check());
         }
      }
   }
}

//Segmented second range closed by a sentinel
void test_lex_sentinel_second_range_segmented()
{
   test_detail::seg_vector<int> sv;
   int a1[] = {1, 2, 3};
   int a2[] = {4, 5};
   sv.add_segment_range(a1, a1 + 3);
   sv.add_segment_range(a2, a2 + 2);

   int eq[]      = {1, 2, 3, 4, 5};
   int less[]    = {1, 2, 3, 4, 4};
   int greater[] = {1, 2, 3, 5, 0};
   int shorter[] = {1, 2, 3, 4};
   int longer[]  = {1, 2, 3, 4, 5, 6};
   BOOST_TEST(!segmented_lexicographical_compare(eq, eq + 5, sv.begin(), test_detail::make_sentinel(sv.end())));
   BOOST_TEST( segmented_lexicographical_compare(less, less + 5, sv.begin(), test_detail::make_sentinel(sv.end())));
   BOOST_TEST(!segmented_lexicographical_compare(greater, greater + 5, sv.begin(), test_detail::make_sentinel(sv.end())));
   BOOST_TEST( segmented_lexicographical_compare(shorter, shorter + 4, sv.begin(), test_detail::make_sentinel(sv.end())));
   BOOST_TEST(!segmented_lexicographical_compare(longer, longer + 6, sv.begin(), test_detail::make_sentinel(sv.end())));
   BOOST_TEST(!segmented_lexicographical_compare
      (sv.begin(), test_detail::make_sentinel(sv.end()), sv.begin(), test_detail::make_sentinel(sv.end())));
}

int main()
{
   test_lex_basic();
   test_lex_empty();
   test_lex_comp_and_mixed_types();
   test_lex_shape_matrix();
   test_lex_default_paths();
   test_lex_sentinel_second_range_segmented();
   return boost::report_errors();
}
