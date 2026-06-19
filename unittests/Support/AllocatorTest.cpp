//===- AllocatorTest.cpp - Allocator Unit Tests -----------------* C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/Support/Memory/Allocator.h"

#include <string>
#include <vector>

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// BumpPtrAllocator Tests
//===----------------------------------------------------------------------===//

class BumpPtrAllocatorTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(BumpPtrAllocatorTest, BasicAllocation) {
  BumpPtrAllocator allocator;

  // Allocate some memory
  void* ptr1 = allocator.allocate(16);
  EXPECT_NE(ptr1, nullptr);

  void* ptr2 = allocator.allocate(32);
  EXPECT_NE(ptr2, nullptr);
  EXPECT_NE(ptr1, ptr2);

  // Check alignment
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(ptr1) % 8, 0u);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(ptr2) % 8, 0u);
}

TEST_F(BumpPtrAllocatorTest, AlignedAllocation) {
  BumpPtrAllocator allocator;

  void* ptr = allocator.allocate(64, 64);
  EXPECT_NE(ptr, nullptr);
  EXPECT_EQ(reinterpret_cast<std::uintptr_t>(ptr) % 64, 0u);
}

TEST_F(BumpPtrAllocatorTest, ObjectAllocation) {
  BumpPtrAllocator allocator;

  // Allocate and construct an object
  int* ptr = allocator.allocate<int>(42);
  EXPECT_NE(ptr, nullptr);
  EXPECT_EQ(*ptr, 42);
}

TEST_F(BumpPtrAllocatorTest, ArrayAllocation) {
  BumpPtrAllocator allocator;

  // Allocate an array
  int* arr = allocator.allocateArray<int>(10);
  EXPECT_NE(arr, nullptr);

  // Write to array (should not crash)
  for (int i = 0; i < 10; ++i) {
    arr[i] = i;
  }
  for (int i = 0; i < 10; ++i) {
    EXPECT_EQ(arr[i], i);
  }
}

TEST_F(BumpPtrAllocatorTest, LargeAllocation) {
  BumpPtrAllocator allocator(4096);

  // Allocate something larger than the slab size
  void* large = allocator.allocate(8192);
  EXPECT_NE(large, nullptr);

  // Can still allocate more
  void* small = allocator.allocate(16);
  EXPECT_NE(small, nullptr);
}

TEST_F(BumpPtrAllocatorTest, BytesAllocated) {
  BumpPtrAllocator allocator;

  allocator.allocate(100);
  EXPECT_GE(allocator.getBytesAllocated(), 100u);

  allocator.allocate(200);
  EXPECT_GE(allocator.getBytesAllocated(), 300u);
}

TEST_F(BumpPtrAllocatorTest, Reset) {
  BumpPtrAllocator allocator;

  // Allocate some memory
  for (int i = 0; i < 100; ++i) {
    allocator.allocate(64);
  }
  EXPECT_GE(allocator.getBytesAllocated(), 6400u);

  // Reset
  allocator.reset();
  EXPECT_EQ(allocator.getBytesAllocated(), 0u);

  // Can still allocate
  void* ptr = allocator.allocate(64);
  EXPECT_NE(ptr, nullptr);
}

TEST_F(BumpPtrAllocatorTest, DestructorFreesMemory) {
  std::size_t numSlabs;

  {
    BumpPtrAllocator allocator(1024);
    for (int i = 0; i < 1000; ++i) {
      allocator.allocate(64);
    }
    numSlabs = allocator.getNumSlabs();
    EXPECT_GT(numSlabs, 1u);
  }

  // Memory should be freed after destructor
  // (We can't easily verify this, but at least it shouldn't crash)
}

TEST_F(BumpPtrAllocatorTest, Move) {
  BumpPtrAllocator allocator1(1024);
  void* ptr = allocator1.allocate(64);
  std::size_t bytes = allocator1.getBytesAllocated();

  // Move construct
  BumpPtrAllocator allocator2(std::move(allocator1));
  EXPECT_EQ(allocator2.getBytesAllocated(), bytes);
  EXPECT_EQ(allocator1.getBytesAllocated(), 0u);
  EXPECT_EQ(allocator1.getNumSlabs(), 0u);
}

//===----------------------------------------------------------------------===//
// SpecificBumpPtrAllocator Tests
//===----------------------------------------------------------------------===//

class SpecificBumpPtrAllocatorTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(SpecificBumpPtrAllocatorTest, AllocateAndDestroy) {
  static int constructorCount = 0;
  static int destructorCount = 0;

  struct TestObject {
    int value;
    TestObject(int v) : value(v) { ++constructorCount; }
    ~TestObject() { ++destructorCount; }
  };

  {
    SpecificBumpPtrAllocator<TestObject> allocator;

    allocator.allocate(1);
    allocator.allocate(2);
    allocator.allocate(3);

    EXPECT_EQ(constructorCount, 3);
    EXPECT_EQ(destructorCount, 0);
  }

  EXPECT_EQ(destructorCount, 3);
}

//===----------------------------------------------------------------------===//
// IntrusiveRefCntPtr Tests
//===----------------------------------------------------------------------===//

class IntrusiveRefCntPtrTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

struct TestRefCounted : public RefCountedBase<TestRefCounted> {
  int value;
  static int destructorCount;

  TestRefCounted(int v = 0) : value(v) {}
  ~TestRefCounted() { ++destructorCount; }
};

int TestRefCounted::destructorCount = 0;

TEST_F(IntrusiveRefCntPtrTest, BasicOperations) {
  TestRefCounted::destructorCount = 0;

  {
    IntrusiveRefCntPtr<TestRefCounted> ptr(new TestRefCounted(42));
    EXPECT_NE(ptr.get(), nullptr);
    EXPECT_EQ(ptr->value, 42);
    EXPECT_EQ(ptr->getRefCount(), 1u);
  }

  EXPECT_EQ(TestRefCounted::destructorCount, 1);
}

TEST_F(IntrusiveRefCntPtrTest, Copy) {
  TestRefCounted::destructorCount = 0;

  {
    IntrusiveRefCntPtr<TestRefCounted> ptr1(new TestRefCounted(1));
    IntrusiveRefCntPtr<TestRefCounted> ptr2 = ptr1;

    EXPECT_EQ(ptr1.get(), ptr2.get());
    EXPECT_EQ(ptr1->getRefCount(), 2u);
  }

  EXPECT_EQ(TestRefCounted::destructorCount, 1);
}

TEST_F(IntrusiveRefCntPtrTest, Move) {
  TestRefCounted::destructorCount = 0;

  {
    IntrusiveRefCntPtr<TestRefCounted> ptr1(new TestRefCounted(1));
    TestRefCounted* raw = ptr1.get();

    IntrusiveRefCntPtr<TestRefCounted> ptr2 = std::move(ptr1);

    EXPECT_EQ(ptr1.get(), nullptr);
    EXPECT_EQ(ptr2.get(), raw);
    EXPECT_EQ(ptr2->getRefCount(), 1u);
  }

  EXPECT_EQ(TestRefCounted::destructorCount, 1);
}

TEST_F(IntrusiveRefCntPtrTest, Reset) {
  TestRefCounted::destructorCount = 0;

  IntrusiveRefCntPtr<TestRefCounted> ptr(new TestRefCounted(1));
  EXPECT_EQ(ptr->getRefCount(), 1u);

  ptr.reset();
  EXPECT_EQ(ptr.get(), nullptr);
  EXPECT_EQ(TestRefCounted::destructorCount, 1);

  ptr.reset(new TestRefCounted(2));
  EXPECT_NE(ptr.get(), nullptr);
  EXPECT_EQ(ptr->value, 2);
}

//===----------------------------------------------------------------------===//
// PointerIntPair Tests
//===----------------------------------------------------------------------===//

class PointerIntPairTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(PointerIntPairTest, BasicOperations) {
  int value = 42;
  PointerIntPair<int, 2, unsigned> pair(&value, 3);

  EXPECT_EQ(pair.getPointer(), &value);
  EXPECT_EQ(pair.getInt(), 3u);
}

TEST_F(PointerIntPairTest, SetOperations) {
  int value1 = 42;
  int value2 = 100;
  PointerIntPair<int, 2, unsigned> pair(&value1, 1);

  pair.setPointer(&value2);
  EXPECT_EQ(pair.getPointer(), &value2);
  EXPECT_EQ(pair.getInt(), 1u);

  pair.setInt(2);
  EXPECT_EQ(pair.getPointer(), &value2);
  EXPECT_EQ(pair.getInt(), 2u);

  pair.setPointerAndInt(&value1, 0);
  EXPECT_EQ(pair.getPointer(), &value1);
  EXPECT_EQ(pair.getInt(), 0u);
}

TEST_F(PointerIntPairTest, Comparison) {
  int value = 42;
  PointerIntPair<int, 2, unsigned> pair1(&value, 1);
  PointerIntPair<int, 2, unsigned> pair2(&value, 1);
  PointerIntPair<int, 2, unsigned> pair3(&value, 2);

  EXPECT_EQ(pair1, pair2);
  EXPECT_NE(pair1, pair3);
}

//===----------------------------------------------------------------------===//
// PointerUnion Tests
//===----------------------------------------------------------------------===//

class PointerUnionTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(PointerUnionTest, BasicOperations) {
  int intValue = 42;
  double doubleValue = 3.14;

  PointerUnion<int, double> unionPtr;

  unionPtr = &intValue;
  EXPECT_TRUE(unionPtr.is<int>());
  EXPECT_FALSE(unionPtr.is<double>());
  EXPECT_EQ(unionPtr.get<int>(), &intValue);
  EXPECT_EQ(unionPtr.cast<int>(), &intValue);
  EXPECT_EQ(unionPtr.dyn_cast<double>(), nullptr);
}

TEST_F(PointerUnionTest, SwitchTypes) {
  int intValue = 42;
  double doubleValue = 3.14;

  PointerUnion<int, double> unionPtr;

  unionPtr = &intValue;
  EXPECT_TRUE(unionPtr.is<int>());

  unionPtr = &doubleValue;
  EXPECT_TRUE(unionPtr.is<double>());
  EXPECT_FALSE(unionPtr.is<int>());
}

TEST_F(PointerUnionTest, NullPointer) {
  PointerUnion<int, double> unionPtr;

  EXPECT_FALSE(unionPtr);
  EXPECT_EQ(unionPtr.get<int>(), nullptr);

  int value = 42;
  unionPtr = &value;
  EXPECT_TRUE(unionPtr);
}

TEST_F(PointerUnionTest, ThreePointers) {
  int a = 1;
  float b = 2.0f;
  char c = 'x';

  PointerUnion<int, float, char> unionPtr;

  unionPtr = &a;
  EXPECT_TRUE(unionPtr.is<int>());

  unionPtr = &b;
  EXPECT_TRUE(unionPtr.is<float>());

  unionPtr = &c;
  EXPECT_TRUE(unionPtr.is<char>());
}
