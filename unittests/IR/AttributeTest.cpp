//===- AttributeTest.cpp - Attribute System Unit Tests --------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Attribute.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/IR/Type.h"
#include "mini_mlir/IR/Types.h"

#include <sstream>
#include <string>

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// Test Fixture
//===----------------------------------------------------------------------===//

class AttributeTest : public ::testing::Test {
protected:
  void SetUp() override {
    context_ = std::make_unique<MLIRContext>();
  }

  void TearDown() override {
    context_.reset();
  }

  std::unique_ptr<MLIRContext> context_;
};

//===----------------------------------------------------------------------===//
// IntegerAttr Tests
//===----------------------------------------------------------------------===//

class IntegerAttrTest : public AttributeTest {};

TEST_F(IntegerAttrTest, BasicIntegerAttr) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr attr = IntegerAttr::get(context_.get(), i32, 42);

  EXPECT_TRUE(attr.isValid());
  EXPECT_EQ(attr.getValue(), 42);
  EXPECT_EQ(attr.getType(), i32);
}

TEST_F(IntegerAttrTest, NegativeValue) {
  IntegerType i64 = IntegerType::getI64(context_.get());
  IntegerAttr attr = IntegerAttr::get(context_.get(), i64, -100);

  EXPECT_EQ(attr.getValue(), -100);
}

TEST_F(IntegerAttrTest, TypeUniquing) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr a1 = IntegerAttr::get(context_.get(), i32, 42);
  IntegerAttr a2 = IntegerAttr::get(context_.get(), i32, 42);

  EXPECT_EQ(a1, a2);
  EXPECT_EQ(a1.getAsOpaquePointer(), a2.getAsOpaquePointer());
}

TEST_F(IntegerAttrTest, DifferentValuesNotEqual) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr a1 = IntegerAttr::get(context_.get(), i32, 42);
  IntegerAttr a2 = IntegerAttr::get(context_.get(), i32, 43);

  EXPECT_NE(a1, a2);
}

TEST_F(IntegerAttrTest, PrintIntegerAttr) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr attr = IntegerAttr::get(context_.get(), i32, 42);
  attr.print(oss);
  EXPECT_EQ(oss.str(), "42 : i32");
}

TEST_F(IntegerAttrTest, TypeCasting) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  Attribute attr = IntegerAttr::get(context_.get(), i32, 42);

  EXPECT_TRUE(attr.isa<IntegerAttr>());
  EXPECT_FALSE(attr.isa<FloatAttr>());

  IntegerAttr intAttr = attr.cast<IntegerAttr>();
  EXPECT_EQ(intAttr.getValue(), 42);
}

//===----------------------------------------------------------------------===//
// FloatAttr Tests
//===----------------------------------------------------------------------===//

class FloatAttrTest : public AttributeTest {};

TEST_F(FloatAttrTest, BasicFloatAttr) {
  FloatType f32 = FloatType::getF32(context_.get());
  FloatAttr attr = FloatAttr::get(context_.get(), f32, 3.14);

  EXPECT_TRUE(attr.isValid());
  EXPECT_DOUBLE_EQ(attr.getValue(), 3.14);
  EXPECT_EQ(attr.getType(), f32);
}

TEST_F(FloatAttrTest, TypeUniquing) {
  FloatType f64 = FloatType::getF64(context_.get());
  FloatAttr a1 = FloatAttr::get(context_.get(), f64, 2.718);
  FloatAttr a2 = FloatAttr::get(context_.get(), f64, 2.718);

  EXPECT_EQ(a1, a2);
  EXPECT_EQ(a1.getAsOpaquePointer(), a2.getAsOpaquePointer());
}

TEST_F(FloatAttrTest, PrintFloatAttr) {
  std::ostringstream oss;

  FloatType f32 = FloatType::getF32(context_.get());
  FloatAttr attr = FloatAttr::get(context_.get(), f32, 1.5);
  attr.print(oss);
  // Just check it contains the value
  EXPECT_TRUE(oss.str().find("1.5") != std::string::npos);
}

//===----------------------------------------------------------------------===//
// BoolAttr Tests
//===----------------------------------------------------------------------===//

class BoolAttrTest : public AttributeTest {};

TEST_F(BoolAttrTest, BasicBoolAttr) {
  BoolAttr trueAttr = BoolAttr::get(context_.get(), true);
  BoolAttr falseAttr = BoolAttr::get(context_.get(), false);

  EXPECT_TRUE(trueAttr.isValid());
  EXPECT_TRUE(trueAttr.getValue());
  EXPECT_FALSE(falseAttr.getValue());
}

TEST_F(BoolAttrTest, TypeUniquing) {
  BoolAttr t1 = BoolAttr::get(context_.get(), true);
  BoolAttr t2 = BoolAttr::get(context_.get(), true);
  BoolAttr f1 = BoolAttr::get(context_.get(), false);
  BoolAttr f2 = BoolAttr::get(context_.get(), false);

  EXPECT_EQ(t1, t2);
  EXPECT_EQ(t1.getAsOpaquePointer(), t2.getAsOpaquePointer());
  EXPECT_EQ(f1, f2);
  EXPECT_NE(t1, f1);
}

TEST_F(BoolAttrTest, PrintBoolAttr) {
  std::ostringstream oss1, oss2;

  BoolAttr trueAttr = BoolAttr::get(context_.get(), true);
  trueAttr.print(oss1);
  EXPECT_EQ(oss1.str(), "true");

  BoolAttr falseAttr = BoolAttr::get(context_.get(), false);
  falseAttr.print(oss2);
  EXPECT_EQ(oss2.str(), "false");
}

//===----------------------------------------------------------------------===//
// StringAttr Tests
//===----------------------------------------------------------------------===//

class StringAttrTest : public AttributeTest {};

TEST_F(StringAttrTest, BasicStringAttr) {
  StringAttr attr = StringAttr::get(context_.get(), "hello");

  EXPECT_TRUE(attr.isValid());
  EXPECT_EQ(attr.getValue(), "hello");
}

TEST_F(StringAttrTest, EmptyString) {
  StringAttr attr = StringAttr::get(context_.get(), "");

  EXPECT_TRUE(attr.isValid());
  EXPECT_EQ(attr.getValue(), "");
}

TEST_F(StringAttrTest, TypeUniquing) {
  StringAttr s1 = StringAttr::get(context_.get(), "test");
  StringAttr s2 = StringAttr::get(context_.get(), "test");

  EXPECT_EQ(s1, s2);
  EXPECT_EQ(s1.getAsOpaquePointer(), s2.getAsOpaquePointer());
}

TEST_F(StringAttrTest, DifferentStringsNotEqual) {
  StringAttr s1 = StringAttr::get(context_.get(), "foo");
  StringAttr s2 = StringAttr::get(context_.get(), "bar");

  EXPECT_NE(s1, s2);
}

TEST_F(StringAttrTest, PrintStringAttr) {
  std::ostringstream oss;

  StringAttr attr = StringAttr::get(context_.get(), "hello");
  attr.print(oss);
  EXPECT_EQ(oss.str(), "\"hello\"");
}

//===----------------------------------------------------------------------===//
// TypeAttr Tests
//===----------------------------------------------------------------------===//

class TypeAttrTest : public AttributeTest {};

TEST_F(TypeAttrTest, BasicTypeAttr) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  TypeAttr attr = TypeAttr::get(context_.get(), i32);

  EXPECT_TRUE(attr.isValid());
  EXPECT_EQ(attr.getValue(), i32);
}

TEST_F(TypeAttrTest, TypeUniquing) {
  FloatType f32 = FloatType::getF32(context_.get());
  TypeAttr t1 = TypeAttr::get(context_.get(), f32);
  TypeAttr t2 = TypeAttr::get(context_.get(), f32);

  EXPECT_EQ(t1, t2);
  EXPECT_EQ(t1.getAsOpaquePointer(), t2.getAsOpaquePointer());
}

TEST_F(TypeAttrTest, PrintTypeAttr) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  TypeAttr attr = TypeAttr::get(context_.get(), i32);
  attr.print(oss);
  EXPECT_EQ(oss.str(), "i32");
}

//===----------------------------------------------------------------------===//
// ArrayAttr Tests
//===----------------------------------------------------------------------===//

class ArrayAttrTest : public AttributeTest {};

TEST_F(ArrayAttrTest, BasicArrayAttr) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr a1 = IntegerAttr::get(context_.get(), i32, 1);
  IntegerAttr a2 = IntegerAttr::get(context_.get(), i32, 2);

  ArrayAttr arr = ArrayAttr::get(context_.get(), {a1, a2});

  EXPECT_TRUE(arr.isValid());
  EXPECT_EQ(arr.size(), 2u);
  EXPECT_EQ(arr.getValue(0), a1);
  EXPECT_EQ(arr.getValue(1), a2);
}

TEST_F(ArrayAttrTest, EmptyArray) {
  ArrayAttr arr = ArrayAttr::get(context_.get(), {});

  EXPECT_TRUE(arr.isValid());
  EXPECT_EQ(arr.size(), 0u);
  EXPECT_TRUE(arr.empty());
}

TEST_F(ArrayAttrTest, TypeUniquing) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr a1 = IntegerAttr::get(context_.get(), i32, 1);
  IntegerAttr a2 = IntegerAttr::get(context_.get(), i32, 2);

  ArrayAttr arr1 = ArrayAttr::get(context_.get(), {a1, a2});
  ArrayAttr arr2 = ArrayAttr::get(context_.get(), {a1, a2});

  EXPECT_EQ(arr1, arr2);
  EXPECT_EQ(arr1.getAsOpaquePointer(), arr2.getAsOpaquePointer());
}

TEST_F(ArrayAttrTest, PrintArrayAttr) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr a1 = IntegerAttr::get(context_.get(), i32, 1);
  IntegerAttr a2 = IntegerAttr::get(context_.get(), i32, 2);

  ArrayAttr arr = ArrayAttr::get(context_.get(), {a1, a2});
  arr.print(oss);
  EXPECT_EQ(oss.str(), "[1 : i32, 2 : i32]");
}

//===----------------------------------------------------------------------===//
// DictionaryAttr Tests
//===----------------------------------------------------------------------===//

class DictionaryAttrTest : public AttributeTest {};

TEST_F(DictionaryAttrTest, BasicDictionaryAttr) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr value = IntegerAttr::get(context_.get(), i32, 42);
  StringAttr nameAttr = StringAttr::get(context_.get(), "test");

  NamedAttribute attr("key", value);
  DictionaryAttr dict = DictionaryAttr::get(context_.get(), {attr});

  EXPECT_TRUE(dict.isValid());
  EXPECT_EQ(dict.size(), 1u);
  EXPECT_TRUE(dict.contains("key"));
  EXPECT_EQ(dict.get("key"), value);
}

TEST_F(DictionaryAttrTest, EmptyDictionary) {
  DictionaryAttr dict = DictionaryAttr::get(context_.get(), {});

  EXPECT_TRUE(dict.isValid());
  EXPECT_EQ(dict.size(), 0u);
  EXPECT_TRUE(dict.empty());
}

TEST_F(DictionaryAttrTest, MultipleAttributes) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr i1 = IntegerAttr::get(context_.get(), i32, 1);
  IntegerAttr i2 = IntegerAttr::get(context_.get(), i32, 2);
  StringAttr s1 = StringAttr::get(context_.get(), "hello");

  DictionaryAttr dict = DictionaryAttr::get(context_.get(), {
    NamedAttribute("a", i1),
    NamedAttribute("b", i2),
    NamedAttribute("c", s1)
  });

  EXPECT_EQ(dict.size(), 3u);
  EXPECT_EQ(dict.get("a"), i1);
  EXPECT_EQ(dict.get("b"), i2);
  EXPECT_EQ(dict.get("c"), s1);
}

TEST_F(DictionaryAttrTest, MissingKey) {
  DictionaryAttr dict = DictionaryAttr::get(context_.get(), {});
  Attribute result = dict.get("nonexistent");

  EXPECT_FALSE(result.isValid());
}

TEST_F(DictionaryAttrTest, PrintDictionaryAttr) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr value = IntegerAttr::get(context_.get(), i32, 42);

  DictionaryAttr dict = DictionaryAttr::get(context_.get(), {
    NamedAttribute("answer", value)
  });
  dict.print(oss);
  EXPECT_EQ(oss.str(), "{answer = 42 : i32}");
}

//===----------------------------------------------------------------------===//
// SymbolRefAttr Tests
//===----------------------------------------------------------------------===//

class SymbolRefAttrTest : public AttributeTest {};

TEST_F(SymbolRefAttrTest, BasicSymbolRef) {
  SymbolRefAttr attr = SymbolRefAttr::get(context_.get(), "my_function");

  EXPECT_TRUE(attr.isValid());
  EXPECT_EQ(attr.getSymbol(), "my_function");
}

TEST_F(SymbolRefAttrTest, TypeUniquing) {
  SymbolRefAttr s1 = SymbolRefAttr::get(context_.get(), "func");
  SymbolRefAttr s2 = SymbolRefAttr::get(context_.get(), "func");

  EXPECT_EQ(s1, s2);
  EXPECT_EQ(s1.getAsOpaquePointer(), s2.getAsOpaquePointer());
}

TEST_F(SymbolRefAttrTest, PrintSymbolRef) {
  std::ostringstream oss;

  SymbolRefAttr attr = SymbolRefAttr::get(context_.get(), "main");
  attr.print(oss);
  EXPECT_EQ(oss.str(), "@main");
}

//===----------------------------------------------------------------------===//
// Attribute Utilities Tests
//===----------------------------------------------------------------------===//

class AttributeUtilitiesTest : public AttributeTest {};

TEST_F(AttributeUtilitiesTest, IsPrimitiveAttribute) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr intAttr = IntegerAttr::get(context_.get(), i32, 42);
  FloatType f32 = FloatType::getF32(context_.get());
  FloatAttr floatAttr = FloatAttr::get(context_.get(), f32, 1.0);
  BoolAttr boolAttr = BoolAttr::get(context_.get(), true);
  StringAttr strAttr = StringAttr::get(context_.get(), "test");

  ArrayAttr arrayAttr = ArrayAttr::get(context_.get(), {intAttr});

  EXPECT_TRUE(detail::isPrimitiveAttribute(intAttr));
  EXPECT_TRUE(detail::isPrimitiveAttribute(floatAttr));
  EXPECT_TRUE(detail::isPrimitiveAttribute(boolAttr));
  EXPECT_TRUE(detail::isPrimitiveAttribute(strAttr));
  EXPECT_FALSE(detail::isPrimitiveAttribute(arrayAttr));
}

TEST_F(AttributeUtilitiesTest, IsaMultiple) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr intAttr = IntegerAttr::get(context_.get(), i32, 42);
  FloatType f32 = FloatType::getF32(context_.get());
  FloatAttr floatAttr = FloatAttr::get(context_.get(), f32, 1.0);

  Attribute attr = intAttr;

  EXPECT_TRUE((attr.isa<IntegerAttr, FloatAttr>()));
  EXPECT_TRUE((attr.isa<IntegerAttr, BoolAttr>()));
  EXPECT_FALSE((attr.isa<FloatAttr, BoolAttr>()));
}

TEST_F(AttributeUtilitiesTest, AttributeComparison) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr a1 = IntegerAttr::get(context_.get(), i32, 42);
  IntegerAttr a2 = IntegerAttr::get(context_.get(), i32, 42);
  IntegerAttr a3 = IntegerAttr::get(context_.get(), i32, 43);

  EXPECT_EQ(a1, a2);
  EXPECT_NE(a1, a3);
}
