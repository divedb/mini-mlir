//===- LLVMDialect.h - LLVM Dialect ----------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the LLVM dialect for lowering to LLVM IR.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_DIALECT_LLVM_LLVMDIALECT_H
#define MINI_MLIR_DIALECT_LLVM_LLVMDIALECT_H

#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Types.h"

namespace mini_mlir {

class MLIRContext;

//===----------------------------------------------------------------------===//
// LLVMDialect - LLVM IR dialect
//===----------------------------------------------------------------------===//

/// LLVMDialect - A dialect representing LLVM IR operations.
///
/// This dialect includes:
/// - llvm.mlir.constant: Create an LLVM constant
/// - llvm.add: Integer addition
/// - llvm.sub: Integer subtraction
/// - llvm.mul: Integer multiplication
/// - llvm.sdiv: Signed integer division
/// - llvm.icmp: Integer comparison
/// - llvm.call: Function call
/// - llvm.return: Return from function
/// - llvm.br: Unconditional branch
/// - llvm.cond_br: Conditional branch
/// - llvm.func: Function definition
/// - llvm.alloca: Stack allocation
/// - llvm.load: Load from pointer
/// - llvm.store: Store to pointer
/// - llvm.getelementptr: Get element pointer
class LLVMDialect : public Dialect {
public:
  explicit LLVMDialect(MLIRContext* context);

  static StringRef getDialectNamespace() { return "llvm"; }

  Operation* parseOperation(StringRef name,
                            ArrayRef<Value> operands,
                            ArrayRef<Type> resultTypes,
                            ArrayRef<NamedAttribute> attributes) override;

  void printOperation(Operation* op, raw_ostream& os) const override;

  bool verifyOperation(Operation* op) const override;
};

/// LLVMPointerType - An LLVM pointer type (opaque or typed).
class LLVMPointerType : public Type {
public:
  using Type::Type;

  static LLVMPointerType get(MLIRContext* ctx, Type elementType = Type());

  static TypeKind getTypeKind() { return TypeKind::LLVMType; }

  [[nodiscard]] Type getElementType() const;
  [[nodiscard]] bool isOpaque() const;

  void print(raw_ostream& os) const;
};

//===----------------------------------------------------------------------===//
// LLVM Operations
//===----------------------------------------------------------------------===//

namespace llvm {

/// ConstantOp - LLVM constant.
class ConstantOp {
public:
  explicit ConstantOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }
  [[nodiscard]] Attribute getValue() const {
    return operation_->getAttribute("value");
  }

  static constexpr StringRef getOperationName() { return "llvm.mlir.constant"; }

  static Operation* create(MLIRContext* ctx, Type type, int64_t value);
  static Operation* create(MLIRContext* ctx, Type type, double value);

private:
  Operation* operation_;
};

/// AddOp - Integer addition.
class AddOp {
public:
  explicit AddOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "llvm.add"; }

  static Operation* create(MLIRContext* ctx, Value lhs, Value rhs);

private:
  Operation* operation_;
};

/// SubOp - Integer subtraction.
class SubOp {
public:
  explicit SubOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "llvm.sub"; }

  static Operation* create(MLIRContext* ctx, Value lhs, Value rhs);

private:
  Operation* operation_;
};

/// MulOp - Integer multiplication.
class MulOp {
public:
  explicit MulOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "llvm.mul"; }

  static Operation* create(MLIRContext* ctx, Value lhs, Value rhs);

private:
  Operation* operation_;
};

/// SDivOp - Signed integer division.
class SDivOp {
public:
  explicit SDivOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Value getLhs() const { return operation_->getOperand(0); }
  [[nodiscard]] Value getRhs() const { return operation_->getOperand(1); }
  [[nodiscard]] Value getResult() const { return operation_->getResult(0); }

  static constexpr StringRef getOperationName() { return "llvm.sdiv"; }

  static Operation* create(MLIRContext* ctx, Value lhs, Value rhs);

private:
  Operation* operation_;
};

/// ReturnOp - Return from function.
class ReturnOp {
public:
  explicit ReturnOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] ArrayRef<Value> getOperands() const {
    return operation_->getOperands();
  }

  static constexpr StringRef getOperationName() { return "llvm.return"; }

  static Operation* create(MLIRContext* ctx, ArrayRef<Value> values = {});

private:
  Operation* operation_;
};

/// CallOp - Function call.
class CallOp {
public:
  explicit CallOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] StringRef getCallee() const;
  [[nodiscard]] ArrayRef<Value> getArgOperands() const {
    return operation_->getOperands();
  }

  static constexpr StringRef getOperationName() { return "llvm.call"; }

  static Operation* create(MLIRContext* ctx, StringRef callee,
                           ArrayRef<Value> args,
                           ArrayRef<Type> resultTypes);

private:
  Operation* operation_;
};

/// FuncOp - LLVM function definition.
class FuncOp {
public:
  explicit FuncOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] StringRef getName() const;
  [[nodiscard]] FunctionType getFunctionType() const;
  [[nodiscard]] Region& getBody() const;
  [[nodiscard]] Block* getEntryBlock() const;

  static constexpr StringRef getOperationName() { return "llvm.func"; }

  static Operation* create(MLIRContext* ctx, StringRef name,
                          FunctionType type);

  static Operation* createExternal(MLIRContext* ctx, StringRef name,
                                   FunctionType type);

private:
  Operation* operation_;
};

/// BranchOp - Unconditional branch.
class BranchOp {
public:
  explicit BranchOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Block* getDest() const;
  [[nodiscard]] ArrayRef<Value> getDestOperands() const;

  static constexpr StringRef getOperationName() { return "llvm.br"; }

  static Operation* create(MLIRContext* ctx, Block* dest,
                           ArrayRef<Value> destOperands = {});

private:
  Operation* operation_;
};

/// CondBranchOp - Conditional branch.
class CondBranchOp {
public:
  explicit CondBranchOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }
  [[nodiscard]] Value getCondition() const;
  [[nodiscard]] Block* getTrueDest() const;
  [[nodiscard]] Block* getFalseDest() const;
  [[nodiscard]] ArrayRef<Value> getTrueDestOperands() const;
  [[nodiscard]] ArrayRef<Value> getFalseDestOperands() const;

  static constexpr StringRef getOperationName() { return "llvm.cond_br"; }

  static Operation* create(MLIRContext* ctx, Value condition,
                           Block* trueDest, ArrayRef<Value> trueOperands,
                           Block* falseDest, ArrayRef<Value> falseOperands);

private:
  Operation* operation_;
};

} // namespace llvm
} // namespace mini_mlir

#endif // MINI_MLIR_DIALECT_LLVM_LLVMDIALECT_H
