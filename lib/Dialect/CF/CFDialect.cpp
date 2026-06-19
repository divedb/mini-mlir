//===- CFDialect.cpp - Control Flow Dialect Implementation -*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the Control Flow Dialect.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Dialect/CF/CFDialect.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"

#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// CFDialect Implementation
//===----------------------------------------------------------------------===//

CFDialect::CFDialect(MLIRContext* context)
    : Dialect(getDialectNamespace(), context) {
  // Register operations
  // In a full implementation, we would register ops here
}

Operation* CFDialect::parseOperation(StringRef name,
                                     ArrayRef<Value> operands,
                                     ArrayRef<Type> resultTypes,
                                     ArrayRef<NamedAttribute> attributes) {
  if (name == "cf.br") {
    // In a full implementation, we would extract destination and operands
    // For now, create a placeholder operation
    return Operation::create(getContext(), name, operands, resultTypes, attributes);
  }
  if (name == "cf.cond_br") {
    // In a full implementation, we would extract condition and destinations
    return Operation::create(getContext(), name, operands, resultTypes, attributes);
  }
  if (name == "cf.switch") {
    // In a full implementation, we would extract flag and cases
    return Operation::create(getContext(), name, operands, resultTypes, attributes);
  }
  if (name == "cf.assert") {
    // Extract condition and message
    if (operands.size() >= 1) {
      return cf::AssertOp::create(getContext(), operands[0], "assertion failed");
    }
    return nullptr;
  }
  return nullptr;
}

void CFDialect::printOperation(Operation* op, raw_ostream& os) const {
  StringRef name = op->getName();

  // Strip dialect prefix
  StringRef opName = name;
  if (opName.starts_with("cf.")) {
    opName = opName.drop_front(3);
  }

  // Print operation name
  os << "cf." << opName;

  // Handle specific operations
  if (opName == "br") {
    // cf.br ^dest(%args...)
    os << " ^";
    // In a full implementation, we would print the destination block
    os << "dest";
    if (op->getNumOperands() > 0) {
      os << "(";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).print(os);
      }
      os << ")";
    }
  } else if (opName == "cond_br") {
    // cf.cond_br %cond, ^true(%args...), ^false(%args...)
    if (op->getNumOperands() > 0) {
      os << " ";
      op->getOperand(0).print(os);
      os << ", ";
    }
    os << "^true";
    // Print true branch operands
    os << ", ^false";
    // Print false branch operands
  } else if (opName == "switch") {
    // cf.switch %flag : i32, [
    //   default: ^default(%args...)
    //   1: ^case1(%args...)
    // ]
    if (op->getNumOperands() > 0) {
      os << " ";
      op->getOperand(0).print(os);
    }
  } else if (opName == "assert") {
    // cf.assert %cond, "message"
    if (op->getNumOperands() > 0) {
      os << " ";
      op->getOperand(0).print(os);
    }
    Attribute msg = op->getAttribute("msg");
    if (msg.isValid()) {
      os << ", \"";
      msg.print(os);
      os << "\"";
    }
  } else {
    // Generic printing
    if (op->getNumOperands() > 0) {
      os << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).print(os);
      }
    }
  }
}

bool CFDialect::verifyOperation(Operation* op) const {
  StringRef name = op->getName();

  // Strip dialect prefix
  StringRef opName = name;
  if (opName.starts_with("cf.")) {
    opName = opName.drop_front(3);
  }

  if (opName == "br") {
    // Branch must have operands (destination arguments)
    // In a full implementation, we would verify successors
    return true;
  }

  if (opName == "cond_br") {
    // Conditional branch must have a condition
    if (op->getNumOperands() < 1) return false;
    return true;
  }

  if (opName == "switch") {
    // Switch must have a flag
    if (op->getNumOperands() < 1) return false;
    return true;
  }

  if (opName == "assert") {
    // Assert must have a condition
    if (op->getNumOperands() < 1) return false;
    if (!op->hasAttribute("msg")) return false;
    return true;
  }

  return false;
}

//===----------------------------------------------------------------------===//
// BranchOp Implementation
//===----------------------------------------------------------------------===//

namespace cf {

Operation* BranchOp::create(MLIRContext* ctx, Block* dest,
                           ArrayRef<Value> destOperands) {
  SmallVector<Value, 4> allOperands;
  for (Value op : destOperands) {
    allOperands.push_back(op);
  }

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
// CondBranchOp Implementation
//===----------------------------------------------------------------------===//

Operation* CondBranchOp::create(MLIRContext* ctx, Value condition,
                               Block* trueDest, ArrayRef<Value> trueOperands,
                               Block* falseDest, ArrayRef<Value> falseOperands) {
  SmallVector<Value, 8> allOperands;
  allOperands.push_back(condition);
  for (Value op : trueOperands) {
    allOperands.push_back(op);
  }
  for (Value op : falseOperands) {
    allOperands.push_back(op);
  }

  auto* op = Operation::create(ctx, getOperationName(), allOperands, {});

  if (trueDest) op->addSuccessor(trueDest);
  if (falseDest) op->addSuccessor(falseDest);

  // Store number of true operands so we can split operand list
  op->setAttribute("num_true_operands",
    IntegerAttr::get(ctx, IntegerType::getI32(ctx), trueOperands.size()));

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

//===----------------------------------------------------------------------===//
// SwitchOp Implementation
//===----------------------------------------------------------------------===//

Operation* SwitchOp::create(MLIRContext* ctx, Value flag,
                           Block* defaultDest, ArrayRef<Value> defaultOperands,
                           ArrayRef<int64_t> caseValues,
                           ArrayRef<Block*> caseDests,
                           ArrayRef<ArrayRef<Value>> caseOperands) {
  SmallVector<Value, 16> allOperands;
  allOperands.push_back(flag);
  for (Value op : defaultOperands) {
    allOperands.push_back(op);
  }
  for (auto& ops : caseOperands) {
    for (Value op : ops) {
      allOperands.push_back(op);
    }
  }

  auto* op = Operation::create(ctx, getOperationName(), allOperands, {});

  // Store case values as an array attribute
  SmallVector<Attribute, 8> caseAttrs;
  for (int64_t val : caseValues) {
    caseAttrs.push_back(IntegerAttr::get(ctx, IntegerType::getI64(ctx), val));
  }
  op->setAttribute("caseValues", ArrayAttr::get(ctx, caseAttrs));

  return op;
}

Value SwitchOp::getFlag() const {
  return operation_->getOperand(0);
}

Block* SwitchOp::getDefaultDest() const {
  return nullptr;
}

ArrayRef<Value> SwitchOp::getDefaultDestOperands() const {
  return {};
}

unsigned SwitchOp::getNumCases() const {
  Attribute caseValues = operation_->getAttribute("caseValues");
  if (auto arr = caseValues.dyn_cast<ArrayAttr>()) {
    return arr.size();
  }
  return 0;
}

int64_t SwitchOp::getCaseValue(unsigned i) const {
  Attribute caseValues = operation_->getAttribute("caseValues");
  if (auto arr = caseValues.dyn_cast<ArrayAttr>()) {
    if (i < arr.size()) {
      if (auto intAttr = arr.getValue(i).dyn_cast<IntegerAttr>()) {
        return intAttr.getValue();
      }
    }
  }
  return 0;
}

Block* SwitchOp::getCaseDest(unsigned i) const {
  return nullptr;
}

ArrayRef<Value> SwitchOp::getCaseDestOperands(unsigned i) const {
  return {};
}

//===----------------------------------------------------------------------===//
// AssertOp Implementation
//===----------------------------------------------------------------------===//

Operation* AssertOp::create(MLIRContext* ctx, Value condition, StringRef message) {
  auto* op = Operation::create(ctx, getOperationName(), {condition}, {});

  // Store message as a string attribute
  op->setAttribute("msg", StringAttr::get(ctx, message));

  return op;
}

Value AssertOp::getCondition() const {
  return operation_->getOperand(0);
}

StringRef AssertOp::getMessage() const {
  Attribute msg = operation_->getAttribute("msg");
  if (auto strAttr = msg.dyn_cast<StringAttr>()) {
    return strAttr.getValue();
  }
  return "";
}

} // namespace cf

} // namespace mini_mlir
