//===- Type.cpp - Type System Implementation -----------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Type.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/TypeStorage.h"
#include "mini_mlir/Dialect/LLVM/LLVMDialect.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <iostream>
#include <sstream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Type Implementation
//===----------------------------------------------------------------------===//

TypeKind Type::getKind() const {
  return static_cast<const TypeStorageBase*>(storage_)->kind;
}

void Type::print(raw_ostream& os) const {
  if (!storage_) {
    os << "<<NULL TYPE>>";
    return;
  }

  switch (getKind()) {
    case TypeKind::IntegerType:
      cast<IntegerType>().print(os);
      break;
    case TypeKind::FloatType:
     cast<FloatType>().print(os);
      break;
    case TypeKind::IndexType:
      os << "index";
      break;
    case TypeKind::NoneType:
      os << "none";
      break;
    case TypeKind::FunctionType:
      cast<FunctionType>().print(os);
      break;
    case TypeKind::TupleType:
      cast<TupleType>().print(os);
      break;
    case TypeKind::VectorType:
      cast<VectorType>().print(os);
      break;
    case TypeKind::RankedTensorType:
      cast<RankedTensorType>().print(os);
      break;
    case TypeKind::UnrankedTensorType:
      cast<UnrankedTensorType>().print(os);
      break;
    case TypeKind::MemRefType:
      cast<MemRefType>().print(os);
      break;
    case TypeKind::LLVMType:
      cast<LLVMPointerType>().print(os);
      break;
  }
}

void Type::dump() const {
  print(std::cerr);
  std::cerr << std::endl;
}

//===----------------------------------------------------------------------===//
// IntegerType Implementation
//===----------------------------------------------------------------------===//

IntegerType IntegerType::get(MLIRContext* ctx, unsigned width, SignednessSemantics signedness) {
  return IntegerType(ctx->getIntegerTypeStorage(width, static_cast<unsigned>(signedness)));
}

unsigned IntegerType::getWidth() const {
  return static_cast<const IntegerTypeStorage*>(storage_)->width;
}

IntegerType::SignednessSemantics IntegerType::getSignedness() const {
  return static_cast<const IntegerTypeStorage*>(storage_)->signedness;
}

void IntegerType::print(raw_ostream& os) const {
  switch (getSignedness()) {
    case Signed:   os << "si" << getWidth(); break;
    case Unsigned: os << "ui" << getWidth(); break;
    case Signless: os << "i" << getWidth(); break;
  }
}

//===----------------------------------------------------------------------===//
// FloatType Implementation
//===----------------------------------------------------------------------===//

FloatType FloatType::get(MLIRContext* ctx, FloatSemantics semantics) {
  return FloatType(ctx->getFloatTypeStorage(static_cast<unsigned>(semantics)));
}

FloatType::FloatSemantics FloatType::getFloatSemantics() const {
  return static_cast<const FloatTypeStorage*>(storage_)->semantics;
}

unsigned FloatType::getWidth() const {
  switch (getFloatSemantics()) {
    case FloatSemantics::Float16:
    case FloatSemantics::BFloat16:
      return 16;
    case FloatSemantics::Float32:
      return 32;
    case FloatSemantics::Float64:
      return 64;
    case FloatSemantics::Float80:
      return 80;
    case FloatSemantics::Float128:
      return 128;
  }
  return 0;
}

bool FloatType::isIEEE() const {
  switch (getFloatSemantics()) {
    case FloatSemantics::Float16:
    case FloatSemantics::Float32:
    case FloatSemantics::Float64:
    case FloatSemantics::Float128:
      return true;
    case FloatSemantics::BFloat16:
    case FloatSemantics::Float80:
      return false;
  }
  return false;
}

void FloatType::print(raw_ostream& os) const {
  switch (getFloatSemantics()) {
    case FloatSemantics::Float16:  os << "f16"; break;
    case FloatSemantics::Float32:  os << "f32"; break;
    case FloatSemantics::Float64:  os << "f64"; break;
    case FloatSemantics::BFloat16: os << "bf16"; break;
    case FloatSemantics::Float80:  os << "f80"; break;
    case FloatSemantics::Float128: os << "f128"; break;
  }
}

//===----------------------------------------------------------------------===//
// IndexType Implementation
//===----------------------------------------------------------------------===//

IndexType IndexType::get(MLIRContext* ctx) {
  return IndexType(ctx->getIndexTypeStorage());
}

void IndexType::print(raw_ostream& os) const {
  os << "index";
}

//===----------------------------------------------------------------------===//
// NoneType Implementation
//===----------------------------------------------------------------------===//

NoneType NoneType::get(MLIRContext* ctx) {
  return NoneType(ctx->getNoneTypeStorage());
}

void NoneType::print(raw_ostream& os) const {
  os << "none";
}

//===----------------------------------------------------------------------===//
// FunctionType Implementation
//===----------------------------------------------------------------------===//

FunctionType FunctionType::get(MLIRContext* ctx, ArrayRef<Type> inputs, ArrayRef<Type> results) {
  return FunctionType(ctx->getFunctionTypeStorage(inputs, results));
}

unsigned FunctionType::getNumInputs() const {
  return static_cast<const FunctionTypeStorage*>(storage_)->numInputs;
}

unsigned FunctionType::getNumResults() const {
  return static_cast<const FunctionTypeStorage*>(storage_)->numResults;
}

Type FunctionType::getInput(unsigned i) const {
  return static_cast<const FunctionTypeStorage*>(storage_)->getInputs()[i];
}

Type FunctionType::getResult(unsigned i) const {
  return static_cast<const FunctionTypeStorage*>(storage_)->getResults()[i];
}

ArrayRef<Type> FunctionType::getInputs() const {
  return static_cast<const FunctionTypeStorage*>(storage_)->getInputs();
}

ArrayRef<Type> FunctionType::getResults() const {
  return static_cast<const FunctionTypeStorage*>(storage_)->getResults();
}

void FunctionType::print(raw_ostream& os) const {
  os << "(";
  auto inputs = getInputs();
  for (size_t i = 0; i < inputs.size(); ++i) {
    if (i > 0) os << ", ";
    inputs[i].print(os);
  }
  os << ") -> (";
  auto results = getResults();
  for (size_t i = 0; i < results.size(); ++i) {
    if (i > 0) os << ", ";
    results[i].print(os);
  }
  os << ")";
}

//===----------------------------------------------------------------------===//
// TupleType Implementation
//===----------------------------------------------------------------------===//

TupleType TupleType::get(MLIRContext* ctx, ArrayRef<Type> elements) {
  return TupleType(ctx->getTupleTypeStorage(elements));
}

unsigned TupleType::size() const {
  return static_cast<const TupleTypeStorage*>(storage_)->numElements;
}

Type TupleType::getElementType(unsigned i) const {
  return static_cast<const TupleTypeStorage*>(storage_)->getTypes()[i];
}

ArrayRef<Type> TupleType::getTypes() const {
  return static_cast<const TupleTypeStorage*>(storage_)->getTypes();
}

void TupleType::print(raw_ostream& os) const {
  os << "tuple<";
  auto types = getTypes();
  for (size_t i = 0; i < types.size(); ++i) {
    if (i > 0) os << ", ";
    types[i].print(os);
  }
  os << ">";
}

//===----------------------------------------------------------------------===//
// VectorType Implementation
//===----------------------------------------------------------------------===//

VectorType VectorType::get(MLIRContext* ctx, ArrayRef<int64_t> shape, Type elementType) {
  return VectorType(ctx->getVectorTypeStorage(shape, elementType));
}

unsigned VectorType::getRank() const {
  return static_cast<const VectorTypeStorage*>(storage_)->rank;
}

ArrayRef<int64_t> VectorType::getShape() const {
  return static_cast<const VectorTypeStorage*>(storage_)->getShape();
}

Type VectorType::getElementType() const {
  return static_cast<const VectorTypeStorage*>(storage_)->elementType;
}

int64_t VectorType::getNumElements() const {
  int64_t count = 1;
  for (int64_t dim : getShape()) {
    count *= dim;
  }
  return count;
}

bool VectorType::hasStaticShape() const {
  for (int64_t dim : getShape()) {
    if (dim < 0) return false;
  }
  return true;
}

void VectorType::print(raw_ostream& os) const {
  os << "vector<";
  auto shape = getShape();
  for (size_t i = 0; i < shape.size(); ++i) {
    if (i > 0) os << "x";
    os << shape[i];
  }
  os << "x";
  getElementType().print(os);
  os << ">";
}

//===----------------------------------------------------------------------===//
// RankedTensorType Implementation
//===----------------------------------------------------------------------===//

RankedTensorType RankedTensorType::get(MLIRContext* ctx, ArrayRef<int64_t> shape, Type elementType) {
  return RankedTensorType(ctx->getRankedTensorTypeStorage(shape, elementType));
}

unsigned RankedTensorType::getRank() const {
  return static_cast<const RankedTensorTypeStorage*>(storage_)->rank;
}

ArrayRef<int64_t> RankedTensorType::getShape() const {
  return static_cast<const RankedTensorTypeStorage*>(storage_)->getShape();
}

Type RankedTensorType::getElementType() const {
  return static_cast<const RankedTensorTypeStorage*>(storage_)->elementType;
}

bool RankedTensorType::hasStaticShape() const {
  for (int64_t dim : getShape()) {
    if (isDynamic(dim)) return false;
  }
  return true;
}

bool RankedTensorType::isDynamicDim(unsigned idx) const {
  return isDynamic(getShape()[idx]);
}

int64_t RankedTensorType::getNumElements() const {
  if (!hasStaticShape()) return -1;
  int64_t count = 1;
  for (int64_t dim : getShape()) {
    count *= dim;
  }
  return count;
}

void RankedTensorType::print(raw_ostream& os) const {
  os << "tensor<";
  auto shape = getShape();
  for (size_t i = 0; i < shape.size(); ++i) {
    if (i > 0) os << "x";
    if (isDynamic(shape[i])) {
      os << "?";
    } else {
      os << shape[i];
    }
  }
  if (!shape.empty()) os << "x";
  getElementType().print(os);
  os << ">";
}

//===----------------------------------------------------------------------===//
// UnrankedTensorType Implementation
//===----------------------------------------------------------------------===//

UnrankedTensorType UnrankedTensorType::get(MLIRContext* ctx, Type elementType) {
  return UnrankedTensorType(ctx->getUnrankedTensorTypeStorage(elementType));
}

Type UnrankedTensorType::getElementType() const {
  return static_cast<const UnrankedTensorTypeStorage*>(storage_)->elementType;
}

void UnrankedTensorType::print(raw_ostream& os) const {
  os << "tensor<*x";
  getElementType().print(os);
  os << ">";
}

//===----------------------------------------------------------------------===//
// MemRefType Implementation
//===----------------------------------------------------------------------===//

MemRefType MemRefType::get(MLIRContext* ctx, ArrayRef<int64_t> shape, Type elementType) {
  return MemRefType(ctx->getMemRefTypeStorage(shape, elementType));
}

unsigned MemRefType::getRank() const {
  return static_cast<const MemRefTypeStorage*>(storage_)->rank;
}

ArrayRef<int64_t> MemRefType::getShape() const {
  return static_cast<const MemRefTypeStorage*>(storage_)->getShape();
}

Type MemRefType::getElementType() const {
  return static_cast<const MemRefTypeStorage*>(storage_)->elementType;
}

bool MemRefType::hasStaticShape() const {
  for (int64_t dim : getShape()) {
    if (dim < 0) return false;
  }
  return true;
}

void MemRefType::print(raw_ostream& os) const {
  os << "memref<";
  auto shape = getShape();
  for (size_t i = 0; i < shape.size(); ++i) {
    if (i > 0) os << "x";
    if (shape[i] < 0) {
      os << "?";
    } else {
      os << shape[i];
    }
  }
  if (!shape.empty()) os << "x";
  getElementType().print(os);
  os << ">";
}

//===----------------------------------------------------------------------===//
// Type Utilities
//===----------------------------------------------------------------------===//

namespace detail {

bool isStandardType(Type type) {
  return type.isa<IntegerType>() || type.isa<FloatType>() || type.isa<IndexType>();
}

std::optional<unsigned> getBitWidth(Type type) {
  if (auto intType = type.dyn_cast<IntegerType>()) {
    return intType.getWidth();
  }
  if (auto floatType = type.dyn_cast<FloatType>()) {
    return floatType.getWidth();
  }
  return std::nullopt;
}

} // namespace detail

} // namespace mini_mlir
