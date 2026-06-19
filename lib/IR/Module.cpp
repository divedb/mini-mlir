//===- Module.cpp - Module Implementation ---------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Module.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/AsmPrinter.h"

#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Module Implementation
//===----------------------------------------------------------------------===//

Module::Module(MLIRContext* ctx) : context_(ctx) {
  // Create a module operation
  moduleOp_ = Operation::create(ctx, "builtin.module", {}, {});
  body_.push_back(new Block());
}

Module::~Module() {
  if (moduleOp_) {
    Operation::destroy(moduleOp_);
  }
}

Block* Module::getEntryBlock() {
  if (body_.empty()) {
    body_.push_back(new Block());
  }
  return body_.getEntryBlock();
}

void Module::push_back(Operation* op) {
  getEntryBlock()->push_back(op);
}

void Module::print(raw_ostream& os) const {
  AsmPrinter printer(os);
  // Cast away const to print — AsmPrinter doesn't modify
  printer.printModule(const_cast<Module*>(this));
}

void Module::dump() const {
  print(std::cerr);
}

//===----------------------------------------------------------------------===//
// ModuleOp Implementation
//===----------------------------------------------------------------------===//

Region& ModuleOp::getBody() {
  // TODO: Get the body region from the operation
  static Region emptyRegion;
  return emptyRegion;
}

MLIRContext* ModuleOp::getContext() const {
  return op_ ? op_->getContext() : nullptr;
}

void ModuleOp::print(raw_ostream& os) const {
  if (op_) {
    op_->print(os);
  }
}

} // namespace mini_mlir
