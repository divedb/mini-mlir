//===- ToyDialect.cpp - Toy Dialect Implementation -------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the Toy dialect for demonstrating lowering pipelines.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Dialect/Toy/ToyDialect.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"

#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// ToyDialect Implementation
//===----------------------------------------------------------------------===//

ToyDialect::ToyDialect(MLIRContext* context)
    : Dialect(getDialectNamespace(), context, TypeID::get<ToyDialect>()) {
  // Register operations
}

Operation* ToyDialect::parseOperation(StringRef name,
                                      ArrayRef<Value> operands,
                                      ArrayRef<Type> resultTypes,
                                      ArrayRef<NamedAttribute> attributes) {
  if (name == "toy.constant") {
    // Create a placeholder constant with empty double values
    return toy::ConstantOp::create(getContext(), ArrayRef<double>{}, ArrayRef<int64_t>{});
  }
  if (name == "toy.add") {
    if (operands.size() >= 2) {
      return toy::AddOp::create(getContext(), operands[0], operands[1]);
    }
    return nullptr;
  }
  if (name == "toy.mul") {
    if (operands.size() >= 2) {
      return toy::MulOp::create(getContext(), operands[0], operands[1]);
    }
    return nullptr;
  }
  if (name == "toy.print") {
    if (operands.size() >= 1) {
      return toy::PrintOp::create(getContext(), operands[0]);
    }
    return nullptr;
  }
  if (name == "toy.reshape") {
    // In a full implementation, parse the new shape from attributes
    return nullptr;
  }
  if (name == "toy.transpose") {
    if (operands.size() >= 1) {
      return toy::TransposeOp::create(getContext(), operands[0]);
    }
    return nullptr;
  }
  if (name == "toy.func") {
    return toy::FuncOp::create(getContext(), "", FunctionType());
  }
  if (name == "toy.return") {
    return toy::ReturnOp::create(getContext(), operands);
  }
  if (name == "toy.generic_call") {
    return toy::GenericCallOp::create(getContext(), "", operands, resultTypes);
  }
  return nullptr;
}

void ToyDialect::printOperation(Operation* op, raw_ostream& os) const {
  StringRef name = op->getName();

  // Strip dialect prefix
  StringRef opName = name;
  if (opName.starts_with("toy.")) {
    opName = opName.drop_front(4);
  }

  // Print operation name
  os << "toy." << opName;

  // Handle specific operations
  if (opName == "constant") {
    // toy.constant dense<[values]> : type
    toy::ConstantOp constOp(op);
    ArrayAttr values = constOp.getValues();
    if (values.isValid()) {
      os << " dense<";
      values.print(os);
      os << ">";
    }
    if (op->getNumResults() > 0) {
      os << " : ";
      op->getResultTypes()[0].print(os);
    }
  } else if (opName == "add" || opName == "mul") {
    // toy.add %lhs, %rhs : type
    if (op->getNumOperands() >= 2) {
      os << " ";
      op->getOperand(0).print(os);
      os << ", ";
      op->getOperand(1).print(os);
    }
    if (op->getNumResults() > 0) {
      os << " : ";
      op->getResultTypes()[0].print(os);
    }
  } else if (opName == "print") {
    // toy.print %input : type
    if (op->getNumOperands() >= 1) {
      os << " ";
      op->getOperand(0).print(os);
      if (op->getOperand(0).isValid()) {
        os << " : ";
        op->getOperand(0).getType().print(os);
      }
    }
  } else if (opName == "reshape") {
    // toy.reshape %input : type -> type
    if (op->getNumOperands() >= 1) {
      os << " ";
      op->getOperand(0).print(os);
      os << " : ";
      op->getOperand(0).getType().print(os);
      if (op->getNumResults() > 0) {
        os << " -> ";
        op->getResultTypes()[0].print(os);
      }
    }
  } else if (opName == "transpose") {
    // toy.transpose %input : type
    if (op->getNumOperands() >= 1) {
      os << " ";
      op->getOperand(0).print(os);
      os << " : ";
      op->getOperand(0).getType().print(os);
    }
  } else if (opName == "func") {
    // toy.func @name(%args: types) -> result_types { ... }
    toy::FuncOp funcOp(op);
    os << " @" << funcOp.getName();
    os << " : ";
    funcOp.getFunctionType().print(os);
    if (op->getNumRegions() > 0) {
      os << " {\n";
      Region& body = funcOp.getBody();
      for (auto& block : body.getBlocks()) {
        os << "  ";
        block->print(os);
        os << "\n";
      }
      os << "}";
    }
  } else if (opName == "return") {
    // toy.return %values...
    if (op->getNumOperands() > 0) {
      os << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).print(os);
      }
    }
  } else if (opName == "generic_call") {
    // toy.generic_call @callee(%args...) : (types) -> (types)
    toy::GenericCallOp callOp(op);
    os << " @" << callOp.getCallee();
    if (op->getNumOperands() > 0) {
      os << "(";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).print(os);
      }
      os << ")";
    }
    os << " : () -> ()";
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

bool ToyDialect::verifyOperation(Operation* op) const {
  StringRef name = op->getName();

  // Strip dialect prefix
  StringRef opName = name;
  if (opName.starts_with("toy.")) {
    opName = opName.drop_front(4);
  }

  if (opName == "constant") {
    // Must have exactly one result
    if (op->getNumResults() != 1) return false;
    // Must have a values attribute
    if (!op->hasAttribute("values")) return false;
    return true;
  }

  if (opName == "add" || opName == "mul") {
    // Must have exactly 2 operands
    if (op->getNumOperands() != 2) return false;
    // Must have exactly 1 result
    if (op->getNumResults() != 1) return false;
    // Operand types must match
    Type lhsType = op->getOperand(0).getType();
    Type rhsType = op->getOperand(1).getType();
    if (lhsType != rhsType) return false;
    return true;
  }

  if (opName == "print") {
    // Must have exactly 1 operand
    if (op->getNumOperands() != 1) return false;
    // No results
    if (op->getNumResults() != 0) return false;
    return true;
  }

  if (opName == "reshape") {
    // Must have exactly 1 operand
    if (op->getNumOperands() != 1) return false;
    // Must have exactly 1 result
    if (op->getNumResults() != 1) return false;
    return true;
  }

  if (opName == "transpose") {
    // Must have exactly 1 operand
    if (op->getNumOperands() != 1) return false;
    // Must have exactly 1 result
    if (op->getNumResults() != 1) return false;
    return true;
  }

  if (opName == "func") {
    // Must have a name attribute
    if (!op->hasAttribute("sym_name")) return false;
    // Must have a type attribute
    if (!op->hasAttribute("function_type")) return false;
    return true;
  }

  if (opName == "return") {
    // Return is always valid
    return true;
  }

  if (opName == "generic_call") {
    // Must have a callee attribute
    if (!op->hasAttribute("callee")) return false;
    return true;
  }

  return false;
}

//===----------------------------------------------------------------------===//
// Toy Operation Implementations
//===----------------------------------------------------------------------===//

namespace toy {

//===----------------------------------------------------------------------===//
// ConstantOp Implementation
//===----------------------------------------------------------------------===//

ArrayAttr ConstantOp::getValues() const {
  Attribute values = operation_->getAttribute("values");
  if (auto arr = values.dyn_cast<ArrayAttr>()) {
    return arr;
  }
  return ArrayAttr();
}

Type ConstantOp::getType() const {
  if (operation_->getNumResults() > 0) {
    return operation_->getResultTypes()[0];
  }
  return Type();
}

Value ConstantOp::getResult() const {
  if (operation_->getNumResults() > 0) {
    return operation_->getResult(0);
  }
  return Value();
}

Operation* ConstantOp::create(MLIRContext* ctx, ArrayRef<double> values,
                              ArrayRef<int64_t> shape) {
  // Create the tensor type
  Type f32 = FloatType::getF32(ctx);
  Type tensorType = RankedTensorType::get(ctx, shape, f32);

  // Create the values array attribute
  SmallVector<Attribute, 8> valueAttrs;
  for (double val : values) {
    valueAttrs.push_back(FloatAttr::get(ctx, f32, val));
  }
  ArrayAttr valuesAttr = ArrayAttr::get(ctx, valueAttrs);

  auto* op = Operation::create(ctx, getOperationName(), {}, {tensorType});
  op->setAttribute("values", valuesAttr);

  return op;
}

Operation* ConstantOp::create(MLIRContext* ctx, ArrayRef<int64_t> values,
                              ArrayRef<int64_t> shape) {
  // Create the tensor type
  Type i64 = IntegerType::getI64(ctx);
  Type tensorType = RankedTensorType::get(ctx, shape, i64);

  // Create the values array attribute
  SmallVector<Attribute, 8> valueAttrs;
  for (int64_t val : values) {
    valueAttrs.push_back(IntegerAttr::get(ctx, i64, val));
  }
  ArrayAttr valuesAttr = ArrayAttr::get(ctx, valueAttrs);

  auto* op = Operation::create(ctx, getOperationName(), {}, {tensorType});
  op->setAttribute("values", valuesAttr);

  return op;
}

//===----------------------------------------------------------------------===//
// AddOp Implementation
//===----------------------------------------------------------------------===//

Type AddOp::getElementType() const {
  if (operation_->getNumResults() > 0) {
    Type resultType = operation_->getResultTypes()[0];
    if (auto tensor = resultType.dyn_cast<RankedTensorType>()) {
      return tensor.getElementType();
    }
  }
  return Type();
}

Operation* AddOp::create(MLIRContext* ctx, Value lhs, Value rhs) {
  Type resultType = lhs.getType();
  auto* op = Operation::create(ctx, getOperationName(), {lhs, rhs}, {resultType});
  return op;
}

//===----------------------------------------------------------------------===//
// MulOp Implementation
//===----------------------------------------------------------------------===//

Operation* MulOp::create(MLIRContext* ctx, Value lhs, Value rhs) {
  Type resultType = lhs.getType();
  auto* op = Operation::create(ctx, getOperationName(), {lhs, rhs}, {resultType});
  return op;
}

//===----------------------------------------------------------------------===//
// PrintOp Implementation
//===----------------------------------------------------------------------===//

Operation* PrintOp::create(MLIRContext* ctx, Value input) {
  auto* op = Operation::create(ctx, getOperationName(), {input}, {});
  return op;
}

//===----------------------------------------------------------------------===//
// ReshapeOp Implementation
//===----------------------------------------------------------------------===//

ArrayRef<int64_t> ReshapeOp::getNewShape() const {
  // In a full implementation, this would return the actual shape
  return {};
}

Operation* ReshapeOp::create(MLIRContext* ctx, Value input,
                             ArrayRef<int64_t> newShape) {
  // Create the new tensor type
  Type inputType = input.getType();
  RankedTensorType inputTensor = inputType.dyn_cast<RankedTensorType>();
  Type elementType = inputTensor.isValid() ? inputTensor.getElementType() : Type();

  Type resultType = RankedTensorType::get(ctx, newShape, elementType);
  auto* op = Operation::create(ctx, getOperationName(), {input}, {resultType});

  // Store shape as attribute
  SmallVector<Attribute, 4> shapeAttrs;
  for (int64_t dim : newShape) {
    shapeAttrs.push_back(IntegerAttr::get(ctx, IntegerType::getI64(ctx), dim));
  }
  op->setAttribute("new_shape", ArrayAttr::get(ctx, shapeAttrs));

  return op;
}

//===----------------------------------------------------------------------===//
// TransposeOp Implementation
//===----------------------------------------------------------------------===//

Operation* TransposeOp::create(MLIRContext* ctx, Value input) {
  Type inputType = input.getType();
  RankedTensorType inputTensor = inputType.dyn_cast<RankedTensorType>();

  // Create transposed type (swap dimensions)
  Type resultType = inputType;  // Simplified
  if (inputTensor.isValid()) {
    auto shape = inputTensor.getShape();
    if (shape.size() == 2) {
      SmallVector<int64_t, 2> newShape = {shape[1], shape[0]};
      resultType = RankedTensorType::get(ctx, newShape, inputTensor.getElementType());
    }
  }

  auto* op = Operation::create(ctx, getOperationName(), {input}, {resultType});
  return op;
}

//===----------------------------------------------------------------------===//
// FuncOp Implementation
//===----------------------------------------------------------------------===//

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

unsigned FuncOp::getNumArguments() const {
  Block* entry = getEntryBlock();
  return entry ? entry->getNumArguments() : 0;
}

BlockArgument* FuncOp::getArgument(unsigned index) const {
  Block* entry = getEntryBlock();
  return entry ? entry->getArgument(index) : nullptr;
}

Operation* FuncOp::create(MLIRContext* ctx, StringRef name, FunctionType type) {
  auto* op = Operation::create(ctx, getOperationName(), {}, {});

  op->setAttribute("sym_name", StringAttr::get(ctx, name));
  op->setAttribute("function_type", TypeAttr::get(ctx, type));

  // Create an empty region
  op->addRegion(std::make_unique<Region>());
  Block* entryBlock = new Block();
  op->getRegion(0).push_back(entryBlock);

  // Add block arguments
  for (unsigned i = 0; i < type.getNumInputs(); ++i) {
    entryBlock->addArgument(type.getInput(i));
  }

  return op;
}

//===----------------------------------------------------------------------===//
// ReturnOp Implementation
//===----------------------------------------------------------------------===//

Operation* ReturnOp::create(MLIRContext* ctx, ArrayRef<Value> values) {
  return Operation::create(ctx, getOperationName(), values, {});
}

//===----------------------------------------------------------------------===//
// GenericCallOp Implementation
//===----------------------------------------------------------------------===//

StringRef GenericCallOp::getCallee() const {
  Attribute callee = operation_->getAttribute("callee");
  if (auto symRef = callee.dyn_cast<SymbolRefAttr>()) {
    return symRef.getSymbol();
  }
  return "";
}

ArrayRef<Value> GenericCallOp::getResults() const {
  return {};
}

Operation* GenericCallOp::create(MLIRContext* ctx, StringRef callee,
                                 ArrayRef<Value> args,
                                 ArrayRef<Type> resultTypes) {
  auto* op = Operation::create(ctx, getOperationName(), args, resultTypes);
  op->setAttribute("callee", SymbolRefAttr::get(ctx, callee));
  return op;
}

} // namespace toy

} // namespace mini_mlir
