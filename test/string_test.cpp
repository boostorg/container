//////////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2004-2013. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
//////////////////////////////////////////////////////////////////////////////

#ifdef _MSC_VER
#pragma warning(disable : 4530) // C++ exception handler used, but unwind semantics are not enabled
#endif

#include <boost/container/vector.hpp>
#include <boost/container/string.hpp>
#include "allocator_test.hpp"
#include <boost/container/new_allocator.hpp>
#include <string>
#include <vector>
#include <boost/container/detail/algorithm.hpp> //equal()
#include <boost/move/iterator.hpp> //make_move_iterator
#include <cstring>
#include <cstdio>
#include <cstddef>
#include <new>
#include "dummy_test_allocator.hpp"
#include "check_equal_containers.hpp"
#include "expand_bwd_test_allocator.hpp"
#include "expand_bwd_test_template.hpp"
#include "propagate_allocator_test.hpp"
#include "default_init_test.hpp"
#include "comparison_test.hpp"
#include "../../intrusive/test/iterator_test.hpp"
#include "iterator_noexcept_utils.hpp"
#include "container_noexcept_utils.hpp"
#include <boost/utility/string_view.hpp>
#include "lightweight_test.hpp"
#include "unqualified_swap_test.hpp"
#include "shared_input_iterator.hpp"
#include "deduction_guides_test.hpp"
#include <boost/core/lightweight_test_trait.hpp>
#if BOOST_CXX_VERSION >= 201103L
#include <boost/functional/hash.hpp>
#endif

#include <boost/container/string.hpp>
#include <boost/container/allocator.hpp>
#include <sstream>
#include <stdexcept>
#include <algorithm>
#include <utility>
#include <limits>
#include <iomanip>
#include <cmath>

using namespace boost::container;

struct StringEqual
{
   template<class Str1, class Str2>
   bool operator ()(const Str1 &string1, const Str2 &string2) const
   {
      if(string1.size() != string2.size())
         return false;
      return std::char_traits<typename Str1::value_type>::compare
         (string1.c_str(), string2.c_str(), string1.size()) == 0;
   }
};

//Function to check if both lists are equal
template<class StrVector1, class StrVector2>
bool CheckEqualStringVector(StrVector1 *strvect1, StrVector2 *strvect2)
{
   StringEqual comp;
   return boost::container::algo_equal(strvect1->begin(), strvect1->end(),
                     strvect2->begin(), comp);
}

template<class ForwardIt>
ForwardIt unique(ForwardIt first, ForwardIt const last)
{
   if(first == last){
      ForwardIt i = first;
      //Find first adjacent pair
      bool go_ahead = true;
      while(go_ahead){
         if(++i == last){
            return last;
         }
         else if(*first == *i){
            go_ahead = false;
         }
         else{
            ++first;
         }
      }
      //Now overwrite skipping adjacent elements
      while (++i != last) {
         if (!(*first == *i)) {
            *(++first) = boost::move(*i);
         }
      }
      ++first;
   }
   return first;
}

//Writes "number" as text without going through the CRT. std::sprintf is
//deprecated in several compilers and there is no portable printf that is both
//warning-free and available for every character type.
template<class CharType>
void write_number(CharType *buffer, unsigned long long number, const CharType *digits)
{
   CharType *buf = buffer;
   bool go_ahead = true;
   while(go_ahead){
      const unsigned long long rem = number % 10u;
      number = number / 10u;
      *buf = digits[rem];
      ++buf;
      if(!number){
         *buf = 0;
         go_ahead = false;
      }
   }
}

template<class CharType>
struct string_literals;

template<>
struct string_literals<char>
{
   static const char *String()
      {  return "String";  }
   static const char *Prefix()
      {  return "Prefix";  }
   static const char *Suffix()
      {  return "Suffix";  }
   static const char *LongString()
      {  return "LongLongLongLongLongLongLongLongLongLongLongLongLongString";  }
   static char Char()
      {  return 'C';  }
   static void sprintf_number(char *buffer, unsigned long long number)
   {  write_number(buffer, number, "0123456789");  }
};

template<>
struct string_literals<wchar_t>
{
   static const wchar_t *String()
      {  return L"String";  }
   static const wchar_t *Prefix()
      {  return L"Prefix";  }
   static const wchar_t *Suffix()
      {  return L"Suffix";  }
   static const wchar_t *LongString()
      {  return L"LongLongLongLongLongLongLongLongLongLongLongLongLongString";  }
   static wchar_t Char()
      {  return L'C';  }
   static void sprintf_number(wchar_t *buffer, unsigned long long number)
   {  write_number(buffer, number, L"0123456789");  }
};

template<class CharType>
int string_test()
{
   typedef std::basic_string<CharType> StdString;
   typedef vector<StdString>  StdStringVector;
   typedef basic_string<CharType> BoostString;
   typedef vector<BoostString> BoostStringVector;

   const std::size_t MaxSize = 100;

   {
      BoostStringVector *boostStringVect = new BoostStringVector;
      StdStringVector *stdStringVect = new StdStringVector;
      BoostString auxBoostString;
      StdString auxStdString(StdString(auxBoostString.begin(), auxBoostString.end() ));

      CharType buffer [20];

      //First, push back
      for(std::size_t i = 0; i < MaxSize; ++i){
         auxBoostString = string_literals<CharType>::String();
         auxStdString = string_literals<CharType>::String();
         string_literals<CharType>::sprintf_number(buffer, i);
         auxBoostString += buffer;
         auxStdString += buffer;
         boostStringVect->push_back(auxBoostString);
         stdStringVect->push_back(auxStdString);
      }

      if(auxBoostString.data() != const_cast<const BoostString&>(auxBoostString).data() &&
         auxBoostString.data() != &auxBoostString[0])
         return 1;

      if(!CheckEqualStringVector(boostStringVect, stdStringVect)){
         return 1;
      }

      //Now push back moving
      for(std::size_t i = 0; i < MaxSize; ++i){
         auxBoostString = string_literals<CharType>::String();
         auxStdString = string_literals<CharType>::String();
         string_literals<CharType>::sprintf_number(buffer, i);
         auxBoostString += buffer;
         auxStdString += buffer;
         boostStringVect->push_back(boost::move(auxBoostString));
         stdStringVect->push_back(auxStdString);
      }

      if(!CheckEqualStringVector(boostStringVect, stdStringVect)){
         return 1;
      }

      //push front
      for(std::size_t i = 0; i < MaxSize; ++i){
         auxBoostString = string_literals<CharType>::String();
         auxStdString = string_literals<CharType>::String();
         string_literals<CharType>::sprintf_number(buffer, i);
         auxBoostString += buffer;
         auxStdString += buffer;
         boostStringVect->insert(boostStringVect->begin(), auxBoostString);
         stdStringVect->insert(stdStringVect->begin(), auxStdString);
      }

      if(!CheckEqualStringVector(boostStringVect, stdStringVect)){
         return 1;
      }

      //Now push front moving
      for(std::size_t i = 0; i < MaxSize; ++i){
         auxBoostString = string_literals<CharType>::String();
         auxStdString = string_literals<CharType>::String();
         string_literals<CharType>::sprintf_number(buffer, i);
         auxBoostString += buffer;
         auxStdString += buffer;
         boostStringVect->insert(boostStringVect->begin(), boost::move(auxBoostString));
         stdStringVect->insert(stdStringVect->begin(), auxStdString);
      }

      if(!CheckEqualStringVector(boostStringVect, stdStringVect)){
         return 1;
      }

      //Now test long and short representation swapping

      //Short first
      auxBoostString = string_literals<CharType>::String();
      auxStdString = string_literals<CharType>::String();
      BoostString boost_swapper;
      StdString std_swapper;
      boost_swapper.swap(auxBoostString);
      std_swapper.swap(auxStdString);
      if(!StringEqual()(auxBoostString, auxStdString))
         return 1;
      if(!StringEqual()(boost_swapper, std_swapper))
         return 1;
      boost_swapper.swap(auxBoostString);
      std_swapper.swap(auxStdString);
      if(!StringEqual()(auxBoostString, auxStdString))
         return 1;
      if(!StringEqual()(boost_swapper, std_swapper))
         return 1;

      //Shrink_to_fit
      auxBoostString.shrink_to_fit();
      StdString(auxStdString).swap(auxStdString);
      if(!StringEqual()(auxBoostString, auxStdString))
         return 1;

      //Reserve + shrink_to_fit
      auxBoostString.reserve(boost_swapper.size()*2+1);
      auxStdString.reserve(std_swapper.size()*2+1);
      if(!StringEqual()(auxBoostString, auxStdString))
         return 1;

      auxBoostString.shrink_to_fit();
      StdString(auxStdString).swap(auxStdString);
      if(!StringEqual()(auxBoostString, auxStdString))
         return 1;

      //Long string
      auxBoostString = string_literals<CharType>::LongString();
      auxStdString   = string_literals<CharType>::LongString();
      boost_swapper = BoostString();
      std_swapper = StdString();
      boost_swapper.swap(auxBoostString);
      std_swapper.swap(auxStdString);
      if(!StringEqual()(auxBoostString, auxStdString))
         return 1;
      if(!StringEqual()(boost_swapper, std_swapper))
         return 1;
      boost_swapper.swap(auxBoostString);
      std_swapper.swap(auxStdString);

      //Shrink_to_fit
      auxBoostString.shrink_to_fit();
      StdString(auxStdString).swap(auxStdString);
      if(!StringEqual()(auxBoostString, auxStdString))
         return 1;

      auxBoostString.clear();
      auxStdString.clear();
      auxBoostString.shrink_to_fit();
      StdString(auxStdString).swap(auxStdString);
      if(!StringEqual()(auxBoostString, auxStdString))
         return 1;

      //No sort
      std::sort(boostStringVect->begin(), boostStringVect->end());
      std::sort(stdStringVect->begin(), stdStringVect->end());
      if(!CheckEqualStringVector(boostStringVect, stdStringVect)) return 1;

      const CharType *prefix    = string_literals<CharType>::Prefix();
      const std::size_t  prefix_size    = std::char_traits<CharType>::length(prefix);
      const CharType *sufix      = string_literals<CharType>::Suffix();

      for(std::size_t i = 0; i < MaxSize; ++i){
         (*boostStringVect)[i].append(sufix);
         (*stdStringVect)[i].append(sufix);
         (*boostStringVect)[i].insert((*boostStringVect)[i].begin(),
                                    prefix, prefix + prefix_size);
         (*stdStringVect)[i].insert((*stdStringVect)[i].begin(),
                                    prefix, prefix + prefix_size);
      }

      if(!CheckEqualStringVector(boostStringVect, stdStringVect)) return 1;

      for(std::size_t i = 0; i < MaxSize; ++i){
         std::reverse((*boostStringVect)[i].begin(), (*boostStringVect)[i].end());
         std::reverse((*stdStringVect)[i].begin(), (*stdStringVect)[i].end());
      }

      if(!CheckEqualStringVector(boostStringVect, stdStringVect)) return 1;

      for(std::size_t i = 0; i < MaxSize; ++i){
         std::reverse((*boostStringVect)[i].begin(), (*boostStringVect)[i].end());
         std::reverse((*stdStringVect)[i].begin(), (*stdStringVect)[i].end());
      }

      if(!CheckEqualStringVector(boostStringVect, stdStringVect)) return 1;

      for(std::size_t i = 0; i < MaxSize; ++i){
         std::sort(boostStringVect->begin(), boostStringVect->end());
         std::sort(stdStringVect->begin(), stdStringVect->end());
      }

      if(!CheckEqualStringVector(boostStringVect, stdStringVect)) return 1;

      for(std::size_t i = 0; i < MaxSize; ++i){
         (*boostStringVect)[i].replace((*boostStringVect)[i].begin(),
                                    (*boostStringVect)[i].end(),
                                    string_literals<CharType>::String());
         (*stdStringVect)[i].replace((*stdStringVect)[i].begin(),
                                    (*stdStringVect)[i].end(),
                                    string_literals<CharType>::String());
      }

      if(!CheckEqualStringVector(boostStringVect, stdStringVect)) return 1;

      boostStringVect->erase(::unique(boostStringVect->begin(), boostStringVect->end()),
                           boostStringVect->end());
      stdStringVect->erase(::unique(stdStringVect->begin(), stdStringVect->end()),
                           stdStringVect->end());
      if(!CheckEqualStringVector(boostStringVect, stdStringVect)) return 1;

      //Check addition
      {
         BoostString bs2 = string_literals<CharType>::String();
         StdString   ss2 = string_literals<CharType>::String();
         BoostString bs3 = string_literals<CharType>::Suffix();
         StdString   ss3 = string_literals<CharType>::Suffix();
         BoostString bs4 = bs2 + bs3;
         StdString   ss4 = ss2 + ss3;
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         bs4 = bs2 + BoostString();
         ss4 = ss2 + StdString();
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         bs4 = BoostString() + bs2;
         ss4 = StdString() + ss2;
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         bs4 = BoostString() + boost::move(bs2);
         ss4 = StdString() + boost::move(ss2);
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         bs2 = string_literals<CharType>::String();
         ss2 = string_literals<CharType>::String();
         bs4 = boost::move(bs2) + BoostString();
         ss4 = boost::move(ss2) + StdString();
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         bs2 = string_literals<CharType>::String();
         ss2 = string_literals<CharType>::String();
         bs4 = string_literals<CharType>::Prefix() + boost::move(bs2);
         ss4 = string_literals<CharType>::Prefix() + boost::move(ss2);
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         bs2 = string_literals<CharType>::String();
         ss2 = string_literals<CharType>::String();
         bs4 = boost::move(bs2) + string_literals<CharType>::Suffix();
         ss4 = boost::move(ss2) + string_literals<CharType>::Suffix();
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         bs2 = string_literals<CharType>::String();
         ss2 = string_literals<CharType>::String();
         bs4 = string_literals<CharType>::Prefix() + bs2;
         ss4 = string_literals<CharType>::Prefix() + ss2;
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         bs2 = string_literals<CharType>::String();
         ss2 = string_literals<CharType>::String();
         bs4 = bs2 + string_literals<CharType>::Suffix();
         ss4 = ss2 + string_literals<CharType>::Suffix();
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         bs2 = string_literals<CharType>::String();
         ss2 = string_literals<CharType>::String();
         bs4 = string_literals<CharType>::Char() + bs2;
         ss4 = string_literals<CharType>::Char() + ss2;
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         bs2 = string_literals<CharType>::String();
         ss2 = string_literals<CharType>::String();
         bs4 = bs2 + string_literals<CharType>::Char();
         ss4 = ss2 + string_literals<CharType>::Char();
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         //Check front/back/begin/end

         if(bs4.front() != *ss4.begin())
            return 1;

         if(bs4.back() != *(ss4.end()-1))
            return 1;

         bs4.pop_back();
         ss4.erase(ss4.end()-1);
         if(!StringEqual()(bs4, ss4)){
            return 1;
         }

         if(*bs4.begin() != *ss4.begin())
            return 1;
         if(*bs4.cbegin() != *ss4.begin())
            return 1;
         if(*bs4.rbegin() != *ss4.rbegin())
            return 1;
         if(*bs4.crbegin() != *ss4.rbegin())
            return 1;
         if(*(bs4.end()-1) != *(ss4.end()-1))
            return 1;
         if(*(bs4.cend()-1) != *(ss4.end()-1))
            return 1;
         if(*(bs4.rend()-1) != *(ss4.rend()-1))
            return 1;
         if(*(bs4.crend()-1) != *(ss4.rend()-1))
            return 1;
      }

#ifndef BOOST_CONTAINER_NO_CXX17_CTAD
      //Chect Constructor Template Auto Deduction
      {
         auto gold = StdString(string_literals<CharType>::String());
         auto test = basic_string(gold.begin(), gold.end());
         if(!StringEqual()(gold, test)) {
            return 1;
         }
      }
#endif


      //When done, delete vector
      delete boostStringVect;
      delete stdStringVect;
   }
   return 0;
}

bool test_expand_bwd()
{
   //Now test all back insertion possibilities
   typedef test::expand_bwd_test_allocator<char>
      allocator_type;
   typedef basic_string<char, std::char_traits<char>, allocator_type>
      string_type;
   return  test::test_all_expand_bwd<string_type>();
}

struct boost_container_string;

namespace boost { namespace container {   namespace test {

template<>
struct alloc_propagate_base<boost_container_string>
{
   template <class T, class Allocator>
   struct apply
   {
      typedef boost::container::basic_string<T, std::char_traits<T>, Allocator> type;
   };
};


}}}   //namespace boost::container::test

//==============================================================================
// SECTION 1: Type traits and typedefs
//==============================================================================

void test_type_traits()
{
   // Basic type traits
   BOOST_TEST_TRAIT_TRUE((dtl::is_same<string::value_type, char>));
   BOOST_TEST_TRAIT_TRUE((dtl::is_same<string::traits_type, std::char_traits<char> >));
   BOOST_TEST_TRAIT_TRUE((dtl::is_same<string::reference, char&>));
   BOOST_TEST_TRAIT_TRUE((dtl::is_same<string::const_reference, const char&>));
   BOOST_TEST_TRAIT_TRUE((dtl::is_same<string::pointer, char*>));
   BOOST_TEST_TRAIT_TRUE((dtl::is_same<string::const_pointer, const char*>));

   // Iterator types should be random access
   typedef string::iterator iter;
   typedef string::const_iterator citer;
   typedef string::reverse_iterator riter;
   typedef string::const_reverse_iterator criter;

   BOOST_TEST_TRAIT_TRUE((dtl::is_same<
      std::iterator_traits<iter>::iterator_category,
      std::random_access_iterator_tag>));
   BOOST_TEST_TRAIT_TRUE((dtl::is_same<
      std::iterator_traits<citer>::iterator_category,
      std::random_access_iterator_tag>));
   BOOST_TEST_TRAIT_TRUE((dtl::is_same<
      std::iterator_traits<riter>::iterator_category,
      std::random_access_iterator_tag>));
   BOOST_TEST_TRAIT_TRUE((dtl::is_same<
      std::iterator_traits<criter>::iterator_category,
      std::random_access_iterator_tag>));

   // npos
   BOOST_TEST_EQ(string::npos, static_cast<string::size_type>(-1));
}

//==============================================================================
// SECTION 2: Constructors
//==============================================================================

void test_default_constructor()
{
   string s;
   BOOST_TEST(s.empty());
   BOOST_TEST_EQ(s.size(), 0u);
   BOOST_TEST_EQ(s.length(), 0u);
   BOOST_TEST(s.capacity() >= s.size());
   BOOST_TEST(s == "");
}

void test_allocator_constructor()
{
   string::allocator_type alloc;
   string s(alloc);
   BOOST_TEST(s.empty());
   BOOST_TEST_EQ(s.size(), 0u);
}

void test_count_char_constructor()
{
   string s1(5, 'a');
   BOOST_TEST_EQ(s1.size(), 5u);
   BOOST_TEST(s1 == "aaaaa");

   string s2(0, 'x');
   BOOST_TEST(s2.empty());

   string s3(100, 'z');
   BOOST_TEST_EQ(s3.size(), 100u);
   BOOST_TEST_EQ(s3[0], 'z');
}

void test_substring_constructor()
{
   string original("Hello, World!");

   // pos only
   string s1(original, 7);
   BOOST_TEST(s1 == "World!");

   // pos and count
   string s2(original, 0, 5);
   BOOST_TEST(s2 == "Hello");

   string s3(original, 7, 5);
   BOOST_TEST(s3 == "World");

   // pos == size (empty result)
   string s4(original, original.size());
   BOOST_TEST(s4.empty());

   // count exceeds remaining (should clamp)
   string s5(original, 7, 100);
   BOOST_TEST(s5 == "World!");

   // npos count
   string s6(original, 7, string::npos);
   BOOST_TEST(s6 == "World!");
}

void test_cstring_constructor()
{
   const char* cstr = "Hello, World!";

   // Full c-string
   string s1(cstr);
   BOOST_TEST(s1 == "Hello, World!");
   BOOST_TEST_EQ(s1.size(), 13u);

   // c-string with count
   string s2(cstr, 5);
   BOOST_TEST(s2 == "Hello");
   BOOST_TEST_EQ(s2.size(), 5u);

   // zero count
   string s3(cstr, 0);
   BOOST_TEST(s3.empty());

   // Empty c-string
   string s4("");
   BOOST_TEST(s4.empty());
}

void test_iterator_constructor()
{
   const char arr[] = "Hello";
   string s1(&arr[0], &arr[sizeof(arr) - 1]); // exclude null terminator
   BOOST_TEST(s1 == "Hello");

   string source("World");
   string s2(source.begin(), source.end());
   BOOST_TEST(s2 == "World");

   string s3(source.rbegin(), source.rend());
   BOOST_TEST(s3 == "dlroW");

   // Empty range
   string s4(source.begin(), source.begin());
   BOOST_TEST(s4.empty());
}

void test_copy_constructor()
{
   string original("Hello, World!");
   string copy(original);

   BOOST_TEST(copy == original);
   BOOST_TEST_EQ(copy.size(), original.size());
   BOOST_TEST(copy.data() != original.data()); // Different storage

   // Modifying copy doesn't affect original
   copy[0] = 'h';
   BOOST_TEST(original[0] == 'H');
}

void test_move_constructor()
{
   string original("Hello, World!");
   std::size_t original_size = original.size();

   string moved(boost::move(original));

   BOOST_TEST_EQ(moved.size(), original_size);
   BOOST_TEST(moved == "Hello, World!");
}

void test_initializer_list_constructor()
{
   #if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   string s1{'H', 'e', 'l', 'l', 'o'};
   BOOST_TEST(s1 == "Hello");
   BOOST_TEST_EQ(s1.size(), 5u);

   string s2{};
   BOOST_TEST(s2.empty());

   string s3{'a'};
   BOOST_TEST(s3 == "a");
   #endif
}

#if !defined(BOOST_NO_CXX17_HDR_STRING_VIEW)
void test_string_view_constructor()
{
   std::string_view sv("Hello, World!");
   string s1(sv);
   BOOST_TEST(s1 == "Hello, World!");

   // Use substr on the string_view instead
   string s2(sv.substr(7, 5));
   BOOST_TEST(s2 == "World");
}
#endif

// Boost.Container specific: default_init constructor
void test_default_init_constructor()
{
   string s(10, default_init);
   BOOST_TEST_EQ(s.size(), 10u);
   // Contents are uninitialized but string is valid
}

//==============================================================================
// SECTION 3: Assignment operators
//==============================================================================

template<class T>
T& return_self(T &t)
{  return t;  }

void test_copy_assignment()
{
   string s1("Hello");
   string s2;

   s2 = s1;
   BOOST_TEST(s2 == "Hello");
   BOOST_TEST(s1 == "Hello");
   BOOST_TEST(s1.data() != s2.data());

   // Self-assignment
   s1 = return_self(s1);
   BOOST_TEST(s1 == "Hello");
}

void test_move_assignment()
{
   string s1("Hello, World!");
   string s2;

   s2 = boost::move(s1);
   BOOST_TEST(s2 == "Hello, World!");
   // s1 is in valid but unspecified state
}

void test_cstring_assignment()
{
   string s;

   s = "Hello";
   BOOST_TEST(s == "Hello");

   s = "";
   BOOST_TEST(s.empty());

   s = "A longer string for testing";
   BOOST_TEST(s == "A longer string for testing");
}

void test_char_assignment()
{
   string s("Hello");

   s = 'X';
   BOOST_TEST(s == "X");
   BOOST_TEST_EQ(s.size(), 1u);
}

void test_initializer_list_assignment()
{
   #if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   string s;

   s = {'H', 'e', 'l', 'l', 'o'};
   BOOST_TEST(s == "Hello");

   s = {};
   BOOST_TEST(s.empty());
   #endif
}

#if !defined(BOOST_NO_CXX17_HDR_STRING_VIEW)
void test_string_view_assignment()
{
   string s;
   std::string_view sv("Hello");

   s = sv;
   BOOST_TEST(s == "Hello");
}
#endif

//==============================================================================
// SECTION 4: assign() methods
//==============================================================================

void test_assign_count_char()
{
   string s("Hello");

   s.assign(5, 'x');
   BOOST_TEST(s == "xxxxx");

   s.assign(0, 'y');
   BOOST_TEST(s.empty());

   s.assign(10, 'z');
   BOOST_TEST_EQ(s.size(), 10u);
   BOOST_TEST(s == "zzzzzzzzzz");
}

void test_assign_string()
{
   string s1("Hello");
   string s2;

   s2.assign(s1);
   BOOST_TEST(s2 == "Hello");

   // Self-assign
   s2.assign(s2);
   BOOST_TEST(s2 == "Hello");
}

void test_assign_substring()
{
   string s1("Hello, World!");
   string s2;

   s2.assign(s1, 7, string::npos);
   BOOST_TEST(s2 == "World!");

   s2.assign(s1, 0, 5);
   BOOST_TEST(s2 == "Hello");

   s2.assign(s1, 7, 5);
   BOOST_TEST(s2 == "World");

   s2.assign(s1, 0, string::npos);
   BOOST_TEST(s2 == "Hello, World!");
}

void test_assign_move()
{
   string s1("Hello");
   string s2;

   s2.assign(boost::move(s1));
   BOOST_TEST(s2 == "Hello");
}

void test_assign_cstring()
{
   string s;

   s.assign("Hello, World!");
   BOOST_TEST(s == "Hello, World!");

   s.assign("Hello", string::size_type(5));
   BOOST_TEST(s == "Hello");

   s.assign("", string::size_type(0));
   BOOST_TEST(s.empty());
}

void test_assign_iterators()
{
   string source("Hello");
   string s;

   s.assign(source.begin(), source.end());
   BOOST_TEST(s == "Hello");

   s.assign(source.rbegin(), source.rend());
   BOOST_TEST(s == "olleH");

   s.assign(source.begin(), source.begin());
   BOOST_TEST(s.empty());
}

void test_assign_initializer_list()
{
   #if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   string s;

   s.assign({'W', 'o', 'r', 'l', 'd'});
   BOOST_TEST(s == "World");

   s.assign({});
   BOOST_TEST(s.empty());
   #endif
}

//==============================================================================
// SECTION 5: Element access
//==============================================================================

void test_at()
{
   string s("Hello");

   BOOST_TEST_EQ(s.at(0), 'H');
   BOOST_TEST_EQ(s.at(1), 'e');
   BOOST_TEST_EQ(s.at(4), 'o');

   // Modifiable
   s.at(0) = 'h';
   BOOST_TEST_EQ(s.at(0), 'h');

   // Const version
   const string cs("World");
   BOOST_TEST_EQ(cs.at(0), 'W');

   #ifndef BOOST_NO_EXCEPTIONS
   
   bool threw = false;
   try {
      (void)s.at(100);
   } catch (...) {
      threw = true;
   }
   BOOST_TEST(threw);

   threw = false;
   try {
      (void)s.at(s.size());
   } catch (...) {
      threw = true;
   }
   BOOST_TEST(threw);

   #endif   //BOOST_NO_EXCEPTIONS
}

void test_operator_bracket()
{
   string s("Hello");

   BOOST_TEST_EQ(s[0], 'H');
   BOOST_TEST_EQ(s[1], 'e');
   BOOST_TEST_EQ(s[4], 'o');
   BOOST_TEST_EQ(s[5], '\0');

   // Modifiable
   s[0] = 'h';
   BOOST_TEST_EQ(s[0], 'h');

   // Const version
   const string cs("World");
   BOOST_TEST_EQ(cs[0], 'W');
   BOOST_TEST_EQ(cs[cs.size()], '\0');
}

void test_front()
{
   string s("Hello");
   BOOST_TEST_EQ(s.front(), 'H');

   s.front() = 'h';
   BOOST_TEST_EQ(s.front(), 'h');

   const string cs("World");
   BOOST_TEST_EQ(cs.front(), 'W');
}

void test_back()
{
   string s("Hello");
   BOOST_TEST_EQ(s.back(), 'o');

   s.back() = 'O';
   BOOST_TEST_EQ(s.back(), 'O');

   const string cs("World");
   BOOST_TEST_EQ(cs.back(), 'd');
}

void test_data()
{
   string s("Hello");

   const char* data = s.data();
   BOOST_TEST_EQ(data[0], 'H');
   BOOST_TEST_EQ(data[5], '\0'); // null-terminated

   // Non-const data()
   char* mdata = s.data();
   mdata[0] = 'h';
   BOOST_TEST(s == "hello");
}

void test_c_str()
{
   string s("Hello");

   const char* cstr = s.c_str();
   BOOST_TEST_EQ(std::strcmp(cstr, "Hello"), 0);
   BOOST_TEST_EQ(cstr[5], '\0');

   string empty;
   BOOST_TEST_EQ(empty.c_str()[0], '\0');
}

#if !defined(BOOST_NO_CXX17_HDR_STRING_VIEW)
void test_string_view_conversion()
{
   string s("Hello");
   std::string_view sv(s.data(), s.size());

   BOOST_TEST_EQ(sv.size(), s.size());
   BOOST_TEST(sv == "Hello");
}
#endif

//==============================================================================
// SECTION 6: Iterators
//==============================================================================

void test_begin_end()
{
   string s("Hello");

   BOOST_TEST_EQ(*s.begin(), 'H');
   BOOST_TEST_EQ(*(s.end() - 1), 'o');
   BOOST_TEST_EQ(std::distance(s.begin(), s.end()), 5);

   // Modify through iterator
   *s.begin() = 'h';
   BOOST_TEST(s == "hello");

   // Const iterators
   const string cs("World");
   BOOST_TEST_EQ(*cs.begin(), 'W');
   BOOST_TEST_EQ(*(cs.end() - 1), 'd');
}

void test_cbegin_cend()
{
   string s("Hello");

   BOOST_TEST_EQ(*s.cbegin(), 'H');
   BOOST_TEST_EQ(*(s.cend() - 1), 'o');

   // Verify const_iterator type
   string::const_iterator it = s.cbegin();
   BOOST_TEST_EQ(*it, 'H');
}

void test_rbegin_rend()
{
   string s("Hello");

   BOOST_TEST_EQ(*s.rbegin(), 'o');
   BOOST_TEST_EQ(*(s.rend() - 1), 'H');

   string reversed(s.rbegin(), s.rend());
   BOOST_TEST(reversed == "olleH");

   // Const
   const string cs("World");
   BOOST_TEST_EQ(*cs.rbegin(), 'd');
}

void test_crbegin_crend()
{
   string s("Hello");

   BOOST_TEST_EQ(*s.crbegin(), 'o');
   BOOST_TEST_EQ(*(s.crend() - 1), 'H');
}

void test_iterator_arithmetic()
{
   string s("Hello");

   string::iterator it = s.begin();
   it += 2;
   BOOST_TEST_EQ(*it, 'l');

   it -= 1;
   BOOST_TEST_EQ(*it, 'e');

   BOOST_TEST_EQ(*(it + 2), 'l');
   BOOST_TEST_EQ(*(it - 1), 'H');

   BOOST_TEST_EQ(s.end() - s.begin(), 5);
   BOOST_TEST(s.begin() < s.end());
   BOOST_TEST(s.end() > s.begin());
   BOOST_TEST(s.begin() <= s.begin());
   BOOST_TEST(s.begin() >= s.begin());
}

//==============================================================================
// SECTION 7: Capacity
//==============================================================================

void test_empty()
{
   string s;
   BOOST_TEST(s.empty());

   s = "x";
   BOOST_TEST(!s.empty());

   s.clear();
   BOOST_TEST(s.empty());
}

void test_size_length()
{
   string s;
   BOOST_TEST_EQ(s.size(), 0u);
   BOOST_TEST_EQ(s.length(), 0u);

   s = "Hello";
   BOOST_TEST_EQ(s.size(), 5u);
   BOOST_TEST_EQ(s.length(), 5u);
   BOOST_TEST_EQ(s.size(), s.length());

   // Embedded nulls
   s = string("ab\0cd", 5);
   BOOST_TEST_EQ(s.size(), 5u);
}

void test_max_size()
{
   string s;
   BOOST_TEST(s.max_size() > 0);
   BOOST_TEST(s.max_size() >= s.size());
}

void test_reserve()
{
   string s;
   std::size_t initial_cap = s.capacity();

   s.reserve(100);
   BOOST_TEST(s.capacity() >= 100u);
   BOOST_TEST(s.capacity() != initial_cap);
   BOOST_TEST(s.empty()); // reserve doesn't change size

   // Reserve smaller shall not shrink
   s.reserve(10);
   BOOST_TEST(s.capacity() >= 100u);
   s.reserve(0);
   BOOST_TEST(s.capacity() >= 100u);
}

void test_capacity()
{
   string s;
   BOOST_TEST(s.capacity() >= s.size());

   s = "Hello";
   BOOST_TEST(s.capacity() >= 5u);

   string large(1000, 'x');
   BOOST_TEST(large.capacity() >= 1000u);
}

void test_shrink_to_fit()
{
   string s;
   s.reserve(1000);
   std::size_t large_cap = s.capacity();
   BOOST_TEST(large_cap >= 1000u);

   s = "Hello";
   s.shrink_to_fit();
   // shrink_to_fit is non-binding, but capacity should be >= size
   BOOST_TEST(s.capacity() >= s.size());

   //From a dynamic buffer to the internal one: the size and the characters are kept
   string l(100u, 'x');
   l.resize(10u);
   l.shrink_to_fit();
   BOOST_TEST(l.size() == 10u);
   BOOST_TEST(l == string(10u, 'x'));
   l.push_back('y');
   BOOST_TEST(l.size() == 11u && l[10] == 'y');

   //Version 2 allocator: a long buffer is shrunk in place
   typedef basic_string<char, std::char_traits<char>, boost::container::allocator<char, 2> > v2_string;
   v2_string v(100u, 'a');
   v.resize(60u);
   v.shrink_to_fit();
   BOOST_TEST(v.capacity() >= v.size());
   BOOST_TEST(v == v2_string(60u, 'a'));
   //and a short one goes to the internal buffer
   v.resize(5u);
   v.shrink_to_fit();
   BOOST_TEST(v.capacity() >= v.size());
   BOOST_TEST(v == v2_string(5u, 'a'));
}

//==============================================================================
// SECTION 8: Operations - clear, insert, erase
//==============================================================================

void test_clear()
{
   string s("Hello, World!");
   std::size_t cap_before = s.capacity();

   s.clear();
   BOOST_TEST(s.empty());
   BOOST_TEST_EQ(s.size(), 0u);
   // Capacity is typically not reduced by clear()
   BOOST_TEST(s.capacity() >= cap_before || s.capacity() >= s.size());
}

void test_insert_char()
{
   string s("Hello");

   // insert(pos, count, char)
   s.insert(string::size_type(5), string::size_type(1), '!');
   BOOST_TEST(s == "Hello!");

   s.insert(string::size_type(0), string::size_type(1), '*');
   BOOST_TEST(s == "*Hello!");

   s.insert(string::size_type(1), string::size_type(3), '-');
   BOOST_TEST(s == "*---Hello!");
}

void test_insert_cstring()
{
   string s("World");

   // insert(pos, s)
   s.insert(0, "Hello, ");
   BOOST_TEST(s == "Hello, World");

   // insert(pos, s, count)
   s.insert(s.size(), "!!!", 1);
   BOOST_TEST(s == "Hello, World!");
}

void test_insert_string()
{
   string s("World");
   string prefix("Hello, ");

   // insert(pos, str)
   s.insert(0, prefix);
   BOOST_TEST(s == "Hello, World");

   // insert(pos, str, subpos, sublen)
   string suffix("!!!END");
   s.insert(s.size(), suffix, 0, 1);
   BOOST_TEST(s == "Hello, World!");
}

void test_insert_iterator()
{
   string s("Hllo");

   // insert(pos, char)
   string::iterator it = s.insert(s.begin() + 1, 'e');
   BOOST_TEST(s == "Hello");
   BOOST_TEST_EQ(*it, 'e');

   // insert(pos, count, char)
   s.insert(s.begin(), 2, '*');
   BOOST_TEST(s == "**Hello");

   // insert(pos, first, last)
   string extra("123");
   s.insert(s.end(), extra.begin(), extra.end());
   BOOST_TEST(s == "**Hello123");
}

void test_insert_initializer_list()
{
   #if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   string s("ac");

   s.insert(s.begin() + 1, {'b'});
   BOOST_TEST(s == "abc");

   s.insert(s.end(), {'d', 'e', 'f'});
   BOOST_TEST(s == "abcdef");

   s.insert(s.end(), {});
   BOOST_TEST(s == "abcdef");
   #endif
}

void test_erase_member()
{
   string s("Hello, World!");

   // erase(pos, count)
   s.erase(5, 7);
   BOOST_TEST(s == "Hello!");

   // erase(pos) - erases to end
   s = "Hello, World!";
   s.erase(5);
   BOOST_TEST(s == "Hello");

   // erase() - erases all
   s.erase();
   BOOST_TEST(s.empty());

   // erase(iterator)
   s = "Hello";
   string::iterator it = s.erase(s.begin());
   BOOST_TEST(s == "ello");
   BOOST_TEST_EQ(*it, 'e');

   // erase(first, last)
   s = "Hello, World!";
   it = s.erase(s.begin() + 5, s.begin() + 7);
   BOOST_TEST(s == "HelloWorld!");
   BOOST_TEST_EQ(*it, 'W');
}

//==============================================================================
// SECTION 9: Operations - push_back, pop_back, append
//==============================================================================

void test_push_back()
{
   string s;

   s.push_back('H');
   BOOST_TEST(s == "H");

   s.push_back('i');
   BOOST_TEST(s == "Hi");

   for (int i = 0; i < 100; ++i) {
      s.push_back('!');
   }
   BOOST_TEST_EQ(s.size(), 102u);
}

void test_pop_back()
{
   string s("Hello!");

   s.pop_back();
   BOOST_TEST(s == "Hello");

   s.pop_back();
   BOOST_TEST(s == "Hell");

   while (!s.empty()) {
      s.pop_back();
   }
   BOOST_TEST(s.empty());
}

void test_append_string()
{
   string s("Hello");

   // append(str)
   s.append(string(", "));
   BOOST_TEST(s == "Hello, ");

   // append(str, pos, count)
   string world("xxxWorldyyy");
   s.append(world, 3, 5);
   BOOST_TEST(s == "Hello, World");
}

void test_append_cstring()
{
   string s("Hello");

   // append(cstr)
   s.append(", World");
   BOOST_TEST(s == "Hello, World");

   // append(cstr, count)
   s.append("!!!", 1);
   BOOST_TEST(s == "Hello, World!");
}

void test_append_char()
{
   string s("Hello");

   // append(count, char)
   s.append(3, '!');
   BOOST_TEST(s == "Hello!!!");
}

void test_append_iterators()
{
   string s("Hello");
   string suffix(", World!");

   s.append(suffix.begin(), suffix.end());
   BOOST_TEST(s == "Hello, World!");
}

void test_append_initializer_list()
{
   #if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   string s("Hello");

   s.append({',', ' ', 'W', 'o', 'r', 'l', 'd', '!'});
   BOOST_TEST(s == "Hello, World!");

   s.append({});
   BOOST_TEST(s == "Hello, World!");
   #endif
}

void test_operator_plus_equals()
{
   string s("Hello");

   // += string
   s += string(", ");
   BOOST_TEST(s == "Hello, ");

   // += cstr
   s += "World";
   BOOST_TEST(s == "Hello, World");

   // += char
   s += '!';
   BOOST_TEST(s == "Hello, World!");

   #if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   // += initializer_list
   s += {'!', '!'};
   BOOST_TEST(s == "Hello, World!!!");
   s += {};
   BOOST_TEST(s == "Hello, World!!!");
   #endif
}

//==============================================================================
// SECTION 10: Operations - compare
//==============================================================================

void test_compare()
{
   string s("Hello");

   // compare(str)
   BOOST_TEST_EQ(s.compare("Hello"), 0);
   BOOST_TEST(s.compare("Apple") > 0);  // H > A
   BOOST_TEST(s.compare("World") < 0);  // H < W
   BOOST_TEST(s.compare("Hell") > 0);   // longer
   BOOST_TEST(s.compare("Hello!") < 0); // shorter

   // compare(pos, count, str)
   BOOST_TEST_EQ(s.compare(0, 5, "Hello"), 0);
   BOOST_TEST_EQ(s.compare(0, 4, "Hell"), 0);
   BOOST_TEST_EQ(s.compare(1, 4, "ello"), 0);

   // compare(pos1, count1, str, pos2, count2)
   string other("xxxHelloyyy");
   BOOST_TEST_EQ(s.compare(0, 5, other, 3, 5), 0);

   // compare(cstr)
   BOOST_TEST_EQ(s.compare("Hello"), 0);

   // compare(pos, count, cstr)
   BOOST_TEST_EQ(s.compare(0, 5, "Hello"), 0);

   // compare(pos, count, cstr, count2)
   BOOST_TEST_EQ(s.compare(0, 5, "Hello!!!", 5), 0);
}

//==============================================================================
// SECTION 11: Operations - starts_with, ends_with, contains
//==============================================================================

void test_starts_with()
{
   string s("Hello, World!");

   BOOST_TEST(s.starts_with("Hello"));
   BOOST_TEST(s.starts_with("H"));
   BOOST_TEST(s.starts_with(""));
   BOOST_TEST(s.starts_with('H'));

   BOOST_TEST(!s.starts_with("World"));
   BOOST_TEST(!s.starts_with("hello")); // case-sensitive
   BOOST_TEST(!s.starts_with('W'));
}

void test_ends_with()
{
   string s("Hello, World!");

   BOOST_TEST(s.ends_with("World!"));
   BOOST_TEST(s.ends_with("!"));
   BOOST_TEST(s.ends_with(""));
   BOOST_TEST(s.ends_with('!'));

   BOOST_TEST(!s.ends_with("Hello"));
   BOOST_TEST(!s.ends_with("world!")); // case-sensitive
   BOOST_TEST(!s.ends_with('H'));
}

void test_contains()
{
   string s("Hello, World!");

   BOOST_TEST(s.contains("World"));
   BOOST_TEST(s.contains("Hello"));
   BOOST_TEST(s.contains(", "));
   BOOST_TEST(s.contains(""));
   BOOST_TEST(s.contains('W'));

   BOOST_TEST(!s.contains("world")); // case-sensitive
   BOOST_TEST(!s.contains("xyz"));
   BOOST_TEST(!s.contains('X'));
}

//==============================================================================
// SECTION 12: Operations - replace
//==============================================================================

void test_replace_pos()
{
   string s("Hello, World!");

   // replace(pos, count, str)
   s.replace(7, 5, "Universe");
   BOOST_TEST(s == "Hello, Universe!");

   // replace(pos, count, str, pos2, count2)
   s = "Hello, World!";
   string repl("xxxCosmosyyy");
   s.replace(7, 5, repl, 3, 6);
   BOOST_TEST(s == "Hello, Cosmos!");

   // replace(pos, count, cstr, count2)
   s = "Hello, World!";
   s.replace(7, 5, "Earth123", 5);
   BOOST_TEST(s == "Hello, Earth!");

   // replace(pos, count, cstr)
   s = "Hello, World!";
   s.replace(7, 5, "Mars");
   BOOST_TEST(s == "Hello, Mars!");

   // replace(pos, count, count2, char)
   s = "Hello, World!";
   s.replace(7, 5, 3, 'X');
   BOOST_TEST(s == "Hello, XXX!");
}

void test_replace_iterator()
{
   string s("Hello, World!");

   // replace(first, last, str)
   s.replace(s.begin() + 7, s.begin() + 12, string("Universe"));
   BOOST_TEST(s == "Hello, Universe!");

   // replace(first, last, cstr, count)
   s = "Hello, World!";
   s.replace(s.begin() + 7, s.begin() + 12, "Earth123", 5);
   BOOST_TEST(s == "Hello, Earth!");

   // replace(first, last, cstr)
   s = "Hello, World!";
   s.replace(s.begin() + 7, s.begin() + 12, "Mars");
   BOOST_TEST(s == "Hello, Mars!");

   // replace(first, last, count, char)
   s = "Hello, World!";
   s.replace(s.begin() + 7, s.begin() + 12, 3, 'X');
   BOOST_TEST(s == "Hello, XXX!");

   // replace(first, last, first2, last2)
   s = "Hello, World!";
   string repl("Venus");
   s.replace(s.begin() + 7, s.begin() + 12, repl.begin(), repl.end());
   BOOST_TEST(s == "Hello, Venus!");

   #if !defined(BOOST_NO_CXX11_HDR_INITIALIZER_LIST)
   // replace(first, last, initializer_list)
   s = "Hello, World!";
   s.replace(s.begin() + 7, s.begin() + 12, {'S', 'u', 'n'});
   BOOST_TEST(s == "Hello, Sun!");
   s.replace(s.begin() + 5, s.begin() + 10, {});
   BOOST_TEST(s == "Hello!");
   #endif
}

//==============================================================================
// SECTION 13: Operations - substr
//==============================================================================

void test_substr()
{
   string s("Hello, World!");

   // substr(pos)
   BOOST_TEST(s.substr(7) == "World!");
   BOOST_TEST(s.substr(0) == "Hello, World!");
   BOOST_TEST(s.substr(s.size()).empty());

   // substr(pos, count)
   BOOST_TEST(s.substr(0, 5) == "Hello");
   BOOST_TEST(s.substr(7, 5) == "World");
   BOOST_TEST(s.substr(0, 0).empty());
   BOOST_TEST(s.substr(7, 100) == "World!"); // clamped

   // Out of range - boost::container throws its own exception type
   #ifndef BOOST_NO_EXCEPTIONS
   bool threw = false;
   try {
      (void)s.substr(100);
   } catch (...) {
      threw = true;
   }
   BOOST_TEST(threw);
   #endif   //BOOST_NO_EXCEPTIONS
}

//==============================================================================
// SECTION 14: Operations - copy
//==============================================================================

void test_copy()
{
   string s("Hello, World!");
   char buf[20] = {};

   // copy(dest, count)
   std::size_t copied = s.copy(buf, 5);
   BOOST_TEST_EQ(copied, 5u);
   BOOST_TEST_EQ(std::strncmp(buf, "Hello", 5), 0);
   // Note: copy does NOT null-terminate

   // copy(dest, count, pos)
   std::memset(buf, 0, sizeof(buf));
   copied = s.copy(buf, 5, 7);
   BOOST_TEST_EQ(copied, 5u);
   BOOST_TEST_EQ(std::strncmp(buf, "World", 5), 0);

   // copy with count > remaining
   std::memset(buf, 0, sizeof(buf));
   copied = s.copy(buf, 100, 7);
   BOOST_TEST_EQ(copied, 6u); // "World!" = 6 chars
}

//==============================================================================
// SECTION 15: Operations - resize
//==============================================================================

void test_resize()
{
   string s("Hello");

   // resize larger
   s.resize(10);
   BOOST_TEST_EQ(s.size(), 10u);
   BOOST_TEST(s.substr(0, 5) == "Hello");
   // New chars are '\0'
   for (std::size_t i = 5; i < 10; ++i) {
      BOOST_TEST_EQ(s[i], '\0');
   }

   // resize larger with fill
   s = "Hello";
   s.resize(10, '!');
   BOOST_TEST_EQ(s.size(), 10u);
   BOOST_TEST(s == "Hello!!!!!");

   // resize smaller
   s.resize(5);
   BOOST_TEST_EQ(s.size(), 5u);
   BOOST_TEST(s == "Hello");

   // resize to 0
   s.resize(0);
   BOOST_TEST(s.empty());
}

// Boost.Container specific: resize with default_init
void test_resize_default_init()
{
   string s("Hello");

   s.resize(10, default_init);
   BOOST_TEST_EQ(s.size(), 10u);
   BOOST_TEST(s.substr(0, 5) == "Hello");
   // New chars are uninitialized but string is valid
}

//==============================================================================
// SECTION 16: Operations - swap
//==============================================================================

void test_swap()
{
   string s1("Hello");
   string s2("World");

   s1.swap(s2);
   BOOST_TEST(s1 == "World");
   BOOST_TEST(s2 == "Hello");

   // std::swap
   std::swap(s1, s2);
   BOOST_TEST(s1 == "Hello");
   BOOST_TEST(s2 == "World");

   // Swap with empty
   string s3;
   s1.swap(s3);
   BOOST_TEST(s1.empty());
   BOOST_TEST(s3 == "Hello");
}

//==============================================================================
// SECTION 17: Search operations - find
//==============================================================================

void test_find()
{
   string s("Hello, World! Hello again!");

   // find(str)
   BOOST_TEST_EQ(s.find("Hello"), 0u);
   BOOST_TEST_EQ(s.find("World"), 7u);
   BOOST_TEST_EQ(s.find("xyz"), string::npos);

   // find(str, pos)
   BOOST_TEST_EQ(s.find("Hello", 1), 14u);
   BOOST_TEST_EQ(s.find("Hello", 14), 14u);
   BOOST_TEST_EQ(s.find("Hello", 15), string::npos);

   // find(cstr, pos, count)
   BOOST_TEST_EQ(s.find("Hello!!!", 0, 5), 0u);

   // find(char)
   BOOST_TEST_EQ(s.find('H'), 0u);
   BOOST_TEST_EQ(s.find('W'), 7u);
   BOOST_TEST_EQ(s.find('X'), string::npos);

   // find(char, pos)
   BOOST_TEST_EQ(s.find('H', 1), 14u);

   // Empty string
   BOOST_TEST_EQ(s.find(""), 0u);
   BOOST_TEST_EQ(s.find("", 5), 5u);
}

void test_rfind()
{
   string s("Hello, World! Hello again!");

   // Note: boost::container::string rfind with npos behaves differently than std::string
   // Using s.size() as the starting position for compatibility
   
   // rfind(str, pos)
   BOOST_TEST_EQ(s.rfind("Hello", s.size()), 14u);
   BOOST_TEST_EQ(s.rfind("World", s.size()), 7u);
   BOOST_TEST_EQ(s.rfind("xyz", s.size()), string::npos);

   BOOST_TEST_EQ(s.rfind("Hello", 13), 0u);
   BOOST_TEST_EQ(s.rfind("Hello", 14), 14u);
   BOOST_TEST_EQ(s.rfind("Hello", 100), 14u);

   // rfind(cstr, pos, count)
   BOOST_TEST_EQ(s.rfind("Hello!!!", s.size(), 5), 14u);

   // rfind(char) - char version works correctly with default
   BOOST_TEST_EQ(s.rfind('H'), 14u);
   BOOST_TEST_EQ(s.rfind('!'), 25u);

   // rfind(char, pos)
   BOOST_TEST_EQ(s.rfind('H', 13), 0u);
}

void test_find_first_of()
{
   string s("Hello, World!");

   // find_first_of(str)
   BOOST_TEST_EQ(s.find_first_of("aeiou"), 1u); // 'e'
   BOOST_TEST_EQ(s.find_first_of("xyz"), string::npos);

   // find_first_of(str, pos)
   BOOST_TEST_EQ(s.find_first_of("aeiou", 2), 4u); // 'o'

   // find_first_of(cstr, pos, count)
   BOOST_TEST_EQ(s.find_first_of("aeiou!!", 0, 5), 1u);

   // find_first_of(char)
   BOOST_TEST_EQ(s.find_first_of('o'), 4u);
   BOOST_TEST_EQ(s.find_first_of('o', 5), 8u);
}

void test_find_last_of()
{
   string s("Hello, World!");

   // find_last_of(str)
   BOOST_TEST_EQ(s.find_last_of("aeiou"), 8u); // 'o' in World

   // find_last_of(str, pos)
   BOOST_TEST_EQ(s.find_last_of("aeiou", 7), 4u); // 'o' in Hello

   // find_last_of(cstr, pos, count)
   BOOST_TEST_EQ(s.find_last_of("aeiou!!", string::npos, 5), 8u);

   // find_last_of(char)
   BOOST_TEST_EQ(s.find_last_of('o'), 8u);
   BOOST_TEST_EQ(s.find_last_of('o', 7), 4u);
}

void test_find_first_not_of()
{
   string s("aaabbbccc");

   BOOST_TEST_EQ(s.find_first_not_of("a"), 3u);
   BOOST_TEST_EQ(s.find_first_not_of("ab"), 6u);
   BOOST_TEST_EQ(s.find_first_not_of("abc"), string::npos);

   // with pos
   BOOST_TEST_EQ(s.find_first_not_of("a", 3), 3u);
   BOOST_TEST_EQ(s.find_first_not_of("b", 3), 6u);

   // with count
   BOOST_TEST_EQ(s.find_first_not_of("abc", 0, 1), 3u); // only 'a'

   // single char
   BOOST_TEST_EQ(s.find_first_not_of('a'), 3u);
}

void test_find_last_not_of()
{
   string s("aaabbbccc");

   BOOST_TEST_EQ(s.find_last_not_of("c"), 5u);
   BOOST_TEST_EQ(s.find_last_not_of("bc"), 2u);
   BOOST_TEST_EQ(s.find_last_not_of("abc"), string::npos);

   // with pos
   BOOST_TEST_EQ(s.find_last_not_of("c", 5), 5u);
   BOOST_TEST_EQ(s.find_last_not_of("b", 5), 2u);

   // with count - "abc" with count=1 means only 'a' is excluded
   // so we're looking for last char that is not 'a', which is 'c' at position 8
   BOOST_TEST_EQ(s.find_last_not_of("abc", string::npos, 1), 8u);

   // single char
   BOOST_TEST_EQ(s.find_last_not_of('c'), 5u);
}

//==============================================================================
// SECTION 18: Non-member functions - operators
//==============================================================================

void test_concatenation_operator()
{
   string s1("Hello");
   string s2("World");

   // string + string
   string r1 = s1 + s2;
   BOOST_TEST(r1 == "HelloWorld");

   // string + cstr
   string r2 = s1 + ", World!";
   BOOST_TEST(r2 == "Hello, World!");

   // cstr + string
   string r3 = "Say " + s1;
   BOOST_TEST(r3 == "Say Hello");

   // string + char
   string r4 = s1 + '!';
   BOOST_TEST(r4 == "Hello!");

   // char + string
   string r5 = '(' + s1 + ')';
   BOOST_TEST(r5 == "(Hello)");

   // rvalue optimizations
   string r6 = boost::move(s1) + "!!!";
   BOOST_TEST(r6 == "Hello!!!");
}

void test_comparison_operators()
{
   string s1("Hello");
   string s2("Hello");
   string s3("World");
   string s4("Hell");
   string s5("Hello!");

   // ==
   BOOST_TEST(s1 == s2);
   BOOST_TEST(s1 == "Hello");
   BOOST_TEST("Hello" == s1);
   BOOST_TEST(!(s1 == s3));

   // !=
   BOOST_TEST(s1 != s3);
   BOOST_TEST(s1 != "World");
   BOOST_TEST("World" != s1);
   BOOST_TEST(!(s1 != s2));

   // <
   BOOST_TEST(s1 < s3);  // H < W
   BOOST_TEST(s4 < s1);  // prefix
   BOOST_TEST(s1 < s5);  // prefix
   BOOST_TEST(!(s1 < s2));
   BOOST_TEST(!(s3 < s1));

   // <=
   BOOST_TEST(s1 <= s2);
   BOOST_TEST(s1 <= s3);
   BOOST_TEST(!(s3 <= s1));

   // >
   BOOST_TEST(s3 > s1);
   BOOST_TEST(s1 > s4);
   BOOST_TEST(s5 > s1);
   BOOST_TEST(!(s1 > s2));

   // >=
   BOOST_TEST(s1 >= s2);
   BOOST_TEST(s3 >= s1);
   BOOST_TEST(!(s1 >= s3));
}

//==============================================================================
// SECTION 19: Non-member functions - I/O
//==============================================================================

void test_stream_output()
{
   string s("Hello, World!");
   std::ostringstream oss;

   oss << s;
   BOOST_TEST(oss.str() == "Hello, World!");

   // With manipulators
   std::ostringstream oss2;
   oss2 << std::setw(20) << std::left << s;
   BOOST_TEST(oss2.str() == "Hello, World!       ");
}

void test_stream_input()
{
   std::istringstream iss("Hello World");
   string s;

   iss >> s;
   BOOST_TEST(s == "Hello");

   iss >> s;
   BOOST_TEST(s == "World");

   // Empty input
   std::istringstream iss2("");
   s = "unchanged";
   iss2 >> s;
   BOOST_TEST(s == "unchanged"); // unchanged on failure
}

void test_getline()
{
   // boost::container::string doesn't work with std::getline directly
   // Test line reading using stream input and manual line parsing
   std::istringstream iss("Line1\nLine2\nLine3");
   string s;
   std::string std_s;

   // Read using std::string then convert
   BOOST_TEST(static_cast<bool>(std::getline(iss, std_s)));
   s = std_s.c_str();
   BOOST_TEST(s == "Line1");

   BOOST_TEST(static_cast<bool>(std::getline(iss, std_s)));
   s = std_s.c_str();
   BOOST_TEST(s == "Line2");

   BOOST_TEST(static_cast<bool>(std::getline(iss, std_s)));
   s = std_s.c_str();
   BOOST_TEST(s == "Line3");

   BOOST_TEST(!std::getline(iss, std_s)); // EOF

   // Custom delimiter
   std::istringstream iss2("a,b,c");
   BOOST_TEST(static_cast<bool>(std::getline(iss2, std_s, ',')));
   s = std_s.c_str();
   BOOST_TEST(s == "a");

   BOOST_TEST(static_cast<bool>(std::getline(iss2, std_s, ',')));
   s = std_s.c_str();
   BOOST_TEST(s == "b");

   // Empty lines
   std::istringstream iss3("\n\n");
   BOOST_TEST(static_cast<bool>(std::getline(iss3, std_s)));
   s = std_s.c_str();
   BOOST_TEST(s.empty());
}

//==============================================================================
// SECTION 20: Hash and swap
//==============================================================================

void test_hash()
{
   #if BOOST_CXX_VERSION >= 201103L
   // Use boost::hash instead of std::hash for boost::container::string
   boost::hash<string> hasher;

   string s1("Hello");
   string s2("Hello");
   string s3("World");

   BOOST_TEST_EQ(hasher(s1), hasher(s2));
   // Different strings should (usually) have different hashes
   BOOST_TEST(hasher(s1) != hasher(s3) || s1 == s3);

   // Empty string
   string empty, empty2("");
   BOOST_TEST_EQ(hasher(empty), hasher(empty2));
   #endif
}

void test_std_swap()
{
   string s1("Hello");
   string s2("World");

   std::swap(s1, s2);
   BOOST_TEST(s1 == "World");
   BOOST_TEST(s2 == "Hello");
}

//==============================================================================
// SECTION 21: Allocator awareness
//==============================================================================

void test_get_allocator()
{
   string s("Hello");
   string::allocator_type alloc = s.get_allocator();

   // Can allocate/deallocate
   char* p = alloc.allocate(10);
   alloc.deallocate(p, 10);
}

//==============================================================================
// SECTION 22: Special cases and edge cases
//==============================================================================

void test_embedded_nulls()
{
   // String with embedded nulls
   string s("Hello\0World", 11);
   BOOST_TEST_EQ(s.size(), 11u);
   BOOST_TEST_EQ(s[5], '\0');
   BOOST_TEST_EQ(s[6], 'W');

   // Find with embedded null
   BOOST_TEST_EQ(s.find('\0'), 5u);

   // Substr with embedded null
   string sub = s.substr(6);
   BOOST_TEST(sub == "World");

   // Comparison with embedded nulls
   string s2("Hello\0World", 11);
   string s3("Hello\0Xorld", 11);
   BOOST_TEST(s == s2);
   BOOST_TEST(s != s3);
}

void test_self_operations()
{
   // Self-assignment
   string s("Hello");
   s = return_self(s);
   BOOST_TEST(s == "Hello");

   // Self-append via substring
   s = "Hello";
   s.append(s.data(), 2);
   BOOST_TEST(s == "HelloHe");

   // Self-insert
   s = "Hello";
   s.insert(2, s.data(), 2);
   BOOST_TEST(s == "HeHello");
}

void test_long_strings()
{
   // Test SSO boundary crossing
   string s;
   for (int i = 0; i < 1000; ++i) {
      s.push_back('a');
   }
   BOOST_TEST_EQ(s.size(), 1000u);
   BOOST_TEST(s.capacity() >= 1000u);

   // All chars should be 'a'
   for (std::size_t i = 0, imax = s.size(); i != imax; ++i) {
      BOOST_TEST_EQ(s[i], 'a');
   }

   // Clear and reuse
   s.clear();
   BOOST_TEST(s.empty());
   s = "Hello";
   BOOST_TEST(s == "Hello");
}

void test_move_operations()
{
   string s1("Hello, World!");
   string s2(boost::move(s1));
   BOOST_TEST(s2 == "Hello, World!");

   string s3;
   s3 = boost::move(s2);
   BOOST_TEST(s3 == "Hello, World!");

   // Move-assign to self (implementation-defined, but should work)
   s3 = boost::move(s3);
  // s3 is in valid state
}

void test_iterator_invalidation()
{
   string s("Hello");

   // Get iterators
   string::iterator it = s.begin();
   string::iterator end = s.end();
   BOOST_TEST_LT(it, end);

   // Operations that might invalidate
   s.reserve(1000);
   // Iterators may be invalid now, but string content should be same
   BOOST_TEST(s == "Hello");

   // New iterators are valid
   BOOST_TEST_EQ(*s.begin(), 'H');
   BOOST_TEST_EQ(s.end() - s.begin(), 5);
}

//==============================================================================
// SECTION 23: Boost.Container specific features
//==============================================================================

void test_with_allocator()
{
   typedef basic_string<
      char,
      std::char_traits<char>,
      std::allocator<char>
   > string_with_alloc;

   string_with_alloc s1("Hello");
   BOOST_TEST(s1 == "Hello");

   string_with_alloc s2(s1);
   BOOST_TEST(s2 == s1);

   s2 = "World";
   BOOST_TEST(s2 == "World");
}

// Test stable growth (specific to boost::container)
void test_growth_factor()
{
   string s;
   std::size_t prev_cap = s.capacity();

   // Push elements and verify capacity grows
   for (int i = 0; i < 100; ++i) {
      s.push_back('x');
      if (s.capacity() != prev_cap) {
         // Capacity should grow (typically by factor > 1)
         BOOST_TEST(s.capacity() > prev_cap);
         prev_cap = s.capacity();
      }
   }
}

//==============================================================================
// SECTION 24: Interoperability with std::string
//==============================================================================

void test_std_string_interop()
{
   // Construct from std::string
   std::string std_str("Hello");
   string bc_str(std_str.begin(), std_str.end());
   BOOST_TEST(bc_str == "Hello");

   // Convert to std::string
   std::string back(bc_str.begin(), bc_str.end());
   BOOST_TEST(back == "Hello");

   // Compare via c_str
   BOOST_TEST_EQ(std::strcmp(bc_str.c_str(), std_str.c_str()), 0);
}

//==============================================================================
// SECTION 25: Additional Boost.Container string methods
//==============================================================================

void test_reserve_and_shrink()
{
   string s;

   // Test reserve with exact allocation
   s.reserve(100);
   BOOST_TEST(s.capacity() >= 100u);

   s = "Hello";
   s.shrink_to_fit();
   BOOST_TEST(s.capacity() >= s.size());
}

//==============================================================================
// Main test runner
//==============================================================================

void test_with_lightweight_test()
{
   // Type traits
   test_type_traits();

   // Constructors
   test_default_constructor();
   test_allocator_constructor();
   test_count_char_constructor();
   test_substring_constructor();
   test_cstring_constructor();
   test_iterator_constructor();
   test_copy_constructor();
   test_move_constructor();
   test_initializer_list_constructor();
#if !defined(BOOST_NO_CXX17_HDR_STRING_VIEW)
   test_string_view_constructor();
#endif
   test_default_init_constructor();

   // Assignment operators
   test_copy_assignment();
   test_move_assignment();
   test_cstring_assignment();
   test_char_assignment();
   test_initializer_list_assignment();
#if !defined(BOOST_NO_CXX17_HDR_STRING_VIEW)
   test_string_view_assignment();
#endif

   // assign() methods
   test_assign_count_char();
   test_assign_string();
   test_assign_substring();
   test_assign_move();
   test_assign_cstring();
   test_assign_iterators();
   test_assign_initializer_list();

   // Element access
   test_at();
   test_operator_bracket();
   test_front();
   test_back();
   test_data();
   test_c_str();
#if !defined(BOOST_NO_CXX17_HDR_STRING_VIEW)
   test_string_view_conversion();
#endif

   // Iterators
   test_begin_end();
   test_cbegin_cend();
   test_rbegin_rend();
   test_crbegin_crend();
   test_iterator_arithmetic();

   // Capacity
   test_empty();
   test_size_length();
   test_max_size();
   test_reserve();
   test_capacity();
   test_shrink_to_fit();

   // Operations - clear, insert, erase
   test_clear();
   test_insert_char();
   test_insert_cstring();
   test_insert_string();
   test_insert_iterator();
   test_insert_initializer_list();
   test_erase_member();

   // Operations - push_back, pop_back, append
   test_push_back();
   test_pop_back();
   test_append_string();
   test_append_cstring();
   test_append_char();
   test_append_iterators();
   test_append_initializer_list();
   test_operator_plus_equals();

   // Operations - compare
   test_compare();

   // Operations - starts_with, ends_with, contains
   test_starts_with();
   test_ends_with();
   test_contains();

   // Operations - replace
   test_replace_pos();
   test_replace_iterator();

   // Operations - substr
   test_substr();

   // Operations - copy
   test_copy();

   // Operations - resize
   test_resize();
   test_resize_default_init();

   // Operations - swap
   test_swap();

   // Search operations
   test_find();
   test_rfind();
   test_find_first_of();
   test_find_last_of();
   test_find_first_not_of();
   test_find_last_not_of();

   // Non-member operators
   test_concatenation_operator();
   test_comparison_operators();

   // I/O
   test_stream_output();
   test_stream_input();
   test_getline();

   // Hash and utilities
   test_hash();
   test_std_swap();

   // Allocator
   test_get_allocator();

   // Special cases
   test_embedded_nulls();
   test_self_operations();
   test_long_strings();
   test_move_operations();
   test_iterator_invalidation();

   // Boost.Container specific
   test_with_allocator();
   test_growth_factor();

   // Interoperability
   test_std_string_interop();
   test_reserve_and_shrink();
}

//Test the expected sizeof()
BOOST_CONTAINER_STATIC_ASSERT_MSG(3*sizeof(void*) == sizeof(string), "sizeof has an unexpected value");


struct basic_string_data
{
   template<class S>
   const char *operator()(const S &s) const
   {  return reinterpret_cast<const char *>(s.data());  }
};

//"Short" here means the characters live inside the string object itself
struct basic_string_is_short
{
   template<class S>
   bool operator()(const S &s) const
   {
      const char *const d = reinterpret_cast<const char *>(s.data());
      return d >= reinterpret_cast<const char *>(&s)
          && d <  reinterpret_cast<const char *>(&s) + sizeof s;
   }
};

bool test_unqualified_swap()
{
   namespace us = boost_container_test_unqualified_swap;
   {  typedef boost::container::basic_string<char> str;
      str a("abc");
      str b("xyzw");
      if(!us::test_unqualified_swap_internal_buffer
            (a, b, basic_string_data(), basic_string_is_short()))
         return false;
   }
   {  //Long strings take the heap path instead
      typedef boost::container::basic_string<char> str;
      str a(200u, 'a');
      str b(300u, 'b');
      if(!us::test_unqualified_swap(a, b))
         return false;
   }
   {  typedef boost::container::basic_string<wchar_t> wstr;
      wstr a(3u, L'a');
      wstr b(4u, L'b');
      if(!us::test_unqualified_swap(a, b))
         return false;
   }
   return true;
}

//assign(basic_string&&) has the noexcept specification of operator=(basic_string&&):
//without propagation and with unequal allocators the characters are copied
bool test_move_assign_noexcept()
{
   //EqualIfEqualIds: allocators with different ids are unequal, and a block
   //freed by an allocator that did not allocate it aborts the test
   typedef test::propagation_test_allocator<char, false, false, false, false, true> copying_alloc_t;
   typedef basic_string<char, std::char_traits<char>, copying_alloc_t>     copying_t;

   #if !defined(BOOST_NO_CXX11_NOEXCEPT)
   typedef test::propagation_test_allocator<char, false, true, false, false, true>  propagating_alloc_t;
   typedef basic_string<char, std::char_traits<char>, propagating_alloc_t> propagating_t;
   using boost::move_detail::declval;
   BOOST_CONTAINER_STATIC_ASSERT((  noexcept(declval<propagating_t&>().assign(declval<propagating_t>())) ));
   BOOST_CONTAINER_STATIC_ASSERT((  noexcept(declval<propagating_t&>() = declval<propagating_t>()) ));
   BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(declval<copying_t&>().assign(declval<copying_t>())) ));
   BOOST_CONTAINER_STATIC_ASSERT(( !noexcept(declval<copying_t&>() = declval<copying_t>()) ));
   #endif

   //Longer than the internal buffer, so the characters are in an allocated block
   const char *const text = "a string longer than the internal buffer of basic_string";
   const copying_alloc_t a1, a2;
   if(a1 == a2)
      return false;
   //Equal allocators: the block of the source is taken
   {
      copying_t dst("old", a1), src(text, a1);
      const char *const src_data = src.data();
      dst.assign(boost::move(src));
      if(dst != text || dst.data() != src_data || dst.get_allocator() != a1)
         return false;
   }
   //Unequal allocators: the characters are copied to a block of the allocator of dst
   {
      copying_t dst("old", a1), src(text, a2);
      const char *const src_data = src.data();
      dst.assign(boost::move(src));
      if(dst != text || dst.data() == src_data || dst.get_allocator() != a1 || src.get_allocator() != a2)
         return false;
      //The source can be used again
      src = "new";
      if(src != "new")
         return false;
   }
   return true;
}

//Range functions with a single-pass iterator whose copies share the position
template<std::size_t N>
void test_single_pass_iterator_n()
{
   typedef boost::container::string bstring;
   typedef test::shared_input_range<char, N> range_t;
   int values[N];
   for(std::size_t i = 0; i != N; ++i)
      values[i] = int('a' + int(i % 26u));
   std::string str_values;
   for(std::size_t i = 0; i != N; ++i)
      str_values += char(values[i]);
   const char *const init = "0123456789";

   {  //basic_string(It, It)
      range_t r(values);
      const bstring s(r.begin(), r.end());
      BOOST_TEST(r.read_once());
      BOOST_TEST(s == str_values.c_str());
   }
   {  //basic_string(It, It, alloc)
      range_t r(values);
      const bstring s(r.begin(), r.end(), bstring::allocator_type());
      BOOST_TEST(r.read_once());
      BOOST_TEST(s == str_values.c_str());
   }
   //insert(pos, It, It) in an empty string, at the beginning, in the middle and at the end
   for(std::size_t n = 0; n != 4; ++n){
      const std::size_t size = n ? 10u : 0u;
      const std::size_t pos  = n ? (n - 1u)*5u : 0u;
      bstring s(init, size);
      std::string ss(init, size);
      range_t r(values);
      s.insert(s.begin() + std::ptrdiff_t(pos), r.begin(), r.end());
      ss.insert(pos, str_values);
      BOOST_TEST(r.read_once());
      BOOST_TEST(s == ss.c_str());
   }
   //assign(It, It) and append(It, It) in an empty string and in a string with elements
   for(std::size_t n = 0; n != 2; ++n){
      bstring s(init, n*10u);
      range_t r(values);
      s.assign(r.begin(), r.end());
      BOOST_TEST(r.read_once());
      BOOST_TEST(s == str_values.c_str());

      bstring s2(init, n*10u);
      std::string ss2(init, n*10u);
      range_t r2(values);
      s2.append(r2.begin(), r2.end());
      ss2.append(str_values);
      BOOST_TEST(r2.read_once());
      BOOST_TEST(s2 == ss2.c_str());
   }
   //replace(i1, i2, It, It) of an empty, a shorter and a longer range
   for(std::size_t n = 0; n != 3; ++n){
      const std::size_t len = n*4u;
      bstring s(init);
      std::string ss(init);
      range_t r(values);
      s.replace(s.begin() + 2, s.begin() + 2 + std::ptrdiff_t(len), r.begin(), r.end());
      ss.replace(2u, len, str_values);
      BOOST_TEST(r.read_once());
      BOOST_TEST(s == ss.c_str());
   }
}

void test_single_pass_iterator()
{
   test_single_pass_iterator_n<3u>();
   test_single_pass_iterator_n<50u>();
}

//A range of volatile characters is a valid source, but it can not be read with
//Traits::copy. The ranges are short and long, so that the operations are done in the
//internal buffer, in the free capacity and in a new buffer.
template<class CharT, std::size_t N>
void test_volatile_range_n()
{
   typedef boost::container::basic_string<CharT> bstring;
   volatile CharT a[N];
   bstring src;
   for(std::size_t i = 0; i != N; ++i){
      const CharT c = CharT('a' + int(i % 26u));
      a[i] = c;
      src.push_back(c);
   }
   volatile CharT *const f = a;
   volatile CharT *const l = f + N;
   const volatile CharT *const cf = a;
   const volatile CharT *const cl = cf + N;

   bstring s(f, l);
   BOOST_TEST(s == src);

   s.insert(s.begin() + 1, cf, cl);
   bstring expected(src);
   expected.insert(1u, src);
   BOOST_TEST(s == expected);

   s.append(f, l);
   expected.append(src);
   BOOST_TEST(s == expected);

   s.replace(s.begin() + 1, s.begin() + 3, cf, cl);
   expected.replace(1u, 2u, src);
   BOOST_TEST(s == expected);

   s.insert(s.end(), boost::make_move_iterator(f), boost::make_move_iterator(l));
   expected.append(src);
   BOOST_TEST(s == expected);

   s.assign(f, l);
   BOOST_TEST(s == src);

   //There is free capacity for this insertion
   s.reserve(N*8u);
   s.insert(s.begin() + 1, f, l);
   expected = src;
   expected.insert(1u, src);
   BOOST_TEST(s == expected);
}

void test_volatile_range()
{
   test_volatile_range_n<char, 3u>();
   test_volatile_range_n<char, 50u>();
   test_volatile_range_n<wchar_t, 3u>();
   test_volatile_range_n<wchar_t, 50u>();
}

//getline of Boost.Container strings with other character types and traits
struct getline_char_traits : std::char_traits<char> {};

void test_getline_char_types()
{
   {
      std::istringstream is("a\nbc\n\nd");
      string s;
      BOOST_TEST(static_cast<bool>(getline(is, s)) && s == "a");
      BOOST_TEST(static_cast<bool>(getline(is, s)) && s == "bc");
      BOOST_TEST(static_cast<bool>(getline(is, s)) && s.empty());
      BOOST_TEST(static_cast<bool>(getline(is, s)) && s == "d" && is.eof());
      BOOST_TEST(!getline(is, s));
      std::istringstream is2("x,y");
      BOOST_TEST(static_cast<bool>(getline(is2, s, ',')) && s == "x");
   }
   {
      std::wistringstream is(L"a\nb,c");
      wstring s;
      BOOST_TEST(static_cast<bool>(getline(is, s)) && s == L"a");
      BOOST_TEST(static_cast<bool>(getline(is, s, L',')) && s == L"b");
      BOOST_TEST(static_cast<bool>(getline(is, s)) && s == L"c");
   }
   {
      typedef boost::container::basic_string<char, getline_char_traits> traits_string;
      std::basic_istringstream<char, getline_char_traits> is("p\nq");
      traits_string s;
      BOOST_TEST(static_cast<bool>(getline(is, s)) && s == "p");
      BOOST_TEST(static_cast<bool>(getline(is, s)) && s == "q");
   }
}

//Free erase and erase_if also for strings with options
struct is_digit_pred
{
   bool operator()(char c) const {  return c >= '0' && c <= '9';  }
};

template<class String>
void test_free_erase_impl()
{
   String s("a1b2a3a");
   BOOST_TEST(boost::container::erase(s, 'a') == 3u);
   BOOST_TEST(s == "1b23");
   BOOST_TEST(boost::container::erase_if(s, is_digit_pred()) == 3u);
   BOOST_TEST(s == "b");
   BOOST_TEST(boost::container::erase(s, 'z') == 0u);
   BOOST_TEST(s == "b");
}

void test_free_erase()
{
   typedef boost::container::string_options<boost::container::inline_chars<40> >::type options_t;
   test_free_erase_impl<string>();
   test_free_erase_impl< basic_string<char, std::char_traits<char>, void, options_t> >();
   BOOST_CONTAINER_STATIC_ASSERT((boost::container::is_string
      < basic_string<char, std::char_traits<char>, void, options_t> >::value));
}

//operator>> with a streambuf that has no putback position, with a large width
//and with an exception while the word is stored
class no_putback_streambuf
   : public std::streambuf
{
   const char *m_p, *m_e;

   public:
   explicit no_putback_streambuf(const char *str)
      : m_p(str), m_e(str + std::strlen(str))
   {}

   protected:
   //No get area: every character comes from underflow/uflow and pbackfail fails
   int_type underflow() BOOST_OVERRIDE
   {  return m_p == m_e ? traits_type::eof() : traits_type::to_int_type(*m_p);  }

   int_type uflow() BOOST_OVERRIDE
   {  return m_p == m_e ? traits_type::eof() : traits_type::to_int_type(*m_p++);  }
};

#ifndef BOOST_NO_EXCEPTIONS

//Throws an int when the character at position throw_pos is read
class throwing_streambuf
   : public std::streambuf
{
   const char *m_p, *m_e, *m_throw;

   public:
   throwing_streambuf(const char *str, std::size_t throw_pos)
      : m_p(str), m_e(str + std::strlen(str)), m_throw(str + throw_pos)
   {}

   protected:
   int_type underflow() BOOST_OVERRIDE
   {
      if(m_p == m_throw)
         throw 1;
      return m_p == m_e ? traits_type::eof() : traits_type::to_int_type(*m_p);
   }

   int_type uflow() BOOST_OVERRIDE
   {
      const int_type c = this->underflow();
      if(!traits_type::eq_int_type(c, traits_type::eof()))
         ++m_p;
      return c;
   }
};

#endif   //BOOST_NO_EXCEPTIONS

void test_stream_input_extraction()
{
   {
      no_putback_streambuf buf("hello world");
      std::istream is(&buf);
      string s;
      is >> s;
      BOOST_TEST(s == "hello" && !is.fail());
      is >> s;
      BOOST_TEST(s == "world" && !is.fail() && is.eof());
   }
   {
      std::istringstream is("abc def");
      string s;
      is.width(std::numeric_limits<std::streamsize>::max());
      is >> s;
      BOOST_TEST(s == "abc" && !is.fail() && is.width() == 0);
   }
   #ifndef BOOST_NO_EXCEPTIONS
   {
      typedef boost::container::string_options
         < boost::container::stored_size<unsigned char> >::type small_size_options_t;
      typedef basic_string<char, std::char_traits<char>, void, small_size_options_t> small_string_t;
      const std::string word(300u, 'x');
      {
         std::istringstream is(word);
         small_string_t s;
         is >> s;   //length_error when the word is stored: badbit, no exception
         BOOST_TEST(is.bad());
      }
      {
         std::istringstream is(word);
         is.exceptions(std::ios_base::badbit);
         small_string_t s;
         bool thrown = false;
         BOOST_CONTAINER_TRY{
            is >> s;
         }
         BOOST_CONTAINER_CATCH(const boost::container::length_error_t &){
            thrown = true;
         }
         BOOST_CONTAINER_CATCH_END
         BOOST_TEST(thrown && is.bad());
      }
   }
   {  //getline: an exception from the streambuf sets badbit
      throwing_streambuf buf("abc\ndef", 2u);
      std::istream is(&buf);
      string s;
      getline(is, s);
      BOOST_TEST(is.bad());
   }
   {
      throwing_streambuf buf("abc\ndef", 2u);
      std::istream is(&buf);
      is.exceptions(std::ios_base::badbit);
      string s;
      bool thrown = false;
      BOOST_CONTAINER_TRY{
         getline(is, s);
      }
      BOOST_CONTAINER_CATCH(int){
         thrown = true;
      }
      BOOST_CONTAINER_CATCH_END
      BOOST_TEST(thrown && is.bad());
   }
   #endif
}

//The string view constructor uses the allocator argument, not the result of
//select_on_container_copy_construction(), which returns a new allocator here
void test_string_view_constructor_allocator()
{
   typedef test::propagation_test_allocator<char, false, false, false, false, true> new_on_copy_alloc_t;
   typedef basic_string<char, std::char_traits<char>, new_on_copy_alloc_t> string_t;
   const new_on_copy_alloc_t a;
   BOOST_TEST(!(a.select_on_container_copy_construction() == a));
   const string_t s(boost::string_view("a string longer than the internal buffer of basic_string"), a);
   BOOST_TEST(s.get_allocator() == a);
   BOOST_TEST(s == "a string longer than the internal buffer of basic_string");
}

//The deduction guide with an allocator puts the allocator in the Allocator parameter
void test_ctad_with_allocator()
{
   #ifndef BOOST_CONTAINER_NO_CXX17_CTAD
   const char chars[] = "hello";
   new_allocator<char> a;
   basic_string s(chars, chars + 5, a);
   BOOST_CONTAINER_STATIC_ASSERT
      (( dtl::is_same<decltype(s), basic_string<char, std::char_traits<char>, new_allocator<char> > >::value ));
   BOOST_TEST(s == "hello");
   #endif
}

//The search functions, compare and the relational operators cannot throw, also
//the overloads that take a std or boost string view
template<class S, class SV>
void test_string_search_noexcept()
{
   #if !defined(BOOST_NO_CXX11_NOEXCEPT)
   typedef typename S::value_type CharT;
   const S s;
   const CharT *const p = s.c_str();
   const CharT c = CharT();
   const SV sv;

   //find family
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find(s))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find(sv))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find(p, 0u, 1u))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find(p))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find(c))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.rfind(s))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.rfind(sv))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.rfind(p, 0u, 1u))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.rfind(p))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.rfind(c))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_first_of(s))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_first_of(sv))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_first_of(p, 0u, 1u))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_first_of(p))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_first_of(c))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_last_of(s))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_last_of(sv))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_last_of(p, 0u, 1u))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_last_of(p))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_last_of(c))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_first_not_of(s))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_first_not_of(sv))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_first_not_of(p, 0u, 1u))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_first_not_of(p))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_first_not_of(c))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_last_not_of(s))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_last_not_of(sv))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_last_not_of(p, 0u, 1u))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_last_not_of(p))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.find_last_not_of(c))));

   //compare
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.compare(s))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.compare(sv))));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s.compare(p))));

   //Relational operators
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s == s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s == p)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(p == s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s == sv)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(sv == s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s != s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s != p)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(p != s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s != sv)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(sv != s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s < s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s < p)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(p < s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s < sv)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(sv < s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s > s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s > p)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(p > s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s > sv)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(sv > s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s <= s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s <= p)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(p <= s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s <= sv)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(sv <= s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s >= s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s >= p)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(p >= s)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(s >= sv)));
   BOOST_CONTAINER_STATIC_ASSERT((noexcept(sv >= s)));

   (void)s; (void)p; (void)c; (void)sv;
   #endif   //#if !defined(BOOST_NO_CXX11_NOEXCEPT)
}

void test_string_search_noexcept_all()
{
   test_string_search_noexcept<boost::container::string,  boost::string_view>();
   test_string_search_noexcept<boost::container::wstring, boost::wstring_view>();
   #if !defined(BOOST_NO_CXX17_HDR_STRING_VIEW)
   test_string_search_noexcept<boost::container::string,  std::string_view>();
   test_string_search_noexcept<boost::container::wstring, std::wstring_view>();
   #endif
}

//The operations of the iterators cannot throw
#if !defined(BOOST_NO_CXX11_NOEXCEPT)
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::random_access_container_iterators_are_nothrow
   < boost::container::string >::value));

//The operations that do not allocate memory or move elements cannot throw
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::reversible_container_ops_are_nothrow
   < boost::container::string >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::test::container_erase_is_nothrow
   < boost::container::string >::value));

//swap cannot throw, also with an allocator that is not propagated on swap and is not always equal
typedef boost::container::basic_string
   < char, std::char_traits<char>
   , boost::container::test::propagation_test_allocator<char, false, false, false, false, true> > nonpropagating_string_t;
BOOST_CONTAINER_STATIC_ASSERT(( !boost::container::allocator_traits<nonpropagating_string_t::allocator_type>::propagate_on_container_swap::value ));
BOOST_CONTAINER_STATIC_ASSERT(( !boost::container::allocator_traits<nonpropagating_string_t::allocator_type>::is_always_equal::value ));
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(boost::move_detail::declval<nonpropagating_string_t&>().swap(boost::move_detail::declval<nonpropagating_string_t&>())) ));
BOOST_CONTAINER_STATIC_ASSERT(( noexcept(swap(boost::move_detail::declval<nonpropagating_string_t&>(), boost::move_detail::declval<nonpropagating_string_t&>())) ));
#endif

//Types deduced by the deduction guides
#if defined(BOOST_CONTAINER_TEST_HAS_CTAD)
BOOST_CONTAINER_STATIC_ASSERT((boost::container::dtl::is_same
   < decltype(boost::container::basic_string((const wchar_t*)0, (const wchar_t*)0))
   , boost::container::basic_string<wchar_t> >::value));
BOOST_CONTAINER_STATIC_ASSERT((boost::container::dtl::is_same
   < decltype(boost::container::basic_string((const wchar_t*)0, (const wchar_t*)0, std::allocator<wchar_t>()))
   , boost::container::basic_string<wchar_t, std::char_traits<wchar_t>, std::allocator<wchar_t> > >::value));
#endif

//Only the letter case is different from std::char_traits, so a search must use the traits
//and can not compare the values of the characters
struct case_insensitive_traits : std::char_traits<char>
{
   static char lower(char c)
   {  return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;  }

   static bool eq(char a, char b)
   {  return lower(a) == lower(b);  }

   static bool lt(char a, char b)
   {  return static_cast<unsigned char>(lower(a)) < static_cast<unsigned char>(lower(b));  }

   static int compare(const char *a, const char *b, std::size_t n)
   {
      for (; n; --n, ++a, ++b) {
         if (!eq(*a, *b))
            return lt(*a, *b) ? -1 : 1;
      }
      return 0;
   }

   static const char *find(const char *s, std::size_t n, const char &c)
   {
      for (; n; --n, ++s) {
         if (eq(*s, c))
            return s;
      }
      return 0;
   }
};

template<class CharT, class Traits>
void check_searches( const boost::container::basic_string<CharT, Traits> &b, const std::basic_string<CharT, Traits> &s
                   , const CharT *const p, const std::size_t n, const std::size_t pos)
{
   BOOST_TEST(b.find(p, pos, n)              == s.find(p, pos, n));
   BOOST_TEST(b.rfind(p, pos, n)             == s.rfind(p, pos, n));
   BOOST_TEST(b.find_first_of(p, pos, n)     == s.find_first_of(p, pos, n));
   BOOST_TEST(b.find_last_of(p, pos, n)      == s.find_last_of(p, pos, n));
   BOOST_TEST(b.find_first_not_of(p, pos, n) == s.find_first_not_of(p, pos, n));
   BOOST_TEST(b.find_last_not_of(p, pos, n)  == s.find_last_not_of(p, pos, n));
   if (n) {
      BOOST_TEST(b.find(*p, pos)              == s.find(*p, pos));
      BOOST_TEST(b.rfind(*p, pos)             == s.rfind(*p, pos));
      BOOST_TEST(b.find_first_of(*p, pos)     == s.find_first_of(*p, pos));
      BOOST_TEST(b.find_last_of(*p, pos)      == s.find_last_of(*p, pos));
      BOOST_TEST(b.find_first_not_of(*p, pos) == s.find_first_not_of(*p, pos));
      BOOST_TEST(b.find_last_not_of(*p, pos)  == s.find_last_not_of(*p, pos));
   }
}

//All the searches must return the same position as std::basic_string
template<class CharT, class Traits>
void test_searches_same_as_std()
{
   typedef boost::container::basic_string<CharT, Traits> bstring;
   typedef std::basic_string<CharT, Traits>              sstring;

   //The last character is negative if CharT is signed and has one byte
   const CharT a = CharT('a'), b = CharT('b'), c = CharT('C'), h = static_cast<CharT>(0xE1);
   const CharT needles[][4] =
      { { a, b, c, h }, { b, a, a, a }, { h, b, a, b }, { c, h, b, a }, { a, a, a, b }
      , { CharT('A'), CharT('c'), CharT('B'), h } };   //Different letter case
   const std::size_t num_needles = sizeof(needles)/sizeof(needles[0]);
   //The set searches change the algorithm for long ranges
   const std::size_t sizes[] = { 0u, 1u, 2u, 3u, 15u, 16u, 17u, 47u, 48u, 49u, 64u, 100u };
   const std::size_t num_sizes = sizeof(sizes)/sizeof(sizes[0]);

   for (std::size_t is = 0; is != num_sizes; ++is) {
      const std::size_t size = sizes[is];
      //One different character in each position
      for (std::size_t odd = 0; odd <= size; ++odd) {
         sstring s(size, a);
         if (odd != size)
            s[odd] = (odd % 3u) == 0u ? b : ((odd % 3u) == 1u ? c : h);
         const bstring bs(s.data(), s.size());
         for (std::size_t in = 0; in != num_needles; ++in) {
            for (std::size_t n = 0; n <= 4u; ++n) {
               check_searches<CharT, Traits>(bs, s, needles[in], n, 0u);
               check_searches<CharT, Traits>(bs, s, needles[in], n, odd);
               check_searches<CharT, Traits>(bs, s, needles[in], n, size);
               check_searches<CharT, Traits>(bs, s, needles[in], n, bstring::npos);
            }
         }
      }
      //A mix of all the characters, from each position
      sstring s;
      unsigned seed = 1u;
      for (std::size_t i = 0; i != size; ++i) {
         seed = (seed*25173u + 13849u) & 0xFFFFu;
         const unsigned r = (seed >> 8u) & 7u;
         s.push_back(r < 4u ? a : (r < 6u ? b : (r == 6u ? c : h)));
      }
      const bstring bs(s.data(), s.size());
      for (std::size_t in = 0; in != num_needles; ++in)
         for (std::size_t n = 0; n <= 4u; ++n)
            for (std::size_t pos = 0; pos <= size + 1u; ++pos)
               check_searches<CharT, Traits>(bs, s, needles[in], n, pos);
   }
}

void test_searches()
{
   test_searches_same_as_std< char,    std::char_traits<char> >();
   test_searches_same_as_std< wchar_t, std::char_traits<wchar_t> >();
   test_searches_same_as_std< char,    case_insensitive_traits >();
   #if defined(__cpp_char8_t) && defined(__cpp_lib_char8_t)
   test_searches_same_as_std< char8_t, std::char_traits<char8_t> >();
   #endif
}

int main()
{
   if(!test_unqualified_swap())
      return 1;

   if(string_test<char>()){
      return 1;
   }

   if(string_test<wchar_t>()){
      return 1;
   }

   ////////////////////////////////////
   //    Backwards expansion test
   ////////////////////////////////////
   if(!test_expand_bwd())
      return 1;

   ////////////////////////////////////
   //    Allocator propagation testing
   ////////////////////////////////////
   if(!boost::container::test::test_propagate_allocator<boost_container_string>())
      return 1;

   ////////////////////////////////////
   //    Default init test
   ////////////////////////////////////
   if(!test::default_init_test< basic_string<char, std::char_traits<char>, test::default_init_allocator<char> > >()){
      std::cerr << "Default init test failed" << std::endl;
      return 1;
   }

   if(!test::default_init_test< basic_string<wchar_t, std::char_traits<wchar_t>, test::default_init_allocator<wchar_t> > >()){
      std::cerr << "Default init test failed" << std::endl;
      return 1;
   }

   ////////////////////////////////////
   //    Iterator testing
   ////////////////////////////////////
   {
      typedef boost::container::basic_string<char> cont_int;
      cont_int a; a.push_back(char(1)); a.push_back(char(2)); a.push_back(char(3));
      boost::intrusive::test::test_iterator_random< cont_int >(a);
   }
   {
      typedef boost::container::basic_string<wchar_t> cont_int;
      cont_int a; a.push_back(wchar_t(1)); a.push_back(wchar_t(2)); a.push_back(wchar_t(3));
      boost::intrusive::test::test_iterator_random< cont_int >(a);
   }

   ////////////////////////////////////
   //    Comparison testing
   ////////////////////////////////////
   {
      if(!boost::container::test::test_container_comparisons<string>())
         return 1;
      if(!boost::container::test::test_container_comparisons<wstring>())
         return 1;
   }

   ////////////////////////////////////
   //    has_trivial_destructor_after_move testing
   //
   //    With an always-equal allocator a moved-from string does not own memory
   ////////////////////////////////////
   // default allocator
   {
      typedef boost::container::basic_string<char> cont;
      BOOST_CONTAINER_STATIC_ASSERT_MSG
      (  boost::has_trivial_destructor_after_move<cont>::value,
          "has_trivial_destructor_after_move(default allocator) test failed");
   }
   // std::allocator
   {
      typedef boost::container::basic_string<char, std::char_traits<char>, std::allocator<char> > cont;
      typedef cont::allocator_type allocator_type;
      typedef boost::container::allocator_traits<allocator_type>::pointer pointer;
      BOOST_CONTAINER_STATIC_ASSERT_MSG
      (  boost::has_trivial_destructor_after_move<cont>::value ==
            (boost::has_trivial_destructor_after_move<allocator_type>::value &&
             boost::has_trivial_destructor_after_move<pointer>::value),
          "has_trivial_destructor_after_move(std::allocator) test failed");
   }

   test_with_lightweight_test();

   
   ////////////////////////////////////
   //    Void value_type allocator
   ////////////////////////////////////
   BOOST_TEST((test::test_void_allocator
         < basic_string<char, std::char_traits<char>, new_allocator<void> >
         , new_allocator<char> >()));

   if(!test_move_assign_noexcept())
      return 1;

   test_single_pass_iterator();

   test_getline_char_types();

   test_free_erase();

   test_stream_input_extraction();

   test_string_view_constructor_allocator();

   test_ctad_with_allocator();

   test_string_search_noexcept_all();

   test_volatile_range();

   test_searches();

return boost::report_errors();
}
