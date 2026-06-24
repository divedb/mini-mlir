//===- BuiltinDialect.cpp - Builtin Dialect Implementation ---*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Dialect/Builtin/BuiltinDialect.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Block.h"

#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// BuiltinDialect Implementation
//===----------------------------------------------------------------------===//

BuiltinDialect::BuiltinDialect(MLIRContext* context)
    : Dialect(getDialectNamespace(), context, TypeID::get<BuiltinDialect>()) {
}

Operation* BuiltinDialect::parseOperation(StringRef name,
                                           ArrayRef<Value> operands,
                                           ArrayRef<Type> resultTypes,
                                           ArrayRef<NamedAttribute> attributes) {
  if (name == "builtin.module") {
    auto* op = Operation::create(getContext(), name, operands, resultTypes, {});
    auto region = std::make_unique<Region>();
    region->push_back(new Block());
    op->addRegion(std::move(region));
    return op;
  }

  if (name == "builtin.func" || name == "builtin.return") {
    std::vector<NamedAttribute> attrs(attributes.begin(), attributes.end());
    return Operation::create(getContext(), name, operands, resultTypes, attrs);
  }

  return nullptr;
}

void BuiltinDialect::printOperation(Operation* op, raw_ostream& os) const {
  StringRef name = op->getName();

  if (name == "builtin.module") {
    os << "module {\n";
    for (auto& block : op->getRegion(0).getBlocks()) {
      for (auto& innerOp : block->getOperations()) {
        os << "  ";
        innerOp->print(os);
        os << "\n";
      }
    }
    os << "}";
  } else if (name == "builtin.func") {
    auto funcName = op->getAttribute("sym_name");
    auto funcType = op->getAttribute("function_type");

    os << "func ";
    if (funcName.isValid()) {
      funcName.print(os);
    }
    os << "(";

    // Print arguments
    if (op->getNumRegions() > 0 && !op->getRegion(0).empty()) {
      Block* entry = op->getRegion(0).getEntryBlock();
      for (unsigned i = 0; i < entry->getNumArguments(); ++i) {
        if (i > 0) os << ", ";
        os << "%arg" << i << " : ";
        entry->getArgument(i)->getType().print(os);
      }
    }

    os << ")";

    // Print return type
    if (funcType.isValid()) {
      os << " -> ";
      funcType.print(os);
    }

    os << " {\n";

    // Print body
    if (op->getNumRegions() > 0) {
      for (auto& block : op->getRegion(0).getBlocks()) {
        for (auto& innerOp : block->getOperations()) {
          os << "    ";
          innerOp->print(os);
          os << "\n";
        }
      }
    }

    os << "  }";
  } else if (name == "builtin.return") {
    os << "return";
    if (op->getNumOperands() > 0) {
      os << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).print(os);
      }
    }
  } else {
    // Default printing
    op->print(os);
  }
}

bool BuiltinDialect::verifyOperation(Operation* op) const {
  StringRef name = op->getName();

  if (name == "builtin.module") {
    // Module should have 0-1 regions
    return op->getNumRegions() <= 1;
  }

  if (name == "builtin.func") {
    // Func should have a name and type
    if (!op->hasAttribute("sym_name")) return false;
    if (!op->hasAttribute("function_type")) return false;
    // Func should have exactly one region
    return op->getNumRegions() == 1;
  }

  if (name == "builtin.return") {
    // Return operands should match function return type
    return true;
  }

  return true;
}

//===----------------------------------------------------------------------===//
// builtin::ModuleOp Implementation
//===----------------------------------------------------------------------===//

Operation* builtin::ModuleOp::create(MLIRContext* ctx) {
  auto* op = Operation::create(ctx, getOperationName(), {}, {});
  auto region = std::make_unique<Region>();
  region->push_back(new Block());
  op->addRegion(std::move(region));
  return op;
}

Region& builtin::ModuleOp::getBody() {
  return operation_->getRegion(0);
}

MLIRContext* builtin::ModuleOp::getContext() const {
  return operation_->getContext();
}

void builtin::ModuleOp::print(raw_ostream& os) const {
  operation_->print(os);
}

//===----------------------------------------------------------------------===//
// builtin::FuncOp Implementation
//===----------------------------------------------------------------------===//

Operation* builtin::FuncOp::create(MLIRContext* ctx, StringRef name, FunctionType type) {
  std::vector<NamedAttribute> attrs;
  attrs.emplace_back("sym_name", StringAttr::get(ctx, name));
  attrs.emplace_back("function_type", TypeAttr::get(ctx, type));

  auto* op = Operation::create(ctx, getOperationName(), {}, {}, attrs);
  auto region = std::make_unique<Region>();
  auto* entryBlock = new Block();
  for (unsigned i = 0; i < type.getNumInputs(); ++i) {
    entryBlock->addArgument(type.getInput(i));
  }
  region->push_back(entryBlock);
  op->addRegion(std::move(region));
  return op;
}

StringRef builtin::FuncOp::getName() const {
  StringAttr nameAttr = operation_->getAttribute("sym_name").dyn_cast<StringAttr>();
  return nameAttr.isValid() ? nameAttr.getValue() : "";
}

FunctionType builtin::FuncOp::getFunctionType() const {
  TypeAttr typeAttr = operation_->getAttribute("function_type").dyn_cast<TypeAttr>();
  if (typeAttr.isValid()) {
    return typeAttr.getValue().dyn_cast<FunctionType>();
  }
  return FunctionType();
}

Region& builtin::FuncOp::getBody() {
  return operation_->getRegion(0);
}

unsigned builtin::FuncOp::getNumArguments() const {
  if (operation_->getNumRegions() == 0) return 0;
  if (operation_->getRegion(0).empty()) return 0;
  return operation_->getRegion(0).getEntryBlock()->getNumArguments();
}

BlockArgument* builtin::FuncOp::getArgument(unsigned i) const {
  if (operation_->getNumRegions() == 0) return nullptr;
  if (operation_->getRegion(0).empty()) return nullptr;
  return operation_->getRegion(0).getEntryBlock()->getArgument(i);
}

//===----------------------------------------------------------------------===//
// builtin::ReturnOp Implementation
//===----------------------------------------------------------------------===//

Operation* builtin::ReturnOp::create(MLIRContext* ctx, ArrayRef<Value> operands) {
  return Operation::create(ctx, getOperationName(), operands, {});
}

ArrayRef<Value> builtin::ReturnOp::getOperands() const {
  return operation_->getOperands();
}

} // namespace mini_mlir
