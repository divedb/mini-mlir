//===- BuiltinDialect.h - Builtin Dialect ---------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Builtin dialect, which provides core operations.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_DIALECT_BUILTIN_DIALECT_H
#define MINI_MLIR_DIALECT_BUILTIN_DIALECT_H

#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Types.h"

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// BuiltinDialect - Core dialect providing fundamental operations
//===----------------------------------------------------------------------===//

class BuiltinDialect : public Dialect {
public:
  explicit BuiltinDialect(MLIRContext* context);

  static StringRef getDialectNamespace() { return "builtin"; }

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
// ModuleOp - The module operation
//===----------------------------------------------------------------------===//

namespace builtin {

/// ModuleOp - The top-level module operation.
class ModuleOp {
public:
  explicit ModuleOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the module's region.
  [[nodiscard]] Region& getBody();

  /// Get the context.
  [[nodiscard]] MLIRContext* getContext() const;

  /// Print the module.
  void print(raw_ostream& os) const;

  static constexpr StringRef getOperationName() { return "builtin.module"; }

  /// Create a module operation.
  static Operation* create(MLIRContext* ctx);

private:
  Operation* operation_;
};

/// FuncOp - A function operation.
class FuncOp {
public:
  explicit FuncOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the function name.
  [[nodiscard]] StringRef getName() const;

  /// Get the function type.
  [[nodiscard]] FunctionType getFunctionType() const;

  /// Get the function's region.
  [[nodiscard]] Region& getBody();

  /// Get the number of arguments.
  [[nodiscard]] unsigned getNumArguments() const;

  /// Get an argument.
  [[nodiscard]] BlockArgument* getArgument(unsigned i) const;

  static constexpr StringRef getOperationName() { return "builtin.func"; }

  /// Create a function operation.
  static Operation* create(MLIRContext* ctx, StringRef name, FunctionType type);

private:
  Operation* operation_;
};

/// ReturnOp - A return operation.
class ReturnOp {
public:
  explicit ReturnOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the return operands.
  [[nodiscard]] ArrayRef<Value> getOperands() const;

  static constexpr StringRef getOperationName() { return "builtin.return"; }

  /// Create a return operation.
  static Operation* create(MLIRContext* ctx, ArrayRef<Value> operands = {});

private:
  Operation* operation_;
};

} // namespace builtin

} // namespace mini_mlir

#endif // MINI_MLIR_DIALECT_BUILTIN_BUILTIN_DIALECT_H
