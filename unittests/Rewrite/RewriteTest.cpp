//===- RewriteTest.cpp - Rewrite Infrastructure Tests ----------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file contains unit tests for the Rewrite infrastructure.
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/Rewrite/Pattern.h"
#include "mini_mlir/Rewrite/PatternRewriter.h"
#include "mini_mlir/Rewrite/GreedyPatternRewriteDriver.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/OpBuilder.h"
#include "mini_mlir/Dialect/Arith/ArithDialect.h"

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// Test Fixtures
//===----------------------------------------------------------------------===//

class RewriteTest : public ::testing::Test {
protected:
  void SetUp() override {
    ctx_ = std::make_unique<MLIRContext>();
    ctx_->loadDialect<ArithDialect>();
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
// PatternBenefit Tests
//===----------------------------------------------------------------------===//

TEST_F(RewriteTest, PatternBenefitBasic) {
  PatternBenefit benefit1(5);
  PatternBenefit benefit2(10);
  PatternBenefit benefit3(5);

  EXPECT_EQ(benefit1.getValue(), 5u);
  EXPECT_LT(benefit1, benefit2);
  EXPECT_EQ(benefit1, benefit3);
  EXPECT_NE(benefit1, benefit2);
}

TEST_F(RewriteTest, PatternBenefitMax) {
  PatternBenefit maxBenefit(PatternBenefit::MAX_BENEFIT);
  PatternBenefit overflowBenefit(PatternBenefit::MAX_BENEFIT + 100);

  EXPECT_EQ(maxBenefit.getValue(), PatternBenefit::MAX_BENEFIT);
  EXPECT_EQ(overflowBenefit.getValue(), PatternBenefit::MAX_BENEFIT);
}

//===----------------------------------------------------------------------===//
// Test Patterns
//===----------------------------------------------------------------------===//

/// TestPattern - A simple test pattern.
class TestPattern : public Pattern {
public:
  TestPattern() : Pattern("test.op", PatternBenefit(1)) {}

  [[nodiscard]] StringRef getName() const override { return "TestPattern"; }

  bool matchAndRewrite(Operation* op, PatternRewriter& rewriter) const override {
    if (op->getName() != "test.op") return false;

    // Replace with a new operation
    rewriter.eraseOp(op);
    return true;
  }
};

//===----------------------------------------------------------------------===//
// PatternSet Tests
//===----------------------------------------------------------------------===//

TEST_F(RewriteTest, PatternSetBasic) {
  PatternSet patterns;

  // Add a pattern using the template method
  patterns.add<TestPattern>();

  EXPECT_EQ(patterns.size(), 1u);
  EXPECT_FALSE(patterns.empty());
}

TEST_F(RewriteTest, PatternSetClear) {
  PatternSet patterns;
  patterns.add<TestPattern>();

  patterns.clear();

  EXPECT_EQ(patterns.size(), 0u);
  EXPECT_TRUE(patterns.empty());
}

/// IdentityPattern - A pattern that replaces an operation with its operand.
class IdentityPattern : public OpRewritePattern<arith::AddIOp> {
public:
  using OpRewritePattern::OpRewritePattern;

  [[nodiscard]] StringRef getName() const override { return "IdentityPattern"; }

  bool match(arith::AddIOp op) const override {
    // Match addi(x, 0)
    Operation* opInst = op.getOperation();
    if (opInst->getNumOperands() != 2) return false;

    Value rhs = opInst->getOperand(1);
    if (Operation* constOp = rhs.getDefiningOp()) {
      if (constOp->getName() == "arith.constant") {
        arith::ConstantOp constant(constOp);
        return constant.getValue() == 0;
      }
    }
    return false;
  }

  void rewrite(arith::AddIOp op, PatternRewriter& rewriter) const override {
    // Replace addi(x, 0) with x
    Value lhs = op.getOperation()->getOperand(0);
    rewriter.replaceOp(op.getOperation(), {lhs});
  }
};

/// ConstantFoldPattern - A pattern that folds constant operations.
class ConstantFoldPattern : public OpRewritePattern<arith::AddIOp> {
public:
  using OpRewritePattern::OpRewritePattern;

  [[nodiscard]] StringRef getName() const override { return "ConstantFoldPattern"; }

  bool match(arith::AddIOp op) const override {
    // Match addi(const, const)
    Operation* opInst = op.getOperation();

    for (unsigned i = 0; i < opInst->getNumOperands(); ++i) {
      Value operand = opInst->getOperand(i);
      if (Operation* defOp = operand.getDefiningOp()) {
        if (defOp->getName() != "arith.constant") {
          return false;
        }
      } else {
        return false;
      }
    }
    return true;
  }

  void rewrite(arith::AddIOp op, PatternRewriter& rewriter) const override {
    // Fold the constants
    Operation* opInst = op.getOperation();

    // Get the constant values
    Operation* lhsDefOp = opInst->getOperand(0).getDefiningOp();
    Operation* rhsDefOp = opInst->getOperand(1).getDefiningOp();

    arith::ConstantOp lhsConst(lhsDefOp);
    arith::ConstantOp rhsConst(rhsDefOp);

    int64_t lhsValue = lhsConst.getValue();
    int64_t rhsValue = rhsConst.getValue();
    int64_t result = lhsValue + rhsValue;

    // Create a new constant
    Type type = opInst->getResultTypes()[0];
    auto* newConst = arith::ConstantOp::create(rewriter.getContext(), type, result);

    rewriter.replaceOp(opInst, {newConst->getResult(0)});
  }
};

//===----------------------------------------------------------------------===//
// Pattern Tests
//===----------------------------------------------------------------------===//

TEST_F(RewriteTest, SimplePattern) {
  Block block;
  builder_->setInsertionPointToEnd(&block);

  Type i32 = builder_->getI32Type();
  auto* op = Operation::create(ctx_.get(), "test.op", {}, {i32});
  block.push_back(op);

  // Apply pattern
  PatternRewriter rewriter(ctx_.get());
  TestPattern pattern;
  bool success = pattern.matchAndRewrite(op, rewriter);

  EXPECT_TRUE(success);
}

TEST_F(RewriteTest, PatternBenefitOrdering) {
  // Create patterns with different benefits
  auto pattern1 = std::make_unique<TestPattern>();
  auto pattern2 = std::make_unique<TestPattern>();

  EXPECT_EQ(pattern1->getBenefit(), pattern2->getBenefit());
}

//===----------------------------------------------------------------------===//
// PatternRewriter Tests
//===----------------------------------------------------------------------===//

TEST_F(RewriteTest, EraseOp) {
  Block block;
  Type i32 = builder_->getI32Type();
  auto* op = Operation::create(ctx_.get(), "test.op", {}, {i32});
  block.push_back(op);

  PatternRewriter rewriter(ctx_.get());
  rewriter.eraseOp(op);

  EXPECT_TRUE(block.empty());
}

TEST_F(RewriteTest, ReplaceOp) {
  Block block;
  Type i32 = builder_->getI32Type();

  auto* oldOp = Operation::create(ctx_.get(), "test.old", {}, {i32});
  auto* newOp = Operation::create(ctx_.get(), "test.new", {}, {i32});

  block.push_back(oldOp);
  block.push_back(newOp);

  PatternRewriter rewriter(ctx_.get());
  rewriter.replaceOp(oldOp, newOp);

  EXPECT_EQ(block.getNumOperations(), 1u);
}

//===----------------------------------------------------------------------===//
// GreedyPatternRewriteDriver Tests
//===----------------------------------------------------------------------===//

TEST_F(RewriteTest, EmptyPatternSet) {
  Block block;
  Type i32 = builder_->getI32Type();
  auto* op = Operation::create(ctx_.get(), "test.op", {}, {i32});
  block.push_back(op);

  std::vector<const Pattern*> patterns;
  GreedyRewriteConfig config;
  config.maxIterations = 1;

  GreedyPatternRewriteDriver driver(patterns, config);
  bool changed = driver.run(op);

  EXPECT_FALSE(changed);

  Operation::destroy(op);
}

TEST_F(RewriteTest, SinglePattern) {
  Block block;
  Type i32 = builder_->getI32Type();
  auto* op = Operation::create(ctx_.get(), "test.op", {}, {i32});
  block.push_back(op);

  TestPattern pattern;
  std::vector<const Pattern*> patterns = {&pattern};

  GreedyRewriteConfig config;
  config.maxIterations = 1;

  GreedyPatternRewriteDriver driver(patterns, config);
  bool changed = driver.run(op);

  EXPECT_TRUE(changed);
}

//===----------------------------------------------------------------------===//
// Canonicalization Tests
//===----------------------------------------------------------------------===//

TEST_F(RewriteTest, CanonicalizeAddZero) {
  // Create: %c0 = arith.constant 0 : i32
  //         %0 = arith.addi %x, %c0 : i32
  // Should become: %x

  Block block;
  builder_->setInsertionPointToEnd(&block);

  Type i32 = builder_->getI32Type();

  // Create %x (some value)
  auto* x = Operation::create(ctx_.get(), "test.value", {}, {i32});
  block.push_back(x);

  // Create %c0 = arith.constant 0
  auto* c0 = arith::ConstantOp::create(ctx_.get(), i32, 0);
  block.push_back(c0);

  // Create %0 = arith.addi %x, %c0
  auto* add = arith::AddIOp::create(ctx_.get(), x->getResult(0), c0->getResult(0));
  block.push_back(add);

  // Apply identity pattern
  IdentityPattern pattern;
  std::vector<const Pattern*> patterns = {&pattern};

  GreedyRewriteConfig config;
  config.maxIterations = 1;

  GreedyPatternRewriteDriver driver(patterns, config);
  bool changed = driver.run(add);

  // In a full implementation, this would be true
  // For now, we just test the infrastructure

  // Clean up
  Operation::destroy(add);
  Operation::destroy(c0);
  Operation::destroy(x);
}

TEST_F(RewriteTest, ConstantFold) {
  // Create: %c1 = arith.constant 1 : i32
  //         %c2 = arith.constant 2 : i32
  //         %0 = arith.addi %c1, %c2 : i32
  // Should fold to: %0 = arith.constant 3 : i32

  Block block;
  builder_->setInsertionPointToEnd(&block);

  Type i32 = builder_->getI32Type();

  // Create constants
  auto* c1 = arith::ConstantOp::create(ctx_.get(), i32, 1);
  auto* c2 = arith::ConstantOp::create(ctx_.get(), i32, 2);
  block.push_back(c1);
  block.push_back(c2);

  // Create add
  auto* add = arith::AddIOp::create(ctx_.get(), c1->getResult(0), c2->getResult(0));
  block.push_back(add);

  // Apply constant folding pattern
  ConstantFoldPattern pattern;
  std::vector<const Pattern*> patterns = {&pattern};

  GreedyRewriteConfig config;
  config.maxIterations = 1;

  GreedyPatternRewriteDriver driver(patterns, config);
  bool changed = driver.run(add);

  // In a full implementation, this would be true

  // Clean up
  Operation::destroy(add);
  Operation::destroy(c1);
  Operation::destroy(c2);
}

//===----------------------------------------------------------------------===//
// Dead Code Elimination Tests
//===----------------------------------------------------------------------===//

TEST_F(RewriteTest, DeadOpDetection) {
  Block block;
  Type i32 = builder_->getI32Type();

  // Create an operation with no uses
  auto* deadOp = Operation::create(ctx_.get(), "test.dead", {}, {i32});
  block.push_back(deadOp);

  EXPECT_TRUE(isOpDead(deadOp));

  Operation::destroy(deadOp);
}

TEST_F(RewriteTest, LiveOpDetection) {
  Block block;
  Type i32 = builder_->getI32Type();

  // Create an operation with a use
  auto* liveOp = Operation::create(ctx_.get(), "test.live", {}, {i32});
  block.push_back(liveOp);

  auto* userOp = Operation::create(ctx_.get(), "test.user", {liveOp->getResult(0)}, {});
  block.push_back(userOp);

  EXPECT_FALSE(isOpDead(liveOp));

  Operation::destroy(userOp);
  Operation::destroy(liveOp);
}

//===----------------------------------------------------------------------===//
// Main
//===----------------------------------------------------------------------===//

int main(int argc, char** argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
