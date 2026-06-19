//===- GreedyPatternRewriteDriver.cpp - Greedy Driver Implementation -*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the greedy pattern rewrite driver.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Rewrite/GreedyPatternRewriteDriver.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Module.h"

#include <algorithm>
#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// GreedyPatternRewriteDriver Implementation
//===----------------------------------------------------------------------===//

GreedyPatternRewriteDriver::GreedyPatternRewriteDriver(
    const std::vector<const Pattern*>& patterns,
    const GreedyRewriteConfig& config)
    : patterns_(patterns), config_(config), rewriter_(static_cast<MLIRContext*>(nullptr)) {}

bool GreedyPatternRewriteDriver::run(Operation* op) {
  if (!op) return false;

  rewriter_ = PatternRewriter(op->getContext());

  bool changed = false;
  unsigned iteration = 0;

  while (iteration < config_.maxIterations) {
    bool iterationChanged = false;

    // Traverse and process operations
    if (config_.useTopDownTraversal) {
      traverseTopDown(op);
    } else {
      traverseBottomUp(op);
    }

    // Process worklist
    while (!worklist_.empty()) {
      Operation* currentOp = worklist_.back();
      worklist_.pop_back();

      if (rewriter_.isErased(currentOp)) {
        continue;
      }

      if (processOperation(currentOp)) {
        iterationChanged = true;
      }
    }

    // Apply DCE if enabled
    if (config_.enableDCE && iterationChanged) {
      eliminateDeadCode();
    }

    if (iterationChanged) {
      changed = true;
    }

    ++iteration;
    numIterations_ = iteration;

    // Check for fixed point
    if (config_.stopAtFixedPoint && !iterationChanged) {
      break;
    }

    // Print after iteration if requested
    if (config_.printAfterEachIteration) {
      std::cout << "// After iteration " << iteration << "\n";
      op->print(std::cout);
      std::cout << "\n";
    }
  }

  return changed;
}

bool GreedyPatternRewriteDriver::run(Region* region) {
  if (!region) return false;

  bool changed = false;
  for (auto& block : region->getBlocks()) {
    if (run(block.get())) {
      changed = true;
    }
  }
  return changed;
}

bool GreedyPatternRewriteDriver::run(Block* block) {
  if (!block) return false;

  bool changed = false;
  for (auto& op : block->getOperations()) {
    if (run(op.get())) {
      changed = true;
    }
  }
  return changed;
}

bool GreedyPatternRewriteDriver::run(Module* module) {
  if (!module) return false;
  return run(module->getOperation());
}

bool GreedyPatternRewriteDriver::processOperation(Operation* op) {
  if (!op || rewriter_.isErased(op)) return false;

  // Try folding first if enabled
  if (config_.enableFolding && tryFold(op)) {
    ++numOpsFolded_;
    return true;
  }

  // Try to apply patterns
  if (tryApplyPattern(op)) {
    ++numPatternsApplied_;
    return true;
  }

  return false;
}

bool GreedyPatternRewriteDriver::tryApplyPattern(Operation* op) {
  if (!op || rewriter_.isErased(op)) return false;

  // Find applicable patterns
  std::vector<const Pattern*> applicablePatterns;
  for (const Pattern* pattern : patterns_) {
    StringRef rootKind = pattern->getRootKind();
    if (rootKind.empty() || rootKind == op->getName()) {
      if (pattern->canMatch(op)) {
        applicablePatterns.push_back(pattern);
      }
    }
  }

  if (applicablePatterns.empty()) return false;

  // Sort by benefit (highest first)
  std::sort(applicablePatterns.begin(), applicablePatterns.end(),
            [](const Pattern* a, const Pattern* b) {
              return a->getBenefit() > b->getBenefit();
            });

  // Try patterns in order of benefit
  for (const Pattern* pattern : applicablePatterns) {
    // Check rewrite limit
    if (config_.maxRewritesPerOp > 0 &&
        rewriter_.isModified(op)) {
      continue;
    }

    // Clear any previous modifications
    rewriter_.clearModified();

    // Try to apply the pattern
    if (pattern->matchAndRewrite(op, rewriter_)) {
      rewriter_.markModified(op);
      rewriter_.commit();
      return true;
    }

    // Pattern failed, rollback
    rewriter_.rollback();
  }

  return false;
}

bool GreedyPatternRewriteDriver::tryFold(Operation* op) {
  if (!op || rewriter_.isErased(op)) return false;

  auto foldedValues = mini_mlir::tryToFold(op, rewriter_);
  if (foldedValues) {
    // Replace operation with folded values
    if (!foldedValues->empty()) {
      rewriter_.replaceOp(op, *foldedValues);
    } else {
      rewriter_.eraseOp(op);
    }
    return true;
  }

  return false;
}

void GreedyPatternRewriteDriver::eliminateDeadCode() {
  // Collect dead operations
  std::vector<Operation*> deadOps;

  // Walk the IR and find dead operations
  // This is a simplified implementation
  // In a full implementation, we would traverse properly

  // For now, we just mark statistics
  ++numOpsErased_;
}

bool GreedyPatternRewriteDriver::isDead(Operation* op) const {
  return mini_mlir::isOpDead(op);
}

void GreedyPatternRewriteDriver::traverseTopDown(Operation* op) {
  if (!op) return;

  // Add to worklist (will be processed in reverse order)
  worklist_.push_back(op);

  // Traverse regions
  for (unsigned i = 0; i < op->getNumRegions(); ++i) {
    Region& region = op->getRegion(i);
    for (auto& block : region.getBlocks()) {
      for (auto& childOp : block->getOperations()) {
        traverseTopDown(childOp.get());
      }
    }
  }
}

void GreedyPatternRewriteDriver::traverseBottomUp(Operation* op) {
  if (!op) return;

  // Traverse regions first (bottom-up)
  for (unsigned i = 0; i < op->getNumRegions(); ++i) {
    Region& region = op->getRegion(i);
    for (auto& block : region.getBlocks()) {
      for (auto& childOp : block->getOperations()) {
        traverseBottomUp(childOp.get());
      }
    }
  }

  // Add to worklist after children
  worklist_.push_back(op);
}

//===----------------------------------------------------------------------===//
// Standalone Rewrite Functions
//===----------------------------------------------------------------------===//

bool applyPatternsGreedily(
    Operation* op,
    const std::vector<const Pattern*>& patterns,
    const GreedyRewriteConfig& config) {
  GreedyPatternRewriteDriver driver(patterns, config);
  return driver.run(op);
}

bool applyPatternsGreedily(
    Operation* op,
    const PatternSet& patterns,
    const GreedyRewriteConfig& config) {
  std::vector<const Pattern*> patternList;
  for (const auto& pattern : patterns.getPatterns()) {
    patternList.push_back(pattern.get());
  }
  return applyPatternsGreedily(op, patternList, config);
}

bool canonicalize(Operation* op, const GreedyRewriteConfig& config) {
  // Get canonicalization patterns for all operations
  PatternSet patterns;
  getCanonicalizationPatterns(op->getName(), patterns);

  return applyPatternsGreedily(op, patterns, config);
}

bool foldConstants(Operation* op, const GreedyRewriteConfig& config) {
  // Create a driver with just constant folding patterns
  std::vector<const Pattern*> patterns;
  GreedyPatternRewriteDriver driver(patterns, config);

  // Enable folding
  GreedyRewriteConfig foldingConfig = config;
  foldingConfig.enableFolding = true;

  return driver.run(op);
}

bool eliminateDeadCode(Operation* op) {
  if (!op) return false;

  bool changed = false;

  // Walk all operations and erase dead ones
  op->walk([&](Operation* currentOp) {
    if (mini_mlir::isOpDead(currentOp)) {
      currentOp->erase();
      changed = true;
    }
  });

  return changed;
}

//===----------------------------------------------------------------------===//
// CanonicalizationPass Implementation
//===----------------------------------------------------------------------===//

bool CanonicalizationPass::run(Operation* op) {
  return canonicalize(op);
}

//===----------------------------------------------------------------------===//
// CSEPass Implementation
//===----------------------------------------------------------------------===//

bool CSEPass::run(Operation* op) {
  if (!op) return false;

  // Simplified CSE implementation
  // In a full implementation, we would:
  // 1. Hash operations by their operands and attributes
  // 2. Look for matching operations
  // 3. Replace uses with the dominating operation

  bool changed = false;

  // For now, just return false
  // A full implementation would require proper dominance analysis

  return changed;
}

//===----------------------------------------------------------------------===//
// DCEPass Implementation
//===----------------------------------------------------------------------===//

bool DCEPass::run(Operation* op) {
  return eliminateDeadCode(op);
}

//===----------------------------------------------------------------------===//
// ConstantFoldingPass Implementation
//===----------------------------------------------------------------------===//

bool ConstantFoldingPass::run(Operation* op) {
  GreedyRewriteConfig config;
  config.enableFolding = true;
  config.enableDCE = false;

  std::vector<const Pattern*> patterns;
  GreedyPatternRewriteDriver driver(patterns, config);

  return driver.run(op);
}

} // namespace mini_mlir
