//===- OpBuilderTest.cpp - OpBuilder Unit Tests ----------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file contains unit tests for the OpBuilder class.
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/IR/OpBuilder.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Module.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/Dialect/Arith/ArithDialect.h"

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// Test Fixtures
//===----------------------------------------------------------------------===//

class OpBuilderTest : public ::testing::Test {
protected:
  void SetUp() override {
    ctx_ = std::make_unique<MLIRContext>();
    ctx_->loadDialect<ArithDialect>();
  }

  void TearDown() override {
    ctx_.reset();
  }

  std::unique_ptr<MLIRContext> ctx_;
};

//===----------------------------------------------------------------------===//
// Basic Construction Tests
//===----------------------------------------------------------------------===//

TEST_F(OpBuilderTest, CreateWithContext) {
  OpBuilder builder(ctx_.get());
  EXPECT_EQ(builder.getContext(), ctx_.get());
}

TEST_F(OpBuilderTest, CreateWithBlock) {
  Block block;
  OpBuilder builder(ctx_.get(), &block);
  EXPECT_EQ(builder.getContext(), ctx_.get());
  EXPECT_EQ(builder.getBlock(), &block);
}

TEST_F(OpBuilderTest, CreateWithModule) {
  Module module(ctx_.get());
  Block* entry = module.getEntryBlock();
  OpBuilder builder(ctx_.get(), entry);
  EXPECT_EQ(builder.getContext(), ctx_.get());
}

//===----------------------------------------------------------------------===//
// Insertion Point Tests
//===----------------------------------------------------------------------===//

TEST_F(OpBuilderTest, SetInsertionPointToStart) {
  Block block;
  OpBuilder builder(ctx_.get());

  builder.setInsertionPointToStart(&block);
  EXPECT_EQ(builder.getBlock(), &block);

  InsertPoint ip = builder.getInsertionPoint();
  EXPECT_TRUE(ip.isAtBeginning());
}

TEST_F(OpBuilderTest, SetInsertionPointToEnd) {
  Block block;
  OpBuilder builder(ctx_.get());

  builder.setInsertionPointToEnd(&block);
  EXPECT_EQ(builder.getBlock(), &block);
}

TEST_F(OpBuilderTest, ClearInsertionPoint) {
  Block block;
  OpBuilder builder(ctx_.get(), &block);

  builder.clearInsertionPoint();
  EXPECT_FALSE(builder.getInsertionPoint().isValid());
}

TEST_F(OpBuilderTest, InsertionGuard) {
  Block block1, block2;
  OpBuilder builder(ctx_.get());
  builder.setInsertionPointToEnd(&block1);

  {
    InsertionGuard guard(builder);
    builder.setInsertionPointToEnd(&block2);
    EXPECT_EQ(builder.getBlock(), &block2);
  }

  EXPECT_EQ(builder.getBlock(), &block1);
}

//===----------------------------------------------------------------------===//
// Type Creation Tests
//===----------------------------------------------------------------------===//

TEST_F(OpBuilderTest, GetIntegerTypes) {
  OpBuilder builder(ctx_.get());

  auto i1 = builder.getI1Type();
  EXPECT_TRUE(i1.isValid());
  EXPECT_EQ(i1.getWidth(), 1u);

  auto i8 = builder.getI8Type();
  EXPECT_EQ(i8.getWidth(), 8u);

  auto i16 = builder.getI16Type();
  EXPECT_EQ(i16.getWidth(), 16u);

  auto i32 = builder.getI32Type();
  EXPECT_EQ(i32.getWidth(), 32u);

  auto i64 = builder.getI64Type();
  EXPECT_EQ(i64.getWidth(), 64u);
}

TEST_F(OpBuilderTest, GetFloatTypes) {
  OpBuilder builder(ctx_.get());

  auto f16 = builder.getF16Type();
  EXPECT_TRUE(f16.isValid());

  auto f32 = builder.getF32Type();
  EXPECT_TRUE(f32.isValid());

  auto f64 = builder.getF64Type();
  EXPECT_TRUE(f64.isValid());
}

TEST_F(OpBuilderTest, GetIndexType) {
  OpBuilder builder(ctx_.get());
  auto index = builder.getIndexType();
  EXPECT_TRUE(index.isValid());
}

TEST_F(OpBuilderTest, GetNoneType) {
  OpBuilder builder(ctx_.get());
  auto none = builder.getNoneType();
  EXPECT_TRUE(none.isValid());
}

TEST_F(OpBuilderTest, GetFunctionType) {
  OpBuilder builder(ctx_.get());

  auto i32 = builder.getI32Type();
  auto f32 = builder.getF32Type();

  auto fnType = builder.getFunctionType({i32, f32}, {i32});
  EXPECT_TRUE(fnType.isValid());
  EXPECT_EQ(fnType.getNumInputs(), 2u);
  EXPECT_EQ(fnType.getNumResults(), 1u);
}

TEST_F(OpBuilderTest, GetTupleType) {
  OpBuilder builder(ctx_.get());

  auto i32 = builder.getI32Type();
  auto f32 = builder.getF32Type();

  auto tupleType = builder.getTupleType({i32, f32});
  EXPECT_TRUE(tupleType.isValid());
  EXPECT_EQ(tupleType.size(), 2u);
}

//===----------------------------------------------------------------------===//
// Attribute Creation Tests
//===----------------------------------------------------------------------===//

TEST_F(OpBuilderTest, GetBoolAttr) {
  OpBuilder builder(ctx_.get());

  auto trueAttr = builder.getBoolAttr(true);
  EXPECT_TRUE(trueAttr.isValid());
  EXPECT_TRUE(trueAttr.getValue());

  auto falseAttr = builder.getBoolAttr(false);
  EXPECT_TRUE(falseAttr.isValid());
  EXPECT_FALSE(falseAttr.getValue());
}

TEST_F(OpBuilderTest, GetIntegerAttr) {
  OpBuilder builder(ctx_.get());

  auto i32 = builder.getI32Type();
  auto attr = builder.getIntegerAttr(i32, 42);
  EXPECT_TRUE(attr.isValid());
  EXPECT_EQ(attr.getValue(), 42);
}

TEST_F(OpBuilderTest, GetFloatAttr) {
  OpBuilder builder(ctx_.get());

  auto f32 = builder.getF32Type();
  auto attr = builder.getFloatAttr(f32, 3.14);
  EXPECT_TRUE(attr.isValid());
}

TEST_F(OpBuilderTest, GetStringAttr) {
  OpBuilder builder(ctx_.get());

  auto attr = builder.getStringAttr("hello");
  EXPECT_TRUE(attr.isValid());
  EXPECT_EQ(attr.getValue(), "hello");
}

TEST_F(OpBuilderTest, GetTypeAttr) {
  OpBuilder builder(ctx_.get());

  auto i32 = builder.getI32Type();
  auto attr = builder.getTypeAttr(i32);
  EXPECT_TRUE(attr.isValid());
  EXPECT_TRUE(attr.getValue() == i32);
}

TEST_F(OpBuilderTest, GetNamedAttr) {
  OpBuilder builder(ctx_.get());

  auto i32 = builder.getI32Type();
  auto intAttr = builder.getIntegerAttr(i32, 42);
  auto namedAttr = builder.getNamedAttr("value", intAttr);

  EXPECT_EQ(namedAttr.getName(), "value");
  EXPECT_EQ(namedAttr.getValue(), intAttr);
}

//===----------------------------------------------------------------------===//
// Operation Creation Tests
//===----------------------------------------------------------------------===//

TEST_F(OpBuilderTest, CreateSimpleOperation) {
  Block block;
  OpBuilder builder(ctx_.get());
  builder.setInsertionPointToEnd(&block);

  Type i32 = builder.getI32Type();
  Operation* op = builder.create("test.op", {}, {i32});

  EXPECT_NE(op, nullptr);
  EXPECT_EQ(op->getName(), "test.op");
  EXPECT_EQ(op->getNumResults(), 1u);
  EXPECT_EQ(block.getNumOperations(), 1u);
}

TEST_F(OpBuilderTest, CreateOperationWithOperands) {
  Block block;
  OpBuilder builder(ctx_.get());
  builder.setInsertionPointToEnd(&block);

  Type i32 = builder.getI32Type();

  // Create first operation
  Operation* constOp = builder.create("test.const", {}, {i32});
  EXPECT_EQ(block.getNumOperations(), 1u);

  // Create second operation with operand from first
  Value operand = constOp->getResult(0);
  Operation* useOp = builder.create("test.use", {operand}, {i32});
  EXPECT_EQ(block.getNumOperations(), 2u);
  EXPECT_EQ(useOp->getNumOperands(), 1u);
}

TEST_F(OpBuilderTest, CreateOperationWithAttributes) {
  Block block;
  OpBuilder builder(ctx_.get());
  builder.setInsertionPointToEnd(&block);

  Type i32 = builder.getI32Type();
  auto valueAttr = builder.getIntegerAttr(i32, 42);
  auto namedAttr = builder.getNamedAttr("value", valueAttr);

  Operation* op = builder.create("test.const", {}, {i32}, {namedAttr});
  EXPECT_NE(op, nullptr);
  EXPECT_TRUE(op->hasAttribute("value"));
}

TEST_F(OpBuilderTest, InsertAtStart) {
  Block block;
  OpBuilder builder(ctx_.get());

  // Insert first operation at end
  builder.setInsertionPointToEnd(&block);
  Type i32 = builder.getI32Type();
  Operation* op1 = builder.create("test.op1", {}, {i32});

  // Insert second operation at start
  builder.setInsertionPointToStart(&block);
  Operation* op2 = builder.create("test.op2", {}, {i32});

  // op2 should be first
  EXPECT_EQ(block.front(), op2);
}

//===----------------------------------------------------------------------===//
// Block Creation Tests
//===----------------------------------------------------------------------===//

TEST_F(OpBuilderTest, CreateBlock) {
  Region region;
  OpBuilder builder(ctx_.get());

  Type i32 = builder.getI32Type();
  Block* block = builder.createBlock(&region, {i32, i32});

  EXPECT_NE(block, nullptr);
  EXPECT_EQ(region.getNumBlocks(), 1u);
  EXPECT_EQ(block->getNumArguments(), 2u);
}

//===----------------------------------------------------------------------===//
// Listener Tests
//===----------------------------------------------------------------------===//

TEST_F(OpBuilderTest, ListenerCalled) {
  Block block;
  OpBuilder builder(ctx_.get());
  builder.setInsertionPointToEnd(&block);

  Operation* createdOp = nullptr;
  builder.addListener([&createdOp](Operation* op) {
    createdOp = op;
  });

  Type i32 = builder.getI32Type();
  Operation* op = builder.create("test.op", {}, {i32});

  EXPECT_EQ(createdOp, op);
}

TEST_F(OpBuilderTest, MultipleListeners) {
  Block block;
  OpBuilder builder(ctx_.get());
  builder.setInsertionPointToEnd(&block);

  int callCount = 0;
  builder.addListener([&callCount](Operation*) { ++callCount; });
  builder.addListener([&callCount](Operation*) { ++callCount; });

  Type i32 = builder.getI32Type();
  builder.create("test.op", {}, {i32});

  EXPECT_EQ(callCount, 2);
}

TEST_F(OpBuilderTest, ClearListeners) {
  Block block;
  OpBuilder builder(ctx_.get());
  builder.setInsertionPointToEnd(&block);

  int callCount = 0;
  builder.addListener([&callCount](Operation*) { ++callCount; });
  builder.clearListeners();

  Type i32 = builder.getI32Type();
  builder.create("test.op", {}, {i32});

  EXPECT_EQ(callCount, 0);
}
