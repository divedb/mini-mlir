//===- PassTest.cpp - Pass Infrastructure Tests ----------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file contains unit tests for the Pass infrastructure.
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/Pass/Pass.h"
#include "mini_mlir/Pass/PassManager.h"
#include "mini_mlir/Pass/AnalysisManager.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Module.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/OpBuilder.h"
#include "mini_mlir/Dialect/Arith/ArithDialect.h"

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// Test Fixtures
//===----------------------------------------------------------------------===//

class PassTest : public ::testing::Test {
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
// Test Passes
//===----------------------------------------------------------------------===//

/// TestPass - A simple test pass that counts operations.
class TestPass : public Pass {
public:
  [[nodiscard]] StringRef getName() const override { return "TestPass"; }
  [[nodiscard]] StringRef getArgument() const override { return "test"; }
  [[nodiscard]] StringRef getDescription() const override {
    return "A simple test pass";
  }

  bool run(Operation* op) override {
    count_ = 0;
    countOperations(op);
    return true;
  }

  [[nodiscard]] unsigned getCount() const { return count_; }

private:
  void countOperations(Operation* op) {
    ++count_;
    for (unsigned i = 0; i < op->getNumRegions(); ++i) {
      Region& region = op->getRegion(i);
      for (auto& block : region.getBlocks()) {
        for (auto& childOp : block->getOperations()) {
          countOperations(childOp.get());
        }
      }
    }
  }

  unsigned count_ = 0;
};

/// CountingPass - A pass that counts how many times it runs.
class CountingPass : public Pass {
public:
  [[nodiscard]] StringRef getName() const override { return "CountingPass"; }
  [[nodiscard]] StringRef getArgument() const override { return "counting"; }
  [[nodiscard]] StringRef getDescription() const override {
    return "A pass that counts executions";
  }

  bool run(Operation* op) override {
    ++runCount_;
    return true;
  }

  [[nodiscard]] unsigned getRunCount() const { return runCount_; }

private:
  unsigned runCount_ = 0;
};

//===----------------------------------------------------------------------===//
// Pass Tests
//===----------------------------------------------------------------------===//

TEST_F(PassTest, SimplePass) {
  // Create an operation
  auto* op = Operation::create(ctx_.get(), "test.op", {}, {});

  // Run the test pass
  TestPass pass;
  bool success = pass.run(op);

  EXPECT_TRUE(success);
  EXPECT_EQ(pass.getCount(), 1u);

  // Clean up
  Operation::destroy(op);
}

TEST_F(PassTest, PassRegistry) {
  PassRegistry& registry = PassRegistry::getGlobalRegistry();

  // Register a pass
  registry.registerPass("test", []() -> std::unique_ptr<Pass> {
    return std::make_unique<TestPass>();
  });

  EXPECT_TRUE(registry.hasPass("test"));
  EXPECT_FALSE(registry.hasPass("nonexistent"));

  // Create a pass
  auto pass = registry.createPass("test");
  EXPECT_NE(pass, nullptr);
  EXPECT_EQ(pass->getName(), "TestPass");
}

//===----------------------------------------------------------------------===//
// PassManager Tests
//===----------------------------------------------------------------------===//

TEST_F(PassTest, EmptyPassManager) {
  PassManager pm(ctx_.get());

  auto* op = Operation::create(ctx_.get(), "test.op", {}, {});
  bool success = pm.run(op);

  EXPECT_TRUE(success);

  Operation::destroy(op);
}

TEST_F(PassTest, SinglePass) {
  PassManager pm(ctx_.get());
  pm.addPass(std::make_unique<TestPass>());

  auto* op = Operation::create(ctx_.get(), "test.op", {}, {});
  bool success = pm.run(op);

  EXPECT_TRUE(success);

  Operation::destroy(op);
}

TEST_F(PassTest, MultiplePasses) {
  PassManager pm(ctx_.get());
  pm.addPass(std::make_unique<CountingPass>());
  pm.addPass(std::make_unique<CountingPass>());
  pm.addPass(std::make_unique<CountingPass>());

  auto* op = Operation::create(ctx_.get(), "test.op", {}, {});
  bool success = pm.run(op);

  EXPECT_TRUE(success);
  EXPECT_EQ(pm.getNumPassesRun(), 3u);

  Operation::destroy(op);
}

TEST_F(PassTest, PassManagerOptions) {
  PassManagerOptions options;
  options.verifyAfterEachPass = true;
  options.stopOnFailure = true;

  PassManager pm(ctx_.get(), options);

  EXPECT_EQ(pm.getOptions().verifyAfterEachPass, true);
  EXPECT_EQ(pm.getOptions().stopOnFailure, true);
}

TEST_F(PassTest, PassManagerBuilder) {
  PassManagerBuilder builder;
  builder.addPass<TestPass>()
         .addPass<CountingPass>();

  auto pm = builder.build(ctx_.get());
  EXPECT_NE(pm, nullptr);
  EXPECT_EQ(pm->size(), 2u);
}

TEST_F(PassTest, PrintIRPass) {
  PassManager pm(ctx_.get());
  pm.addPass(std::make_unique<PrintIRPass>("Test message"));

  auto* op = Operation::create(ctx_.get(), "test.op", {}, {});
  bool success = pm.run(op);

  EXPECT_TRUE(success);

  Operation::destroy(op);
}

TEST_F(PassTest, VerifierPassWrapper) {
  PassManager pm(ctx_.get());
  pm.addPass(std::make_unique<VerifierPassWrapper>());

  // Create a valid operation
  Type i32 = builder_->getI32Type();
  auto* op = Operation::create(ctx_.get(), "test.op", {}, {i32});

  bool success = pm.run(op);
  EXPECT_TRUE(success);

  Operation::destroy(op);
}

//===----------------------------------------------------------------------===//
// AnalysisManager Tests
//===----------------------------------------------------------------------===//

TEST_F(PassTest, AnalysisManagerBasic) {
  auto* op = Operation::create(ctx_.get(), "test.op", {}, {});
  AnalysisManager am(op);

  EXPECT_EQ(am.getOperation(), op);
  EXPECT_EQ(am.getContext(), ctx_.get());

  Operation::destroy(op);
}

TEST_F(PassTest, AnalysisManagerCache) {
  auto* op = Operation::create(ctx_.get(), "test.op", {}, {});
  AnalysisManager am(op);

  // First call should compute
  auto* analysis1 = am.getAnalysis<DominanceInfo>();
  EXPECT_NE(analysis1, nullptr);

  // Second call should return cached
  auto* analysis2 = am.getAnalysis<DominanceInfo>();
  EXPECT_EQ(analysis1, analysis2);

  Operation::destroy(op);
}

TEST_F(PassTest, AnalysisManagerInvalidate) {
  auto* op = Operation::create(ctx_.get(), "test.op", {}, {});
  AnalysisManager am(op);

  // Compute analysis
  am.getAnalysis<DominanceInfo>();

  // Invalidate
  am.invalidateAnalysis<DominanceInfo>();
  EXPECT_FALSE(am.hasAnalysis<DominanceInfo>());

  Operation::destroy(op);
}

TEST_F(PassTest, AnalysisManagerInvalidateAll) {
  auto* op = Operation::create(ctx_.get(), "test.op", {}, {});
  AnalysisManager am(op);

  // Compute analyses
  am.getAnalysis<DominanceInfo>();
  am.getAnalysis<SymbolTableInfo>();

  // Invalidate all
  am.invalidateAllAnalyses();
  EXPECT_FALSE(am.hasAnalysis<DominanceInfo>());
  EXPECT_FALSE(am.hasAnalysis<SymbolTableInfo>());

  Operation::destroy(op);
}

//===----------------------------------------------------------------------===//
// Main
//===----------------------------------------------------------------------===//

int main(int argc, char** argv) {
  testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
