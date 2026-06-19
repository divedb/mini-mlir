//===- Operation.h - SSA Operation -----------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Operation class, which represents an SSA operation.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_OPERATION_H
#define MINI_MLIR_IR_OPERATION_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/Support/ADT/ArrayRef.h"
#include "mini_mlir/IR/Value.h"
#include "mini_mlir/IR/Type.h"
#include "mini_mlir/IR/Attribute.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Block.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <vector>

namespace mini_mlir {

class Block;
class Region;
class MLIRContext;
class OperationName;

//===----------------------------------------------------------------------===//
// OperandStorage - Storage for operation operands
//===----------------------------------------------------------------------===//

class OperandStorage {
public:
  OperandStorage() = default;

  void init(ArrayRef<Value> operands) {
    operands_.assign(operands.begin(), operands.end());
  }

  [[nodiscard]] unsigned size() const { return static_cast<unsigned>(operands_.size()); }
  [[nodiscard]] bool empty() const { return operands_.empty(); }

  [[nodiscard]] Value get(unsigned i) const {
    assert(i < operands_.size() && "operand index out of range");
    return operands_[i];
  }

  void set(unsigned i, Value value) {
    assert(i < operands_.size() && "operand index out of range");
    operands_[i] = value;
  }

  [[nodiscard]] ArrayRef<Value> getAll() const { return operands_; }

private:
  std::vector<Value> operands_;
};

//===----------------------------------------------------------------------===//
// ResultStorage - Storage for operation results
//===----------------------------------------------------------------------===//

class ResultStorage {
public:
  ResultStorage() = default;

  void init(ArrayRef<Type> types, Operation* owner);

  [[nodiscard]] unsigned size() const { return static_cast<unsigned>(resultStorages_.size()); }
  [[nodiscard]] bool empty() const { return resultStorages_.empty(); }

  [[nodiscard]] Value getResult(unsigned i) const;
  [[nodiscard]] ArrayRef<Type> getTypes() const { return types_; }

private:
  std::vector<Type> types_;
  std::vector<std::unique_ptr<OpResultStorage>> resultStorages_;
};

//===----------------------------------------------------------------------===//
// Operation - Represents an SSA operation
//===----------------------------------------------------------------------===//

/// Operation - Represents an SSA operation in the IR.
/// An operation has:
/// - A name (operation name like "arith.addi")
/// - Zero or more operands (input values)
/// - Zero or more results (output values)
/// - Zero or more regions (for operations like "scf.for")
/// - Zero or more attributes
/// - A location (for diagnostics)
class Operation {
public:
  /// Create a new operation.
  static Operation* create(MLIRContext* ctx, StringRef name,
                          ArrayRef<Value> operands,
                          ArrayRef<Type> resultTypes,
                          ArrayRef<NamedAttribute> attributes = {});

  /// Destroy an operation.
  static void destroy(Operation* op);

  /// Get the operation name.
  [[nodiscard]] StringRef getName() const { return name_; }

  /// Get the MLIR context.
  [[nodiscard]] MLIRContext* getContext() const { return context_; }

  //===--------------------------------------------------------------------===//
  // Operands
  //===--------------------------------------------------------------------===//

  [[nodiscard]] unsigned getNumOperands() const { return operands_.size(); }
  [[nodiscard]] Value getOperand(unsigned i) const { return operands_.get(i); }
  void setOperand(unsigned i, Value value);
  [[nodiscard]] ArrayRef<Value> getOperands() const { return operands_.getAll(); }

  //===--------------------------------------------------------------------===//
  // Results
  //===--------------------------------------------------------------------===//

  [[nodiscard]] unsigned getNumResults() const { return results_.size(); }
  [[nodiscard]] Value getResult(unsigned i) const { return results_.getResult(i); }
  [[nodiscard]] ArrayRef<Type> getResultTypes() const { return results_.getTypes(); }

  //===--------------------------------------------------------------------===//
  // Attributes
  //===--------------------------------------------------------------------===//

  [[nodiscard]] unsigned getNumAttributes() const;
  [[nodiscard]] Attribute getAttribute(StringRef name) const;
  [[nodiscard]] bool hasAttribute(StringRef name) const;
  void setAttribute(StringRef name, Attribute value);

  [[nodiscard]] DictionaryAttr getAttrDictionary() const;

  //===--------------------------------------------------------------------===//
  // Regions
  //===--------------------------------------------------------------------===//

  [[nodiscard]] unsigned getNumRegions() const { return static_cast<unsigned>(regions_.size()); }
  [[nodiscard]] Region& getRegion(unsigned i);
  [[nodiscard]] const Region& getRegion(unsigned i) const;

  /// Add a region to this operation.
  void addRegion(std::unique_ptr<Region> region);

  /// Get mutable regions.
  std::vector<std::unique_ptr<Region>>& getRegions() { return regions_; }

  //===--------------------------------------------------------------------===//
  // Successors
  //===--------------------------------------------------------------------===//

  /// Get the number of successors.
  [[nodiscard]] unsigned getNumSuccessors() const {
    return static_cast<unsigned>(successors_.size());
  }

  /// Get a successor block.
  [[nodiscard]] Block* getSuccessor(unsigned i) const {
    assert(i < successors_.size() && "successor index out of range");
    return successors_[i];
  }

  /// Set a successor block.
  void setSuccessor(unsigned i, Block* block) {
    assert(i < successors_.size() && "successor index out of range");
    successors_[i] = block;
  }

  /// Add a successor block.
  void addSuccessor(Block* block) { successors_.push_back(block); }

  /// Remove all successors.
  void clearSuccessors() { successors_.clear(); }

  //===--------------------------------------------------------------------===//
  // Blocks
  //===--------------------------------------------------------------------===//

  /// Get the parent block (nullptr if not in a block).
  [[nodiscard]] Block* getParentBlock() const { return parentBlock_; }

  /// Get the parent region (nullptr if not in a region).
  [[nodiscard]] Region* getParentRegion() const;

  //===--------------------------------------------------------------------===//
  // Order in Block
  //===--------------------------------------------------------------------===//

  /// Get the next operation in the block.
  [[nodiscard]] Operation* getNextNode() const { return nextNode_; }

  /// Get the previous operation in the block.
  [[nodiscard]] Operation* getPrevNode() const { return prevNode_; }

  /// Remove this operation from its parent block.
  void remove();

  /// Erase this operation and delete it.
  void erase();

  //===--------------------------------------------------------------------===//
  // Printing
  //===--------------------------------------------------------------------===//

  void print(raw_ostream& os) const;
  void dump() const;

  //===--------------------------------------------------------------------===//
  // Walk for traversing the IR
  //===--------------------------------------------------------------------===//

  template <typename Func>
  void walk(Func&& callback) {
    // First visit this operation
    callback(this);

    // Then walk all regions
    for (auto& region : regions_) {
      for (auto& block : region->getBlocks()) {
        for (auto& op : block->getOperations()) {
          op->walk(callback);
        }
      }
    }
  }

  // Make destructor public for unique_ptr compatibility
  ~Operation();

private:
  Operation(MLIRContext* ctx, StringRef name,
            ArrayRef<Type> resultTypes);

  // Non-copyable
  Operation(const Operation&) = delete;
  Operation& operator=(const Operation&) = delete;

  MLIRContext* context_;
  StringRef name_;
  OperandStorage operands_;
  ResultStorage results_;
  DictionaryAttr attributes_;
  std::vector<std::unique_ptr<Region>> regions_;
  std::vector<Block*> successors_;
  Block* parentBlock_ = nullptr;
  Operation* prevNode_ = nullptr;
  Operation* nextNode_ = nullptr;

  friend class Block;
  friend class Region;
};

//===----------------------------------------------------------------------===//
// OpResult - Result of an operation
//===----------------------------------------------------------------------===//

class OpResult : public Value {
public:
  using Value::Value;

  static ValueKind getValueKind() { return ValueKind::OpResult; }

  /// Create an OpResult from its storage.
  static OpResult get(OpResultStorage* storage) {
    return OpResult(storage);
  }

  [[nodiscard]] Operation* getOwner() const;
  [[nodiscard]] unsigned getResultNumber() const;
};

//===----------------------------------------------------------------------===//
// OperationName - Unique'd operation name
//===----------------------------------------------------------------------===//

class OperationName {
public:
  OperationName() : name_() {}
  explicit OperationName(StringRef name) : name_(name) {}

  [[nodiscard]] StringRef getStringRef() const { return name_; }
  [[nodiscard]] bool empty() const { return name_.empty(); }

  bool operator==(const OperationName& other) const { return name_ == other.name_; }
  bool operator!=(const OperationName& other) const { return name_ != other.name_; }
  bool operator<(const OperationName& other) const { return name_ < other.name_; }

private:
  StringRef name_;
};

} // namespace mini_mlir

#endif // MINI_MLIR_IR_OPERATION_H
