//===- PatternRewriter.cpp - Pattern Rewriter Implementation ----*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the PatternRewriter class.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Rewrite/PatternRewriter.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"

#include <algorithm>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// RewriterBase Implementation
//===----------------------------------------------------------------------===//

void RewriterBase::eraseOp(Operation* op) {
  if (!op) return;

  notifyOperationErased(op);

  // Remove from parent block
  if (Block* block = op->getParentBlock()) {
    block->erase(op);
  } else {
    Operation::destroy(op);
  }
}

void RewriterBase::eraseBlock(Block* block) {
  if (!block) return;

  notifyBlockErased(block);

  // Erase all operations in the block
  while (!block->empty()) {
    eraseOp(block->back());
  }

  // Remove block from parent region
  if (Region* region = block->getParent()) {
    region->erase(block);
  } else {
    delete block;
  }
}

void RewriterBase::replaceOp(Operation* op, Operation* newOp) {
  if (!op || !newOp) return;

  // Insert the new op before the old op in the parent block
  if (Block* block = op->getParentBlock()) {
    block->insert(op, newOp);
  }

  // Manually replace uses of old results with new results in the parent block
  // This works without use tracking by scanning all operands in the block
  if (Block* block = newOp->getParentBlock()) {
    unsigned numResults = std::min(op->getNumResults(), newOp->getNumResults());
    for (unsigned i = 0; i < numResults; ++i) {
      Value oldVal = op->getResult(i);
      Value newVal = newOp->getResult(i);
      // Scan all operations in the block (after the new op) for uses
      bool foundSelf = false;
      for (auto& opPtr : block->getOperations()) {
        Operation* current = opPtr.get();
        if (current == newOp && !foundSelf) {
          foundSelf = true;
          continue; // skip the new op itself (it might reference old values)
        }
        for (unsigned j = 0; j < current->getNumOperands(); ++j) {
          if (current->getOperand(j) == oldVal) {
            current->setOperand(j, newVal);
          }
        }
      }
    }
  }

  // Erase the old operation
  eraseOp(op);
}

void RewriterBase::replaceOp(Operation* op, ArrayRef<Value> newValues) {
  if (!op) return;

  // Replace all uses of results
  unsigned numResults = static_cast<unsigned>(std::min<size_t>(op->getNumResults(), newValues.size()));
  for (unsigned i = 0; i < numResults; ++i) {
    replaceAllUsesWith(op->getResult(i), newValues[i]);
  }

  // Erase the old operation
  eraseOp(op);
}

void RewriterBase::replaceAllUsesWith(Value from, Value to) {
  if (from.isInvalid() || to.isInvalid()) return;

  notifyValueReplaced(from, to);
  from.replaceAllUsesWith(to);
}

void RewriterBase::replaceAllUsesWith(Value from, ArrayRef<Value> to) {
  // This is a simplified implementation
  // In a full implementation, we would handle the case where one value
  // is replaced by multiple values
  if (!to.empty()) {
    replaceAllUsesWith(from, to[0]);
  }
}

void RewriterBase::replaceOpUsesWith(Operation* from, Operation* to) {
  if (!from || !to) return;

  unsigned numResults = static_cast<unsigned>(std::min<size_t>(from->getNumResults(), to->getNumResults()));
  for (unsigned i = 0; i < numResults; ++i) {
    replaceAllUsesWith(from->getResult(i), to->getResult(i));
  }
}

void RewriterBase::insertBlock(Region* region, Block* block) {
  if (!region || !block) return;

  notifyBlockInserted(block);
  region->push_back(block);
}

void RewriterBase::moveBlock(Block* block, Region* region, Block* insertBefore) {
  if (!block || !region) return;

  // Remove from current region
  if (Region* currentRegion = block->getParent()) {
    currentRegion->remove(block);
  }

  // Insert into new region
  if (insertBefore) {
    region->insert(insertBefore, block);
  } else {
    region->push_back(block);
  }
}

void RewriterBase::mergeBlocks(Block* source, Block* dest, ArrayRef<Value> argReplacements) {
  if (!source || !dest) return;

  // Replace block arguments with replacement values
  for (unsigned i = 0; i < source->getNumArguments() && i < argReplacements.size(); ++i) {
    BlockArgument* arg = source->getArgument(i);
    // Use the arg directly - BlockArgument inherits from Value
    arg->replaceAllUsesWith(argReplacements[i]);
  }

  // Move all operations from source to dest
  while (!source->empty()) {
    Operation* op = source->front();
    source->remove(op);
    dest->push_back(op);
  }

  // Erase the now-empty source block
  eraseBlock(source);
}

Block* RewriterBase::splitBlock(Block* block, Operation* splitBefore) {
  if (!block || !splitBefore) return nullptr;

  // Create a new block
  Block* newBlock = new Block();

  // Move operations after split point to new block
  // In a full implementation, we would properly handle this

  // Insert new block after original
  if (Region* region = block->getParent()) {
    // Find the position to insert
    // For now, just push to end
    region->push_back(newBlock);
  }

  notifyBlockInserted(newBlock);
  return newBlock;
}

void RewriterBase::inlineRegionBefore(Region& from, Region& to, Block* insertBefore) {
  // Move all blocks from 'from' to 'to'
  while (!from.empty()) {
    Block* frontBlock = from.front();
    Block* block = from.remove(frontBlock);
    if (insertBefore) {
      to.insert(insertBefore, block);
    } else {
      to.push_back(block);
    }
  }
}

std::unique_ptr<Region> RewriterBase::cloneRegion(Region& region) {
  auto clonedRegion = std::make_unique<Region>();

  // In a full implementation, we would clone all blocks and operations
  // For now, just return an empty region

  return clonedRegion;
}

//===----------------------------------------------------------------------===//
// RewriterBase Listener Notifications
//===----------------------------------------------------------------------===//

void RewriterBase::notifyOperationInserted(Operation* op) {
  for (auto& listener : listeners_) {
    listener->operationInserted(op);
  }
}

void RewriterBase::notifyOperationErased(Operation* op) {
  for (auto& listener : listeners_) {
    listener->operationErased(op);
  }
}

void RewriterBase::notifyBlockInserted(Block* block) {
  for (auto& listener : listeners_) {
    listener->blockInserted(block);
  }
}

void RewriterBase::notifyBlockErased(Block* block) {
  for (auto& listener : listeners_) {
    listener->blockErased(block);
  }
}

void RewriterBase::notifyValueReplaced(Value from, Value to) {
  for (auto& listener : listeners_) {
    listener->valueReplaced(from, to);
  }
}

//===----------------------------------------------------------------------===//
// Helper Functions
//===----------------------------------------------------------------------===//

bool isOpDead(Operation* op) {
  if (!op) return true;

  // An operation is dead if:
  // 1. It has no results, or
  // 2. All its results have no uses

  if (op->getNumResults() == 0) {
    // Operations with no results are not necessarily dead
    // (they may have side effects)
    return false;
  }

  // Check if all results have no uses
  for (unsigned i = 0; i < op->getNumResults(); ++i) {
    Value result = op->getResult(i);
    if (result.isValid() && result.isUsed()) {
      return false;
    }
  }

  return true;
}

bool isConstantOp(Operation* op) {
  if (!op) return false;

  StringRef name = op->getName();
  return name == "arith.constant" ||
         name == "std.constant" ||
         name == "builtin.constant";
}

std::optional<SmallVector<Value, 1>> tryToFold(Operation* op, PatternRewriter& rewriter) {
  if (!op) return std::nullopt;

  // Check for constant operations
  if (!isConstantOp(op)) {
    return std::nullopt;
  }

  // For constant operations, we could try to evaluate them
  // This is a simplified implementation

  return std::nullopt;
}

} // namespace mini_mlir
