//===- Block.h - Basic Block -----------------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Block class, which represents a basic block in the IR.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_BLOCK_H
#define MINI_MLIR_IR_BLOCK_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/ArrayRef.h"
#include "mini_mlir/IR/Value.h"
#include "mini_mlir/IR/Type.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace mini_mlir {

class Operation;
class Region;
class BlockArgument;

//===----------------------------------------------------------------------===//
// Block - Represents a basic block in the IR
//===----------------------------------------------------------------------===//

/// Block - A basic block in the IR.
/// A Block contains:
/// - A list of block arguments (SSA values that are parameters to the block)
/// - A list of operations (the body of the block)
///
/// The last operation in a block is typically a terminator.
class Block {
public:
  using OpListType = std::vector<std::unique_ptr<Operation>>;

  Block() = default;
  explicit Block(StringRef label) : label_(label) {}
  ~Block();

  // Non-copyable
  Block(const Block&) = delete;
  Block& operator=(const Block&) = delete;

  //===--------------------------------------------------------------------===//
  // Block Arguments
  //===--------------------------------------------------------------------===//

  /// Add a block argument.
  BlockArgument* addArgument(Type type);

  /// Add block arguments from a list of types.
  void addArguments(ArrayRef<Type> types);

  /// Get the number of arguments.
  [[nodiscard]] unsigned getNumArguments() const {
    return static_cast<unsigned>(arguments_.size());
  }

  /// Get the argument at index i.
  [[nodiscard]] BlockArgument* getArgument(unsigned i) {
    assert(i < arguments_.size() && "argument index out of range");
    return arguments_[i].get();
  }

  /// Get all arguments.
  [[nodiscard]] ArrayRef<std::unique_ptr<BlockArgument>> getArguments() const {
    return arguments_;
  }

  /// Get the argument types.
  [[nodiscard]] std::vector<Type> getArgumentTypes() const;

  //===--------------------------------------------------------------------===//
  // Operations
  //===--------------------------------------------------------------------===//

  /// Get the number of operations.
  [[nodiscard]] unsigned getNumOperations() const {
    return static_cast<unsigned>(operations_.size());
  }

  /// Check if the block is empty (no operations).
  [[nodiscard]] bool empty() const { return operations_.empty(); }

  /// Get the first operation.
  [[nodiscard]] Operation* front() const {
    return operations_.empty() ? nullptr : operations_.front().get();
  }

  /// Get the last operation.
  [[nodiscard]] Operation* back() const {
    return operations_.empty() ? nullptr : operations_.back().get();
  }

  /// Get all operations.
  [[nodiscard]] OpListType& getOperations() { return operations_; }
  [[nodiscard]] const OpListType& getOperations() const { return operations_; }

  /// Insert an operation at the end.
  void push_back(Operation* op);

  /// Insert an operation at the beginning.
  void push_front(Operation* op);

  /// Insert an operation before the given operation.
  void insert(Operation* before, Operation* op);

  /// Remove an operation from the block (does not delete).
  Operation* remove(Operation* op);

  /// Erase an operation (remove and delete).
  void erase(Operation* op);

  /// Clear all operations.
  void clear();

  //===--------------------------------------------------------------------===//
  // Parent Region
  //===--------------------------------------------------------------------===//

  /// Get the parent region.
  [[nodiscard]] Region* getParent() const { return parent_; }

  /// Check if this block is the entry block of its parent region.
  [[nodiscard]] bool isEntryBlock() const;

  //===--------------------------------------------------------------------===//
  // Successors (for CFG)
  //===--------------------------------------------------------------------===//

  /// Get the number of successors.
  [[nodiscard]] unsigned getNumSuccessors() const;

  /// Get the successor at index i.
  [[nodiscard]] Block* getSuccessor(unsigned i) const;

  //===--------------------------------------------------------------------===//
  // Label
  //===--------------------------------------------------------------------===//

  /// Set the block label (e.g., "bb0", "bb1").
  void setLabel(StringRef label) { label_ = label.str(); }

  /// Get the block label.
  [[nodiscard]] StringRef getLabel() const { return label_; }

  //===--------------------------------------------------------------------===//
  // Printing
  //===--------------------------------------------------------------------===//

  void print(raw_ostream& os) const;
  void dump() const;

private:
  std::vector<std::unique_ptr<BlockArgument>> arguments_;
  OpListType operations_;
  Region* parent_ = nullptr;
  std::string label_;

  friend class Region;
  friend class Operation;
};

//===----------------------------------------------------------------------===//
// BlockArgument - A block argument (SSA value)
//===----------------------------------------------------------------------===//

/// BlockArgument - Represents an SSA value that is a parameter to a block.
class BlockArgument : public Value {
public:
  using Value::Value;

  static ValueKind getValueKind() { return ValueKind::BlockArgument; }

  /// Get the owner block.
  [[nodiscard]] Block* getOwner() const;

  /// Get the argument number.
  [[nodiscard]] unsigned getArgNumber() const;

  friend class Block;
};

} // namespace mini_mlir

#endif // MINI_MLIR_IR_BLOCK_H
