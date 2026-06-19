//===- Attribute.h - Attribute System -------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Attribute class for the attribute system.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_ATTRIBUTE_H
#define MINI_MLIR_IR_ATTRIBUTE_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/Support/Compiler.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <utility>

namespace mini_mlir {

class MLIRContext;
class Attribute;
class Type;

using raw_ostream = std::ostream;

//===----------------------------------------------------------------------===//
// AttributeKind - Enum for different attribute kinds
//===----------------------------------------------------------------------===//

enum class AttributeKind : uint8_t {
#define ATTRIBUTE_KIND(Name) Name##Attr,
#include "AttributeKinds.def"
};

//===----------------------------------------------------------------------===//
// Attribute - Represents an attribute in the IR
//===----------------------------------------------------------------------===//

/// Attribute - Represents an attribute in the IR.
/// Attributes are immutable and uniqued, similar to Types.
class Attribute {
public:
  /// Default constructor creates a null attribute.
  Attribute() : storage_(nullptr) {}

  /// Check if this attribute is valid (not null).
  [[nodiscard]] bool isValid() const { return storage_ != nullptr; }
  [[nodiscard]] bool isInvalid() const { return storage_ == nullptr; }
  explicit operator bool() const { return isValid(); }

  /// Get the attribute kind.
  [[nodiscard]] AttributeKind getKind() const;

  /// Print this attribute.
  void print(raw_ostream& os) const;

  /// Dump this attribute to stderr.
  void dump() const;

  /// Get as opaque pointer.
  [[nodiscard]] const void* getAsOpaquePointer() const { return storage_; }

  /// Construct from opaque pointer.
  static Attribute getFromOpaquePointer(const void* ptr) {
    return Attribute(const_cast<void*>(ptr));
  }

  /// Comparison operators.
  bool operator==(const Attribute& other) const { return storage_ == other.storage_; }
  bool operator!=(const Attribute& other) const { return storage_ != other.storage_; }
  bool operator<(const Attribute& other) const { return storage_ < other.storage_; }

  //===--------------------------------------------------------------------===//
  // Attribute Casting
  //===--------------------------------------------------------------------===//

  template <typename U>
  [[nodiscard]] bool isa() const;

  template <typename U, typename V, typename... Vs>
  [[nodiscard]] bool isa() const;

  template <typename U>
  [[nodiscard]] U cast() const {
    assert(isa<U>() && "invalid attribute cast");
    return U(storage_);
  }

  template <typename U>
  [[nodiscard]] U dyn_cast() const {
    return isa<U>() ? U(storage_) : U();
  }

protected:
  explicit Attribute(void* storage) : storage_(storage) {}

  void* storage_;
  friend class MLIRContext;
};

//===----------------------------------------------------------------------===//
// Attribute Casting Implementation
//===----------------------------------------------------------------------===//

template <typename U>
bool Attribute::isa() const {
  if (!storage_) return false;
  return getKind() == U::getAttributeKind();
}

template <typename U, typename V, typename... Vs>
bool Attribute::isa() const {
  return isa<U>() || isa<V, Vs...>();
}

//===----------------------------------------------------------------------===//
// Stream Output
//===----------------------------------------------------------------------===//

inline raw_ostream& operator<<(raw_ostream& os, Attribute attr) {
  attr.print(os);
  return os;
}

} // namespace mini_mlir

namespace std {

template <>
struct hash<mini_mlir::Attribute> {
  size_t operator()(mini_mlir::Attribute attr) const noexcept {
    return hash<const void*>()(attr.getAsOpaquePointer());
  }
};

} // namespace std

#endif // MINI_MLIR_IR_ATTRIBUTE_H
