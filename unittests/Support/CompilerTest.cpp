//===- CompilerTest.cpp - Compiler Utilities Tests --------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/Support/Compiler.h"
#include "mini_mlir/Support/TypeID.h"

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// Type Traits Tests
//===----------------------------------------------------------------------===//

TEST(CompilerTest, RemoveCVRef) {
  // Test remove_cvref_t
  static_assert(std::is_same_v<remove_cvref_t<int>, int>);
  static_assert(std::is_same_v<remove_cvref_t<const int>, int>);
  static_assert(std::is_same_v<remove_cvref_t<int&>, int>);
  static_assert(std::is_same_v<remove_cvref_t<const int&>, int>);
  static_assert(std::is_same_v<remove_cvref_t<int&&>, int>);
  static_assert(std::is_same_v<remove_cvref_t<volatile int&>, int>);
}

TEST(CompilerTest, IsOneOf) {
  static_assert(is_one_of_v<int, int, float, double>);
  static_assert(is_one_of_v<float, int, float, double>);
  static_assert(!is_one_of_v<char, int, float, double>);
  static_assert(is_one_of_v<int, int>);
}

TEST(CompilerTest, NthType) {
  static_assert(std::is_same_v<nth_type_t<0, int, float, double>, int>);
  static_assert(std::is_same_v<nth_type_t<1, int, float, double>, float>);
  static_assert(std::is_same_v<nth_type_t<2, int, float, double>, double>);
}

//===----------------------------------------------------------------------===//
// Concepts Tests
//===----------------------------------------------------------------------===//

TEST(CompilerTest, Concepts) {
  // Hashable concept
  static_assert(Hashable<int>);
  static_assert(Hashable<std::string>);

  // EqualityComparable concept
  struct Comparable {
    bool operator==(const Comparable&) const { return true; }
  };
  static_assert(EqualityComparable<Comparable>);
  static_assert(EqualityComparable<int>);

  // Copyable concept
  static_assert(Copyable<int>);
  static_assert(Copyable<std::string>);

  // Movable concept
  static_assert(Movable<int>);
  static_assert(Movable<std::unique_ptr<int>>);
}

//===----------------------------------------------------------------------===//
// TypeInfo Tests
//===----------------------------------------------------------------------===//

TEST(CompilerTest, TypeInfo) {
  auto intInfo = TypeInfo::get<int>();
  auto floatInfo = TypeInfo::get<float>();
  auto anotherIntInfo = TypeInfo::get<int>();

  EXPECT_EQ(intInfo, anotherIntInfo);
  EXPECT_NE(intInfo, floatInfo);
  EXPECT_NE(intInfo.getId(), nullptr);
  EXPECT_NE(floatInfo.getId(), nullptr);
}

TEST(CompilerTest, TypeID) {
  TypeID intID = TypeID::get<int>();
  TypeID anotherIntID = TypeID::get<int>();
  TypeID floatID = TypeID::get<float>();

  EXPECT_TRUE(intID);
  EXPECT_EQ(intID, anotherIntID);
  EXPECT_NE(intID, floatID);
  EXPECT_NE(intID.getAsOpaquePointer(), nullptr);
}

//===----------------------------------------------------------------------===//
// ScopeGuard Tests
//===----------------------------------------------------------------------===//

TEST(CompilerTest, ScopeGuard) {
  int value = 0;

  {
    auto guard = makeScopeGuard([&value] { value = 42; });
    EXPECT_EQ(value, 0);
  }

  EXPECT_EQ(value, 42);
}

TEST(CompilerTest, ScopeGuardDismiss) {
  int value = 0;

  {
    auto guard = makeScopeGuard([&value] { value = 42; });
    guard.dismiss();
    EXPECT_EQ(value, 0);
  }

  // Value should not change after dismiss
  EXPECT_EQ(value, 0);
}

TEST(CompilerTest, ScopeGuardMove) {
  int value = 0;

  {
    auto guard1 = makeScopeGuard([&value] { value = 10; });
    auto guard2 = std::move(guard1);
    EXPECT_EQ(value, 0);
  }

  EXPECT_EQ(value, 10);
}

//===----------------------------------------------------------------------===//
// Cast Utilities Tests
//===----------------------------------------------------------------------===//

namespace {

struct Base {
  virtual ~Base() = default;
};

struct Derived : Base {};

struct Other : Base {};

} // anonymous namespace

TEST(CompilerTest, IsaCast) {
  Base* base = new Derived;
  Base* other = new Other;
  Base* null = nullptr;

  EXPECT_TRUE(isa<Derived>(base));
  EXPECT_FALSE(isa<Other>(base));
  EXPECT_FALSE(isa<Derived>(null));

  auto* derived = dyn_cast<Derived>(base);
  EXPECT_NE(derived, nullptr);

  auto* notDerived = dyn_cast<Derived>(other);
  EXPECT_EQ(notDerived, nullptr);

  delete base;
  delete other;
}

//===----------------------------------------------------------------------===//
// ForEach Tests
//===----------------------------------------------------------------------===//

TEST(CompilerTest, ForEach) {
  int sum = 0;
  forEach<5>([&sum](auto idx) {
    sum += idx;
  });
  EXPECT_EQ(sum, 0 + 1 + 2 + 3 + 4);
}
