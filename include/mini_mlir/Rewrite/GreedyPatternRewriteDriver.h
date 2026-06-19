//===- GreedyPatternRewriteDriver.h - Greedy Rewrite Driver ----*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the greedy pattern rewrite driver.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_REWRITE_GREEDYPATTERNREWRITEDRIVER_H
#define MINI_MLIR_REWRITE_GREEDYPATTERNREWRITEDRIVER_H

#include "mini_mlir/Rewrite/Pattern.h"
#include "mini_mlir/Rewrite/PatternRewriter.h"
#include "mini_mlir/Pass/Pass.h"
#include "mini_mlir/Support/ADT/SmallVector.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace mini_mlir {

class Operation;
class Block;
class Region;
class Module;
class MLIRContext;

//===----------------------------------------------------------------------===//
// GreedyRewriteConfig - Configuration for greedy rewriter
//===----------------------------------------------------------------------===//

/// GreedyRewriteConfig - Configuration options for the greedy rewriter.
struct GreedyRewriteConfig {
  /// Maximum number of iterations to run the rewriter.
  unsigned maxIterations = 10;

  /// Use top-down traversal order.
  bool useTopDownTraversal = true;

  /// Enable folding before applying patterns.
  bool enableFolding = true;

  /// Enable dead code elimination.
  bool enableDCE = true;

  /// Stop after a fixed point is reached.
  bool stopAtFixedPoint = true;

  /// Print IR after each iteration (for debugging).
  bool printAfterEachIteration = false;

  /// Maximum number of rewrites per operation (0 = unlimited).
  unsigned maxRewritesPerOp = 0;
};

//===----------------------------------------------------------------------===//
// GreedyPatternRewriteDriver - Applies patterns greedily
//===----------------------------------------------------------------------===//

/// GreedyPatternRewriteDriver - Applies patterns greedily until fixed point.
///
/// The greedy driver:
/// 1. Traverses the IR in a specified order
/// 2. At each operation, tries to apply matching patterns
/// 3. Applies the highest benefit pattern that matches
/// 4. Repeats until no more changes are made or max iterations reached
class GreedyPatternRewriteDriver {
public:
  /// Create a driver with the given patterns and configuration.
  explicit GreedyPatternRewriteDriver(
      const std::vector<const Pattern*>& patterns,
      const GreedyRewriteConfig& config = GreedyRewriteConfig());

  /// Run the driver on the given operation.
  /// Returns true if any changes were made.
  bool run(Operation* op);

  /// Run the driver on a region.
  bool run(Region* region);

  /// Run the driver on a block.
  bool run(Block* block);

  /// Run the driver on a module.
  bool run(Module* module);

  //===--------------------------------------------------------------------===//
  // Statistics
  //===--------------------------------------------------------------------===//

  /// Get the number of iterations run.
  [[nodiscard]] unsigned getNumIterations() const { return numIterations_; }

  /// Get the number of patterns applied.
  [[nodiscard]] unsigned getNumPatternsApplied() const { return numPatternsApplied_; }

  /// Get the number of operations folded.
  [[nodiscard]] unsigned getNumOpsFolded() const { return numOpsFolded_; }

  /// Get the number of dead operations erased.
  [[nodiscard]] unsigned getNumOpsErased() const { return numOpsErased_; }

  /// Reset statistics.
  void resetStatistics() {
    numIterations_ = 0;
    numPatternsApplied_ = 0;
    numOpsFolded_ = 0;
    numOpsErased_ = 0;
  }

private:
  /// Process a single operation.
  /// Returns true if the operation was modified or erased.
  bool processOperation(Operation* op);

  /// Try to apply a pattern to an operation.
  /// Returns true if a pattern was applied.
  bool tryApplyPattern(Operation* op);

  /// Try to fold an operation.
  /// Returns true if the operation was folded.
  bool tryFold(Operation* op);

  /// Try to eliminate dead code.
  void eliminateDeadCode();

  /// Check if an operation is dead and can be erased.
  [[nodiscard]] bool isDead(Operation* op) const;

  /// Traverse operations in top-down order.
  void traverseTopDown(Operation* op);

  /// Traverse operations in bottom-up order.
  void traverseBottomUp(Operation* op);

  std::vector<const Pattern*> patterns_;
  GreedyRewriteConfig config_;
  PatternRewriter rewriter_;

  // Worklist of operations to process
  std::vector<Operation*> worklist_;

  // Statistics
  unsigned numIterations_ = 0;
  unsigned numPatternsApplied_ = 0;
  unsigned numOpsFolded_ = 0;
  unsigned numOpsErased_ = 0;
};

//===----------------------------------------------------------------------===//
// Standalone Rewrite Functions
//===----------------------------------------------------------------------===//

/// Apply patterns greedily to an operation.
/// Returns true if any changes were made.
bool applyPatternsGreedily(
    Operation* op,
    const std::vector<const Pattern*>& patterns,
    const GreedyRewriteConfig& config = GreedyRewriteConfig());

/// Apply patterns from a PatternSet to an operation.
bool applyPatternsGreedily(
    Operation* op,
    const PatternSet& patterns,
    const GreedyRewriteConfig& config = GreedyRewriteConfig());

/// Apply canonicalization patterns to an operation.
bool canonicalize(Operation* op, const GreedyRewriteConfig& config = GreedyRewriteConfig());

/// Apply constant folding to an operation.
bool foldConstants(Operation* op, const GreedyRewriteConfig& config = GreedyRewriteConfig());

/// Apply dead code elimination to an operation.
bool eliminateDeadCode(Operation* op);

//===----------------------------------------------------------------------===//
// Canonicalization Pass
//===----------------------------------------------------------------------===//

/// CanonicalizationPass - A pass that applies canonicalization patterns.
class CanonicalizationPass : public Pass {
public:
  [[nodiscard]] StringRef getName() const override { return "Canonicalization"; }
  [[nodiscard]] StringRef getArgument() const override { return "canonicalize"; }
  [[nodiscard]] StringRef getDescription() const override {
    return "Apply canonicalization patterns";
  }

  bool run(Operation* op) override;
};

//===----------------------------------------------------------------------===//
// CSE Pass (Common Subexpression Elimination)
//===----------------------------------------------------------------------===//

/// CSEPass - A pass that eliminates common subexpressions.
class CSEPass : public Pass {
public:
  [[nodiscard]] StringRef getName() const override { return "CSE"; }
  [[nodiscard]] StringRef getArgument() const override { return "cse"; }
  [[nodiscard]] StringRef getDescription() const override {
    return "Eliminate common subexpressions";
  }

  bool run(Operation* op) override;
};

//===----------------------------------------------------------------------===//
// DCE Pass (Dead Code Elimination)
//===----------------------------------------------------------------------===//

/// DCEPass - A pass that eliminates dead code.
class DCEPass : public Pass {
public:
  [[nodiscard]] StringRef getName() const override { return "DCE"; }
  [[nodiscard]] StringRef getArgument() const override { return "dce"; }
  [[nodiscard]] StringRef getDescription() const override {
    return "Eliminate dead code";
  }

  bool run(Operation* op) override;
};

//===----------------------------------------------------------------------===//
// Constant Folding Pass
//===----------------------------------------------------------------------===//

/// ConstantFoldingPass - A pass that folds constants.
class ConstantFoldingPass : public Pass {
public:
  [[nodiscard]] StringRef getName() const override { return "ConstantFolding"; }
  [[nodiscard]] StringRef getArgument() const override { return "const-fold"; }
  [[nodiscard]] StringRef getDescription() const override {
    return "Fold constant operations";
  }

  bool run(Operation* op) override;
};

} // namespace mini_mlir

#endif // MINI_MLIR_REWRITE_GREEDYPATTERNREWRITEDRIVER_H
