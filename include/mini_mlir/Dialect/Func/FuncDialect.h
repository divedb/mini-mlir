//===- FuncDialect.h - Function Dialect -----------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Func dialect, which provides function operations.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_DIALECT_FUNC_FUNCDIALECT_H
#define MINI_MLIR_DIALECT_FUNC_FUNCDIALECT_H

#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Value.h"

namespace mini_mlir {

class Block;
class Region;

//===----------------------------------------------------------------------===//
// FuncDialect - Function Dialect
//===----------------------------------------------------------------------===//

/// FuncDialect - The function dialect provides operations for defining
/// and calling functions.
class FuncDialect : public Dialect {
public:
  explicit FuncDialect(MLIRContext* context);

  static StringRef getDialectNamespace() { return "func"; }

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
// FuncOp - Function definition operation
//===----------------------------------------------------------------------===//

namespace func {

/// FuncOp - Defines a function.
///
/// Syntax:
/// func.func @name(%arg0: type0, %arg1: type1) -> (result_types) {
///   // function body
/// }
///
/// A function has:
/// - A symbol name (for referencing)
/// - A function type (argument types -> result types)
/// - A single region containing blocks
/// - Optional attributes (visibility, etc.)
class FuncOp {
public:
  explicit FuncOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the function name (symbol name).
  [[nodiscard]] StringRef getName() const;

  /// Get the function type.
  [[nodiscard]] FunctionType getFunctionType() const;

  /// Get the function's region (body).
  [[nodiscard]] Region& getBody() const;

  /// Get the entry block.
  [[nodiscard]] Block* getEntryBlock() const;

  /// Get the number of arguments.
  [[nodiscard]] unsigned getNumArguments() const;

  /// Get an argument by index.
  [[nodiscard]] BlockArgument* getArgument(unsigned index) const;

  /// Get all arguments.
  [[nodiscard]] std::vector<BlockArgument*> getArguments() const;

  /// Get the number of results.
  [[nodiscard]] unsigned getNumResults() const;

  /// Get a result type by index.
  [[nodiscard]] Type getResultType(unsigned index) const;

  /// Check if the function is external (has no body).
  [[nodiscard]] bool isExternal() const;

  /// Check if the function is private (not visible outside module).
  [[nodiscard]] bool isPrivate() const;

  /// Check if the function is public (visible outside module).
  [[nodiscard]] bool isPublic() const;

  /// Add an argument to the function.
  BlockArgument* addArgument(Type type);

  static constexpr StringRef getOperationName() { return "func.func"; }

  /// Create a function operation.
  static Operation* create(MLIRContext* ctx, StringRef name,
                          FunctionType type,
                          ArrayRef<NamedAttribute> attrs = {});

  /// Create an external function (no body).
  static Operation* createExternal(MLIRContext* ctx, StringRef name,
                                   FunctionType type,
                                   ArrayRef<NamedAttribute> attrs = {});

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// ReturnOp - Return from function
//===----------------------------------------------------------------------===//

/// ReturnOp - Returns from a function.
///
/// Syntax: func.return %values...
///
/// A return operation terminates a function and returns values to the caller.
class ReturnOp {
public:
  explicit ReturnOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the return values.
  [[nodiscard]] ArrayRef<Value> getOperands() const;

  /// Get the number of return values.
  [[nodiscard]] unsigned getNumOperands() const {
    return operation_->getNumOperands();
  }

  /// Get a return value by index.
  [[nodiscard]] Value getOperand(unsigned index) const {
    return operation_->getOperand(index);
  }

  /// Get the types of return values.
  [[nodiscard]] std::vector<Type> getOperandTypes() const;

  static constexpr StringRef getOperationName() { return "func.return"; }

  /// Create a return operation.
  static Operation* create(MLIRContext* ctx, ArrayRef<Value> values = {});

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// CallOp - Function call operation
//===----------------------------------------------------------------------===//

/// CallOp - Calls a function.
///
/// Syntax: %results = func.call @callee(%args...) : (arg_types) -> (result_types)
///
/// A call operation:
/// - References a function by symbol name
/// - Passes arguments to the function
/// - Returns the function's results
class CallOp {
public:
  explicit CallOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the callee (function name).
  [[nodiscard]] StringRef getCallee() const;

  /// Get the function type.
  [[nodiscard]] FunctionType getFunctionType() const;

  /// Get the call arguments.
  [[nodiscard]] ArrayRef<Value> getArgOperands() const;

  /// Get the number of call arguments.
  [[nodiscard]] unsigned getNumArgOperands() const;

  /// Get a call argument by index.
  [[nodiscard]] Value getArgOperand(unsigned index) const;

  /// Get the call results.
  [[nodiscard]] ArrayRef<Value> getResults() const;

  /// Get the number of results.
  [[nodiscard]] unsigned getNumResults() const;

  /// Get a result by index.
  [[nodiscard]] Value getResult(unsigned index) const;

  static constexpr StringRef getOperationName() { return "func.call"; }

  /// Create a call operation.
  static Operation* create(MLIRContext* ctx, StringRef callee,
                          ArrayRef<Value> args,
                          ArrayRef<Type> resultTypes);

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// ConstantOp - Function constant operation
//===----------------------------------------------------------------------===//

/// ConstantOp - Defines a constant value in a function.
///
/// Syntax: %result = func.constant @symbol : type
///
/// Creates a reference to a global constant or function.
class ConstantOp {
public:
  explicit ConstantOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the symbol being referenced.
  [[nodiscard]] StringRef getSymbol() const;

  /// Get the result type.
  [[nodiscard]] Type getType() const;

  /// Get the result value.
  [[nodiscard]] Value getResult() const;

  static constexpr StringRef getOperationName() { return "func.constant"; }

  /// Create a constant operation.
  static Operation* create(MLIRContext* ctx, StringRef symbol, Type type);

private:
  Operation* operation_;
};

//===----------------------------------------------------------------------===//
// CallIndirectOp - Indirect function call
//===----------------------------------------------------------------------===//

/// CallIndirectOp - Calls a function through a function pointer.
///
/// Syntax: %results = func.call_indirect %callee(%args...) : (arg_types) -> (result_types)
class CallIndirectOp {
public:
  explicit CallIndirectOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the callee (function pointer).
  [[nodiscard]] Value getCallee() const;

  /// Get the call arguments.
  [[nodiscard]] ArrayRef<Value> getArgOperands() const;

  /// Get the function type.
  [[nodiscard]] FunctionType getFunctionType() const;

  /// Get the results.
  [[nodiscard]] ArrayRef<Value> getResults() const;

  static constexpr StringRef getOperationName() { return "func.call_indirect"; }

  /// Create an indirect call operation.
  static Operation* create(MLIRContext* ctx, Value callee,
                          ArrayRef<Value> args,
                          ArrayRef<Type> resultTypes);

private:
  Operation* operation_;
};

} // namespace func

//===----------------------------------------------------------------------===//
// Helper Functions
//===----------------------------------------------------------------------===//

/// Get all functions in a module.
std::vector<func::FuncOp> getModuleFunctions(Operation* module);

/// Look up a function by name in a module.
func::FuncOp lookupFunction(Operation* module, StringRef name);

/// Check if a function exists in a module.
bool hasFunction(Operation* module, StringRef name);

} // namespace mini_mlir

#endif // MINI_MLIR_DIALECT_FUNC_FUNCDIALECT_H
