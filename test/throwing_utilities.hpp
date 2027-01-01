///////////////////////////////////////////////////////////////////////////
//
// (C) Copyright Ion Gaztanaga 2026-2026. Distributed under the Boost
// Software License, Version 1.0. (See accompanying file
// LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
// See http://www.boost.org/libs/container for documentation.
//
///////////////////////////////////////////////////////////////////////////

#ifndef BOOST_CONTAINER_TEST_THROWING_UTILITIES_HPP
#define BOOST_CONTAINER_TEST_THROWING_UTILITIES_HPP

#include <boost/container/detail/config_begin.hpp>
#include <boost/container/detail/workaround.hpp>
#include <boost/container/uses_allocator_fwd.hpp>
#include <boost/container/vector.hpp>
#include <boost/move/detail/type_traits.hpp>
#include <boost/move/utility_core.hpp>
#include <cstddef>
#include <cstdlib>
#include <ostream>

namespace boost {
namespace container {
namespace test {

//A standard allocator whose default constructor is not noexcept.
template<class T>
struct throwing_default_ctor_allocator
{
   typedef T value_type;

   throwing_default_ctor_allocator() BOOST_NOEXCEPT_IF(false) {}
   template<class U>
   throwing_default_ctor_allocator(const throwing_default_ctor_allocator<U> &) BOOST_NOEXCEPT_OR_NOTHROW {}

   T* allocate(std::size_t n)
   {  return static_cast<T*>(::operator new(n*sizeof(T)));  }
   void deallocate(T *p, std::size_t) BOOST_NOEXCEPT_OR_NOTHROW
   {  ::operator delete(p);  }

   friend bool operator==(const throwing_default_ctor_allocator &, const throwing_default_ctor_allocator &)
   {  return true;  }
   friend bool operator!=(const throwing_default_ctor_allocator &, const throwing_default_ctor_allocator &)
   {  return false;  }
};

//A less-than comparator with a state. A moved-from comparator has tag -1, so a
//container that keeps a moved-from comparator is detected.
template<class T>
class tagged_less
{
   BOOST_COPYABLE_AND_MOVABLE(tagged_less)

   public:
   explicit tagged_less(int tag = 0) : tag_(tag) {}
   tagged_less(const tagged_less &o) : tag_(o.tag_) {}
   tagged_less(BOOST_RV_REF(tagged_less) o) : tag_(o.tag_) {  o.tag_ = -1;  }
   tagged_less &operator=(BOOST_COPY_ASSIGN_REF(tagged_less) o)
   {  tag_ = o.tag_; return *this;  }
   tagged_less &operator=(BOOST_RV_REF(tagged_less) o)
   {  tag_ = o.tag_; o.tag_ = -1; return *this;  }

   bool operator()(const T &l, const T &r) const
   {  return l < r;  }

   int tag_;
};

//A less-than comparator that counts its copy assignments (moves are copies),
//so a test can check that an operation does not assign the comparator.
template<class T>
class copy_assign_counting_less
{
   public:
   copy_assign_counting_less() {}
   copy_assign_counting_less(const copy_assign_counting_less &) {}
   copy_assign_counting_less &operator=(const copy_assign_counting_less &)
   {  ++copy_assignments; return *this;  }

   bool operator()(const T &l, const T &r) const
   {  return l < r;  }

   static int copy_assignments;
};

template<class T>
int copy_assign_counting_less<T>::copy_assignments = 0;

}  //namespace test {
}  //namespace container {
}  //namespace boost {

//The operations of these types never throw, but some of them are not noexcept.
//They test the noexcept of the containers and the traits.

//Only the constructor from two arguments is noexcept
struct throwing_default
{
   throwing_default() {}
   throwing_default(int) {}
   throwing_default(int, int) BOOST_NOEXCEPT {}
   throwing_default(int, int, int) {}
};

//The copy is not noexcept, the move is noexcept
class throwing_copy
{
   BOOST_COPYABLE_AND_MOVABLE(throwing_copy)

   public:
   throwing_copy() {}
   throwing_copy(const throwing_copy &) {}
   throwing_copy(BOOST_RV_REF(throwing_copy)) BOOST_NOEXCEPT {}
   throwing_copy &operator=(BOOST_COPY_ASSIGN_REF(throwing_copy)) {  return *this;  }
   throwing_copy &operator=(BOOST_RV_REF(throwing_copy)) BOOST_NOEXCEPT {  return *this;  }
};

//A copy-only type (a move is a copy) and the copy is not noexcept
struct throwing_copy_and_move
{
   explicit throwing_copy_and_move(int v = 0) : m_v(v) {}
   throwing_copy_and_move(const throwing_copy_and_move &o) : m_v(o.m_v) {}
   throwing_copy_and_move &operator=(const throwing_copy_and_move &o)
   {  m_v = o.m_v; return *this;  }
   friend bool operator<(const throwing_copy_and_move &l, const throwing_copy_and_move &r)
   {  return l.m_v < r.m_v;  }

   int m_v;
};

//A static member of a class template, so that this header can be included in
//several translation units.
template<class Derived>
struct destructor_calls_counter
{
   static unsigned destructor_calls;
};

template<class Derived>
unsigned destructor_calls_counter<Derived>::destructor_calls = 0u;

//The destructor is not noexcept
struct throwing_dtor
   : public destructor_calls_counter<throwing_dtor>
{
   ~throwing_dtor() BOOST_NOEXCEPT_IF(false)
   {  ++destructor_calls;  }
};

#if !defined(BOOST_NO_CXX11_NOEXCEPT) && !defined(BOOST_NO_CXX11_RVALUE_REFERENCES)

//A sequence with a move constructor that is not noexcept
template<class T>
class throwing_move_vector
   : public boost::container::vector<T>
{
   typedef boost::container::vector<T> base_t;

   public:
   throwing_move_vector()
   {}

   throwing_move_vector(const throwing_move_vector &x)
      : base_t(x)
   {}

   throwing_move_vector(throwing_move_vector &&x) noexcept(false)
      : base_t(boost::move(static_cast<base_t&>(x)))
   {}

   throwing_move_vector& operator=(const throwing_move_vector &x)
   {  base_t::operator=(x); return *this;  }

   throwing_move_vector& operator=(throwing_move_vector &&x)
   {  base_t::operator=(boost::move(static_cast<base_t&>(x))); return *this;  }
};

//In these types, the constructors with an allocator and the constructors without it have
//different noexcept, to check that the selected constructor is used.
template<class Allocator>
struct uses_allocator_suffix
{
   typedef Allocator allocator_type;
   uses_allocator_suffix() {}
   explicit uses_allocator_suffix(const allocator_type &) noexcept {}
   uses_allocator_suffix(uses_allocator_suffix &&) noexcept {}
   uses_allocator_suffix(uses_allocator_suffix &&, const allocator_type &) {}
   uses_allocator_suffix(int, int) {}
   uses_allocator_suffix(int, int, const allocator_type &) noexcept {}
};

template<class Allocator>
struct uses_allocator_prefix
{
   typedef Allocator allocator_type;
   uses_allocator_prefix() {}
   uses_allocator_prefix(boost::container::allocator_arg_t, const allocator_type &) noexcept {}
   uses_allocator_prefix(uses_allocator_prefix &&) noexcept {}
   uses_allocator_prefix(boost::container::allocator_arg_t, const allocator_type &, uses_allocator_prefix &&) {}
   uses_allocator_prefix(int) {}
   uses_allocator_prefix(boost::container::allocator_arg_t, const allocator_type &, int) noexcept {}
};

#endif   //#if !defined(BOOST_NO_CXX11_NOEXCEPT) && !defined(BOOST_NO_CXX11_RVALUE_REFERENCES)

//Elements that own dynamic memory, count the living objects and can throw in the selected
//operation (see test_elem_throw).

struct test_exception {};

//Counts the operations of the test elements and throws in the selected one. It is a class template,
//so that this header can be included in several translation units.
template<class Dummy>
struct test_elem_throw_impl
{
   private:
   static int throw_on_ctor_after /*= -1*/;
   static int throw_on_copy_after /*= -1*/;
   static int throw_on_move_after /*= -1*/;

   public:
   static void on_ctor_after(int x) { throw_on_ctor_after = x; }
   static void on_copy_after(int x) { throw_on_copy_after = x; }
   static void on_move_after(int x) { throw_on_move_after = x; }

   static void do_not_throw()
   {
      throw_on_ctor_after = -1;
      throw_on_copy_after = -1;
      throw_on_move_after = -1;
   }

   static void in_constructor() { maybe_throw(throw_on_ctor_after); }
   static void in_copy() { maybe_throw(throw_on_copy_after); }
   static void in_move() { maybe_throw(throw_on_move_after); }

   private:
   static void maybe_throw(int& counter)
   {
      if (counter > 0)
      {
      --counter;
      if (counter == 0)
      {
         --counter;
         #ifndef BOOST_NO_EXCEPTIONS
         throw test_exception();
         #else
         std::abort();
         #endif
      }
      }
   }
};

template<class Dummy>
int test_elem_throw_impl<Dummy>::throw_on_ctor_after = -1;

template<class Dummy>
int test_elem_throw_impl<Dummy>::throw_on_copy_after = -1;

template<class Dummy>
int test_elem_throw_impl<Dummy>::throw_on_move_after = -1;

typedef test_elem_throw_impl<void> test_elem_throw;

template<class Dummy>
struct test_elem_live_count
{
   static int value;
};

template<class Dummy>
int test_elem_live_count<Dummy>::value = 0;

struct test_elem_base
{
   private:
   BOOST_COPYABLE_AND_MOVABLE(test_elem_base)

   public:
   test_elem_base()
   {
      test_elem_throw::in_constructor();
      _index = new int(0);
      ++test_elem_live_count<void>::value;
   }

   test_elem_base(int index)
   {
      test_elem_throw::in_constructor();
      _index = new int(index);
      ++test_elem_live_count<void>::value;
   }

   explicit test_elem_base(const test_elem_base& rhs)
   {
      test_elem_throw::in_copy();
      _index = new int(*rhs._index);
      ++test_elem_live_count<void>::value;
   }

   test_elem_base(BOOST_RV_REF(test_elem_base) rhs)
   {
      test_elem_throw::in_move();
      _index = rhs._index;
      rhs._index = 0;
      ++test_elem_live_count<void>::value;
   }

   test_elem_base &operator=(BOOST_COPY_ASSIGN_REF(test_elem_base) rhs)
   {
      test_elem_throw::in_copy();
      if (_index) { delete _index; }
      _index = new int(*rhs._index);
      return *this;
   }

   test_elem_base &operator=(BOOST_RV_REF(test_elem_base) rhs)
   {
      test_elem_throw::in_move();
      if (_index) { delete _index; }
      _index = rhs._index;
      rhs._index = 0;
      return *this;
   }

   ~test_elem_base()
   {
      if (_index) { delete _index; }
      --test_elem_live_count<void>::value;
   }

   friend bool operator==(const test_elem_base& a, const test_elem_base& b)
   {
      return a._index && b._index && *(a._index) == *(b._index);
   }

   friend bool operator==(int a, const test_elem_base& b)
   {
      return b._index != 0 && a == *(b._index);
   }

   friend bool operator==(const test_elem_base& a, int b)
   {
      return a._index != 0 && *(a._index) == b;
   }

   friend bool operator<(const test_elem_base& a, const test_elem_base& b)
   {
      return b._index != 0 && (a._index == 0 || *(a._index) < *(b._index));
   }

   friend std::ostream& operator<<(std::ostream& out, const test_elem_base& elem)
   {
      if (elem._index) { out << *elem._index; }
      else { out << "null"; }
      return out;
   }

   template <typename Archive>
   void serialize(Archive& ar, unsigned /* version */)
   {
      ar & *_index;
   }

   static bool no_living_elem()
   {
      return test_elem_live_count<void>::value == 0;
   }

   private:
   int* _index;
};

struct regular_elem : test_elem_base
{
   private:
   BOOST_COPYABLE_AND_MOVABLE(regular_elem)

   public:
   regular_elem()
   {}

   regular_elem(int index) : test_elem_base(index) {}

   regular_elem(const regular_elem& rhs)
      :test_elem_base(rhs)
   {}

   regular_elem(BOOST_RV_REF(regular_elem) rhs)
      :test_elem_base(BOOST_MOVE_BASE(test_elem_base, rhs))
   {}

   regular_elem &operator=(BOOST_COPY_ASSIGN_REF(regular_elem) rhs)
   {
      static_cast<test_elem_base&>(*this) = rhs;
      return *this;
   }

   regular_elem &operator=(BOOST_RV_REF(regular_elem) rhs)
   {
      static_cast<test_elem_base&>(*this) = BOOST_MOVE_BASE(test_elem_base, rhs);
      return *this;
   }
};

struct noex_move : test_elem_base
{
   private:
   BOOST_COPYABLE_AND_MOVABLE(noex_move)

   public:
   noex_move()
   {}

   noex_move(int index) : test_elem_base(index) {}

   noex_move(const noex_move& rhs)
      :test_elem_base(rhs)
   {}

   noex_move(BOOST_RV_REF(noex_move) rhs) BOOST_NOEXCEPT
      :test_elem_base(BOOST_MOVE_BASE(test_elem_base, rhs))
   {}

   noex_move &operator=(BOOST_COPY_ASSIGN_REF(noex_move) rhs)
   {
      static_cast<test_elem_base&>(*this) = rhs;
      return *this;
   }

   noex_move &operator=(BOOST_RV_REF(noex_move) rhs) BOOST_NOEXCEPT
   {
      static_cast<test_elem_base&>(*this) = BOOST_MOVE_BASE(test_elem_base, rhs);
      return *this;
   }
};

struct noex_copy : test_elem_base
{
   private:
   BOOST_COPYABLE_AND_MOVABLE(noex_copy)

   public:
   noex_copy(){}

   noex_copy(int index) : test_elem_base(index) {}

   noex_copy(const noex_copy& rhs) BOOST_NOEXCEPT
      :test_elem_base(rhs)
   {}

   noex_copy(BOOST_RV_REF(noex_copy) rhs)
      :test_elem_base(BOOST_MOVE_BASE(test_elem_base, rhs))
   {}

   noex_copy &operator=(BOOST_COPY_ASSIGN_REF(noex_copy) rhs) BOOST_NOEXCEPT
   {
      static_cast<test_elem_base&>(*this) = rhs;
      return *this;
   }

   noex_copy &operator=(BOOST_RV_REF(noex_copy) rhs)
   {
      static_cast<test_elem_base&>(*this) = BOOST_MOVE_BASE(test_elem_base, rhs);
      return *this;
   }
};

struct only_movable : test_elem_base
{
   private:
   BOOST_MOVABLE_BUT_NOT_COPYABLE(only_movable)

   public:
   only_movable(){};

   only_movable(int index) : test_elem_base(index) {}

   only_movable(BOOST_RV_REF(only_movable) rhs)
      :test_elem_base(BOOST_MOVE_BASE(test_elem_base, rhs))
   {}

   only_movable &operator=(BOOST_RV_REF(only_movable) rhs)
   {
      static_cast<test_elem_base&>(*this) = BOOST_MOVE_BASE(test_elem_base, rhs);
      return *this;
   }
};

struct no_default_ctor : test_elem_base
{

   private:
   BOOST_COPYABLE_AND_MOVABLE(no_default_ctor)

   public:
   no_default_ctor(int index) : test_elem_base(index) {}

   no_default_ctor(const no_default_ctor& rhs)
      :test_elem_base(rhs)
   {}

   no_default_ctor(BOOST_RV_REF(no_default_ctor) rhs)
      :test_elem_base(BOOST_MOVE_BASE(test_elem_base, rhs))
   {}

  no_default_ctor &operator=(BOOST_RV_REF(no_default_ctor) rhs)
  {
      static_cast<test_elem_base&>(*this) = BOOST_MOVE_BASE(test_elem_base, rhs);
      return *this;
  }

  no_default_ctor &operator=(BOOST_COPY_ASSIGN_REF(no_default_ctor) rhs)
  {
      static_cast<test_elem_base&>(*this) = rhs;
      return *this;
  }
};

//Trivially copyable, but the construction from an int can throw
struct trivial_throwing_ctor
{
   explicit trivial_throwing_ctor(int i)
      : value(i)
   {  test_elem_throw::in_constructor();  }

   friend bool operator==(const trivial_throwing_ctor& a, int b)
   {  return a.value == b; }

   int value;
};

#if !defined(BOOST_NO_EXCEPTIONS)

template<class Container>
void insertion_test_fill(Container &c, int size, int free_capacity)
{
   c.reserve(std::size_t(size + free_capacity));
   for(int i = 0; i != size; ++i)
      c.emplace_back(i);
}

template<class Container>
bool insertion_test_check(const Container &c, int size)
{
   if(c.size() != std::size_t(size))
      return false;
   for(int i = 0; i != size; ++i)
      if(!(c[std::size_t(i)] == i))
         return false;
   return true;
}

//If the constructor of an emplaced element throws, the container does not change,
//also if the moves of the elements can throw.
template<class Container>
bool test_emplace_throw_has_no_effects(int free_capacity)
{
   for(int size = 0; size != 9; ++size){
      for(int pos = 0; pos <= size; ++pos){
         Container c;
         insertion_test_fill(c, size, free_capacity);
         bool thrown = false;
         test_elem_throw::on_ctor_after(1);
         try{  c.emplace(c.begin() + pos, 100);  }
         catch(test_exception &){   thrown = true; }
         test_elem_throw::do_not_throw();
         if(!thrown || !insertion_test_check(c, size))
            return false;
      }
   }
   return true;
}

//If the copy of a new element throws, the container does not change.
//The moves of the elements must be noexcept.
template<class Container>
bool test_insert_throw_has_no_effects(int free_capacity)
{
   typedef typename Container::value_type value_type;
   const value_type x[5] = { value_type(100), value_type(101), value_type(102), value_type(103), value_type(104) };
   for(int size = 0; size != 9; ++size){
      for(int pos = 0; pos <= size; ++pos){
         for(int n = 1; n != 6; ++n){
            for(int k = 1; k <= n; ++k){
               for(int op = (n == 1 ? 0 : 1); op != 3; ++op){
                  Container c;
                  insertion_test_fill(c, size, free_capacity);
                  bool thrown = false;
                  test_elem_throw::on_copy_after(k);
                  try{
                     switch(op){
                        case 0:  c.insert(c.begin() + pos, x[0]);  break;
                        case 1:  c.insert(c.begin() + pos, std::size_t(n), x[0]);  break;
                        default: c.insert(c.begin() + pos, &x[0], &x[0] + n);  break;
                     }
                  }
                  catch(test_exception &){   thrown = true; }
                  test_elem_throw::do_not_throw();
                  if(!thrown || !insertion_test_check(c, size))
                     return false;
               }
            }
         }
      }
   }
   return true;
}

//The containers must hold noex_move, regular_elem and trivial_throwing_ctor
template<class NoexMoveContainer, class RegularContainer, class TrivialContainer>
bool test_insertion_throw_has_no_effects()
{
   for(int free_capacity = 0; free_capacity != 24; free_capacity += 4){
      if(!test_emplace_throw_has_no_effects<NoexMoveContainer>(free_capacity) ||
         !test_emplace_throw_has_no_effects<RegularContainer>(free_capacity) ||
         !test_emplace_throw_has_no_effects<TrivialContainer>(free_capacity))
         return false;
      if(!test_insert_throw_has_no_effects<NoexMoveContainer>(free_capacity))
         return false;
   }
   return test_elem_base::no_living_elem();
}

#endif   //#if !defined(BOOST_NO_EXCEPTIONS)

#if defined(BOOST_NO_CXX11_NOEXCEPT) || defined(BOOST_NO_CXX11_RVALUE_REFERENCES)

//The traits can not detect the operations that do not throw
namespace boost {
namespace move_detail {

template<>
struct is_nothrow_move_constructible< ::throwing_copy >
{  static const bool value = true;  };

template<>
struct is_nothrow_move_assignable< ::throwing_copy >
{  static const bool value = true;  };

template<>
struct is_nothrow_move_constructible< ::noex_move >
{  static const bool value = true;  };

template<>
struct is_nothrow_move_assignable< ::noex_move >
{  static const bool value = true;  };

template<>
struct is_nothrow_copy_constructible< ::noex_copy >
{  static const bool value = true;  };

template<>
struct is_nothrow_copy_assignable< ::noex_copy >
{  static const bool value = true;  };

}  //namespace move_detail {
}  //namespace boost {

#endif

//Element types whose copy or move operations throw an int when a static
//flag is set. They test that the exceptions of the element operations reach
//the caller, so they are only available with exceptions.
#ifndef BOOST_NO_EXCEPTIONS

namespace boost {
namespace container {
namespace test {

//The flags are static members of a class template, so that this header can
//be included in several translation units. Each type has its own flags.
template<class Derived>
struct throw_on_move_flag
{
   static bool throw_on_move;
};

template<class Derived>
bool throw_on_move_flag<Derived>::throw_on_move = false;

template<class Derived>
struct throw_on_copy_flag
{
   static bool throw_on_copy;
};

template<class Derived>
bool throw_on_copy_flag<Derived>::throw_on_copy = false;

//The move constructor throws if throw_on_move is set. The move and copy
//assignments never throw.
class throwing_move_ctor_value
   : public throw_on_move_flag<throwing_move_ctor_value>
{
   BOOST_COPYABLE_AND_MOVABLE(throwing_move_ctor_value)

   public:
   explicit throwing_move_ctor_value(int v = 0) : m_v(v) {}
   throwing_move_ctor_value(const throwing_move_ctor_value &o) : m_v(o.m_v) {}
   throwing_move_ctor_value(BOOST_RV_REF(throwing_move_ctor_value) o) : m_v(o.m_v)
   {  if(throw_on_move) throw int(1);  }
   throwing_move_ctor_value &operator=(BOOST_COPY_ASSIGN_REF(throwing_move_ctor_value) o) BOOST_NOEXCEPT_OR_NOTHROW
   {  m_v = o.m_v; return *this;  }
   throwing_move_ctor_value &operator=(BOOST_RV_REF(throwing_move_ctor_value) o) BOOST_NOEXCEPT_OR_NOTHROW
   {  m_v = o.m_v; return *this;  }

   int m_v;
};

//A copy-only type (a move is a copy): the copy constructor and the copy
//assignment throw if throw_on_copy is set.
class throwing_copy_value
   : public throw_on_copy_flag<throwing_copy_value>
{
   public:
   explicit throwing_copy_value(int v = 0) : m_v(v) {}
   throwing_copy_value(const throwing_copy_value &o) : m_v(o.m_v)
   {  if(throw_on_copy) throw int(1);  }
   throwing_copy_value &operator=(const throwing_copy_value &o)
   {
      if(throw_on_copy) throw int(1);
      m_v = o.m_v;
      return *this;
   }

   int m_v;
};

//A less-than comparator whose copy constructor, copy assignment and swap throw
//if throw_on_copy is set. The default constructor and the moves do not throw.
template<class T>
class throwing_less
   : public throw_on_copy_flag< throwing_less<T> >
{
   typedef throw_on_copy_flag< throwing_less<T> > flag_t;

   public:
   throwing_less() BOOST_NOEXCEPT_OR_NOTHROW {}
   throwing_less(const throwing_less &) : flag_t()
   {  if(flag_t::throw_on_copy) throw int(1);  }
   throwing_less &operator=(const throwing_less &)
   {
      if(flag_t::throw_on_copy) throw int(1);
      return *this;
   }
   #if !defined(BOOST_NO_CXX11_RVALUE_REFERENCES)
   throwing_less(throwing_less &&) BOOST_NOEXCEPT_OR_NOTHROW : flag_t() {}
   throwing_less &operator=(throwing_less &&) BOOST_NOEXCEPT_OR_NOTHROW {  return *this;  }
   #endif

   friend void swap(throwing_less &, throwing_less &)
   {  if(throwing_less::throw_on_copy) throw int(1);  }

   bool operator()(const T &l, const T &r) const
   {  return l < r;  }
};

//A less-than comparator whose copy and move operations throw if throw_on_copy
//is set. Its swap does not throw and is noexcept, so a container that swaps the
//comparators with this swap does not throw. tag_ checks that the swap ran.
template<class T>
class nothrow_swap_less
   : public throw_on_copy_flag< nothrow_swap_less<T> >
{
   typedef throw_on_copy_flag< nothrow_swap_less<T> > flag_t;

   public:
   explicit nothrow_swap_less(int tag = 0) BOOST_NOEXCEPT_OR_NOTHROW : tag_(tag) {}
   nothrow_swap_less(const nothrow_swap_less &o) : flag_t(), tag_(o.tag_)
   {  if(flag_t::throw_on_copy) throw int(1);  }
   nothrow_swap_less &operator=(const nothrow_swap_less &o)
   {
      if(flag_t::throw_on_copy) throw int(1);
      tag_ = o.tag_;
      return *this;
   }
   #if !defined(BOOST_NO_CXX11_RVALUE_REFERENCES)
   nothrow_swap_less(nothrow_swap_less &&o) : flag_t(), tag_(o.tag_)
   {  if(flag_t::throw_on_copy) throw int(1);  }
   nothrow_swap_less &operator=(nothrow_swap_less &&o)
   {
      if(flag_t::throw_on_copy) throw int(1);
      tag_ = o.tag_;
      return *this;
   }
   #endif

   friend void swap(nothrow_swap_less &a, nothrow_swap_less &b) BOOST_NOEXCEPT_OR_NOTHROW
   {  const int t = a.tag_; a.tag_ = b.tag_; b.tag_ = t;  }

   bool operator()(const T &l, const T &r) const
   {  return l < r;  }

   int tag_;
};

}  //namespace test {
}  //namespace container {
}  //namespace boost {

#endif   //BOOST_NO_EXCEPTIONS

#include <boost/container/detail/config_end.hpp>

#endif   //BOOST_CONTAINER_TEST_THROWING_UTILITIES_HPP
