//===- AnalysisManager.cpp - Analysis Manager Implementation ----*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the AnalysisManager class.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Pass/AnalysisManager.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Value.h"

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// AnalysisManager Implementation
//===----------------------------------------------------------------------===//

AnalysisManager::AnalysisManager(Operation* op) : operation_(op) {
  assert(op && "operation cannot be null");
}

MLIRContext* AnalysisManager::getContext() const {
  return operation_ ? operation_->getContext() : nullptr;
}

AnalysisManager AnalysisManager::getChildAnalysisManager(Operation* child) {
  // Create a new analysis manager for the child operation
  return AnalysisManager(child);
}

AnalysisManager* AnalysisManager::getParentAnalysisManager() {
  // In a full implementation, we'd track parent analysis managers
  return nullptr;
}

//===----------------------------------------------------------------------===//
// DominanceInfo Implementation
//===----------------------------------------------------------------------===//

void DominanceInfo::compute(AnalysisManager* am) {
  // Simplified dominance computation
  // In a full implementation, this would:
  // 1. Build the CFG
  // 2. Compute dominator tree
  // 3. Store dominance information
}

bool DominanceInfo::dominates(Block* a, Block* b) const {
  // Simplified dominance check
  // In a full implementation, this would query the dominator tree
  return a == b;
}

bool DominanceInfo::dominates(Value value, Operation* use) const {
  // Simplified value dominance check
  // A value dominates a use if:
  // 1. The value is a block argument and the use is in that block
  // 2. The value is an operation result and the defining operation dominates the use

  if (!value.isValid() || !use) {
    return false;
  }

  // Get the defining operation
  Operation* defOp = value.getDefiningOp();
  if (!defOp) {
    // Block argument - check if use is in the same block
    Block* parentBlock = value.getParentBlock();
    Block* useBlock = use->getParentBlock();
    return parentBlock == useBlock;
  }

  // Check if defining operation dominates use
  Block* defBlock = defOp->getParentBlock();
  Block* useBlock = use->getParentBlock();

  if (defBlock != useBlock) {
    // Different blocks - need full dominance analysis
    return dominates(defBlock, useBlock);
  }

  // Same block - check if def comes before use
  for (Operation* curr = use; curr; curr = curr->getPrevNode()) {
    if (curr == defOp) {
      return true;
    }
  }

  return false;
}

//===----------------------------------------------------------------------===//
// SymbolTableInfo Implementation
//===----------------------------------------------------------------------===//

void SymbolTableInfo::compute(AnalysisManager* am) {
  // Build symbol table from operation
  // In a full implementation, this would walk the IR and collect all symbols
}

Operation* SymbolTableInfo::lookup(StringRef name) const {
  auto it = symbols_.find(name.str());
  return it != symbols_.end() ? it->second : nullptr;
}

void SymbolTableInfo::addSymbol(Operation* op) {
  if (!op) return;

  // Get symbol name from operation
  // In a full implementation, this would get the symbol name attribute
}

void SymbolTableInfo::removeSymbol(Operation* op) {
  if (!op) return;

  // Remove symbol from table
  // In a full implementation, this would get the symbol name and remove it
}

} // namespace mini_mlir
