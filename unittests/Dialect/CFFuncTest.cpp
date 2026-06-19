//===- CFFuncTest.cpp - CF and Func Dialect Tests --------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file contains unit tests for the CF and Func dialects.
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/Dialect/CF/CFDialect.h"
#include "mini_mlir/Dialect/Func/FuncDialect.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/OpBuilder.h"

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// Test Fixtures
//===----------------------------------------------------------------------===//

class CFDialectTest : public ::testing::Test {
protected:
  void SetUp() override {
    ctx_ = std::make_unique<MLIRContext>();
    ctx_->loadDialect<CFDialect>();
    builder_ = std::make_unique<OpBuilder>(ctx_.get());
  }

  void TearDown() override {
    builder_.reset();
    ctx_.reset();
  }

  std::unique_ptr<MLIRContext> ctx_;
  std::unique_ptr<OpBuilder> builder_;
};

class FuncDialectTest : public ::testing::Test {
protected:
  void SetUp() override {
    ctx_ = std::make_unique<MLIRContext>();
    ctx_->loadDialect<FuncDialect>();
    builder_ = std::make_unique<OpBuilder>(ctx_.get());
  }

  void TearDown() override {
    builder_.reset();
    ctx_.reset();
  }

  std::unique_ptr<MLIRContext> ctx_;
  std::unique_ptr<OpBuilder> builder_;
};

//===----------------------------------------------------------------------===//
// CF Dialect Tests
//===----------------------------------------------------------------------===//

TEST_F(CFDialectTest, DialectNamespace) {
  CFDialect* dialect = ctx_->getLoadedDialect<CFDialect>();
  ASSERT_NE(dialect, nullptr);
  EXPECT_EQ(dialect->getNamespace(), "cf");
}

TEST_F(CFDialectTest, CreateBranchOp) {
  Block* dest = new Block();
  Type i32 = builder_->getI32Type();

  // Create a branch operation
  auto* br = cf::BranchOp::create(ctx_.get(), dest, {});

  ASSERT_NE(br, nullptr);
  EXPECT_EQ(br->getName(), "cf.br");

  delete dest;
  Operation::destroy(br);
}

TEST_F(CFDialectTest, CreateCondBranchOp) {
  Block* trueDest = new Block();
  Block* falseDest = new Block();
  Type i1 = builder_->getI1Type();

  // Create a condition value
  auto* cond = Operation::create(ctx_.get(), "test.cond", {}, {i1});

  // Create a conditional branch
  auto* condBr = cf::CondBranchOp::create(ctx_.get(), cond->getResult(0),
                                          trueDest, {}, falseDest, {});

  ASSERT_NE(condBr, nullptr);
  EXPECT_EQ(condBr->getName(), "cf.cond_br");

  delete trueDest;
  delete falseDest;
  Operation::destroy(condBr);
  Operation::destroy(cond);
}

TEST_F(CFDialectTest, CreateAssertOp) {
  Type i1 = builder_->getI1Type();

  // Create a condition
  auto* cond = Operation::create(ctx_.get(), "test.cond", {}, {i1});

  // Create an assertion
  auto* assertOp = cf::AssertOp::create(ctx_.get(), cond->getResult(0),
                                        "assertion failed");

  ASSERT_NE(assertOp, nullptr);
  EXPECT_EQ(assertOp->getName(), "cf.assert");

  Operation::destroy(assertOp);
  Operation::destroy(cond);
}

//===----------------------------------------------------------------------===//
// Func Dialect Tests
//===----------------------------------------------------------------------===//

TEST_F(FuncDialectTest, DialectNamespace) {
  FuncDialect* dialect = ctx_->getLoadedDialect<FuncDialect>();
  ASSERT_NE(dialect, nullptr);
  EXPECT_EQ(dialect->getNamespace(), "func");
}

TEST_F(FuncDialectTest, CreateFuncOp) {
  Type i32 = builder_->getI32Type();
  FunctionType funcType = builder_->getFunctionType({i32}, {i32});

  // Create a function
  auto* func = func::FuncOp::create(ctx_.get(), "test_func", funcType);

  ASSERT_NE(func, nullptr);
  EXPECT_EQ(func->getName(), "func.func");

  func::FuncOp funcOp(func);
  EXPECT_EQ(funcOp.getName(), "test_func");
  EXPECT_EQ(funcOp.getNumArguments(), 1u);
  EXPECT_EQ(funcOp.getNumResults(), 1u);

  Operation::destroy(func);
}

TEST_F(FuncDialectTest, CreateExternalFuncOp) {
  Type i32 = builder_->getI32Type();
  FunctionType funcType = builder_->getFunctionType({i32, i32}, {i32});

  // Create an external function
  auto* func = func::FuncOp::createExternal(ctx_.get(), "external_func", funcType);

  ASSERT_NE(func, nullptr);

  func::FuncOp funcOp(func);
  EXPECT_EQ(funcOp.getName(), "external_func");
  EXPECT_TRUE(funcOp.isExternal());

  Operation::destroy(func);
}

TEST_F(FuncDialectTest, CreateReturnOp) {
  Type i32 = builder_->getI32Type();

  // Create a value to return
  auto* val = Operation::create(ctx_.get(), "test.val", {}, {i32});

  // Create a return operation
  auto* ret = func::ReturnOp::create(ctx_.get(), {val->getResult(0)});

  ASSERT_NE(ret, nullptr);
  EXPECT_EQ(ret->getName(), "func.return");

  func::ReturnOp returnOp(ret);
  EXPECT_EQ(returnOp.getNumOperands(), 1u);

  Operation::destroy(ret);
  Operation::destroy(val);
}

TEST_F(FuncDialectTest, CreateCallOp) {
  Type i32 = builder_->getI32Type();

  // Create argument values
  auto* arg1 = Operation::create(ctx_.get(), "test.arg1", {}, {i32});
  auto* arg2 = Operation::create(ctx_.get(), "test.arg2", {}, {i32});

  // Create a call operation
  auto* call = func::CallOp::create(ctx_.get(), "callee",
                                   {arg1->getResult(0), arg2->getResult(0)},
                                   {i32});

  ASSERT_NE(call, nullptr);
  EXPECT_EQ(call->getName(), "func.call");

  func::CallOp callOp(call);
  EXPECT_EQ(callOp.getCallee(), "callee");
  EXPECT_EQ(callOp.getNumArgOperands(), 2u);

  Operation::destroy(call);
  Operation::destroy(arg1);
  Operation::destroy(arg2);
}

TEST_F(FuncDialectTest, FuncOpAddArgument) {
  Type i32 = builder_->getI32Type();
  FunctionType funcType = builder_->getFunctionType({}, {});

  // Create a function with no arguments
  auto* func = func::FuncOp::create(ctx_.get(), "test_func", funcType);

  func::FuncOp funcOp(func);
  EXPECT_EQ(funcOp.getNumArguments(), 0u);

  // Add an argument
  BlockArgument* arg = funcOp.addArgument(i32);
  ASSERT_NE(arg, nullptr);
  EXPECT_EQ(funcOp.getNumArguments(), 1u);

  Operation::destroy(func);
}

TEST_F(FuncDialectTest, FunctionVisibility) {
  Type i32 = builder_->getI32Type();
  FunctionType funcType = builder_->getFunctionType({}, {});

  // Create a public function
  auto* publicFunc = func::FuncOp::create(ctx_.get(), "public_func", funcType,
                                          {builder_->getNamedAttr("sym_visibility",
                                                                 builder_->getStringAttr("public"))});

  func::FuncOp publicOp(publicFunc);
  EXPECT_TRUE(publicOp.isPublic());
  EXPECT_FALSE(publicOp.isPrivate());

  // Create a private function
  auto* privateFunc = func::FuncOp::create(ctx_.get(), "private_func", funcType,
                                           {builder_->getNamedAttr("sym_visibility",
                                                                  builder_->getStringAttr("private"))});

  func::FuncOp privateOp(privateFunc);
  EXPECT_FALSE(privateOp.isPublic());
  EXPECT_TRUE(privateOp.isPrivate());

  Operation::destroy(publicFunc);
  Operation::destroy(privateFunc);
}

//===----------------------------------------------------------------------===//
// Integration Tests
//===----------------------------------------------------------------------===//

TEST_F(FuncDialectTest, SimpleFunction) {
  Type i32 = builder_->getI32Type();
  FunctionType funcType = builder_->getFunctionType({i32}, {i32});

  // Create a function: func @identity(%x: i32) -> i32 { return %x }
  auto* func = func::FuncOp::create(ctx_.get(), "identity", funcType);

  func::FuncOp funcOp(func);
  Block* entry = funcOp.getEntryBlock();
  ASSERT_NE(entry, nullptr);

  // Set insertion point to the entry block
  builder_->setInsertionPointToEnd(entry);

  // Create a return operation
  BlockArgument* arg = funcOp.getArgument(0);
  // Use arg directly - BlockArgument inherits from Value
  auto* ret = func::ReturnOp::create(ctx_.get(), {*arg});
  entry->push_back(ret);

  // Verify the function
  EXPECT_EQ(entry->getNumOperations(), 1u);

  Operation::destroy(func);
}

TEST_F(CFDialectTest, BranchToBlock) {
  Block* block1 = new Block();
  Block* block2 = new Block();

  Type i32 = builder_->getI32Type();

  // Create a value in block1
  builder_->setInsertionPointToEnd(block1);
  auto* val = Operation::create(ctx_.get(), "test.val", {}, {i32});
  block1->push_back(val);

  // Create a branch from block1 to block2
  auto* br = cf::BranchOp::create(ctx_.get(), block2, {val->getResult(0)});
  block1->push_back(br);

  // Verify
  EXPECT_EQ(block1->getNumOperations(), 2u);
  EXPECT_EQ(block1->back()->getName(), "cf.br");

  // Clean up
  while (!block1->empty()) {
    Operation::destroy(block1->remove(block1->back()));
  }
  while (!block2->empty()) {
    Operation::destroy(block2->remove(block2->back()));
  }
  delete block1;
  delete block2;
}

//===----------------------------------------------------------------------===//
// Main
//===----------------------------------------------------------------------===//

int main(int argc, char** argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
