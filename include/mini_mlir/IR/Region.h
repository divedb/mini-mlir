//===- Region.h - Region ---------------------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Region class, which represents a region in the IR.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_REGION_H
#define MINI_MLIR_IR_REGION_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/ArrayRef.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

namespace mini_mlir {

class Block;
class Operation;

using raw_ostream = std::ostream;

//===----------------------------------------------------------------------===//
// Region - A region contains a list of blocks
//===----------------------------------------------------------------------===//

/// Region - Represents a region in the IR.
/// A Region is a list of blocks that form a CFG. Regions are used by
/// operations that need to contain structured control flow (like functions,
/// loops, conditionals, etc.).
///
/// A Region has:
/// - A list of blocks (the first block is the entry block)
/// - An optional parent operation
class Region {
public:
  using BlockListType = std::vector<std::unique_ptr<Block>>;

  Region() = default;
  ~Region();

  // Non-copyable
  Region(const Region&) = delete;
  Region& operator=(const Region&) = delete;

  // Movable
  Region(Region&&) = default;
  Region& operator=(Region&&) = default;

  //===--------------------------------------------------------------------===//
  // Blocks
  //===--------------------------------------------------------------------===//

  /// Get the number of blocks.
  [[nodiscard]] unsigned getNumBlocks() const {
    return static_cast<unsigned>(blocks_.size());
  }

  /// Check if the region is empty.
  [[nodiscard]] bool empty() const { return blocks_.empty(); }

  /// Get the entry block (first block).
  [[nodiscard]] Block* getEntryBlock() {
    return blocks_.empty() ? nullptr : blocks_.front().get();
  }
  [[nodiscard]] const Block* getEntryBlock() const {
    return blocks_.empty() ? nullptr : blocks_.front().get();
  }

  /// Get the front block.
  [[nodiscard]] Block* front() { return getEntryBlock(); }
  [[nodiscard]] const Block* front() const { return getEntryBlock(); }

  /// Get the back block.
  [[nodiscard]] Block* back() {
    return blocks_.empty() ? nullptr : blocks_.back().get();
  }
  [[nodiscard]] const Block* back() const {
    return blocks_.empty() ? nullptr : blocks_.back().get();
  }

  /// Get all blocks.
  [[nodiscard]] BlockListType& getBlocks() { return blocks_; }
  [[nodiscard]] const BlockListType& getBlocks() const { return blocks_; }

  /// Push a block to the back.
  void push_back(Block* block);

  /// Push a block to the front.
  void push_front(Block* block);

  /// Insert a block at a specific position.
  void insert(Block* before, Block* block);

  /// Remove a block (does not delete).
  Block* remove(Block* block);

  /// Erase a block (remove and delete).
  void erase(Block* block);

  /// Clear all blocks.
  void clear();

  //===--------------------------------------------------------------------===//
  // Parent Operation
  //===--------------------------------------------------------------------===//

  /// Get the parent operation.
  [[nodiscard]] Operation* getParentOp() const { return parentOp_; }

  //===--------------------------------------------------------------------===//
  // Iteration
  //===--------------------------------------------------------------------===//

  /// Iterator over blocks.
  using iterator = BlockListType::iterator;
  using const_iterator = BlockListType::const_iterator;

  iterator begin() { return blocks_.begin(); }
  iterator end() { return blocks_.end(); }
  const_iterator begin() const { return blocks_.begin(); }
  const_iterator end() const { return blocks_.end(); }

  //===--------------------------------------------------------------------===//
  // Printing
  //===--------------------------------------------------------------------===//

  void print(raw_ostream& os) const;
  void dump() const;

private:
  BlockListType blocks_;
  Operation* parentOp_ = nullptr;

  friend class Operation;
  friend class Block;
};

} // namespace mini_mlir

#endif // MINI_MLIR_IR_REGION_H
