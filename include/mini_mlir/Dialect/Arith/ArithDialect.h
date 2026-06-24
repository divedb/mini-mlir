//===- ArithDialect.h - Arithmetic Dialect --------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Arith dialect, which provides arithmetic operations.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_DIALECT_ARITH_DIALECT_H
#define MINI_MLIR_DIALECT_ARITH_DIALECT_H

#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Types.h"

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// ArithDialect - Arithmetic dialect for basic math operations
//===----------------------------------------------------------------------===//

class ArithDialect : public Dialect {
public:
  explicit ArithDialect(MLIRContext* context);

  static StringRef getDialectNamespace() { return "arith"; }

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
// Arith Operations
//===----------------------------------------------------------------------===//

namespace arith {

/// AddIOp - Integer addition.
class AddIOp {
public:
  explicit AddIOp(Operation* op) : operation_(op) {}

  /// Get the underlying operation.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the lhs operand.
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }

  /// Get the rhs operand.
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }

  /// Get the result.
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "arith.addi"; }

  /// Create an AddIOp.
  static Operation* create(MLIRContext* ctx, Value lhs, Value rhs);

private:
  Operation* operation_;
};

/// SubIOp - Integer subtraction.
class SubIOp {
public:
  explicit SubIOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "arith.subi"; }

  static Operation* create(MLIRContext* ctx, Value lhs, Value rhs);

private:
  Operation* operation_;
};

/// MulIOp - Integer multiplication.
class MulIOp {
public:
  explicit MulIOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "arith.muli"; }

  static Operation* create(MLIRContext* ctx, Value lhs, Value rhs);

private:
  Operation* operation_;
};

/// DivIOp - Integer division.
class DivIOp {
public:
  explicit DivIOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "arith.divi"; }

  static Operation* create(MLIRContext* ctx, Value lhs, Value rhs);

private:
  Operation* operation_;
};

/// ConstantOp - Integer constant.
class ConstantOp {
public:
  explicit ConstantOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }
  [[nodiscard]] int64_t getValue() const;
  [[nodiscard]] Type getType() const { return getResult().getType(); }

  static constexpr StringRef getOperationName() { return "arith.constant"; }

  static Operation* create(MLIRContext* ctx, Type type, int64_t value);

private:
  Operation* operation_;
};

/// AddFOp - Floating-point addition.
class AddFOp {
public:
  explicit AddFOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "arith.addf"; }

  static Operation* create(MLIRContext* ctx, Value lhs, Value rhs);

private:
  Operation* operation_;
};

/// CmpIOp - Integer comparison.
class CmpIOp {
public:
  enum class Predicate : unsigned {
    EQ = 0,  // Equal
    NE = 1,  // Not equal
    SLT = 2, // Signed less than
    SLE = 3, // Signed less than or equal
    SGT = 4, // Signed greater than
    SGE = 5, // Signed greater than or equal
    ULT = 6, // Unsigned less than
    ULE = 7, // Unsigned less than or equal
    UGT = 8, // Unsigned greater than
    UGE = 9, // Unsigned greater than or equal
  };

  explicit CmpIOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Predicate getPredicate() const;
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "arith.cmpi"; }

  static Operation* create(MLIRContext* ctx, Predicate pred, Value lhs, Value rhs);

private:
  Operation* operation_;
};

} // namespace arith

} // namespace mini_mlir

#endif // MINI_MLIR_DIALECT_ARITH_ARITH_DIALECT_H
