//===- Value.h - SSA Value ------------------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Value class, which represents an SSA value in the IR.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_VALUE_H
#define MINI_MLIR_IR_VALUE_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/IR/Type.h"

#include <cassert>
#include <cstddef>
#include <cstdint>

namespace mini_mlir {

class Operation;
class Block;
class BlockArgument;
class OpResult;

//===----------------------------------------------------------------------===//
// ValueKind - Enum for different value kinds
//===----------------------------------------------------------------------===//

enum class ValueKind : uint8_t {
  BlockArgument,  // Value is a block argument
  OpResult,       // Value is a result of an operation
};

//===----------------------------------------------------------------------===//
// Value - Base class for SSA values
//===----------------------------------------------------------------------===//

/// Value - Represents an SSA value in the IR.
/// A Value is either a BlockArgument (a parameter to a Block) or an
/// OpResult (a result produced by an Operation).
class Value {
public:
  Value() : storage_(nullptr) {}

  /// Check if this value is valid.
  [[nodiscard]] bool isValid() const { return storage_ != nullptr; }
  [[nodiscard]] bool isInvalid() const { return storage_ == nullptr; }
  explicit operator bool() const { return isValid(); }

  /// Get the type of this value.
  [[nodiscard]] Type getType() const;

  /// Get the value kind.
  [[nodiscard]] ValueKind getKind() const;

  /// Get the defining operation (returns nullptr for BlockArgument).
  [[nodiscard]] Operation* getDefiningOp() const;

  /// Get the parent block.
  [[nodiscard]] Block* getParentBlock() const;

  /// Replace all uses of this value with another value.
  void replaceAllUsesWith(Value newValue);

  /// Check if this value is used.
  [[nodiscard]] bool isUsed() const;

  /// Get the number of uses.
  [[nodiscard]] unsigned getNumUses() const;

  /// Print this value.
  void print(raw_ostream& os) const;
  void dump() const;

  /// Comparison operators.
  bool operator==(const Value& other) const { return storage_ == other.storage_; }
  bool operator!=(const Value& other) const { return storage_ != other.storage_; }
  bool operator<(const Value& other) const { return storage_ < other.storage_; }

  /// Get the opaque pointer for this value (for use as map key).
  [[nodiscard]] const void* getAsOpaquePointer() const { return storage_; }

  //===--------------------------------------------------------------------===//
  // Value Casting
  //===--------------------------------------------------------------------===//

  template <typename U>
  [[nodiscard]] bool isa() const {
    if (!storage_) return false;
    return getKind() == U::getValueKind();
  }

  template <typename U, typename V, typename... Vs>
  [[nodiscard]] bool isa() const {
    return isa<U>() || isa<V, Vs...>();
  }

  template <typename U>
  [[nodiscard]] U cast() const {
    assert(isa<U>() && "invalid value cast");
    return U(storage_);
  }

  template <typename U>
  [[nodiscard]] U dyn_cast() const {
    return isa<U>() ? U(storage_) : U();
  }

protected:
  explicit Value(void* storage) : storage_(storage) {}

  void* storage_;
  friend class Operation;
  friend class Block;
};

//===----------------------------------------------------------------------===//
// UseList - Tracks uses of a value
//===----------------------------------------------------------------------===//

class UseList {
public:
  UseList() = default;

  void addUse(Operation* op, unsigned operandIndex);
  void removeUse(Operation* op, unsigned operandIndex);
  void replaceAllUsesWith(Value newValue);

  [[nodiscard]] bool empty() const { return uses_.empty(); }
  [[nodiscard]] unsigned size() const { return static_cast<unsigned>(uses_.size()); }

private:
  // Each use is (Operation*, operandIndex)
  std::vector<std::pair<Operation*, unsigned>> uses_;
};

//===----------------------------------------------------------------------===//
// ValueStorage - Base class for value storage
//===----------------------------------------------------------------------===//

struct ValueStorageBase {
  ValueKind kind;
  Type type;
  UseList uses;

  ValueStorageBase(ValueKind k, Type t) : kind(k), type(t) {}
};

//===----------------------------------------------------------------------===//
// BlockArgumentStorage - Storage for block arguments
//===----------------------------------------------------------------------===//

class Block;

struct BlockArgumentStorage : ValueStorageBase {
  Block* owner;

  BlockArgumentStorage(Type type, Block* owner)
      : ValueStorageBase(ValueKind::BlockArgument, type), owner(owner) {}
};

//===----------------------------------------------------------------------===//
// OpResultStorage - Storage for operation results
//===----------------------------------------------------------------------===//

class Operation;

struct OpResultStorage : ValueStorageBase {
  Operation* owner;
  unsigned resultNumber;

  OpResultStorage(Type type, Operation* owner, unsigned resultNumber)
      : ValueStorageBase(ValueKind::OpResult, type),
        owner(owner), resultNumber(resultNumber) {}
};

} // namespace mini_mlir

#endif // MINI_MLIR_IR_VALUE_H
