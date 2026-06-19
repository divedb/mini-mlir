//===- IRTest.cpp - SSA IR Unit Tests -------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Value.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Module.h"

#include <sstream>
#include <string>

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// Test Fixture
//===----------------------------------------------------------------------===//

class IRTest : public ::testing::Test {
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
// Block Tests
//===----------------------------------------------------------------------===//

class BlockTest : public IRTest {};

TEST_F(BlockTest, EmptyBlock) {
  Block block;
  EXPECT_EQ(block.getNumOperations(), 0u);
  EXPECT_EQ(block.getNumArguments(), 0u);
  EXPECT_TRUE(block.empty());
  EXPECT_EQ(block.getParent(), nullptr);
}

TEST_F(BlockTest, AddArguments) {
  Block block;
  IntegerType i32 = IntegerType::getI32(context_.get());
  FloatType f64 = FloatType::getF64(context_.get());

  block.addArgument(i32);
  block.addArgument(f64);

  EXPECT_EQ(block.getNumArguments(), 2u);

  BlockArgument* arg0 = block.getArgument(0);
  BlockArgument* arg1 = block.getArgument(1);

  EXPECT_TRUE(arg0->isValid());
  EXPECT_EQ(arg0->getType(), i32);
  EXPECT_EQ(arg0->getOwner(), &block);
  EXPECT_EQ(arg0->getArgNumber(), 0u);

  EXPECT_TRUE(arg1->isValid());
  EXPECT_EQ(arg1->getType(), f64);
  EXPECT_EQ(arg1->getOwner(), &block);
  EXPECT_EQ(arg1->getArgNumber(), 1u);
}

TEST_F(BlockTest, AddMultipleArguments) {
  Block block;
  IntegerType i32 = IntegerType::getI32(context_.get());

  block.addArguments({i32, i32, i32});

  EXPECT_EQ(block.getNumArguments(), 3u);
}

TEST_F(BlockTest, PushOperation) {
  Block block;
  Operation* op = Operation::create(context_.get(), "test.op", {}, {});

  block.push_back(op);

  EXPECT_EQ(block.getNumOperations(), 1u);
  EXPECT_EQ(block.front(), op);
  EXPECT_EQ(block.back(), op);
  EXPECT_EQ(op->getParentBlock(), &block);
}

TEST_F(BlockTest, PushFrontOperation) {
  Block block;
  Operation* op1 = Operation::create(context_.get(), "test.op1", {}, {});
  Operation* op2 = Operation::create(context_.get(), "test.op2", {}, {});

  block.push_back(op1);
  block.push_front(op2);

  EXPECT_EQ(block.getNumOperations(), 2u);
  EXPECT_EQ(block.front(), op2);
  EXPECT_EQ(block.back(), op1);
}

TEST_F(BlockTest, RemoveOperation) {
  Block block;
  Operation* op = Operation::create(context_.get(), "test.op", {}, {});

  block.push_back(op);
  Operation* removed = block.remove(op);

  EXPECT_EQ(block.getNumOperations(), 0u);
  EXPECT_EQ(removed, op);
  EXPECT_EQ(op->getParentBlock(), nullptr);

  Operation::destroy(removed);
}

TEST_F(BlockTest, EraseOperation) {
  Block block;
  Operation* op = Operation::create(context_.get(), "test.op", {}, {});

  block.push_back(op);
  block.erase(op);

  EXPECT_EQ(block.getNumOperations(), 0u);
}

TEST_F(BlockTest, PrintBlock) {
  Block block;
  IntegerType i32 = IntegerType::getI32(context_.get());
  block.addArgument(i32);

  std::ostringstream oss;
  block.print(oss);

  EXPECT_TRUE(oss.str().find("^bb") != std::string::npos);
}

//===----------------------------------------------------------------------===//
// Region Tests
//===----------------------------------------------------------------------===//

class RegionTest : public IRTest {};

TEST_F(RegionTest, EmptyRegion) {
  Region region;
  EXPECT_EQ(region.getNumBlocks(), 0u);
  EXPECT_TRUE(region.empty());
  EXPECT_EQ(region.getParentOp(), nullptr);
}

TEST_F(RegionTest, PushBlock) {
  Region region;
  Block* block = new Block();

  region.push_back(block);

  EXPECT_EQ(region.getNumBlocks(), 1u);
  EXPECT_EQ(region.getEntryBlock(), block);
  EXPECT_EQ(block->getParent(), &region);
}

TEST_F(RegionTest, PushFrontBlock) {
  Region region;
  Block* block1 = new Block();
  Block* block2 = new Block();

  region.push_back(block1);
  region.push_front(block2);

  EXPECT_EQ(region.getNumBlocks(), 2u);
  EXPECT_EQ(region.getEntryBlock(), block2);
}

TEST_F(RegionTest, EraseBlock) {
  Region region;
  Block* block = new Block();

  region.push_back(block);
  region.erase(block);

  EXPECT_EQ(region.getNumBlocks(), 0u);
}

TEST_F(RegionTest, Iteration) {
  Region region;
  Block* block1 = new Block();
  Block* block2 = new Block();

  region.push_back(block1);
  region.push_back(block2);

  unsigned count = 0;
  for (auto& block : region) {
    (void)block;
    ++count;
  }
  EXPECT_EQ(count, 2u);
}

//===----------------------------------------------------------------------===//
// Operation Tests
//===----------------------------------------------------------------------===//

class OperationTest : public IRTest {};

TEST_F(OperationTest, CreateOperation) {
  Operation* op = Operation::create(context_.get(), "test.op", {}, {});

  EXPECT_TRUE(op != nullptr);
  EXPECT_EQ(op->getName(), "test.op");
  EXPECT_EQ(op->getNumOperands(), 0u);
  EXPECT_EQ(op->getNumResults(), 0u);
  EXPECT_EQ(op->getParentBlock(), nullptr);

  Operation::destroy(op);
}

TEST_F(OperationTest, OperationWithResults) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  Operation* op = Operation::create(context_.get(), "test.op", {}, {i32, i32});

  EXPECT_EQ(op->getNumResults(), 2u);
  EXPECT_EQ(op->getResultTypes().size(), 2u);

  Operation::destroy(op);
}

TEST_F(OperationTest, OperationWithOperands) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  Operation* op1 = Operation::create(context_.get(), "test.op1", {}, {i32});
  Operation* op2 = Operation::create(context_.get(), "test.op2", {op1->getResult(0)}, {i32});

  EXPECT_EQ(op2->getNumOperands(), 1u);

  Operation::destroy(op2);
  Operation::destroy(op1);
}

TEST_F(OperationTest, OperationWithAttributes) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  IntegerAttr value = IntegerAttr::get(context_.get(), i32, 42);

  Operation* op = Operation::create(context_.get(), "test.op", {}, {},
    {NamedAttribute("value", value)});

  EXPECT_TRUE(op->hasAttribute("value"));
  EXPECT_EQ(op->getAttribute("value"), value);

  Operation::destroy(op);
}

TEST_F(OperationTest, PrintOperation) {
  Operation* op = Operation::create(context_.get(), "test.op", {}, {});

  std::ostringstream oss;
  op->print(oss);

  EXPECT_TRUE(oss.str().find("test.op") != std::string::npos);

  Operation::destroy(op);
}

//===----------------------------------------------------------------------===//
// Module Tests
//===----------------------------------------------------------------------===//

class ModuleTest : public IRTest {};

TEST_F(ModuleTest, CreateModule) {
  Module module(context_.get());

  EXPECT_EQ(module.getContext(), context_.get());
  EXPECT_FALSE(module.getBody().empty());
}

TEST_F(ModuleTest, PushOperation) {
  Module module(context_.get());
  Operation* op = Operation::create(context_.get(), "test.op", {}, {});

  module.push_back(op);

  EXPECT_EQ(module.getEntryBlock()->getNumOperations(), 1u);
}

TEST_F(ModuleTest, PrintModule) {
  Module module(context_.get());

  std::ostringstream oss;
  module.print(oss);

  EXPECT_TRUE(oss.str().find("module") != std::string::npos);
}

//===----------------------------------------------------------------------===//
// Value Tests
//===----------------------------------------------------------------------===//

class ValueTest : public IRTest {};

TEST_F(ValueTest, BlockArgumentValue) {
  Block block;
  IntegerType i32 = IntegerType::getI32(context_.get());
  BlockArgument* arg = block.addArgument(i32);

  EXPECT_TRUE(arg->isValid());
  EXPECT_EQ(arg->getType(), i32);
  EXPECT_EQ(arg->getKind(), ValueKind::BlockArgument);
  EXPECT_TRUE(arg->isa<BlockArgument>());
  EXPECT_FALSE(arg->isa<OpResult>());
}

TEST_F(ValueTest, ValueComparison) {
  Block block;
  IntegerType i32 = IntegerType::getI32(context_.get());
  BlockArgument* arg1 = block.addArgument(i32);
  BlockArgument* arg2 = block.addArgument(i32);

  Value v1 = *arg1;
  Value v2 = *arg2;

  EXPECT_EQ(v1, v1);
  EXPECT_NE(v1, v2);
}

TEST_F(ValueTest, PrintValue) {
  Block block;
  IntegerType i32 = IntegerType::getI32(context_.get());
  BlockArgument* arg = block.addArgument(i32);

  std::ostringstream oss;
  arg->print(oss);

  EXPECT_TRUE(oss.str().find("%arg") != std::string::npos);
}
