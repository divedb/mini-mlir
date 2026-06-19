//===- Types.h - Concrete Type Definitions ---------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines concrete types for the type system.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_TYPES_H
#define MINI_MLIR_IR_TYPES_H

#include "Type.h"
#include "mini_mlir/Support/ADT/ArrayRef.h"

#include <cassert>
#include <cstdint>
#include <cstring>

namespace mini_mlir {

class MLIRContext;

//===----------------------------------------------------------------------===//
// IntegerType - Integer types of arbitrary width
//===----------------------------------------------------------------------===//

class IntegerType : public Type {
public:
  using Type::Type;

  enum SignednessSemantics : uint8_t {
    Signless = 0,
    Signed = 1,
    Unsigned = 2,
  };

  static IntegerType get(MLIRContext* ctx, unsigned width,
                         SignednessSemantics signedness = Signless);
  static IntegerType getSigned(MLIRContext* ctx, unsigned width) {
    return get(ctx, width, Signed);
  }
  static IntegerType getUnsigned(MLIRContext* ctx, unsigned width) {
    return get(ctx, width, Unsigned);
  }

  static IntegerType getI1(MLIRContext* ctx) { return get(ctx, 1); }
  static IntegerType getI8(MLIRContext* ctx) { return get(ctx, 8); }
  static IntegerType getI16(MLIRContext* ctx) { return get(ctx, 16); }
  static IntegerType getI32(MLIRContext* ctx) { return get(ctx, 32); }
  static IntegerType getI64(MLIRContext* ctx) { return get(ctx, 64); }

  static TypeKind getTypeKind() { return TypeKind::IntegerType; }

  [[nodiscard]] unsigned getWidth() const;
  [[nodiscard]] SignednessSemantics getSignedness() const;
  [[nodiscard]] bool isSigned() const { return getSignedness() == Signed; }
  [[nodiscard]] bool isUnsigned() const { return getSignedness() == Unsigned; }
  [[nodiscard]] bool isSignless() const { return getSignedness() == Signless; }

  void print(raw_ostream& os) const ;
};

//===----------------------------------------------------------------------===//
// FloatType - Floating-point types
//===----------------------------------------------------------------------===//

class FloatType : public Type {
public:
  using Type::Type;

  enum class FloatSemantics : uint8_t {
    Float16 = 0,
    Float32 = 1,
    Float64 = 2,
    BFloat16 = 3,
    Float80 = 4,
    Float128 = 5,
  };

  static FloatType get(MLIRContext* ctx, FloatSemantics semantics);
  static FloatType getF16(MLIRContext* ctx) { return get(ctx, FloatSemantics::Float16); }
  static FloatType getF32(MLIRContext* ctx) { return get(ctx, FloatSemantics::Float32); }
  static FloatType getF64(MLIRContext* ctx) { return get(ctx, FloatSemantics::Float64); }
  static FloatType getBF16(MLIRContext* ctx) { return get(ctx, FloatSemantics::BFloat16); }

  static TypeKind getTypeKind() { return TypeKind::FloatType; }

  [[nodiscard]] FloatSemantics getFloatSemantics() const;
  [[nodiscard]] unsigned getWidth() const;
  [[nodiscard]] bool isIEEE() const;

  void print(raw_ostream& os) const ;
};

//===----------------------------------------------------------------------===//
// IndexType - Index type for array indexing
//===----------------------------------------------------------------------===//

class IndexType : public Type {
public:
  using Type::Type;

  static IndexType get(MLIRContext* ctx);
  static TypeKind getTypeKind() { return TypeKind::IndexType; }

  void print(raw_ostream& os) const ;
};

//===----------------------------------------------------------------------===//
// NoneType - Represents the absence of a value
//===----------------------------------------------------------------------===//

class NoneType : public Type {
public:
  using Type::Type;

  static NoneType get(MLIRContext* ctx);
  static TypeKind getTypeKind() { return TypeKind::NoneType; }

  void print(raw_ostream& os) const ;
};

//===----------------------------------------------------------------------===//
// FunctionType - Function type with inputs and results
//===----------------------------------------------------------------------===//

class FunctionType : public Type {
public:
  using Type::Type;

  static FunctionType get(MLIRContext* ctx, ArrayRef<Type> inputs, ArrayRef<Type> results);

  static TypeKind getTypeKind() { return TypeKind::FunctionType; }

  [[nodiscard]] unsigned getNumInputs() const;
  [[nodiscard]] unsigned getNumResults() const;
  [[nodiscard]] Type getInput(unsigned i) const;
  [[nodiscard]] Type getResult(unsigned i) const;
  [[nodiscard]] ArrayRef<Type> getInputs() const;
  [[nodiscard]] ArrayRef<Type> getResults() const;

  void print(raw_ostream& os) const ;
};

//===----------------------------------------------------------------------===//
// TupleType - Tuple type with multiple elements
//===----------------------------------------------------------------------===//

class TupleType : public Type {
public:
  using Type::Type;

  static TupleType get(MLIRContext* ctx, ArrayRef<Type> elements);

  static TypeKind getTypeKind() { return TypeKind::TupleType; }

  [[nodiscard]] unsigned size() const;
  [[nodiscard]] bool empty() const { return size() == 0; }
  [[nodiscard]] Type getElementType(unsigned i) const;
  [[nodiscard]] ArrayRef<Type> getTypes() const;

  void print(raw_ostream& os) const ;
};

//===----------------------------------------------------------------------===//
// VectorType - Fixed-size vector type
//===----------------------------------------------------------------------===//

class VectorType : public Type {
public:
  using Type::Type;

  static VectorType get(MLIRContext* ctx, ArrayRef<int64_t> shape, Type elementType);

  static TypeKind getTypeKind() { return TypeKind::VectorType; }

  [[nodiscard]] unsigned getRank() const;
  [[nodiscard]] ArrayRef<int64_t> getShape() const;
  [[nodiscard]] Type getElementType() const;
  [[nodiscard]] int64_t getNumElements() const;
  [[nodiscard]] bool hasStaticShape() const;

  void print(raw_ostream& os) const ;
};

//===----------------------------------------------------------------------===//
// RankedTensorType - Ranked tensor type
//===----------------------------------------------------------------------===//

class RankedTensorType : public Type {
public:
  using Type::Type;

  static constexpr int64_t kDynamicDimension = -1;

  static RankedTensorType get(MLIRContext* ctx, ArrayRef<int64_t> shape, Type elementType);

  static TypeKind getTypeKind() { return TypeKind::RankedTensorType; }

  [[nodiscard]] static bool isDynamic(int64_t dim) { return dim == kDynamicDimension; }

  [[nodiscard]] unsigned getRank() const;
  [[nodiscard]] ArrayRef<int64_t> getShape() const;
  [[nodiscard]] Type getElementType() const;
  [[nodiscard]] bool hasStaticShape() const;
  [[nodiscard]] bool isDynamicDim(unsigned idx) const;
  [[nodiscard]] int64_t getNumElements() const;
  void print(raw_ostream& os) const ;
};

//===----------------------------------------------------------------------===//
// UnrankedTensorType - Unranked tensor type
//===----------------------------------------------------------------------===//

class UnrankedTensorType : public Type {
public:
  using Type::Type;

  static UnrankedTensorType get(MLIRContext* ctx, Type elementType);

  static TypeKind getTypeKind() { return TypeKind::UnrankedTensorType; }

  [[nodiscard]] Type getElementType() const;

    void print(raw_ostream& os) const ;
};

//===----------------------------------------------------------------------===//
// MemRefType - Memory reference type
//===----------------------------------------------------------------------===//

class MemRefType : public Type {
public:
  using Type::Type;

  static MemRefType get(MLIRContext* ctx, ArrayRef<int64_t> shape, Type elementType);

  static TypeKind getTypeKind() { return TypeKind::MemRefType; }

  [[nodiscard]] unsigned getRank() const;
  [[nodiscard]] ArrayRef<int64_t> getShape() const;
  [[nodiscard]] Type getElementType() const;
  [[nodiscard]] bool hasStaticShape() const;

  void print(raw_ostream& os) const ;
};

//===----------------------------------------------------------------------===//
// Type Utilities
//===----------------------------------------------------------------------===//

namespace detail {

[[nodiscard]] bool isStandardType(Type type);
[[nodiscard]] std::optional<unsigned> getBitWidth(Type type);

} // namespace detail

} // namespace mini_mlir

#endif // MINI_MLIR_IR_TYPES_H
