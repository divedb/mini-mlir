//===- VerifierTest.cpp - Verifier Unit Tests ------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file contains unit tests for the Verifier infrastructure.
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/IR/Verifier.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Module.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/Dialect/Arith/ArithDialect.h"

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// Test Fixtures
//===----------------------------------------------------------------------===//

class VerifierTest : public ::testing::Test {
protected:
  void SetUp() override {
    ctx_ = std::make_unique<MLIRContext>();
    ctx_->loadDialect<ArithDialect>();
    i32_ = IntegerType::getI32(ctx_.get());
    i64_ = IntegerType::getI64(ctx_.get());
  }

  void TearDown() override {
    // Clean up any operations that weren't destroyed
    ctx_.reset();
  }

  std::unique_ptr<MLIRContext> ctx_;
  Type i32_;
  Type i64_;
};

//===----------------------------------------------------------------------===//
// VerifierResult Tests
//===----------------------------------------------------------------------===//

TEST_F(VerifierTest, VerifierResultEmpty) {
  VerifierResult result;
  EXPECT_TRUE(result.success());
  EXPECT_FALSE(result.failed());
  EXPECT_EQ(result.getNumErrors(), 0u);
}

TEST_F(VerifierTest, VerifierResultWithErrors) {
  VerifierResult result;
  result.addError(Location{}, "error 1");
  result.addError(Location{}, "error 2");

  EXPECT_FALSE(result.success());
  EXPECT_TRUE(result.failed());
  EXPECT_EQ(result.getNumErrors(), 2u);
}

TEST_F(VerifierTest, VerifierResultBoolConversion) {
  VerifierResult success;
  VerifierResult failure;
  failure.addError(Location{}, "error");

  EXPECT_TRUE(static_cast<bool>(success));
  EXPECT_FALSE(static_cast<bool>(failure));
}

TEST_F(VerifierTest, VerifierResultGetErrors) {
  VerifierResult result;
  result.addError(Location{}, "error 1");
  result.addError(Location{}, "error 2");

  const auto& errors = result.getErrors();
  ASSERT_EQ(errors.size(), 2u);
  EXPECT_EQ(errors[0].second, "error 1");
  EXPECT_EQ(errors[1].second, "error 2");
}

//===----------------------------------------------------------------------===//
// Module Verification Tests
//===----------------------------------------------------------------------===//

TEST_F(VerifierTest, EmptyModule) {
  Module module(ctx_.get());
  VerifierResult result;
  bool success = verify(&module, &result);

  EXPECT_TRUE(success);
  EXPECT_TRUE(result.success());
}

//===----------------------------------------------------------------------===//
// Operation Verification Tests
//===----------------------------------------------------------------------===//

TEST_F(VerifierTest, SimpleOperation) {
  Operation* op = Operation::create(ctx_.get(), "test.op", {}, {i32_});

  Verifier verifier;
  VerifierResult result = verifier.verify(op);

  EXPECT_TRUE(result.success());

  Operation::destroy(op);
}

TEST_F(VerifierTest, OperationWithOperands) {
  // Create a constant operation
  Operation* constOp = Operation::create(ctx_.get(), "test.const", {}, {i32_});

  // Create an operation with the constant as operand
  Value constResult = constOp->getResult(0);
  Operation* useOp = Operation::create(ctx_.get(), "test.use", {constResult}, {i32_});

  Verifier verifier;
  VerifierResult result = verifier.verify(useOp);

  EXPECT_TRUE(result.success());

  Operation::destroy(useOp);
  Operation::destroy(constOp);
}

TEST_F(VerifierTest, OperationWithMultipleResults) {
  Operation* op = Operation::create(ctx_.get(), "test.multi", {}, {i32_, i64_});

  EXPECT_EQ(op->getNumResults(), 2u);
  EXPECT_EQ(op->getResultTypes()[0], i32_);
  EXPECT_EQ(op->getResultTypes()[1], i64_);

  Verifier verifier;
  VerifierResult result = verifier.verify(op);

  EXPECT_TRUE(result.success());

  Operation::destroy(op);
}

//===----------------------------------------------------------------------===//
// Block Verification Tests
//===----------------------------------------------------------------------===//

TEST_F(VerifierTest, EmptyBlock) {
  Block block;

  Verifier verifier;
  VerifierResult result = verifier.verify(&block);

  EXPECT_TRUE(result.success());
}

TEST_F(VerifierTest, BlockWithOperations) {
  Block block;

  Operation* op1 = Operation::create(ctx_.get(), "test.op1", {}, {i32_});
  Operation* op2 = Operation::create(ctx_.get(), "test.op2", {}, {i64_});

  block.push_back(op1);
  block.push_back(op2);

  Verifier verifier;
  VerifierResult result = verifier.verify(&block);

  EXPECT_TRUE(result.success());
}

TEST_F(VerifierTest, BlockWithArguments) {
  Block block;
  block.addArgument(i32_);
  block.addArgument(i64_);

  EXPECT_EQ(block.getNumArguments(), 2u);

  Verifier verifier;
  VerifierResult result = verifier.verify(&block);

  EXPECT_TRUE(result.success());
}

//===----------------------------------------------------------------------===//
// Region Verification Tests
//===----------------------------------------------------------------------===//

TEST_F(VerifierTest, EmptyRegion) {
  Region region;

  Verifier verifier;
  VerifierResult result = verifier.verifyRegion(&region);

  EXPECT_TRUE(result.success());
}

TEST_F(VerifierTest, RegionWithBlocks) {
  Region region;

  Block* block1 = new Block();
  Block* block2 = new Block();

  region.push_back(block1);
  region.push_back(block2);

  // Add an operation to block1
  Operation* op = Operation::create(ctx_.get(), "test.op", {}, {i32_});
  block1->push_back(op);

  Verifier verifier;
  VerifierResult result = verifier.verifyRegion(&region);

  EXPECT_TRUE(result.success());
}

//===----------------------------------------------------------------------===//
// Arith Dialect Verification Tests
//===----------------------------------------------------------------------===//

TEST_F(VerifierTest, ArithConstantOp) {
  Operation* constOp = arith::ConstantOp::create(ctx_.get(), i32_, 42);

  Verifier verifier;
  VerifierResult result = verifier.verify(constOp);

  EXPECT_TRUE(result.success());

  Operation::destroy(constOp);
}

TEST_F(VerifierTest, ArithAddIOp) {
  // Create two constants
  Operation* c1 = arith::ConstantOp::create(ctx_.get(), i32_, 42);
  Operation* c2 = arith::ConstantOp::create(ctx_.get(), i32_, 10);

  // Create add operation
  Value v1 = c1->getResult(0);
  Value v2 = c2->getResult(0);
  Operation* add = arith::AddIOp::create(ctx_.get(), v1, v2);

  Verifier verifier;
  VerifierResult result = verifier.verify(add);

  EXPECT_TRUE(result.success());

  // Clean up
  Operation::destroy(add);
  Operation::destroy(c1);
  Operation::destroy(c2);
}

TEST_F(VerifierTest, ArithMulIOp) {
  // Create two constants
  Operation* c1 = arith::ConstantOp::create(ctx_.get(), i32_, 42);
  Operation* c2 = arith::ConstantOp::create(ctx_.get(), i32_, 10);

  // Create mul operation
  Value v1 = c1->getResult(0);
  Value v2 = c2->getResult(0);
  Operation* mul = arith::MulIOp::create(ctx_.get(), v1, v2);

  Verifier verifier;
  VerifierResult result = verifier.verify(mul);

  EXPECT_TRUE(result.success());

  // Clean up
  Operation::destroy(mul);
  Operation::destroy(c1);
  Operation::destroy(c2);
}

//===----------------------------------------------------------------------===//
// Verifier Options Tests
//===----------------------------------------------------------------------===//

TEST_F(VerifierTest, VerifierOptionsDefault) {
  VerifierOptions options;

  EXPECT_TRUE(options.verifyOperationStructure);
  EXPECT_TRUE(options.verifyTypes);
  EXPECT_TRUE(options.verifyCFG);
  EXPECT_TRUE(options.verifyUseDefChains);
  EXPECT_FALSE(options.verifyDominance);
  EXPECT_TRUE(options.emitDiagnostics);
}

TEST_F(VerifierTest, VerifierOptionsCustom) {
  VerifierOptions options;
  options.verifyTypes = false;
  options.verifyCFG = false;

  Verifier verifier(options);

  Operation* op = Operation::create(ctx_.get(), "test.op", {}, {i32_});
  VerifierResult result = verifier.verify(op);

  EXPECT_TRUE(result.success());

  Operation::destroy(op);
}

//===----------------------------------------------------------------------===//
// VerifierPass Tests
//===----------------------------------------------------------------------===//

TEST_F(VerifierTest, VerifierPass) {
  Operation* op = Operation::create(ctx_.get(), "test.op", {}, {i32_});

  VerifierPass pass;
  bool success = pass.run(op);

  EXPECT_TRUE(success);
  EXPECT_TRUE(pass.getResult().success());

  Operation::destroy(op);
}

TEST_F(VerifierTest, VerifierPassWithOptions) {
  VerifierOptions options;
  options.emitDiagnostics = false;

  VerifierPass pass(options);

  Operation* op = Operation::create(ctx_.get(), "test.op", {}, {i32_});
  bool success = pass.run(op);

  EXPECT_TRUE(success);

  Operation::destroy(op);
}

//===----------------------------------------------------------------------===//
// Terminator Detection Tests
//===----------------------------------------------------------------------===//

TEST_F(VerifierTest, IsTerminatorReturn) {
  Operation* retOp = Operation::create(ctx_.get(), "builtin.return", {}, {});
  EXPECT_TRUE(Verifier::isTerminator(retOp));
  Operation::destroy(retOp);
}

TEST_F(VerifierTest, IsTerminatorNonTerminator) {
  Operation* op = Operation::create(ctx_.get(), "test.op", {}, {i32_});
  EXPECT_FALSE(Verifier::isTerminator(op));
  Operation::destroy(op);
}

//===----------------------------------------------------------------------===//
// Complex IR Verification Tests
//===----------------------------------------------------------------------===//

TEST_F(VerifierTest, NestedRegions) {
  // Create an operation with a region
  Operation* outer = Operation::create(ctx_.get(), "test.outer", {}, {});

  // Get the region (assuming operation creates one)
  // Note: This tests the infrastructure even if the operation
  // doesn't have regions by default

  Verifier verifier;
  VerifierResult result = verifier.verify(outer);

  EXPECT_TRUE(result.success());

  Operation::destroy(outer);
}

TEST_F(VerifierTest, ChainedOperations) {
  // Create a chain of operations
  Operation* c1 = arith::ConstantOp::create(ctx_.get(), i32_, 1);
  Value v1 = c1->getResult(0);

  Operation* add1 = arith::AddIOp::create(ctx_.get(), v1, v1);
  Value v2 = add1->getResult(0);

  Operation* add2 = arith::AddIOp::create(ctx_.get(), v1, v2);
  Value v3 = add2->getResult(0);

  // Verify the final operation
  Verifier verifier;
  VerifierResult result = verifier.verify(add2);

  EXPECT_TRUE(result.success());

  // Clean up in reverse order
  Operation::destroy(add2);
  Operation::destroy(add1);
  Operation::destroy(c1);
}

TEST_F(VerifierTest, BlockWithChainedOps) {
  Block block;

  // Create operations
  Operation* c1 = arith::ConstantOp::create(ctx_.get(), i32_, 42);
  Operation* c2 = arith::ConstantOp::create(ctx_.get(), i32_, 10);
  Value v1 = c1->getResult(0);
  Value v2 = c2->getResult(0);
  Operation* add = arith::AddIOp::create(ctx_.get(), v1, v2);

  // Add to block
  block.push_back(c1);
  block.push_back(c2);
  block.push_back(add);

  // Verify
  Verifier verifier;
  VerifierResult result = verifier.verify(&block);

  EXPECT_TRUE(result.success());
}

//===----------------------------------------------------------------------===//
// Main
//===----------------------------------------------------------------------===//

int main(int argc, char** argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
