#include "intrusive-ptr.h"

#include <gtest/gtest.h>

#include <thread>

namespace ct_test {

struct Object : ct::IntrusiveRefCounter<Object> {};

struct Derived : Object {};

TEST(correctness, default_ref_counter_ctor) {
  Object o;
  ASSERT_EQ(o.use_count(), 0);
}

TEST(correctness, ref_counter_copy_ctor) {
  auto a = new Object();
  ct::IntrusivePtr<Object> ptr(a);
  ASSERT_EQ(a->use_count(), 1);

  Object b = *a;
  ASSERT_EQ(b.use_count(), 0);
}

TEST(correctness, ref_counter_assignment) {
  auto a = new Object();
  ct::IntrusivePtr<Object> ptr1(a);
  ct::IntrusivePtr<Object> ptr2(a);
  ASSERT_EQ(a->use_count(), 2);

  Object b;
  *a = b;
  ASSERT_EQ(a->use_count(), 2);
}

TEST(correctness, default_ptr_ctor) {
  ct::IntrusivePtr<Object> ptr;
  ASSERT_EQ(ptr.get(), nullptr);
  ASSERT_EQ(bool(ptr), false);
  ASSERT_EQ(!ptr, true);
}

TEST(correctness, ptr_ctor) {
  auto o = new Object();
  ct::IntrusivePtr<Object> ptr3(o);
  ASSERT_EQ(o->use_count(), 1);
  { // IntrusivePtr ctor increments ref counter
    ct::IntrusivePtr<Object> ptr(o);
    ASSERT_EQ(ptr.get(), o);
    ASSERT_EQ(ptr->use_count(), 2);
    ASSERT_EQ(o->use_count(), 2);
  } // and decrements in destructor
  ASSERT_EQ(o->use_count(), 1);
  {
    ct::IntrusivePtr<Object> ptr(o);
    ASSERT_EQ(ptr->use_count(), 2);
    ASSERT_EQ(o->use_count(), 2);
    ptr.detach(); // doesn't decrement counter
  }
  ASSERT_EQ(o->use_count(), 2);
  { // doesn't decrement counter with add_ref = false
    ct::IntrusivePtr<Object> ptr(o, false);
    ASSERT_EQ(o->use_count(), 2);
  } // but does increment
  ASSERT_EQ(o->use_count(), 1);
}

TEST(correctness, ptr_copy_move_ctor) {
  auto o = new Derived();
  ct::IntrusivePtr<Derived> a(o);
  ASSERT_EQ(o->use_count(), 1);
  auto b = a;
  ASSERT_EQ(o->use_count(), 2);
  ct::IntrusivePtr<Object> c = b;
  ASSERT_EQ(o->use_count(), 3);

  c = std::move(b);
  ASSERT_EQ(o->use_count(), 2);
}

TEST(correctness, thread_safety_check) {
  /// Num threads to run
  auto N = std::thread::hardware_concurrency();

  /// Number of copy ctor calls in a worker thread
  auto N_ctors = 16 * 1000000 / N;

  ASSERT_GT(N, 1);

  auto o = new Derived();
  ct::IntrusivePtr<Object> ptr(o);
  std::vector<std::thread> workers;
  for (size_t i = 0; i < N; ++i) {
    workers.emplace_back([o, N_ctors]() {
      for (size_t j = 0; j < N_ctors; j++) {
        ct::IntrusivePtr<Object> ptr_copy(o);
      }
    });
  }

  for (auto& W : workers) {
    W.join();
  }

  ASSERT_EQ(o->use_count(), 1);
}

static_assert(std::is_constructible_v<ct::IntrusivePtr<Object>, const ct::IntrusivePtr<Object>&>);
static_assert(std::is_constructible_v<ct::IntrusivePtr<Object>, ct::IntrusivePtr<Object>&&>);
static_assert(std::is_assignable_v<ct::IntrusivePtr<Object>, const ct::IntrusivePtr<Object>&>);
static_assert(std::is_assignable_v<ct::IntrusivePtr<Object>, ct::IntrusivePtr<Object>&&>);

static_assert(std::is_constructible_v<ct::IntrusivePtr<Object>, const ct::IntrusivePtr<Derived>&>);
static_assert(std::is_constructible_v<ct::IntrusivePtr<Object>, ct::IntrusivePtr<Derived>&&>);
static_assert(std::is_assignable_v<ct::IntrusivePtr<Object>, const ct::IntrusivePtr<Derived>&>);
static_assert(std::is_assignable_v<ct::IntrusivePtr<Object>, ct::IntrusivePtr<Derived>&&>);

static_assert(!std::is_constructible_v<ct::IntrusivePtr<Derived>, const ct::IntrusivePtr<Object>&>);
static_assert(!std::is_constructible_v<ct::IntrusivePtr<Derived>, ct::IntrusivePtr<Object>&&>);
static_assert(!std::is_assignable_v<ct::IntrusivePtr<Derived>, const ct::IntrusivePtr<Object>&>);
static_assert(!std::is_assignable_v<ct::IntrusivePtr<Derived>, ct::IntrusivePtr<Object>&&>);

static_assert(!std::is_constructible_v<ct::IntrusivePtr<Object>, const ct::IntrusivePtr<int>&>);
static_assert(!std::is_constructible_v<ct::IntrusivePtr<Object>, ct::IntrusivePtr<int>&&>);
static_assert(!std::is_assignable_v<ct::IntrusivePtr<Object>, const ct::IntrusivePtr<int>&>);
static_assert(!std::is_assignable_v<ct::IntrusivePtr<Object>, ct::IntrusivePtr<int>&&>);

static_assert(std::is_constructible_v<ct::IntrusivePtr<const int>, const ct::IntrusivePtr<int>&>);
static_assert(std::is_constructible_v<ct::IntrusivePtr<const int>, ct::IntrusivePtr<int>&&>);
static_assert(std::is_assignable_v<ct::IntrusivePtr<const int>, const ct::IntrusivePtr<int>&>);
static_assert(std::is_assignable_v<ct::IntrusivePtr<const int>, ct::IntrusivePtr<int>&&>);

static_assert(!std::is_constructible_v<ct::IntrusivePtr<int>, const ct::IntrusivePtr<const int>&>);
static_assert(!std::is_constructible_v<ct::IntrusivePtr<int>, ct::IntrusivePtr<const int>&&>);
static_assert(!std::is_assignable_v<ct::IntrusivePtr<int>, const ct::IntrusivePtr<const int>&>);
static_assert(!std::is_assignable_v<ct::IntrusivePtr<int>, ct::IntrusivePtr<const int>&&>);

} // namespace ct_test
