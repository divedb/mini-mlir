//===- PatternRewriter.h - IR Rewriter -------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the PatternRewriter class for modifying IR during rewrites.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_REWRITE_PATTERNREWRITER_H
#define MINI_MLIR_REWRITE_PATTERNREWRITER_H

#include "mini_mlir/IR/OpBuilder.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Value.h"
#include "mini_mlir/Support/ADT/ArrayRef.h"
#include "mini_mlir/Support/ADT/SmallVector.h"

#include <cassert>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <unordered_set>
#include <vector>

namespace mini_mlir {

class Operation;
class Block;
class Region;
class MLIRContext;
class PatternRewriter;

//===----------------------------------------------------------------------===//
// RewriterBase - Base class for IR rewriters
//===----------------------------------------------------------------------===//

/// RewriterBase - Base class for IR rewriters.
///
/// This class provides the core functionality for modifying IR:
/// - Creating new operations
/// - Erasing operations
/// - Replacing values
/// - Modifying blocks and regions
class RewriterBase : public OpBuilder {
public:
  explicit RewriterBase(MLIRContext* ctx) : OpBuilder(ctx) {}
  explicit RewriterBase(Block* block, bool insertAtStart = false)
      : OpBuilder(block ? (block->getParent() ?
                          block->getParent()->getParentOp() ?
                          block->getParent()->getParentOp()->getContext() : nullptr : nullptr) : nullptr) {
    if (block) {
      if (insertAtStart) {
        setInsertionPointToStart(block);
      } else {
        setInsertionPointToEnd(block);
      }
    }
  }

  //===--------------------------------------------------------------------===//
  // Operation Modification
  //===--------------------------------------------------------------------===//

  /// Erase an operation.
  virtual void eraseOp(Operation* op);

  /// Erase a block and all its operations.
  virtual void eraseBlock(Block* block);

  /// Replace an operation with a new operation.
  template <typename OpT, typename... Args>
  OpT replaceOpWithNewOp(Operation* op, Args&&... args) {
    OpT newOp = create<OpT>(std::forward<Args>(args)...);
    replaceOp(op, newOp.getOperation());
    return newOp;
  }

  /// Replace an operation with another operation.
  virtual void replaceOp(Operation* op, Operation* newOp);

  /// Replace an operation with multiple results.
  virtual void replaceOp(Operation* op, ArrayRef<Value> newValues);

  //===--------------------------------------------------------------------===//
  // Value Modification
  //===--------------------------------------------------------------------===//

  /// Replace all uses of a value with another value.
  virtual void replaceAllUsesWith(Value from, Value to);

  /// Replace all uses of a value with a range of values.
  virtual void replaceAllUsesWith(Value from, ArrayRef<Value> to);

  /// Replace uses of values from one operation with results from another.
  virtual void replaceOpUsesWith(Operation* from, Operation* to);

  //===--------------------------------------------------------------------===//
  // Block Modification
  //===--------------------------------------------------------------------===//

  /// Insert a block into a region.
  virtual void insertBlock(Region* region, Block* block);

  /// Move a block to a new location.
  virtual void moveBlock(Block* block, Region* region, Block* insertBefore);

  /// Merge one block into another.
  /// The source block is erased after the merge.
  virtual void mergeBlocks(Block* source, Block* dest,
                           ArrayRef<Value> argReplacements = {});

  /// Split a block at the given operation.
  /// Returns the new block containing the operations after the split point.
  virtual Block* splitBlock(Block* block, Operation* splitBefore);

  //===--------------------------------------------------------------------===//
  // Region Modification
  //===--------------------------------------------------------------------===//

  /// Inline the operations of one region into another.
  virtual void inlineRegionBefore(Region& from, Region& to, Block* insertBefore);

  /// Clone a region.
  virtual std::unique_ptr<Region> cloneRegion(Region& region);

  //===--------------------------------------------------------------------===//
  // Listener Interface
  //===--------------------------------------------------------------------===//

  /// Listener - Interface for listening to rewriter modifications.
  class Listener {
  public:
    virtual ~Listener() = default;

    /// Called when an operation is inserted.
    virtual void operationInserted(Operation* op) {}

    /// Called before an operation is erased.
    virtual void operationErased(Operation* op) {}

    /// Called when a block is inserted.
    virtual void blockInserted(Block* block) {}

    /// Called before a block is erased.
    virtual void blockErased(Block* block) {}

    /// Called when a value is replaced.
    virtual void valueReplaced(Value from, Value to) {}
  };

  /// Add a listener.
  void addListener(std::unique_ptr<Listener> listener) {
    listeners_.push_back(std::move(listener));
  }

  /// Add a listener by type.
  template <typename ListenerT, typename... Args>
  ListenerT* addListener(Args&&... args) {
    auto listener = std::make_unique<ListenerT>(std::forward<Args>(args)...);
    ListenerT* ptr = listener.get();
    listeners_.push_back(std::move(listener));
    return ptr;
  }

protected:
  /// Notify listeners about an operation insertion.
  void notifyOperationInserted(Operation* op);

  /// Notify listeners before an operation is erased.
  void notifyOperationErased(Operation* op);

  /// Notify listeners about a block insertion.
  void notifyBlockInserted(Block* block);

  /// Notify listeners before a block is erased.
  void notifyBlockErased(Block* block);

  /// Notify listeners about a value replacement.
  void notifyValueReplaced(Value from, Value to);

private:
  std::vector<std::unique_ptr<Listener>> listeners_;
};

//===----------------------------------------------------------------------===//
// PatternRewriter - Rewriter for pattern-based rewrites
//===----------------------------------------------------------------------===//

/// PatternRewriter - A rewriter used by pattern-based rewrite drivers.
///
/// This class extends RewriterBase with additional functionality needed
/// for pattern application:
/// - Tracking modified operations
/// - Rollback support (for greedy rewrites)
/// - Pattern-specific context
class PatternRewriter : public RewriterBase {
public:
  explicit PatternRewriter(MLIRContext* ctx) : RewriterBase(ctx) {}
  explicit PatternRewriter(Block* block, bool insertAtStart = false)
      : RewriterBase(block, insertAtStart) {}

  //===--------------------------------------------------------------------===//
  // Pattern Application
  //===--------------------------------------------------------------------===//

  /// Check if an operation has been modified.
  [[nodiscard]] bool isModified(Operation* op) const {
    return modifiedOps_.find(op) != modifiedOps_.end();
  }

  /// Mark an operation as modified.
  void markModified(Operation* op) {
    modifiedOps_.insert(op);
  }

  /// Clear the modified set.
  void clearModified() {
    modifiedOps_.clear();
  }

  /// Get all modified operations.
  [[nodiscard]] const std::unordered_set<Operation*>& getModifiedOps() const {
    return modifiedOps_;
  }

  //===--------------------------------------------------------------------===//
  // Commit and Rollback
  //===--------------------------------------------------------------------===//

  /// Commit all pending changes.
  virtual void commit() {
    modifiedOps_.clear();
    erasedOps_.clear();
  }

  /// Rollback all pending changes.
  /// Note: This is a simplified version. A full implementation would need
  /// to actually undo the changes.
  virtual void rollback() {
    // In a full implementation, we would restore the IR to its original state
    modifiedOps_.clear();
    erasedOps_.clear();
  }

  //===--------------------------------------------------------------------===//
  // Operation Tracking
  //===--------------------------------------------------------------------===//

  /// Track an operation that will be erased.
  void trackErasedOp(Operation* op) {
    erasedOps_.insert(op);
  }

  /// Check if an operation has been erased.
  [[nodiscard]] bool isErased(Operation* op) const {
    return erasedOps_.find(op) != erasedOps_.end();
  }

  /// Erase an operation (public override).
  void eraseOp(Operation* op) override {
    trackErasedOp(op);
    RewriterBase::eraseOp(op);
  }

protected:
private:
  std::unordered_set<Operation*> modifiedOps_;
  std::unordered_set<Operation*> erasedOps_;
};

//===----------------------------------------------------------------------===//
// IRRewriter - Simple rewriter without pattern tracking
//===----------------------------------------------------------------------===//

/// IRRewriter - A simple rewriter for direct IR manipulation.
///
/// Use this when you don't need pattern tracking or rollback support.
class IRRewriter : public RewriterBase {
public:
  using RewriterBase::RewriterBase;
};

//===----------------------------------------------------------------------===//
// Helper Functions
//===----------------------------------------------------------------------===//

/// Check if an operation is dead (has no uses).
[[nodiscard]] bool isOpDead(Operation* op);

/// Check if an operation is a constant.
[[nodiscard]] bool isConstantOp(Operation* op);

/// Try to fold an operation.
/// Returns the folded values if successful, empty otherwise.
std::optional<SmallVector<Value, 1>> tryToFold(Operation* op, PatternRewriter& rewriter);

} // namespace mini_mlir

#endif // MINI_MLIR_REWRITE_PATTERNREWRITER_H
