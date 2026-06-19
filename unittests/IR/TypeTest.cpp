//===- TypeTest.cpp - Type System Unit Tests ------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Type.h"
#include "mini_mlir/IR/Types.h"

#include <sstream>
#include <string>

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// Context Tests
//===----------------------------------------------------------------------===//

class ContextTest : public ::testing::Test {
protected:
  void SetUp() override {
    context_ = std::make_unique<MLIRContext>();
  }

  void TearDown() override {
    context_.reset();
  }

  std::unique_ptr<MLIRContext> context_;
};

TEST_F(ContextTest, CreateContext) {
  ASSERT_NE(context_, nullptr);
}

//===----------------------------------------------------------------------===//
// IntegerType Tests
//===----------------------------------------------------------------------===//

class IntegerTypeTest : public ContextTest {};

TEST_F(IntegerTypeTest, BasicIntegerType) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  EXPECT_TRUE(i32.isValid());
  EXPECT_EQ(i32.getWidth(), 32u);
  EXPECT_TRUE(i32.isSignless());
}

TEST_F(IntegerTypeTest, SignedIntegerType) {
  IntegerType si32 = IntegerType::getSigned(context_.get(), 32);
  EXPECT_EQ(si32.getWidth(), 32u);
  EXPECT_TRUE(si32.isSigned());
  EXPECT_FALSE(si32.isUnsigned());
  EXPECT_FALSE(si32.isSignless());
}

TEST_F(IntegerTypeTest, UnsignedIntegerType) {
  IntegerType ui32 = IntegerType::getUnsigned(context_.get(), 32);
  EXPECT_EQ(ui32.getWidth(), 32u);
  EXPECT_TRUE(ui32.isUnsigned());
  EXPECT_FALSE(ui32.isSigned());
  EXPECT_FALSE(ui32.isSignless());
}

TEST_F(IntegerTypeTest, TypeUniquing) {
  IntegerType i32a = IntegerType::getI32(context_.get());
  IntegerType i32b = IntegerType::getI32(context_.get());
  EXPECT_EQ(i32a, i32b);
  EXPECT_EQ(i32a.getAsOpaquePointer(), i32b.getAsOpaquePointer());
}

TEST_F(IntegerTypeTest, DifferentWidths) {
  IntegerType i1 = IntegerType::getI1(context_.get());
  IntegerType i8 = IntegerType::getI8(context_.get());
  IntegerType i16 = IntegerType::getI16(context_.get());
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerType i64 = IntegerType::getI64(context_.get());

  EXPECT_EQ(i1.getWidth(), 1u);
  EXPECT_EQ(i8.getWidth(), 8u);
  EXPECT_EQ(i16.getWidth(), 16u);
  EXPECT_EQ(i32.getWidth(), 32u);
  EXPECT_EQ(i64.getWidth(), 64u);

  EXPECT_NE(i1, i8);
  EXPECT_NE(i8, i16);
  EXPECT_NE(i16, i32);
  EXPECT_NE(i32, i64);
}

TEST_F(IntegerTypeTest, PrintIntegerType) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  oss.str("");
  i32.print(oss);
  EXPECT_EQ(oss.str(), "i32");

  IntegerType si16 = IntegerType::getSigned(context_.get(), 16);
  oss.str("");
  si16.print(oss);
  EXPECT_EQ(oss.str(), "si16");

  IntegerType ui8 = IntegerType::getUnsigned(context_.get(), 8);
  oss.str("");
  ui8.print(oss);
  EXPECT_EQ(oss.str(), "ui8");
}

TEST_F(IntegerTypeTest, TypeCasting) {
  Type type = IntegerType::getI32(context_.get());

  EXPECT_TRUE(type.isa<IntegerType>());
  EXPECT_FALSE(type.isa<FloatType>());

  IntegerType intType = type.cast<IntegerType>();
  EXPECT_EQ(intType.getWidth(), 32u);

  FloatType floatType = type.dyn_cast<FloatType>();
  EXPECT_FALSE(floatType.isValid());
}

//===----------------------------------------------------------------------===//
// FloatType Tests
//===----------------------------------------------------------------------===//

class FloatTypeTest : public ContextTest {};

TEST_F(FloatTypeTest, BasicFloatTypes) {
  FloatType f16 = FloatType::getF16(context_.get());
  FloatType f32 = FloatType::getF32(context_.get());
  FloatType f64 = FloatType::getF64(context_.get());
  FloatType bf16 = FloatType::getBF16(context_.get());

  EXPECT_EQ(f16.getWidth(), 16u);
  EXPECT_EQ(f32.getWidth(), 32u);
  EXPECT_EQ(f64.getWidth(), 64u);
  EXPECT_EQ(bf16.getWidth(), 16u);

  EXPECT_TRUE(f16.isIEEE());
  EXPECT_TRUE(f32.isIEEE());
  EXPECT_TRUE(f64.isIEEE());
  EXPECT_FALSE(bf16.isIEEE());
}

TEST_F(FloatTypeTest, TypeUniquing) {
  FloatType f32a = FloatType::getF32(context_.get());
  FloatType f32b = FloatType::getF32(context_.get());
  EXPECT_EQ(f32a, f32b);
  EXPECT_EQ(f32a.getAsOpaquePointer(), f32b.getAsOpaquePointer());
}

TEST_F(FloatTypeTest, PrintFloatType) {
  std::ostringstream oss;

  FloatType f16 = FloatType::getF16(context_.get());
  oss.str("");
  f16.print(oss);
  EXPECT_EQ(oss.str(), "f16");

  FloatType f32 = FloatType::getF32(context_.get());
  oss.str("");
  f32.print(oss);
  EXPECT_EQ(oss.str(), "f32");

  FloatType f64 = FloatType::getF64(context_.get());
  oss.str("");
  f64.print(oss);
  EXPECT_EQ(oss.str(), "f64");

  FloatType bf16 = FloatType::getBF16(context_.get());
  oss.str("");
  bf16.print(oss);
  EXPECT_EQ(oss.str(), "bf16");
}

//===----------------------------------------------------------------------===//
// IndexType Tests
//===----------------------------------------------------------------------===//

class IndexTypeTest : public ContextTest {};

TEST_F(IndexTypeTest, BasicIndexType) {
  IndexType index = IndexType::get(context_.get());
  EXPECT_TRUE(index.isValid());
}

TEST_F(IndexTypeTest, TypeUniquing) {
  IndexType index1 = IndexType::get(context_.get());
  IndexType index2 = IndexType::get(context_.get());
  EXPECT_EQ(index1, index2);
  EXPECT_EQ(index1.getAsOpaquePointer(), index2.getAsOpaquePointer());
}

TEST_F(IndexTypeTest, PrintIndexType) {
  std::ostringstream oss;
  IndexType index = IndexType::get(context_.get());
  index.print(oss);
  EXPECT_EQ(oss.str(), "index");
}

//===----------------------------------------------------------------------===//
// NoneType Tests
//===----------------------------------------------------------------------===//

class NoneTypeTest : public ContextTest {};

TEST_F(NoneTypeTest, BasicNoneType) {
  NoneType none = NoneType::get(context_.get());
  EXPECT_TRUE(none.isValid());
}

TEST_F(NoneTypeTest, TypeUniquing) {
  NoneType none1 = NoneType::get(context_.get());
  NoneType none2 = NoneType::get(context_.get());
  EXPECT_EQ(none1, none2);
  EXPECT_EQ(none1.getAsOpaquePointer(), none2.getAsOpaquePointer());
}

TEST_F(NoneTypeTest, PrintNoneType) {
  std::ostringstream oss;
  NoneType none = NoneType::get(context_.get());
  none.print(oss);
  EXPECT_EQ(oss.str(), "none");
}

//===----------------------------------------------------------------------===//
// FunctionType Tests
//===----------------------------------------------------------------------===//

class FunctionTypeTest : public ContextTest {};

TEST_F(FunctionTypeTest, BasicFunctionType) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  FloatType f64 = FloatType::getF64(context_.get());

  FunctionType fn = FunctionType::get(context_.get(), {i32, i32}, {f64});

  EXPECT_EQ(fn.getNumInputs(), 2u);
  EXPECT_EQ(fn.getNumResults(), 1u);
  EXPECT_EQ(fn.getInput(0), i32);
  EXPECT_EQ(fn.getInput(1), i32);
  EXPECT_EQ(fn.getResult(0), f64);
}

TEST_F(FunctionTypeTest, VoidFunction) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  FunctionType fn = FunctionType::get(context_.get(), {i32}, {});

  EXPECT_EQ(fn.getNumInputs(), 1u);
  EXPECT_EQ(fn.getNumResults(), 0u);
}

TEST_F(FunctionTypeTest, TypeUniquing) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  FunctionType fn1 = FunctionType::get(context_.get(), {i32}, {i32});
  FunctionType fn2 = FunctionType::get(context_.get(), {i32}, {i32});

  EXPECT_EQ(fn1, fn2);
  EXPECT_EQ(fn1.getAsOpaquePointer(), fn2.getAsOpaquePointer());
}

TEST_F(FunctionTypeTest, PrintFunctionType) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  FloatType f64 = FloatType::getF64(context_.get());

  FunctionType fn = FunctionType::get(context_.get(), {i32, f64}, {i32});
  fn.print(oss);
  EXPECT_EQ(oss.str(), "(i32, f64) -> (i32)");
}

TEST_F(FunctionTypeTest, PrintVoidFunction) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  FunctionType fn = FunctionType::get(context_.get(), {i32}, {});
  fn.print(oss);
  EXPECT_EQ(oss.str(), "(i32) -> ()");
}

//===----------------------------------------------------------------------===//
// TupleType Tests
//===----------------------------------------------------------------------===//

class TupleTypeTest : public ContextTest {};

TEST_F(TupleTypeTest, BasicTupleType) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  FloatType f64 = FloatType::getF64(context_.get());

  TupleType tuple = TupleType::get(context_.get(), {i32, f64});

  EXPECT_EQ(tuple.size(), 2u);
  EXPECT_EQ(tuple.getElementType(0), i32);
  EXPECT_EQ(tuple.getElementType(1), f64);
}

TEST_F(TupleTypeTest, EmptyTuple) {
  TupleType tuple = TupleType::get(context_.get(), {});
  EXPECT_EQ(tuple.size(), 0u);
  EXPECT_TRUE(tuple.empty());
}

TEST_F(TupleTypeTest, TypeUniquing) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  TupleType t1 = TupleType::get(context_.get(), {i32, i32});
  TupleType t2 = TupleType::get(context_.get(), {i32, i32});

  EXPECT_EQ(t1, t2);
  EXPECT_EQ(t1.getAsOpaquePointer(), t2.getAsOpaquePointer());
}

TEST_F(TupleTypeTest, PrintTupleType) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  FloatType f64 = FloatType::getF64(context_.get());

  TupleType tuple = TupleType::get(context_.get(), {i32, f64});
  tuple.print(oss);
  EXPECT_EQ(oss.str(), "tuple<i32, f64>");
}

//===----------------------------------------------------------------------===//
// VectorType Tests
//===----------------------------------------------------------------------===//

class VectorTypeTest : public ContextTest {};

TEST_F(VectorTypeTest, BasicVectorType) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  VectorType vec = VectorType::get(context_.get(), {4, 8}, i32);

  EXPECT_EQ(vec.getRank(), 2u);
  EXPECT_EQ(vec.getShape().size(), 2u);
  EXPECT_EQ(vec.getShape()[0], 4);
  EXPECT_EQ(vec.getShape()[1], 8);
  EXPECT_EQ(vec.getElementType(), i32);
  EXPECT_EQ(vec.getNumElements(), 32);
  EXPECT_TRUE(vec.hasStaticShape());
}

TEST_F(VectorTypeTest, TypeUniquing) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  VectorType v1 = VectorType::get(context_.get(), {4, 8}, i32);
  VectorType v2 = VectorType::get(context_.get(), {4, 8}, i32);

  EXPECT_EQ(v1, v2);
  EXPECT_EQ(v1.getAsOpaquePointer(), v2.getAsOpaquePointer());
}

TEST_F(VectorTypeTest, PrintVectorType) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  VectorType vec = VectorType::get(context_.get(), {4, 8}, i32);
  vec.print(oss);
  EXPECT_EQ(oss.str(), "vector<4x8xi32>");
}

//===----------------------------------------------------------------------===//
// RankedTensorType Tests
//===----------------------------------------------------------------------===//

class RankedTensorTypeTest : public ContextTest {};

TEST_F(RankedTensorTypeTest, BasicTensorType) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  RankedTensorType tensor = RankedTensorType::get(context_.get(), {2, 3}, i32);

  EXPECT_EQ(tensor.getRank(), 2u);
  EXPECT_EQ(tensor.getShape().size(), 2u);
  EXPECT_EQ(tensor.getShape()[0], 2);
  EXPECT_EQ(tensor.getShape()[1], 3);
  EXPECT_EQ(tensor.getElementType(), i32);
  EXPECT_TRUE(tensor.hasStaticShape());
  EXPECT_EQ(tensor.getNumElements(), 6);
}

TEST_F(RankedTensorTypeTest, DynamicShape) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  RankedTensorType tensor = RankedTensorType::get(
      context_.get(), {2, RankedTensorType::kDynamicDimension, 4}, i32);

  EXPECT_EQ(tensor.getRank(), 3u);
  EXPECT_FALSE(tensor.hasStaticShape());
  EXPECT_TRUE(tensor.isDynamicDim(1));
  EXPECT_FALSE(tensor.isDynamicDim(0));
  EXPECT_EQ(tensor.getNumElements(), -1);
}

TEST_F(RankedTensorTypeTest, TypeUniquing) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  RankedTensorType t1 = RankedTensorType::get(context_.get(), {2, 3}, i32);
  RankedTensorType t2 = RankedTensorType::get(context_.get(), {2, 3}, i32);

  EXPECT_EQ(t1, t2);
  EXPECT_EQ(t1.getAsOpaquePointer(), t2.getAsOpaquePointer());
}

TEST_F(RankedTensorTypeTest, PrintTensorType) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  RankedTensorType tensor = RankedTensorType::get(context_.get(), {2, 3}, i32);
  tensor.print(oss);
  EXPECT_EQ(oss.str(), "tensor<2x3xi32>");
}

TEST_F(RankedTensorTypeTest, PrintDynamicTensor) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  RankedTensorType tensor = RankedTensorType::get(
      context_.get(), {RankedTensorType::kDynamicDimension, 3}, i32);
  tensor.print(oss);
  EXPECT_EQ(oss.str(), "tensor<?x3xi32>");
}

//===----------------------------------------------------------------------===//
// UnrankedTensorType Tests
//===----------------------------------------------------------------------===//

class UnrankedTensorTypeTest : public ContextTest {};

TEST_F(UnrankedTensorTypeTest, BasicUnrankedTensor) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  UnrankedTensorType tensor = UnrankedTensorType::get(context_.get(), i32);

  EXPECT_EQ(tensor.getElementType(), i32);
}

TEST_F(UnrankedTensorTypeTest, TypeUniquing) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  UnrankedTensorType t1 = UnrankedTensorType::get(context_.get(), i32);
  UnrankedTensorType t2 = UnrankedTensorType::get(context_.get(), i32);

  EXPECT_EQ(t1, t2);
  EXPECT_EQ(t1.getAsOpaquePointer(), t2.getAsOpaquePointer());
}

TEST_F(UnrankedTensorTypeTest, PrintUnrankedTensor) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  UnrankedTensorType tensor = UnrankedTensorType::get(context_.get(), i32);
  tensor.print(oss);
  EXPECT_EQ(oss.str(), "tensor<*xi32>");
}

//===----------------------------------------------------------------------===//
// MemRefType Tests
//===----------------------------------------------------------------------===//

class MemRefTypeTest : public ContextTest {};

TEST_F(MemRefTypeTest, BasicMemRefType) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  MemRefType memref = MemRefType::get(context_.get(), {10, 20}, i32);

  EXPECT_EQ(memref.getRank(), 2u);
  EXPECT_EQ(memref.getShape().size(), 2u);
  EXPECT_EQ(memref.getShape()[0], 10);
  EXPECT_EQ(memref.getShape()[1], 20);
  EXPECT_EQ(memref.getElementType(), i32);
  EXPECT_TRUE(memref.hasStaticShape());
}

TEST_F(MemRefTypeTest, TypeUniquing) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  MemRefType m1 = MemRefType::get(context_.get(), {10, 20}, i32);
  MemRefType m2 = MemRefType::get(context_.get(), {10, 20}, i32);

  EXPECT_EQ(m1, m2);
  EXPECT_EQ(m1.getAsOpaquePointer(), m2.getAsOpaquePointer());
}

TEST_F(MemRefTypeTest, PrintMemRefType) {
  std::ostringstream oss;

  IntegerType i32 = IntegerType::getI32(context_.get());
  MemRefType memref = MemRefType::get(context_.get(), {10, 20}, i32);
  memref.print(oss);
  EXPECT_EQ(oss.str(), "memref<10x20xi32>");
}

//===----------------------------------------------------------------------===//
// Type Utilities Tests
//===----------------------------------------------------------------------===//

class TypeUtilitiesTest : public ContextTest {};

TEST_F(TypeUtilitiesTest, IsStandardType) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  FloatType f32 = FloatType::getF32(context_.get());
  IndexType index = IndexType::get(context_.get());
  FunctionType fn = FunctionType::get(context_.get(), {i32}, {f32});

  EXPECT_TRUE(detail::isStandardType(i32));
  EXPECT_TRUE(detail::isStandardType(f32));
  EXPECT_TRUE(detail::isStandardType(index));
  EXPECT_FALSE(detail::isStandardType(fn));
}

TEST_F(TypeUtilitiesTest, GetBitWidth) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  FloatType f64 = FloatType::getF64(context_.get());
  IndexType index = IndexType::get(context_.get());

  auto i32Width = detail::getBitWidth(i32);
  auto f64Width = detail::getBitWidth(f64);
  auto indexWidth = detail::getBitWidth(index);

  EXPECT_TRUE(i32Width.has_value());
  EXPECT_EQ(*i32Width, 32u);

  EXPECT_TRUE(f64Width.has_value());
  EXPECT_EQ(*f64Width, 64u);

  EXPECT_FALSE(indexWidth.has_value());
}

TEST_F(TypeUtilitiesTest, TypeComparison) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerType i64 = IntegerType::getI64(context_.get());
  FloatType f32 = FloatType::getF32(context_.get());

  EXPECT_EQ(i32, i32);
  EXPECT_NE(i32, i64);
  EXPECT_NE(i32, f32);
  EXPECT_LT(i32, i64);  // Based on pointer comparison
}

TEST_F(TypeUtilitiesTest, IsaMultiple) {
  Type i32 = IntegerType::getI32(context_.get());
  Type f32 = FloatType::getF32(context_.get());
  Type index = IndexType::get(context_.get());

  EXPECT_TRUE((i32.isa<IntegerType, FloatType>()));
  EXPECT_TRUE((i32.isa<IntegerType, IndexType>()));
  EXPECT_FALSE((i32.isa<FloatType, IndexType>()));

  EXPECT_TRUE((f32.isa<IntegerType, FloatType>()));
  EXPECT_TRUE((index.isa<IntegerType, IndexType>()));
  EXPECT_FALSE((index.isa<IntegerType, FloatType>()));
}
