//===- Attribute.cpp - Attribute System Implementation --------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Attribute.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/AttributeStorage.h"
#include "mini_mlir/IR/Type.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <sstream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Attribute Implementation
//===----------------------------------------------------------------------===//

AttributeKind Attribute::getKind() const {
  return static_cast<const AttributeStorageBase*>(storage_)->kind;
}

void Attribute::print(raw_ostream& os) const {
  if (!storage_) {
    os << "<<NULL ATTRIBUTE>>";
    return;
  }

  switch (getKind()) {
    case AttributeKind::IntegerAttr:
      cast<IntegerAttr>().print(os);
      break;
    case AttributeKind::FloatAttr:
      cast<FloatAttr>().print(os);
      break;
    case AttributeKind::BoolAttr:
      cast<BoolAttr>().print(os);
      break;
    case AttributeKind::StringAttr:
      cast<StringAttr>().print(os);
      break;
    case AttributeKind::TypeAttr:
      cast<TypeAttr>().print(os);
      break;
    case AttributeKind::ArrayAttr:
      cast<ArrayAttr>().print(os);
      break;
    case AttributeKind::DictionaryAttr:
      cast<DictionaryAttr>().print(os);
      break;
    case AttributeKind::SymbolRefAttr:
      cast<SymbolRefAttr>().print(os);
      break;
  }
}

void Attribute::dump() const {
  print(std::cerr);
  std::cerr << std::endl;
}

//===----------------------------------------------------------------------===//
// IntegerAttr Implementation
//===----------------------------------------------------------------------===//

IntegerAttr IntegerAttr::get(MLIRContext* ctx, Type type, int64_t value) {
  return IntegerAttr(ctx->getIntegerAttrStorage(type, value));
}

Type IntegerAttr::getType() const {
  return static_cast<const IntegerAttrStorage*>(storage_)->type;
}

int64_t IntegerAttr::getValue() const {
  return static_cast<const IntegerAttrStorage*>(storage_)->value;
}

void IntegerAttr::print(raw_ostream& os) const {
  os << getValue() << " : " << getType();
}

//===----------------------------------------------------------------------===//
// FloatAttr Implementation
//===----------------------------------------------------------------------===//

FloatAttr FloatAttr::get(MLIRContext* ctx, Type type, double value) {
  return FloatAttr(ctx->getFloatAttrStorage(type, value));
}

Type FloatAttr::getType() const {
  return static_cast<const FloatAttrStorage*>(storage_)->type;
}

double FloatAttr::getValue() const {
  return static_cast<const FloatAttrStorage*>(storage_)->value;
}

void FloatAttr::print(raw_ostream& os) const {
  os << getValue() << " : " << getType();
}

//===----------------------------------------------------------------------===//
// BoolAttr Implementation
//===----------------------------------------------------------------------===//

BoolAttr BoolAttr::get(MLIRContext* ctx, bool value) {
  return BoolAttr(ctx->getBoolAttrStorage(value));
}

bool BoolAttr::getValue() const {
  return static_cast<const BoolAttrStorage*>(storage_)->value;
}

void BoolAttr::print(raw_ostream& os) const {
  os << (getValue() ? "true" : "false");
}

//===----------------------------------------------------------------------===//
// StringAttr Implementation
//===----------------------------------------------------------------------===//

StringAttr StringAttr::get(MLIRContext* ctx, StringRef value) {
  return StringAttr(ctx->getStringAttrStorage(value));
}

StringRef StringAttr::getValue() const {
  return static_cast<const StringAttrStorage*>(storage_)->getValue();
}

void StringAttr::print(raw_ostream& os) const {
  os << "\"" << getValue() << "\"";
}

//===----------------------------------------------------------------------===//
// TypeAttr Implementation
//===----------------------------------------------------------------------===//

TypeAttr TypeAttr::get(MLIRContext* ctx, Type value) {
  return TypeAttr(ctx->getTypeAttrStorage(value));
}

Type TypeAttr::getValue() const {
  return static_cast<const TypeAttrStorage*>(storage_)->value;
}

void TypeAttr::print(raw_ostream& os) const {
  os << getValue();
}

//===----------------------------------------------------------------------===//
// ArrayAttr Implementation
//===----------------------------------------------------------------------===//

ArrayAttr ArrayAttr::get(MLIRContext* ctx, ArrayRef<Attribute> values) {
  return ArrayAttr(ctx->getArrayAttrStorage(values));
}

unsigned ArrayAttr::size() const {
  return static_cast<const ArrayAttrStorage*>(storage_)->numElements;
}

Attribute ArrayAttr::getValue(unsigned i) const {
  return static_cast<const ArrayAttrStorage*>(storage_)->getValues()[i];
}

ArrayRef<Attribute> ArrayAttr::getValues() const {
  return static_cast<const ArrayAttrStorage*>(storage_)->getValues();
}

void ArrayAttr::print(raw_ostream& os) const {
  os << "[";
  auto values = getValues();
  for (size_t i = 0; i < values.size(); ++i) {
    if (i > 0) os << ", ";
    values[i].print(os);
  }
  os << "]";
}

//===----------------------------------------------------------------------===//
// DictionaryAttr Implementation
//===----------------------------------------------------------------------===//

DictionaryAttr DictionaryAttr::get(MLIRContext* ctx,
                                   ArrayRef<NamedAttribute> values) {
  return DictionaryAttr(ctx->getDictionaryAttrStorage(values));
}

unsigned DictionaryAttr::size() const {
  return static_cast<const DictionaryAttrStorage*>(storage_)->numElements;
}

Attribute DictionaryAttr::get(StringRef name) const {
  auto values = getValues();
  for (const auto& attr : values) {
    if (attr.getName() == name) {
      return attr.getValue();
    }
  }
  return Attribute();
}

bool DictionaryAttr::contains(StringRef name) const {
  return get(name).isValid();
}

ArrayRef<NamedAttribute> DictionaryAttr::getValues() const {
  return static_cast<const DictionaryAttrStorage*>(storage_)->getValues();
}

void DictionaryAttr::print(raw_ostream& os) const {
  os << "{";
  auto values = getValues();
  for (size_t i = 0; i < values.size(); ++i) {
    if (i > 0) os << ", ";
    os << values[i].getName() << " = ";
    values[i].getValue().print(os);
  }
  os << "}";
}

//===----------------------------------------------------------------------===//
// SymbolRefAttr Implementation
//===----------------------------------------------------------------------===//

SymbolRefAttr SymbolRefAttr::get(MLIRContext* ctx, StringRef symbol) {
  return SymbolRefAttr(ctx->getSymbolRefAttrStorage(symbol));
}

StringRef SymbolRefAttr::getSymbol() const {
  return static_cast<const SymbolRefAttrStorage*>(storage_)->getSymbol();
}

void SymbolRefAttr::print(raw_ostream& os) const {
  os << "@" << getSymbol();
}

//===----------------------------------------------------------------------===//
// Attribute Utilities
//===----------------------------------------------------------------------===//

namespace detail {

bool isPrimitiveAttribute(Attribute attr) {
  return attr.isa<IntegerAttr, FloatAttr, BoolAttr, StringAttr>();
}

} // namespace detail

} // namespace mini_mlir
