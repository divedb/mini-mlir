//===- Attributes.h - Concrete Attribute Definitions -----------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines concrete attributes for the attribute system.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_ATTRIBUTES_H
#define MINI_MLIR_IR_ATTRIBUTES_H

#include "Attribute.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/Support/ADT/ArrayRef.h"

#include <cassert>
#include <cstdint>
#include <utility>

namespace mini_mlir {

class MLIRContext;
class Type;

//===----------------------------------------------------------------------===//
// IntegerAttr - Integer attribute of arbitrary width
//===----------------------------------------------------------------------===//

class IntegerAttr : public Attribute {
public:
  using Attribute::Attribute;

  static IntegerAttr get(MLIRContext* ctx, Type type, int64_t value);

  static AttributeKind getAttributeKind() { return AttributeKind::IntegerAttr; }

  [[nodiscard]] Type getType() const;
  [[nodiscard]] int64_t getValue() const;

  void print(raw_ostream& os) const;
};

//===----------------------------------------------------------------------===//
// FloatAttr - Floating-point attribute
//===----------------------------------------------------------------------===//

class FloatAttr : public Attribute {
public:
  using Attribute::Attribute;

  static FloatAttr get(MLIRContext* ctx, Type type, double value);

  static AttributeKind getAttributeKind() { return AttributeKind::FloatAttr; }

  [[nodiscard]] Type getType() const;
  [[nodiscard]] double getValue() const;

  void print(raw_ostream& os) const;
};

//===----------------------------------------------------------------------===//
// BoolAttr - Boolean attribute
//===----------------------------------------------------------------------===//

class BoolAttr : public Attribute {
public:
  using Attribute::Attribute;

  static BoolAttr get(MLIRContext* ctx, bool value);

  static AttributeKind getAttributeKind() { return AttributeKind::BoolAttr; }

  [[nodiscard]] bool getValue() const;

  void print(raw_ostream& os) const;
};

//===----------------------------------------------------------------------===//
// StringAttr - String attribute
//===----------------------------------------------------------------------===//

class StringAttr : public Attribute {
public:
  using Attribute::Attribute;

  static StringAttr get(MLIRContext* ctx, StringRef value);

  static AttributeKind getAttributeKind() { return AttributeKind::StringAttr; }

  [[nodiscard]] StringRef getValue() const;

  void print(raw_ostream& os) const;
};

//===----------------------------------------------------------------------===//
// TypeAttr - Type attribute (wraps a Type)
//===----------------------------------------------------------------------===//

class TypeAttr : public Attribute {
public:
  using Attribute::Attribute;

  static TypeAttr get(MLIRContext* ctx, Type value);

  static AttributeKind getAttributeKind() { return AttributeKind::TypeAttr; }

  [[nodiscard]] Type getValue() const;

  void print(raw_ostream& os) const;
};

//===----------------------------------------------------------------------===//
// ArrayAttr - Array of attributes
//===----------------------------------------------------------------------===//

class ArrayAttr : public Attribute {
public:
  using Attribute::Attribute;

  static ArrayAttr get(MLIRContext* ctx, ArrayRef<Attribute> values);

  static AttributeKind getAttributeKind() { return AttributeKind::ArrayAttr; }

  [[nodiscard]] unsigned size() const;
  [[nodiscard]] bool empty() const { return size() == 0; }
  [[nodiscard]] Attribute getValue(unsigned i) const;
  [[nodiscard]] ArrayRef<Attribute> getValues() const;

  void print(raw_ostream& os) const;
};

//===----------------------------------------------------------------------===//
// NamedAttribute - A named attribute (name, value) pair
//===----------------------------------------------------------------------===//

class NamedAttribute {
public:
  NamedAttribute(StringRef name, Attribute value)
      : name_(name), value_(value) {}

  [[nodiscard]] StringRef getName() const { return name_; }
  [[nodiscard]] Attribute getValue() const { return value_; }

  bool operator==(const NamedAttribute& other) const {
    return name_ == other.name_ && value_ == other.value_;
  }
  bool operator!=(const NamedAttribute& other) const {
    return !(*this == other);
  }

private:
  StringRef name_;
  Attribute value_;
};

//===----------------------------------------------------------------------===//
// DictionaryAttr - Dictionary of named attributes
//===----------------------------------------------------------------------===//

class DictionaryAttr : public Attribute {
public:
  using Attribute::Attribute;

  static DictionaryAttr get(MLIRContext* ctx,
                            ArrayRef<NamedAttribute> values);

  static AttributeKind getAttributeKind() { return AttributeKind::DictionaryAttr; }

  [[nodiscard]] unsigned size() const;
  [[nodiscard]] bool empty() const { return size() == 0; }

  /// Get a named attribute by name. Returns null attribute if not found.
  [[nodiscard]] Attribute get(StringRef name) const;

  /// Check if the dictionary contains a named attribute.
  [[nodiscard]] bool contains(StringRef name) const;

  /// Get all named attributes.
  [[nodiscard]] ArrayRef<NamedAttribute> getValues() const;

  void print(raw_ostream& os) const;
};

//===----------------------------------------------------------------------===//
// SymbolRefAttr - Reference to a symbol (e.g., function name)
//===----------------------------------------------------------------------===//

class SymbolRefAttr : public Attribute {
public:
  using Attribute::Attribute;

  static SymbolRefAttr get(MLIRContext* ctx, StringRef symbol);

  static AttributeKind getAttributeKind() { return AttributeKind::SymbolRefAttr; }

  [[nodiscard]] StringRef getSymbol() const;

  void print(raw_ostream& os) const;
};

//===----------------------------------------------------------------------===//
// Attribute Utilities
//===----------------------------------------------------------------------===//

namespace detail {

[[nodiscard]] bool isPrimitiveAttribute(Attribute attr);

} // namespace detail

} // namespace mini_mlir

#endif // MINI_MLIR_IR_ATTRIBUTES_H
