//===- Type.h - Type System -----------------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Type class for the type system.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_TYPE_H
#define MINI_MLIR_IR_TYPE_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/Support/ADT/ArrayRef.h"
#include "mini_mlir/Support/Compiler.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <optional>
#include <utility>
#include <vector>

namespace mini_mlir {

class MLIRContext;
class Type;

using raw_ostream = std::ostream;

//===----------------------------------------------------------------------===//
// TypeKind - Enum for different type kinds
//===----------------------------------------------------------------------===//

enum class TypeKind : uint8_t {
#define TYPE_KIND(Name) Name##Type,
#include "TypeKinds.def"
};

//===----------------------------------------------------------------------===//
// Type - Represents a type in the IR
//===----------------------------------------------------------------------===//

/// Type - Represents a type in the IR.
/// Types are immutable and uniqued.
class Type {
public:
  /// Default constructor creates a null type.
  Type() : storage_(nullptr) {}

  /// Check if this type is valid (not null).
  [[nodiscard]] bool isValid() const { return storage_ != nullptr; }
  [[nodiscard]] bool isInvalid() const { return storage_ == nullptr; }
  explicit operator bool() const { return isValid(); }

  /// Get the type kind.
  [[nodiscard]] TypeKind getKind() const;

  /// Print this type.
  void print(raw_ostream& os) const;

  /// Dump this type to stderr.
  void dump() const;

  /// Get as opaque pointer.
  [[nodiscard]] const void* getAsOpaquePointer() const { return storage_; }

  /// Construct from opaque pointer.
  static Type getFromOpaquePointer(const void* ptr) {
    return Type(const_cast<void*>(ptr));
  }

  /// Comparison operators.
  bool operator==(const Type& other) const { return storage_ == other.storage_; }
  bool operator!=(const Type& other) const { return storage_ != other.storage_; }
  bool operator<(const Type& other) const { return storage_ < other.storage_; }

  //===--------------------------------------------------------------------===//
  // Type Casting
  //===--------------------------------------------------------------------===//

  template <typename U>
  [[nodiscard]] bool isa() const;

  template <typename U, typename V, typename... Vs>
  [[nodiscard]] bool isa() const;

  template <typename U>
  [[nodiscard]] U cast() const {
    assert(isa<U>() && "invalid type cast");
    return U(storage_);
  }

  template <typename U>
  [[nodiscard]] U dyn_cast() const {
    return isa<U>() ? U(storage_) : U();
  }

protected:
  explicit Type(void* storage) : storage_(storage) {}

  void* storage_;
  friend class MLIRContext;
};

//===----------------------------------------------------------------------===//
// Type Casting Implementation
//===----------------------------------------------------------------------===//

template <typename U>
bool Type::isa() const {
  if (!storage_) return false;
  return getKind() == U::getTypeKind();
}

template <typename U, typename V, typename... Vs>
bool Type::isa() const {
  return isa<U>() || isa<V, Vs...>();
}

//===----------------------------------------------------------------------===//
// Stream Output
//===----------------------------------------------------------------------===//

inline raw_ostream& operator<<(raw_ostream& os, Type type) {
  type.print(os);
  return os;
}

} // namespace mini_mlir

namespace std {

template <>
struct hash<mini_mlir::Type> {
  size_t operator()(mini_mlir::Type type) const noexcept {
    return hash<const void*>()(type.getAsOpaquePointer());
  }
};

} // namespace std

#endif // MINI_MLIR_IR_TYPE_H
