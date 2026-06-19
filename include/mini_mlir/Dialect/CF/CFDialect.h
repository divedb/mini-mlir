//===- CFDialect.h - Control Flow Dialect ----------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Control Flow Dialect (cf), which provides operations
// for control flow manipulation.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_DIALECT_CF_CFDIALECT_H
#define MINI_MLIR_DIALECT_CF_CFDIALECT_H

#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Value.h"

namespace mini_mlir {

class Block;
class Region;

//===----------------------------------------------------------------------===//
// CFDialect - Control Flow Dialect
//===----------------------------------------------------------------------===//

/// CFDialect - The control flow dialect provides operations for implementing
/// control flow constructs like branches, conditional branches, and switches.
class CFDialect : public Dialect {
public:
  explicit CFDialect(MLIRContext* context);

  static StringRef getDialectNamespace() { return "cf"; }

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
// BranchOp - Unconditional branch
//===----------------------------------------------------------------------===//

namespace cf {

/// BranchOp - An unconditional branch operation.
///
/// Syntax: cf.br ^dest(%arg0, %arg1, ...) : (type0, type1, ...)
///
/// Transfers control unconditionally to the destination block, passing the
/// specified block arguments.
class BranchOp {
public:
  explicit BranchOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the destination block.
  [[nodiscard]] Block* getDest() const;

  /// Get the destination block arguments.
  [[nodiscard]] ArrayRef<Value> getDestOperands() const;

  /// Get the number of destination operands.
  [[nodiscard]] unsigned getNumDestOperands() const;

  /// Get a destination operand.
  [[nodiscard]] Value getDestOperand(unsigned i) const;

  static constexpr StringRef getOperationName() { return "cf.br"; }

  /// Create a branch operation.
  static Operation* create(MLIRContext* ctx, Block* dest,
                          ArrayRef<Value> destOperands = {});

private:
  Operation* operation_;
};

} // namespace cf

//===----------------------------------------------------------------------===//
// CondBranchOp - Conditional branch
//===----------------------------------------------------------------------===//

namespace cf {

/// CondBranchOp - A conditional branch operation.
///
/// Syntax: cf.cond_br %cond, ^true(%arg0, ...), ^false(%arg1, ...)
///            : (type0, ...) -> (type1, ...)
///
/// Transfers control to one of two destination blocks based on a boolean
/// condition, passing the specified block arguments to the chosen block.
class CondBranchOp {
public:
  explicit CondBranchOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the condition value.
  [[nodiscard]] Value getCondition() const;

  /// Get the true destination block.
  [[nodiscard]] Block* getTrueDest() const;

  /// Get the false destination block.
  [[nodiscard]] Block* getFalseDest() const;

  /// Get the true destination operands.
  [[nodiscard]] ArrayRef<Value> getTrueDestOperands() const;

  /// Get the false destination operands.
  [[nodiscard]] ArrayRef<Value> getFalseDestOperands() const;

  static constexpr StringRef getOperationName() { return "cf.cond_br"; }

  /// Create a conditional branch operation.
  static Operation* create(MLIRContext* ctx, Value condition,
                          Block* trueDest, ArrayRef<Value> trueOperands,
                          Block* falseDest, ArrayRef<Value> falseOperands);

private:
  Operation* operation_;
};

} // namespace cf

//===----------------------------------------------------------------------===//
// SwitchOp - Switch statement
//===----------------------------------------------------------------------===//

namespace cf {

/// SwitchOp - A switch operation for multi-way branches.
///
/// Syntax: cf.switch %flag : i32, [
///           default: ^bbDefault(%arg0),
///           0: ^bb0(%arg1),
///           1, 2: ^bb1(%arg2)
///         ]
///
/// Transfers control to one of several destination blocks based on the value
/// of a flag, similar to a C switch statement.
class SwitchOp {
public:
  explicit SwitchOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the flag value.
  [[nodiscard]] Value getFlag() const;

  /// Get the default destination.
  [[nodiscard]] Block* getDefaultDest() const;

  /// Get the default destination operands.
  [[nodiscard]] ArrayRef<Value> getDefaultDestOperands() const;

  /// Get the number of cases.
  [[nodiscard]] unsigned getNumCases() const;

  /// Get a case value.
  [[nodiscard]] int64_t getCaseValue(unsigned i) const;

  /// Get a case destination.
  [[nodiscard]] Block* getCaseDest(unsigned i) const;

  /// Get case destination operands.
  [[nodiscard]] ArrayRef<Value> getCaseDestOperands(unsigned i) const;

  static constexpr StringRef getOperationName() { return "cf.switch"; }

  /// Create a switch operation.
  static Operation* create(MLIRContext* ctx, Value flag,
                          Block* defaultDest, ArrayRef<Value> defaultOperands,
                          ArrayRef<int64_t> caseValues,
                          ArrayRef<Block*> caseDests,
                          ArrayRef<ArrayRef<Value>> caseOperands);

private:
  Operation* operation_;
};

} // namespace cf

//===----------------------------------------------------------------------===//
// AssertOp - Runtime assertion
//===----------------------------------------------------------------------===//

namespace cf {

/// AssertOp - A runtime assertion operation.
///
/// Syntax: cf.assert %cond, "error message"
///
/// Asserts that the condition is true at runtime. If the condition is false,
/// the program terminates with the given error message.
class AssertOp {
public:
  explicit AssertOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the condition value.
  [[nodiscard]] Value getCondition() const;

  /// Get the error message.
  [[nodiscard]] StringRef getMessage() const;

  static constexpr StringRef getOperationName() { return "cf.assert"; }

  /// Create an assertion operation.
  static Operation* create(MLIRContext* ctx, Value condition,
                          StringRef message);

private:
  Operation* operation_;
};

} // namespace cf

} // namespace mini_mlir

#endif // MINI_MLIR_DIALECT_CF_CFDIALECT_H
