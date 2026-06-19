//===- OpBuilder.h - Operation Builder -------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the OpBuilder class, which provides a convenient API for
// creating IR operations.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_OPBUILDER_H
#define MINI_MLIR_IR_OPBUILDER_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/Support/ADT/ArrayRef.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace mini_mlir {

class MLIRContext;
class Region;
class Module;

//===----------------------------------------------------------------------===//
// InsertPoint - Represents an insertion point in a block
//===----------------------------------------------------------------------===//

/// InsertPoint - Represents a location for inserting operations.
/// An insertion point consists of a block and an iterator position within
/// that block.
class InsertPoint {
public:
  /// Create an insertion point at the beginning of a block.
  explicit InsertPoint(Block* block) : block_(block), insertBefore_(nullptr) {}

  /// Create an insertion point before a specific operation.
  InsertPoint(Block* block, Operation* insertBefore)
      : block_(block), insertBefore_(insertBefore) {}

  /// Create an invalid insertion point.
  InsertPoint() : block_(nullptr), insertBefore_(nullptr) {}

  /// Check if this is a valid insertion point.
  [[nodiscard]] bool isValid() const { return block_ != nullptr; }

  /// Get the block.
  [[nodiscard]] Block* getBlock() const { return block_; }

  /// Get the operation to insert before (nullptr means end of block).
  [[nodiscard]] Operation* getInsertBefore() const { return insertBefore_; }

  /// Check if inserting at the beginning of the block.
  [[nodiscard]] bool isAtBeginning() const {
    return block_ && !insertBefore_;
  }

private:
  Block* block_;
  Operation* insertBefore_;
};

//===----------------------------------------------------------------------===//
// OpBuilder - Builder for creating IR operations
//===----------------------------------------------------------------------===//

/// OpBuilder - Provides a convenient API for creating IR operations.
///
/// The builder maintains:
/// - An insertion point (block and position within block)
/// - A reference to the MLIRContext
/// - Helper methods for creating types and attributes
///
/// Example usage:
/// @code
/// OpBuilder builder(ctx);
/// builder.setInsertionPointToEnd(block);
///
/// auto* constant = builder.create<arith::ConstantOp>(i32, 42);
/// auto* add = builder.create<arith::AddIOp>(lhs, rhs);
/// @endcode
class OpBuilder {
public:
  using Listener = std::function<void(Operation*)>;

  /// Create a builder with the given context.
  explicit OpBuilder(MLIRContext* ctx);

  /// Create a builder with a specific insertion point.
  OpBuilder(MLIRContext* ctx, const InsertPoint& ip);

  /// Create a builder that inserts at the end of the given block.
  OpBuilder(MLIRContext* ctx, Block* block);

  //===--------------------------------------------------------------------===//
  // Insertion Point Management
  //===--------------------------------------------------------------------===//

  /// Get the current insertion point.
  [[nodiscard]] InsertPoint getInsertionPoint() const { return insertionPoint_; }

  /// Set the insertion point.
  void setInsertionPoint(const InsertPoint& ip) { insertionPoint_ = ip; }

  /// Set insertion point to before a specific operation.
  void setInsertionPoint(Operation* op);

  /// Set insertion point to after a specific operation.
  void setInsertionPointAfter(Operation* op);

  /// Set insertion point to the beginning of a block.
  void setInsertionPointToStart(Block* block);

  /// Set insertion point to the end of a block.
  void setInsertionPointToEnd(Block* block);

  /// Clear the insertion point (builder will not insert anywhere).
  void clearInsertionPoint() { insertionPoint_ = InsertPoint(); }

  /// Get the current block.
  [[nodiscard]] Block* getBlock() const { return insertionPoint_.getBlock(); }

  /// Get the context.
  [[nodiscard]] MLIRContext* getContext() const { return context_; }

  //===--------------------------------------------------------------------===//
  // Operation Creation
  //===--------------------------------------------------------------------===//

  /// Create an operation with the given name, operands, and result types.
  Operation* create(StringRef name,
                    ArrayRef<Value> operands = {},
                    ArrayRef<Type> resultTypes = {},
                    ArrayRef<NamedAttribute> attributes = {});

  /// Create an operation with a single result.
  Operation* create(StringRef name,
                    ArrayRef<Value> operands,
                    Type resultType,
                    ArrayRef<NamedAttribute> attributes = {});

  /// Create an operation using a factory function.
  template <typename OpT, typename... Args>
  OpT create(Args&&... args) {
    Operation* op = OpT::create(context_, std::forward<Args>(args)...);
    insert(op);
    return OpT(op);
  }

  /// Create an operation at a specific location (without using insertion point).
  static Operation* createAtEnd(Block* block, StringRef name,
                                ArrayRef<Value> operands = {},
                                ArrayRef<Type> resultTypes = {},
                                ArrayRef<NamedAttribute> attributes = {});

  //===--------------------------------------------------------------------===//
  // Type Creation Helpers
  //===--------------------------------------------------------------------===//

  /// Get an integer type.
  [[nodiscard]] IntegerType getIntegerType(unsigned width) const;

  /// Get an integer type with specific signedness.
  [[nodiscard]] IntegerType getIntegerType(unsigned width,
                                            IntegerType::SignednessSemantics signedness) const;

  /// Get a signed integer type.
  [[nodiscard]] IntegerType getSignedIntegerType(unsigned width) const;

  /// Get an unsigned integer type.
  [[nodiscard]] IntegerType getUnsignedIntegerType(unsigned width) const;

  /// Get i1 type.
  [[nodiscard]] IntegerType getI1Type() const { return getIntegerType(1); }

  /// Get i8 type.
  [[nodiscard]] IntegerType getI8Type() const { return getIntegerType(8); }

  /// Get i16 type.
  [[nodiscard]] IntegerType getI16Type() const { return getIntegerType(16); }

  /// Get i32 type.
  [[nodiscard]] IntegerType getI32Type() const { return getIntegerType(32); }

  /// Get i64 type.
  [[nodiscard]] IntegerType getI64Type() const { return getIntegerType(64); }

  /// Get a float type.
  [[nodiscard]] FloatType getFloatType(FloatType::FloatSemantics semantics) const;

  /// Get f16 type.
  [[nodiscard]] FloatType getF16Type() const { return getFloatType(FloatType::FloatSemantics::Float16); }

  /// Get f32 type.
  [[nodiscard]] FloatType getF32Type() const { return getFloatType(FloatType::FloatSemantics::Float32); }

  /// Get f64 type.
  [[nodiscard]] FloatType getF64Type() const { return getFloatType(FloatType::FloatSemantics::Float64); }

  /// Get index type.
  [[nodiscard]] IndexType getIndexType() const;

  /// Get none type.
  [[nodiscard]] NoneType getNoneType() const;

  /// Get a function type.
  [[nodiscard]] FunctionType getFunctionType(ArrayRef<Type> inputs,
                                             ArrayRef<Type> results) const;

  /// Get a tuple type.
  [[nodiscard]] TupleType getTupleType(ArrayRef<Type> elements) const;

  /// Get a vector type.
  [[nodiscard]] VectorType getVectorType(ArrayRef<int64_t> shape,
                                         Type elementType) const;

  /// Get a ranked tensor type.
  [[nodiscard]] RankedTensorType getRankedTensorType(ArrayRef<int64_t> shape,
                                                    Type elementType) const;

  /// Get an unranked tensor type.
  [[nodiscard]] UnrankedTensorType getUnrankedTensorType(Type elementType) const;

  /// Get a memref type.
  [[nodiscard]] MemRefType getMemRefType(ArrayRef<int64_t> shape,
                                         Type elementType) const;

  //===--------------------------------------------------------------------===//
  // Attribute Creation Helpers
  //===--------------------------------------------------------------------===//

  /// Get a boolean attribute.
  [[nodiscard]] BoolAttr getBoolAttr(bool value) const;

  /// Get an integer attribute.
  [[nodiscard]] IntegerAttr getIntegerAttr(Type type, int64_t value) const;

  /// Get a float attribute.
  [[nodiscard]] FloatAttr getFloatAttr(Type type, double value) const;

  /// Get a string attribute.
  [[nodiscard]] StringAttr getStringAttr(StringRef value) const;

  /// Get a type attribute.
  [[nodiscard]] TypeAttr getTypeAttr(Type type) const;

  /// Get an array attribute.
  [[nodiscard]] ArrayAttr getArrayAttr(ArrayRef<Attribute> values) const;

  /// Get a dictionary attribute.
  [[nodiscard]] DictionaryAttr getDictionaryAttr(ArrayRef<NamedAttribute> values) const;

  /// Get a named attribute.
  [[nodiscard]] NamedAttribute getNamedAttr(StringRef name, Attribute value) const;

  //===--------------------------------------------------------------------===//
  // Block Creation
  //===--------------------------------------------------------------------===//

  /// Create a new block and insert it into a region.
  Block* createBlock(Region* parent, ArrayRef<Type> argTypes = {});

  /// Create a new block and insert it before another block.
  Block* createBlock(Block* insertBefore, ArrayRef<Type> argTypes = {});

  //===--------------------------------------------------------------------===//
  // Listeners
  //===--------------------------------------------------------------------===//

  /// Add a listener that is called when an operation is created.
  void addListener(Listener listener) {
    listeners_.push_back(std::move(listener));
  }

  /// Clear all listeners.
  void clearListeners() { listeners_.clear(); }

private:
  /// Insert an operation at the current insertion point.
  void insert(Operation* op);

  /// Notify all listeners about a newly created operation.
  void notifyListeners(Operation* op);

  MLIRContext* context_;
  InsertPoint insertionPoint_;
  std::vector<Listener> listeners_;
};

//===----------------------------------------------------------------------===//
// BuilderRAII - RAII helper for saving/restoring insertion point
//===----------------------------------------------------------------------===//

/// BuilderRAII - Saves the insertion point on construction and restores it
/// on destruction.
class InsertionGuard {
public:
  explicit InsertionGuard(OpBuilder& builder)
      : builder_(builder), savedPoint_(builder.getInsertionPoint()) {}

  ~InsertionGuard() { builder_.setInsertionPoint(savedPoint_); }

  // Non-copyable
  InsertionGuard(const InsertionGuard&) = delete;
  InsertionGuard& operator=(const InsertionGuard&) = delete;

private:
  OpBuilder& builder_;
  InsertPoint savedPoint_;
};

} // namespace mini_mlir

#endif // MINI_MLIR_IR_OPBUILDER_H
