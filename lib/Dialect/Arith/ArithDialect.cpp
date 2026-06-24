//===- ArithDialect.cpp - Arithmetic Dialect Implementation ---*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Dialect/Arith/ArithDialect.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"

#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// ArithDialect Implementation
//===----------------------------------------------------------------------===//

ArithDialect::ArithDialect(MLIRContext* context)
    : Dialect(getDialectNamespace(), context, TypeID::get<ArithDialect>()) {
}

Operation* ArithDialect::parseOperation(StringRef name,
                                         ArrayRef<Value> operands,
                                         ArrayRef<Type> resultTypes,
                                         ArrayRef<NamedAttribute> attributes) {
  StringRef opName = name;
  if (opName.starts_with("arith.")) {
    opName = opName.drop_front(6);
  }

  if (opName == "addi" || opName == "subi" || opName == "muli" ||
      opName == "divi" || opName == "addf" || opName == "constant" ||
      opName == "cmpi") {
    // Convert NamedAttribute list to vector for Operation::create
    std::vector<NamedAttribute> attrs(attributes.begin(), attributes.end());
    return Operation::create(getContext(), name, operands, resultTypes, attrs);
  }

  return nullptr;
}

void ArithDialect::printOperation(Operation* op, raw_ostream& os) const {
  StringRef name = op->getName();

  // Get the operation name without the dialect prefix
  StringRef opName = name;
  if (opName.starts_with("arith.")) {
    opName = opName.drop_front(6);
  }

  // Print result
  if (op->getNumResults() > 0) {
    for (unsigned i = 0; i < op->getNumResults(); ++i) {
      if (i > 0) os << ", ";
      os << "%res" << i;
    }
    os << " = ";
  }

  // Print operation name
  os << "arith." << opName;

  // Print operands
  if (op->getNumOperands() > 0) {
    os << " ";
    for (unsigned i = 0; i < op->getNumOperands(); ++i) {
      if (i > 0) os << ", ";
      op->getOperand(i).print(os);
    }
  }

  // Print type
  if (op->getNumResults() > 0) {
    os << " : ";
    for (unsigned i = 0; i < op->getNumResults(); ++i) {
      if (i > 0) os << ", ";
      op->getResultTypes()[i].print(os);
    }
  }

  // Special handling for constant
  if (opName == "constant") {
    Attribute value = op->getAttribute("value");
    if (value.isValid()) {
      os << " = ";
      value.print(os);
    }
  }

  // Special handling for cmpi
  if (opName == "cmpi") {
    Attribute pred = op->getAttribute("predicate");
    if (pred.isValid()) {
      IntegerAttr predInt = pred.dyn_cast<IntegerAttr>();
      if (predInt.isValid()) {
        static const char* predicateNames[] = {
          "eq", "ne", "slt", "sle", "sgt", "sge", "ult", "ule", "ugt", "uge"
        };
        unsigned p = static_cast<unsigned>(predInt.getValue());
        if (p < 10) {
          os << " \"" << predicateNames[p] << "\"";
        }
      }
    }
  }
}

bool ArithDialect::verifyOperation(Operation* op) const {
  StringRef name = op->getName();

  // Strip dialect prefix
  StringRef opName = name;
  if (opName.starts_with("arith.")) {
    opName = opName.drop_front(6);
  }

  // Verify based on operation type
  if (opName == "addi" || opName == "subi" || opName == "muli" || opName == "divi") {
    // Binary integer operations
    if (op->getNumOperands() != 2) return false;
    if (op->getNumResults() != 1) return false;

    Type lhsType = op->getOperand(0).getType();
    Type rhsType = op->getOperand(1).getType();
    Type resultType = op->getResultTypes()[0];

    // Types should be integers and match
    if (!lhsType.isa<IntegerType>()) return false;
    if (lhsType != rhsType) return false;
    if (lhsType != resultType) return false;

    return true;
  }

  if (opName == "addf") {
    // Binary float operations
    if (op->getNumOperands() != 2) return false;
    if (op->getNumResults() != 1) return false;

    Type lhsType = op->getOperand(0).getType();
    Type rhsType = op->getOperand(1).getType();
    Type resultType = op->getResultTypes()[0];

    if (!lhsType.isa<FloatType>()) return false;
    if (lhsType != rhsType) return false;
    if (lhsType != resultType) return false;

    return true;
  }

  if (opName == "constant") {
    // Constant operation
    if (op->getNumOperands() != 0) return false;
    if (op->getNumResults() != 1) return false;

    Attribute value = op->getAttribute("value");
    if (!value.isValid()) return false;

    // Value type should match result type
    return true;
  }

  if (opName == "cmpi") {
    // Comparison operation
    if (op->getNumOperands() != 2) return false;
    if (op->getNumResults() != 1) return false;

    Attribute pred = op->getAttribute("predicate");
    if (!pred.isValid()) return false;

    IntegerAttr predInt = pred.dyn_cast<IntegerAttr>();
    if (!predInt.isValid()) return false;

    unsigned p = static_cast<unsigned>(predInt.getValue());
    if (p > 9) return false;

    // Operands should be same type
    Type lhsType = op->getOperand(0).getType();
    Type rhsType = op->getOperand(1).getType();
    if (lhsType != rhsType) return false;

    return true;
  }

  return false;
}

//===----------------------------------------------------------------------===//
// arith::AddIOp Implementation
//===----------------------------------------------------------------------===//

Operation* arith::AddIOp::create(MLIRContext* ctx, Value lhs, Value rhs) {
  return Operation::create(ctx, getOperationName(), {lhs, rhs}, {lhs.getType()});
}

//===----------------------------------------------------------------------===//
// arith::SubIOp Implementation
//===----------------------------------------------------------------------===//

Operation* arith::SubIOp::create(MLIRContext* ctx, Value lhs, Value rhs) {
  return Operation::create(ctx, getOperationName(), {lhs, rhs}, {lhs.getType()});
}

//===----------------------------------------------------------------------===//
// arith::MulIOp Implementation
//===----------------------------------------------------------------------===//

Operation* arith::MulIOp::create(MLIRContext* ctx, Value lhs, Value rhs) {
  return Operation::create(ctx, getOperationName(), {lhs, rhs}, {lhs.getType()});
}

//===----------------------------------------------------------------------===//
// arith::DivIOp Implementation
//===----------------------------------------------------------------------===//

Operation* arith::DivIOp::create(MLIRContext* ctx, Value lhs, Value rhs) {
  return Operation::create(ctx, getOperationName(), {lhs, rhs}, {lhs.getType()});
}

//===----------------------------------------------------------------------===//
// arith::ConstantOp Implementation
//===----------------------------------------------------------------------===//

Operation* arith::ConstantOp::create(MLIRContext* ctx, Type type, int64_t value) {
  IntegerAttr valueAttr = IntegerAttr::get(ctx, type, value);
  return Operation::create(ctx, getOperationName(), {}, {type},
                          {NamedAttribute("value", valueAttr)});
}

int64_t arith::ConstantOp::getValue() const {
  IntegerAttr valueAttr = operation_->getAttribute("value").dyn_cast<IntegerAttr>();
  return valueAttr.isValid() ? valueAttr.getValue() : 0;
}

//===----------------------------------------------------------------------===//
// arith::AddFOp Implementation
//===----------------------------------------------------------------------===//

Operation* arith::AddFOp::create(MLIRContext* ctx, Value lhs, Value rhs) {
  return Operation::create(ctx, getOperationName(), {lhs, rhs}, {lhs.getType()});
}

//===----------------------------------------------------------------------===//
// arith::CmpIOp Implementation
//===----------------------------------------------------------------------===//

Operation* arith::CmpIOp::create(MLIRContext* ctx, Predicate pred, Value lhs, Value rhs) {
  IntegerType i1 = IntegerType::getI1(ctx);
  IntegerAttr predAttr = IntegerAttr::get(ctx, i1, static_cast<int64_t>(pred));
  return Operation::create(ctx, getOperationName(), {lhs, rhs}, {i1},
                          {NamedAttribute("predicate", predAttr)});
}

arith::CmpIOp::Predicate arith::CmpIOp::getPredicate() const {
  IntegerAttr predAttr = operation_->getAttribute("predicate").dyn_cast<IntegerAttr>();
  if (predAttr.isValid()) {
    return static_cast<Predicate>(predAttr.getValue());
  }
  return Predicate::EQ;
}

} // namespace mini_mlir
