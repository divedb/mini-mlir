//===- AttributeStorage.h - Attribute Storage Definitions -----*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines storage structures for attributes.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_ATTRIBUTE_STORAGE_H
#define MINI_MLIR_IR_ATTRIBUTE_STORAGE_H

#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Attribute.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/IR/Type.h"

#include <cstdint>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// IntegerAttrStorage
//===----------------------------------------------------------------------===//

struct IntegerAttrStorage : AttributeStorageBase {
  Type type;
  int64_t value;

  IntegerAttrStorage(Type t, int64_t v)
      : AttributeStorageBase(AttributeKind::IntegerAttr), type(t), value(v) {}
};

//===----------------------------------------------------------------------===//
// FloatAttrStorage
//===----------------------------------------------------------------------===//

struct FloatAttrStorage : AttributeStorageBase {
  Type type;
  double value;

  FloatAttrStorage(Type t, double v)
      : AttributeStorageBase(AttributeKind::FloatAttr), type(t), value(v) {}
};

//===----------------------------------------------------------------------===//
// BoolAttrStorage
//===----------------------------------------------------------------------===//

struct BoolAttrStorage : AttributeStorageBase {
  bool value;

  explicit BoolAttrStorage(bool v)
      : AttributeStorageBase(AttributeKind::BoolAttr), value(v) {}
};

//===----------------------------------------------------------------------===//
// StringAttrStorage
//===----------------------------------------------------------------------===//

struct StringAttrStorage : AttributeStorageBase {
  unsigned length;
  // String data stored inline after this struct

  explicit StringAttrStorage(StringRef value)
      : AttributeStorageBase(AttributeKind::StringAttr),
        length(static_cast<unsigned>(value.size())) {
    char* strPtr = reinterpret_cast<char*>(this + 1);
    std::memcpy(strPtr, value.data(), value.size());
    strPtr[value.size()] = '\0';
  }

  StringRef getValue() const {
    return {reinterpret_cast<const char*>(this + 1), length};
  }
};

//===----------------------------------------------------------------------===//
// TypeAttrStorage
//===----------------------------------------------------------------------===//

struct TypeAttrStorage : AttributeStorageBase {
  Type value;

  explicit TypeAttrStorage(Type v)
      : AttributeStorageBase(AttributeKind::TypeAttr), value(v) {}
};

//===----------------------------------------------------------------------===//
// ArrayAttrStorage
//===----------------------------------------------------------------------===//

struct ArrayAttrStorage : AttributeStorageBase {
  unsigned numElements;
  // Attributes stored inline after this struct

  explicit ArrayAttrStorage(ArrayRef<Attribute> values)
      : AttributeStorageBase(AttributeKind::ArrayAttr),
        numElements(static_cast<unsigned>(values.size())) {
    Attribute* attrPtr = reinterpret_cast<Attribute*>(this + 1);
    for (size_t i = 0; i < values.size(); ++i) {
      new (&attrPtr[i]) Attribute(values[i]);
    }
  }

  ArrayRef<Attribute> getValues() const {
    return {reinterpret_cast<const Attribute*>(this + 1), numElements};
  }
};

//===----------------------------------------------------------------------===//
// DictionaryAttrStorage
//===----------------------------------------------------------------------===//

struct DictionaryAttrStorage : AttributeStorageBase {
  unsigned numElements;
  // NamedAttributes stored inline after this struct

  explicit DictionaryAttrStorage(ArrayRef<NamedAttribute> values)
      : AttributeStorageBase(AttributeKind::DictionaryAttr),
        numElements(static_cast<unsigned>(values.size())) {
    NamedAttribute* attrPtr = reinterpret_cast<NamedAttribute*>(this + 1);
    for (size_t i = 0; i < values.size(); ++i) {
      new (&attrPtr[i]) NamedAttribute(values[i]);
    }
  }

  ArrayRef<NamedAttribute> getValues() const {
    return {reinterpret_cast<const NamedAttribute*>(this + 1), numElements};
  }
};

//===----------------------------------------------------------------------===//
// SymbolRefAttrStorage
//===----------------------------------------------------------------------===//

struct SymbolRefAttrStorage : AttributeStorageBase {
  unsigned length;
  // Symbol name stored inline after this struct

  explicit SymbolRefAttrStorage(StringRef symbol)
      : AttributeStorageBase(AttributeKind::SymbolRefAttr),
        length(static_cast<unsigned>(symbol.size())) {
    char* strPtr = reinterpret_cast<char*>(this + 1);
    std::memcpy(strPtr, symbol.data(), symbol.size());
    strPtr[symbol.size()] = '\0';
  }

  StringRef getSymbol() const {
    return {reinterpret_cast<const char*>(this + 1), length};
  }
};

} // namespace mini_mlir

#endif // MINI_MLIR_IR_ATTRIBUTE_STORAGE_H
