//===- ToyDialect.h - Toy Dialect for Demonstration ------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines a toy dialect for demonstrating lowering pipelines.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_DIALECT_TOY_TOYDIALECT_H
#define MINI_MLIR_DIALECT_TOY_TOYDIALECT_H

#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Value.h"

namespace mini_mlir {

class MLIRContext;
class Block;

//===----------------------------------------------------------------------===//
// ToyDialect - A toy dialect for demonstration
//===----------------------------------------------------------------------===//

/// ToyDialect - A simple dialect for demonstrating lowering concepts.
///
/// This dialect includes:
/// - toy.constant: Create a constant tensor
/// - toy.add: Element-wise addition
/// - toy.mul: Element-wise multiplication
/// - toy.print: Print a value (for debugging)
/// - toy.reshape: Reshape a tensor
/// - toy.transpose: Transpose a tensor
/// - toy.func: Define a toy function
/// - toy.return: Return from a toy function
class ToyDialect : public Dialect {
public:
  explicit ToyDialect(MLIRContext* context);

  static StringRef getDialectNamespace() { return "toy"; }

  /// Parse an operation in this dialect.
  Operation* parseOperation(StringRef name,
                            ArrayRef<Value> operands,
                            ArrayRef<Type> resultTypes,
                            ArrayRef<NamedAttribute> attributes) override;

  /// Print an operation in this dialect.
  void printOperation(Operation* op, raw_ostream& os) const override;

  /// Verify an operation in this dialect.
  bool verifyOperation(Operation* op) const override;
};

//===----------------------------------------------------------------------===//
// Toy Operations
//===----------------------------------------------------------------------===//

namespace toy {

//===----------------------------------------------------------------------===//
// ConstantOp - Create a constant tensor
//===----------------------------------------------------------------------===//

/// ConstantOp - Creates a constant tensor with the given values.
///
/// Syntax: %result = toy.constant dense<[values]> : tensor<shape, type>
///
/// Example:
///   %0 = toy.constant dense<[1.0, 2.0, 3.0]> : tensor<3xf32>
class ConstantOp {
public:
  explicit ConstantOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the constant values as an array attribute.
  [[nodiscard]] ArrayAttr getValues() const;

  /// Get the result type.
  [[nodiscard]] Type getType() const;

  /// Get the result value.
  [[nodiscard]] Value getResult() const;

  static constexpr StringRef getOperationName() { return "toy.constant"; }

  /// Create a constant operation with float values.
  static Operation* create(MLIRContext* ctx, ArrayRef<double> values,
                          ArrayRef<int64_t> shape);

  /// Create a constant operation with integer values.
  static Operation* create(MLIRContext* ctx, ArrayRef<int64_t> values,
                          ArrayRef<int64_t> shape);

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// AddOp - Element-wise addition
//===----------------------------------------------------------------------===//

/// AddOp - Performs element-wise addition of two tensors.
///
/// Syntax: %result = toy.add %lhs, %rhs : tensor<shape, type>
///
/// Example:
///   %sum = toy.add %a, %b : tensor<3xf32>
class AddOp {
public:
  explicit AddOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the left operand.
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }

  /// Get the right operand.
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }

  /// Get the result.
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  /// Get the element type.
  [[nodiscard]] Type getElementType() const;

  static constexpr StringRef getOperationName() { return "toy.add"; }

  /// Create an add operation.
  static Operation* create(MLIRContext* ctx, Value lhs, Value rhs);

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// MulOp - Element-wise multiplication
//===----------------------------------------------------------------------===//

/// MulOp - Performs element-wise multiplication of two tensors.
///
/// Syntax: %result = toy.mul %lhs, %rhs : tensor<shape, type>
class MulOp {
public:
  explicit MulOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the left operand.
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }

  /// Get the right operand.
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }

  /// Get the result.
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "toy.mul"; }

  /// Create a mul operation.
  static Operation* create(MLIRContext* ctx, Value lhs, Value rhs);

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// PrintOp - Print a value
//===----------------------------------------------------------------------===//

/// PrintOp - Prints a tensor value to stdout (for debugging).
///
/// Syntax: toy.print %input : tensor<shape, type>
class PrintOp {
public:
  explicit PrintOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the input operand.
  [[nodiscard]] Value getInput() const { return operation_->getOperand(0); }

  static constexpr StringRef getOperationName() { return "toy.print"; }

  /// Create a print operation.
  static Operation* create(MLIRContext* ctx, Value input);

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// ReshapeOp - Reshape a tensor
//===----------------------------------------------------------------------===//

/// ReshapeOp - Reshapes a tensor to a new shape.
///
/// Syntax: %result = toy.reshape %input : tensor<old_shape, type> -> tensor<new_shape, type>
class ReshapeOp {
public:
  explicit ReshapeOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the input operand.
  [[nodiscard]] Value getInput() const { return operation_->getOperand(0); }

  /// Get the result.
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  /// Get the new shape.
  [[nodiscard]] ArrayRef<int64_t> getNewShape() const;

  static constexpr StringRef getOperationName() { return "toy.reshape"; }

  /// Create a reshape operation.
  static Operation* create(MLIRContext* ctx, Value input,
                          ArrayRef<int64_t> newShape);

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// TransposeOp - Transpose a tensor
//===----------------------------------------------------------------------===//

/// TransposeOp - Transposes a 2D tensor.
///
/// Syntax: %result = toy.transpose %input : tensor<MxN, type> -> tensor<NxM, type>
class TransposeOp {
public:
  explicit TransposeOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the input operand.
  [[nodiscard]] Value getInput() const { return operation_->getOperand(0); }

  /// Get the result.
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "toy.transpose"; }

  /// Create a transpose operation.
  static Operation* create(MLIRContext* ctx, Value input);

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// FuncOp - Toy function
//===----------------------------------------------------------------------===//

/// FuncOp - Defines a toy function.
///
/// Syntax:
/// toy.func @name(%args: types) -> result_types {
///   // body
/// }
class FuncOp {
public:
  explicit FuncOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the function name.
  [[nodiscard]] StringRef getName() const;

  /// Get the function type.
  [[nodiscard]] FunctionType getFunctionType() const;

  /// Get the function body region.
  [[nodiscard]] Region& getBody() const;

  /// Get the entry block.
  [[nodiscard]] Block* getEntryBlock() const;

  /// Get the number of arguments.
  [[nodiscard]] unsigned getNumArguments() const;

  /// Get an argument by index.
  [[nodiscard]] BlockArgument* getArgument(unsigned index) const;

  static constexpr StringRef getOperationName() { return "toy.func"; }

  /// Create a toy function.
  static Operation* create(MLIRContext* ctx, StringRef name,
                          FunctionType type);

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// ReturnOp - Return from toy function
//===----------------------------------------------------------------------===//

/// ReturnOp - Returns from a toy function.
///
/// Syntax: toy.return %values...
class ReturnOp {
public:
  explicit ReturnOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the return values.
  [[nodiscard]] ArrayRef<Value> getOperands() const {
    return operation_->getOperands();
  }

  static constexpr StringRef getOperationName() { return "toy.return"; }

  /// Create a return operation.
  static Operation* create(MLIRContext* ctx, ArrayRef<Value> values = {});

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// GenericCallOp - Generic function call
//===----------------------------------------------------------------------===//

/// GenericCallOp - Calls a function by name.
///
/// Syntax: %results = toy.generic_call @callee(%args...) : (arg_types) -> (result_types)
class GenericCallOp {
public:
  explicit GenericCallOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the callee name.
  [[nodiscard]] StringRef getCallee() const;

  /// Get the arguments.
  [[nodiscard]] ArrayRef<Value> getArgOperands() const {
    return operation_->getOperands();
  }

  /// Get the results.
  [[nodiscard]] ArrayRef<Value> getResults() const;

  static constexpr StringRef getOperationName() { return "toy.generic_call"; }

  /// Create a call operation.
  static Operation* create(MLIRContext* ctx, StringRef callee,
                          ArrayRef<Value> args,
                          ArrayRef<Type> resultTypes);

private:
  Operation* operation_;
};

} // namespace toy

} // namespace mini_mlir

#endif // MINI_MLIR_DIALECT_TOY_TOYDIALECT_H
