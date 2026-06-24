//===- TypeStorage.h - Type Storage Definitions -----------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines storage structures for types.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_TYPE_STORAGE_H
#define MINI_MLIR_IR_TYPE_STORAGE_H

#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Type.h"
#include "mini_mlir/IR/Types.h"

#include <cstdint>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// IntegerTypeStorage
//===----------------------------------------------------------------------===//

struct IntegerTypeStorage : TypeStorageBase {
  unsigned width;
  IntegerType::SignednessSemantics signedness;

  IntegerTypeStorage(unsigned w, IntegerType::SignednessSemantics s)
      : TypeStorageBase(TypeKind::IntegerType), width(w), signedness(s) {}
};

//===----------------------------------------------------------------------===//
// FloatTypeStorage
//===----------------------------------------------------------------------===//

struct FloatTypeStorage : TypeStorageBase {
  FloatType::FloatSemantics semantics;

  explicit FloatTypeStorage(FloatType::FloatSemantics s)
      : TypeStorageBase(TypeKind::FloatType), semantics(s) {}
};

//===----------------------------------------------------------------------===//
// FunctionTypeStorage
//===----------------------------------------------------------------------===//

struct FunctionTypeStorage : TypeStorageBase {
  unsigned numInputs;
  unsigned numResults;
  // Types stored inline after this struct

  FunctionTypeStorage(ArrayRef<Type> inputs, ArrayRef<Type> results)
      : TypeStorageBase(TypeKind::FunctionType),
        numInputs(static_cast<unsigned>(inputs.size())),
        numResults(static_cast<unsigned>(results.size())) {
    Type* typePtr = reinterpret_cast<Type*>(this + 1);
    for (size_t i = 0; i < inputs.size(); ++i) {
      new (&typePtr[i]) Type(inputs[i]);
    }
    for (size_t i = 0; i < results.size(); ++i) {
      new (&typePtr[numInputs + i]) Type(results[i]);
    }
  }

  ArrayRef<Type> getInputs() const {
    return {reinterpret_cast<const Type*>(this + 1), numInputs};
  }

  ArrayRef<Type> getResults() const {
    return {reinterpret_cast<const Type*>(this + 1) + numInputs, numResults};
  }
};

//===----------------------------------------------------------------------===//
// TupleTypeStorage
//===----------------------------------------------------------------------===//

struct TupleTypeStorage : TypeStorageBase {
  unsigned numElements;
  // Types stored inline after this struct

  explicit TupleTypeStorage(ArrayRef<Type> elements)
      : TypeStorageBase(TypeKind::TupleType),
        numElements(static_cast<unsigned>(elements.size())) {
    Type* typePtr = reinterpret_cast<Type*>(this + 1);
    for (size_t i = 0; i < elements.size(); ++i) {
      new (&typePtr[i]) Type(elements[i]);
    }
  }

  ArrayRef<Type> getTypes() const {
    return {reinterpret_cast<const Type*>(this + 1), numElements};
  }
};

//===----------------------------------------------------------------------===//
// VectorTypeStorage
//===----------------------------------------------------------------------===//

struct VectorTypeStorage : TypeStorageBase {
  unsigned rank;
  Type elementType;
  // Dimensions stored inline after this struct

  VectorTypeStorage(ArrayRef<int64_t> shape, Type elemType)
      : TypeStorageBase(TypeKind::VectorType),
        rank(static_cast<unsigned>(shape.size())),
        elementType(elemType) {
    int64_t* dimPtr = reinterpret_cast<int64_t*>(this + 1);
    for (size_t i = 0; i < shape.size(); ++i) {
      dimPtr[i] = shape[i];
    }
  }

  ArrayRef<int64_t> getShape() const {
    return {reinterpret_cast<const int64_t*>(this + 1), rank};
  }
};

//===----------------------------------------------------------------------===//
// RankedTensorTypeStorage
//===----------------------------------------------------------------------===//

struct RankedTensorTypeStorage : TypeStorageBase {
  unsigned rank;
  Type elementType;
  // Dimensions stored inline after this struct

  RankedTensorTypeStorage(ArrayRef<int64_t> shape, Type elemType)
      : TypeStorageBase(TypeKind::RankedTensorType),
        rank(static_cast<unsigned>(shape.size())),
        elementType(elemType) {
    int64_t* dimPtr = reinterpret_cast<int64_t*>(this + 1);
    for (size_t i = 0; i < shape.size(); ++i) {
      dimPtr[i] = shape[i];
    }
  }

  ArrayRef<int64_t> getShape() const {
    return {reinterpret_cast<const int64_t*>(this + 1), rank};
  }
};

//===----------------------------------------------------------------------===//
// UnrankedTensorTypeStorage
//===----------------------------------------------------------------------===//

struct UnrankedTensorTypeStorage : TypeStorageBase {
  Type elementType;

  explicit UnrankedTensorTypeStorage(Type elemType)
      : TypeStorageBase(TypeKind::UnrankedTensorType), elementType(elemType) {}
};

//===----------------------------------------------------------------------===//
// MemRefTypeStorage
//===----------------------------------------------------------------------===//

//===----------------------------------------------------------------------===//
// LLVMPointerTypeStorage
//===----------------------------------------------------------------------===//

struct LLVMPointerTypeStorage : TypeStorageBase {
  Type elementType; // invalid for opaque pointers

  explicit LLVMPointerTypeStorage(Type elemType)
      : TypeStorageBase(TypeKind::LLVMType), elementType(elemType) {}
};

struct MemRefTypeStorage : TypeStorageBase {
  unsigned rank;
  Type elementType;
  // Dimensions stored inline after this struct

  MemRefTypeStorage(ArrayRef<int64_t> shape, Type elemType)
      : TypeStorageBase(TypeKind::MemRefType),
        rank(static_cast<unsigned>(shape.size())),
        elementType(elemType) {
    int64_t* dimPtr = reinterpret_cast<int64_t*>(this + 1);
    for (size_t i = 0; i < shape.size(); ++i) {
      dimPtr[i] = shape[i];
    }
  }

  ArrayRef<int64_t> getShape() const {
    return {reinterpret_cast<const int64_t*>(this + 1), rank};
  }
};

} // namespace mini_mlir

#endif // MINI_MLIR_IR_TYPE_STORAGE_H
