//===- LLVMDialect.cpp - LLVM Dialect Implementation -----------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Dialect/LLVM/LLVMDialect.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/IR/TypeStorage.h"

#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// LLVMDialect Implementation
//===----------------------------------------------------------------------===//

LLVMDialect::LLVMDialect(MLIRContext* context)
    : Dialect(getDialectNamespace(), context, TypeID::get<LLVMDialect>()) {}

Operation* LLVMDialect::parseOperation(StringRef name,
                                        ArrayRef<Value> operands,
                                        ArrayRef<Type> resultTypes,
                                        ArrayRef<NamedAttribute> attributes) {
  StringRef opName = name;
  if (opName.starts_with("llvm.")) {
    opName = opName.drop_front(5);
  }

  std::vector<NamedAttribute> attrs(attributes.begin(), attributes.end());
  return Operation::create(getContext(), name, operands, resultTypes, attrs);
}

void LLVMDialect::printOperation(Operation* op, raw_ostream& os) const {
  StringRef name = op->getName();
  StringRef opName = name;
  if (opName.starts_with("llvm.")) {
    opName = opName.drop_front(5);
  }

  // Print result
  if (op->getNumResults() > 0) {
    for (unsigned i = 0; i < op->getNumResults(); ++i) {
      if (i > 0) os << ", ";
      os << "%res" << i;
    }
    os << " = ";
  }

  os << "llvm." << opName;

  // Print operands
  if (op->getNumOperands() > 0) {
    os << " ";
    for (unsigned i = 0; i < op->getNumOperands(); ++i) {
      if (i > 0) os << ", ";
      op->getOperand(i).print(os);
    }
  }

  // Print result type
  if (op->getNumResults() > 0) {
    os << " : ";
    op->getResultTypes()[0].print(os);
  }

  // Special handling for llvm.mlir.constant
  if (opName == "mlir.constant") {
    Attribute value = op->getAttribute("value");
    if (value.isValid()) {
      os << " = ";
      value.print(os);
    }
  }
}

bool LLVMDialect::verifyOperation(Operation* op) const {
  StringRef name = op->getName();
  StringRef opName = name;
  if (opName.starts_with("llvm.")) {
    opName = opName.drop_front(5);
  }

  if (opName == "return") {
    return true;
  }

  if (opName == "br") {
    return op->getNumResults() == 0;
  }

  if (opName == "cond_br") {
    return op->getNumOperands() >= 1 &&
           op->getNumResults() == 0;
  }

  if (opName == "add" || opName == "sub" || opName == "mul" || opName == "sdiv") {
    if (op->getNumOperands() != 2) return false;
    if (op->getNumResults() != 1) return false;
    return true;
  }

  if (opName == "mlir.constant") {
    if (op->getNumOperands() != 0) return false;
    if (op->getNumResults() != 1) return false;
    Attribute value = op->getAttribute("value");
    if (!value.isValid()) return false;
    return true;
  }

  if (opName == "call") {
    if (op->getNumOperands() < 0) return false;
    return op->hasAttribute("callee");
  }

  if (opName == "func") {
    return op->hasAttribute("sym_name") && op->hasAttribute("function_type");
  }

  return false;
}

//===----------------------------------------------------------------------===//
// LLVMPointerType Implementation
//===----------------------------------------------------------------------===//

LLVMPointerType LLVMPointerType::get(MLIRContext* ctx, Type elementType) {
  return LLVMPointerType(ctx->getLLVMPointerTypeStorage(elementType));
}

Type LLVMPointerType::getElementType() const {
  return static_cast<const LLVMPointerTypeStorage*>(storage_)->elementType;
}

bool LLVMPointerType::isOpaque() const {
  return !getElementType().isValid();
}

void LLVMPointerType::print(raw_ostream& os) const {
  if (isOpaque()) {
    os << "!llvm.ptr";
  } else {
    os << "!llvm.ptr<";
    getElementType().print(os);
    os << ">";
  }
}

//===----------------------------------------------------------------------===//
// llvm::ConstantOp Implementation
//===----------------------------------------------------------------------===//

namespace llvm {

Operation* ConstantOp::create(MLIRContext* ctx, Type type, int64_t value) {
  IntegerAttr valueAttr = IntegerAttr::get(ctx, type, value);
  return Operation::create(ctx, getOperationName(), {}, {type},
                          {NamedAttribute("value", valueAttr)});
}

Operation* ConstantOp::create(MLIRContext* ctx, Type type, double value) {
  FloatAttr valueAttr = FloatAttr::get(ctx, type, value);
  return Operation::create(ctx, getOperationName(), {}, {type},
                          {NamedAttribute("value", valueAttr)});
}

//===----------------------------------------------------------------------===//
// llvm::AddOp Implementation
//===----------------------------------------------------------------------===//

Operation* AddOp::create(MLIRContext* ctx, Value lhs, Value rhs) {
  return Operation::create(ctx, getOperationName(), {lhs, rhs}, {lhs.getType()});
}

//===----------------------------------------------------------------------===//
// llvm::SubOp Implementation
//===----------------------------------------------------------------------===//

Operation* SubOp::create(MLIRContext* ctx, Value lhs, Value rhs) {
  return Operation::create(ctx, getOperationName(), {lhs, rhs}, {lhs.getType()});
}

//===----------------------------------------------------------------------===//
// llvm::MulOp Implementation
//===----------------------------------------------------------------------===//

Operation* MulOp::create(MLIRContext* ctx, Value lhs, Value rhs) {
  return Operation::create(ctx, getOperationName(), {lhs, rhs}, {lhs.getType()});
}

//===----------------------------------------------------------------------===//
// llvm::SDivOp Implementation
//===----------------------------------------------------------------------===//

Operation* SDivOp::create(MLIRContext* ctx, Value lhs, Value rhs) {
  return Operation::create(ctx, getOperationName(), {lhs, rhs}, {lhs.getType()});
}

//===----------------------------------------------------------------------===//
// llvm::ReturnOp Implementation
//===----------------------------------------------------------------------===//

Operation* ReturnOp::create(MLIRContext* ctx, ArrayRef<Value> values) {
  return Operation::create(ctx, getOperationName(), values, {});
}

//===----------------------------------------------------------------------===//
// llvm::CallOp Implementation
//===----------------------------------------------------------------------===//

Operation* CallOp::create(MLIRContext* ctx, StringRef callee,
                          ArrayRef<Value> args, ArrayRef<Type> resultTypes) {
  return Operation::create(ctx, getOperationName(), args, resultTypes,
                          {NamedAttribute("callee",
                                         SymbolRefAttr::get(ctx, callee))});
}

StringRef CallOp::getCallee() const {
  Attribute calleeAttr = operation_->getAttribute("callee");
  if (auto symRef = calleeAttr.dyn_cast<SymbolRefAttr>()) {
    return symRef.getSymbol();
  }
  return "";
}

//===----------------------------------------------------------------------===//
// llvm::FuncOp Implementation
//===----------------------------------------------------------------------===//

Operation* FuncOp::create(MLIRContext* ctx, StringRef name, FunctionType type) {
  SmallVector<Type, 4> resultTypes;
  auto* op = Operation::create(ctx, getOperationName(), {}, resultTypes);
  op->setAttribute("sym_name", StringAttr::get(ctx, name));
  op->setAttribute("function_type", TypeAttr::get(ctx, type));
  op->addRegion(std::make_unique<Region>());
  Block* entryBlock = new Block();
  op->getRegion(0).push_back(entryBlock);
  for (unsigned i = 0; i < type.getNumInputs(); ++i) {
    entryBlock->addArgument(type.getInput(i));
  }
  return op;
}

Operation* FuncOp::createExternal(MLIRContext* ctx, StringRef name,
                                   FunctionType type) {
  SmallVector<Type, 4> resultTypes;
  auto* op = Operation::create(ctx, getOperationName(), {}, resultTypes);
  op->setAttribute("sym_name", StringAttr::get(ctx, name));
  op->setAttribute("function_type", TypeAttr::get(ctx, type));
  return op;
}

StringRef FuncOp::getName() const {
  Attribute symName = operation_->getAttribute("sym_name");
  if (auto strAttr = symName.dyn_cast<StringAttr>()) {
    return strAttr.getValue();
  }
  return "";
}

FunctionType FuncOp::getFunctionType() const {
  Attribute typeAttr = operation_->getAttribute("function_type");
  if (auto t = typeAttr.dyn_cast<TypeAttr>()) {
    return t.getValue().dyn_cast<FunctionType>();
  }
  return FunctionType();
}

Region& FuncOp::getBody() const {
  return operation_->getRegion(0);
}

Block* FuncOp::getEntryBlock() const {
  if (operation_->getNumRegions() == 0) return nullptr;
  return getBody().getEntryBlock();
}

//===----------------------------------------------------------------------===//
// llvm::BranchOp Implementation
//===----------------------------------------------------------------------===//

Operation* BranchOp::create(MLIRContext* ctx, Block* dest,
                            ArrayRef<Value> destOperands) {
  std::vector<Value> allOperands(destOperands.begin(), destOperands.end());
  auto* op = Operation::create(ctx, getOperationName(), allOperands, {});
  if (dest) op->addSuccessor(dest);
  return op;
}

Block* BranchOp::getDest() const {
  if (operation_->getNumSuccessors() == 0) return nullptr;
  return operation_->getSuccessor(0);
}

ArrayRef<Value> BranchOp::getDestOperands() const {
  return operation_->getOperands();
}

//===----------------------------------------------------------------------===//
// llvm::CondBranchOp Implementation
//===----------------------------------------------------------------------===//

Operation* CondBranchOp::create(MLIRContext* ctx, Value condition,
                                Block* trueDest, ArrayRef<Value> trueOperands,
                                Block* falseDest, ArrayRef<Value> falseOperands) {
  SmallVector<Value, 8> allOperands;
  allOperands.push_back(condition);
  for (Value op : trueOperands) allOperands.push_back(op);
  for (Value op : falseOperands) allOperands.push_back(op);

  auto* op = Operation::create(ctx, getOperationName(), allOperands, {});
  if (trueDest) op->addSuccessor(trueDest);
  if (falseDest) op->addSuccessor(falseDest);

  op->setAttribute("num_true_operands",
    IntegerAttr::get(ctx, IntegerType::getI32(ctx),
                     static_cast<int64_t>(trueOperands.size())));
  return op;
}

Value CondBranchOp::getCondition() const {
  return operation_->getOperand(0);
}

Block* CondBranchOp::getTrueDest() const {
  if (operation_->getNumSuccessors() < 1) return nullptr;
  return operation_->getSuccessor(0);
}

Block* CondBranchOp::getFalseDest() const {
  if (operation_->getNumSuccessors() < 2) return nullptr;
  return operation_->getSuccessor(1);
}

ArrayRef<Value> CondBranchOp::getTrueDestOperands() const {
  unsigned numTrue = 0;
  Attribute attr = operation_->getAttribute("num_true_operands");
  if (auto intAttr = attr.dyn_cast<IntegerAttr>())
    numTrue = static_cast<unsigned>(intAttr.getValue());
  return operation_->getOperands().drop_front().take_front(numTrue);
}

ArrayRef<Value> CondBranchOp::getFalseDestOperands() const {
  unsigned numTrue = 0;
  Attribute attr = operation_->getAttribute("num_true_operands");
  if (auto intAttr = attr.dyn_cast<IntegerAttr>())
    numTrue = static_cast<unsigned>(intAttr.getValue());
  return operation_->getOperands().drop_front().drop_front(numTrue);
}

} // namespace llvm
} // namespace mini_mlir
