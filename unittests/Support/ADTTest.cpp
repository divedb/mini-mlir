//===- ADTTest.cpp - ADT Unit Tests -----------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/Support/ADT/SmallVector.h"
#include "mini_mlir/Support/ADT/DenseMap.h"

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// StringRef Tests
//===----------------------------------------------------------------------===//

class StringRefTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(StringRefTest, Construction) {
  // Default construction
  StringRef empty;
  EXPECT_TRUE(empty.empty());
  EXPECT_EQ(empty.size(), 0u);

  // From C string
  StringRef fromCString = "hello";
  EXPECT_EQ(fromCString.size(), 5u);
  EXPECT_EQ(fromCString[0], 'h');

  // From std::string
  std::string str = "world";
  StringRef fromString = str;
  EXPECT_EQ(fromString.size(), 5u);
  EXPECT_EQ(fromString[0], 'w');

  // From pointer and length
  const char* data = "hello world";
  StringRef fromPtr(data, 5);
  EXPECT_EQ(fromPtr.size(), 5u);
  EXPECT_EQ(fromPtr, StringRef("hello"));
}

TEST_F(StringRefTest, Iterators) {
  StringRef str = "hello";
  std::string result;
  for (char c : str) {
    result += c;
  }
  EXPECT_EQ(result, "hello");
}

TEST_F(StringRefTest, ElementAccess) {
  StringRef str = "hello";
  EXPECT_EQ(str[0], 'h');
  EXPECT_EQ(str[4], 'o');
  EXPECT_EQ(str.front(), 'h');
  EXPECT_EQ(str.back(), 'o');
}

TEST_F(StringRefTest, SubstringOperations) {
  StringRef str = "hello world";

  // drop_front
  EXPECT_EQ(str.drop_front(6), StringRef("world"));
  EXPECT_EQ(str.drop_front(100), StringRef());

  // drop_back
  EXPECT_EQ(str.drop_back(6), StringRef("hello"));
  EXPECT_EQ(str.drop_back(100), StringRef());

  // take_front
  EXPECT_EQ(str.take_front(5), StringRef("hello"));
  EXPECT_EQ(str.take_front(100), str);

  // take_back
  EXPECT_EQ(str.take_back(5), StringRef("world"));
  EXPECT_EQ(str.take_back(100), str);

  // substr
  EXPECT_EQ(str.substr(0, 5), StringRef("hello"));
  EXPECT_EQ(str.substr(6), StringRef("world"));
}

TEST_F(StringRefTest, SearchOperations) {
  StringRef str = "hello world";

  // find
  EXPECT_EQ(str.find('o'), 4u);
  EXPECT_EQ(str.find('o', 5), 7u);
  EXPECT_EQ(str.find('z'), StringRef::npos);

  // rfind
  EXPECT_EQ(str.rfind('o'), 7u);
  EXPECT_EQ(str.rfind('l'), 9u);

  // contains
  EXPECT_TRUE(str.contains('o'));
  EXPECT_FALSE(str.contains('z'));
  EXPECT_TRUE(str.contains(StringRef("world")));
  EXPECT_FALSE(str.contains(StringRef("xyz")));

  // starts_with
  EXPECT_TRUE(str.starts_with("hello"));
  EXPECT_FALSE(str.starts_with("world"));
  EXPECT_TRUE(str.starts_with('h'));

  // ends_with
  EXPECT_TRUE(str.ends_with("world"));
  EXPECT_FALSE(str.ends_with("hello"));
  EXPECT_TRUE(str.ends_with('d'));
}

TEST_F(StringRefTest, Split) {
  StringRef str = "hello,world";

  auto parts = str.split(',');
  EXPECT_EQ(parts.first, StringRef("hello"));
  EXPECT_EQ(parts.second, StringRef("world"));

  // No separator found
  parts = str.split(';');
  EXPECT_EQ(parts.first, str);
  EXPECT_EQ(parts.second, StringRef());
}

TEST_F(StringRefTest, Trim) {
  StringRef str = "  hello  ";

  EXPECT_EQ(str.ltrim(), StringRef("hello  "));
  EXPECT_EQ(str.rtrim(), StringRef("  hello"));
  EXPECT_EQ(str.trim(), StringRef("hello"));
}

TEST_F(StringRefTest, Comparison) {
  StringRef a = "hello";
  StringRef b = "hello";
  StringRef c = "world";

  EXPECT_EQ(a, b);
  EXPECT_NE(a, c);
  EXPECT_LT(a, c);
  EXPECT_GT(c, a);
}

TEST_F(StringRefTest, Conversion) {
  StringRef str = "hello";
  std::string s = str.str();
  EXPECT_EQ(s, "hello");

  std::string_view sv = str;
  EXPECT_EQ(sv, "hello");
}

TEST_F(StringRefTest, Hash) {
  StringRefHash hash;
  StringRef a = "hello";
  StringRef b = "hello";
  StringRef c = "world";

  EXPECT_EQ(hash(a), hash(b));
  EXPECT_NE(hash(a), hash(c));
}

//===----------------------------------------------------------------------===//
// SmallVector Tests
//===----------------------------------------------------------------------===//

class SmallVectorTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(SmallVectorTest, Construction) {
  // Default construction
  SmallVector<int, 4> vec;
  EXPECT_TRUE(vec.empty());
  EXPECT_EQ(vec.size(), 0u);

  // With size
  SmallVector<int, 4> sized(5, 42);
  EXPECT_EQ(sized.size(), 5u);
  for (int val : sized) {
    EXPECT_EQ(val, 42);
  }

  // From initializer list
  SmallVector<int, 4> init = {1, 2, 3, 4, 5};
  EXPECT_EQ(init.size(), 5u);
  EXPECT_EQ(init[0], 1);
  EXPECT_EQ(init[4], 5);
}

TEST_F(SmallVectorTest, PushPop) {
  SmallVector<int, 4> vec;

  vec.push_back(1);
  vec.push_back(2);
  vec.push_back(3);
  EXPECT_EQ(vec.size(), 3u);
  EXPECT_EQ(vec.back(), 3);

  vec.pop_back();
  EXPECT_EQ(vec.size(), 2u);
  EXPECT_EQ(vec.back(), 2);
}

TEST_F(SmallVectorTest, Iterators) {
  SmallVector<int, 4> vec = {1, 2, 3, 4, 5};

  int sum = 0;
  for (int val : vec) {
    sum += val;
  }
  EXPECT_EQ(sum, 15);
}

TEST_F(SmallVectorTest, ElementAccess) {
  SmallVector<int, 4> vec = {1, 2, 3};
  EXPECT_EQ(vec[0], 1);
  EXPECT_EQ(vec[1], 2);
  EXPECT_EQ(vec[2], 3);
  EXPECT_EQ(vec.front(), 1);
  EXPECT_EQ(vec.back(), 3);
  EXPECT_NE(vec.data(), nullptr);
}

TEST_F(SmallVectorTest, SmallSizeOptimization) {
  // Test that small size optimization works
  SmallVector<int, 4> vec;

  // Add elements within inline capacity
  for (int i = 0; i < 4; ++i) {
    vec.push_back(i);
  }
  // At this point, the vector should still be "small"
  // (We can't easily test this directly, but we can verify behavior)

  // Add more elements to trigger heap allocation
  for (int i = 4; i < 100; ++i) {
    vec.push_back(i);
  }

  EXPECT_EQ(vec.size(), 100u);
  for (int i = 0; i < 100; ++i) {
    EXPECT_EQ(vec[i], i);
  }
}

TEST_F(SmallVectorTest, CopyMove) {
  SmallVector<int, 4> original = {1, 2, 3};

  // Copy
  SmallVector<int, 4> copy = original;
  EXPECT_EQ(copy.size(), 3u);
  EXPECT_EQ(copy[0], 1);

  // Modify original
  original[0] = 100;
  EXPECT_EQ(copy[0], 1);  // Copy should be unaffected

  // Move
  SmallVector<int, 4> moved = std::move(copy);
  EXPECT_EQ(moved.size(), 3u);
  EXPECT_EQ(moved[0], 1);
}

TEST_F(SmallVectorTest, Resize) {
  SmallVector<int, 4> vec = {1, 2, 3};

  vec.resize(5);
  EXPECT_EQ(vec.size(), 5u);
  EXPECT_EQ(vec[3], 0);  // Default constructed
  EXPECT_EQ(vec[4], 0);

  vec.resize(2);
  EXPECT_EQ(vec.size(), 2u);
  EXPECT_EQ(vec[0], 1);
  EXPECT_EQ(vec[1], 2);
}

TEST_F(SmallVectorTest, Clear) {
  SmallVector<int, 4> vec = {1, 2, 3, 4, 5};
  EXPECT_EQ(vec.size(), 5u);

  vec.clear();
  EXPECT_TRUE(vec.empty());
  EXPECT_EQ(vec.size(), 0u);
}

TEST_F(SmallVectorTest, Erase) {
  SmallVector<int, 4> vec = {1, 2, 3, 4, 5};

  // Erase single element
  vec.erase(vec.begin() + 2);  // Remove '3'
  EXPECT_EQ(vec.size(), 4u);
  EXPECT_EQ(vec[2], 4);

  // Erase range
  vec.erase(vec.begin(), vec.begin() + 2);  // Remove first 2 elements
  EXPECT_EQ(vec.size(), 2u);
  EXPECT_EQ(vec[0], 4);
  EXPECT_EQ(vec[1], 5);
}

//===----------------------------------------------------------------------===//
// DenseMap Tests
//===----------------------------------------------------------------------===//

class DenseMapTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(DenseMapTest, InsertAndLookup) {
  DenseMap<int, std::string> map;

  // Insert
  auto result = map.insert({1, "one"});
  EXPECT_TRUE(result.second);
  EXPECT_EQ(result.first->second, "one");

  // Duplicate insert
  result = map.insert({1, "uno"});
  EXPECT_FALSE(result.second);
  EXPECT_EQ(result.first->second, "one");  // Original value preserved

  // Find
  auto it = map.find(1);
  EXPECT_NE(it, map.end());
  EXPECT_EQ(it->second, "one");

  // Find non-existent
  it = map.find(2);
  EXPECT_EQ(it, map.end());
}

TEST_F(DenseMapTest, OperatorBracket) {
  DenseMap<int, std::string> map;

  // Insert and access
  map[1] = "one";
  EXPECT_EQ(map[1], "one");

  // Access non-existent (creates default)
  std::string& val = map[2];
  EXPECT_EQ(val, "");
  EXPECT_EQ(map.size(), 2u);
}

TEST_F(DenseMapTest, Iteration) {
  DenseMap<int, int> map;
  for (int i = 0; i < 10; ++i) {
    map[i] = i * 10;
  }

  int sum = 0;
  for (const auto& pair : map) {
    sum += pair.first;
  }
  EXPECT_EQ(sum, 0 + 1 + 2 + 3 + 4 + 5 + 6 + 7 + 8 + 9);
}

TEST_F(DenseMapTest, Erase) {
  DenseMap<int, int> map;
  map[1] = 10;
  map[2] = 20;
  map[3] = 30;

  EXPECT_TRUE(map.erase(2));
  EXPECT_EQ(map.size(), 2u);
  EXPECT_FALSE(map.contains(2));

  EXPECT_FALSE(map.erase(100));  // Non-existent
  EXPECT_EQ(map.size(), 2u);
}

TEST_F(DenseMapTest, Clear) {
  DenseMap<int, int> map;
  for (int i = 0; i < 100; ++i) {
    map[i] = i;
  }
  EXPECT_EQ(map.size(), 100u);

  map.clear();
  EXPECT_TRUE(map.empty());
  EXPECT_EQ(map.size(), 0u);
}

TEST_F(DenseMapTest, StringRefKey) {
  DenseMap<StringRef, int> map;

  map["hello"] = 1;
  map["world"] = 2;

  EXPECT_EQ(map["hello"], 1);
  EXPECT_EQ(map["world"], 2);

  // Test with string literal
  StringRef key = "hello";
  EXPECT_EQ(map[key], 1);
}

//===----------------------------------------------------------------------===//
// DenseSet Tests
//===----------------------------------------------------------------------===//

class DenseSetTest : public ::testing::Test {
protected:
  void SetUp() override {}
};

TEST_F(DenseSetTest, InsertAndLookup) {
  DenseSet<int> set;

  auto result = set.insert(1);
  EXPECT_TRUE(result.second);

  result = set.insert(1);
  EXPECT_FALSE(result.second);  // Duplicate

  EXPECT_TRUE(set.contains(1));
  EXPECT_FALSE(set.contains(2));

  EXPECT_EQ(set.count(1), 1u);
  EXPECT_EQ(set.count(2), 0u);
}

TEST_F(DenseSetTest, Erase) {
  DenseSet<int> set;
  set.insert(1);
  set.insert(2);
  set.insert(3);

  EXPECT_TRUE(set.erase(2));
  EXPECT_EQ(set.size(), 2u);
  EXPECT_FALSE(set.contains(2));

  EXPECT_FALSE(set.erase(100));
}

TEST_F(DenseSetTest, Iteration) {
  DenseSet<int> set;
  for (int i = 0; i < 10; ++i) {
    set.insert(i);
  }

  int count = 0;
  for (int val : set) {
    EXPECT_TRUE(val >= 0 && val < 10);
    ++count;
  }
  EXPECT_EQ(count, 10);
}
