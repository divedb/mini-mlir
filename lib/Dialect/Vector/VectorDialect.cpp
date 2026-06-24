#include "mini_mlir/Dialect/Vector/VectorDialect.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"

namespace mini_mlir {

VectorDialect::VectorDialect(MLIRContext* context)
    : Dialect(getDialectNamespace(), context, TypeID::get<VectorDialect>()) {}

Operation* VectorDialect::parseOperation(StringRef name,
                                          ArrayRef<Value> operands,
                                          ArrayRef<Type> resultTypes,
                                          ArrayRef<NamedAttribute> attributes) {
  if (name == "vector.print") {
    return vector::PrintOp::create(getContext(), operands.empty() ? Value() : operands[0]);
  }
  return nullptr;
}

void VectorDialect::printOperation(Operation* op, raw_ostream& os) const {
  StringRef name = op->getName();
  StringRef opName = name;
  if (opName.starts_with("vector."))
    opName = opName.drop_front(7);

  os << "vector." << opName;

  if (opName == "print") {
    if (op->getNumOperands() > 0) {
      os << " ";
      op->getOperand(0).print(os);
      os << " : ";
      op->getOperand(0).getType().print(os);
    }
  } else {
    if (op->getNumOperands() > 0) {
      os << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).print(os);
      }
    }
    if (op->getNumResults() > 0) {
      os << " : ";
      for (unsigned i = 0; i < op->getNumResults(); ++i) {
        if (i > 0) os << ", ";
        op->getResultTypes()[i].print(os);
      }
    }
  }
}

bool VectorDialect::verifyOperation(Operation* op) const {
  StringRef name = op->getName();
  StringRef opName = name;
  if (opName.starts_with("vector."))
    opName = opName.drop_front(7);

  if (opName == "print") {
    if (op->getNumOperands() != 1) return false;
    return true;
  }

  return false;
}

namespace vector {

Value PrintOp::getValue() const {
  return operation_->getOperand(0);
}

Operation* PrintOp::create(MLIRContext* ctx, Value value) {
  std::vector<Value> operands;
  if (value.isValid())
    operands.push_back(value);
  return Operation::create(ctx, getOperationName(), operands, {});
}

} // namespace vector
} // namespace mini_mlir
