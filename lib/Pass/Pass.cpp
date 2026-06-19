//===- Pass.cpp - Pass Infrastructure Implementation -----------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the Pass base classes.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Pass/Pass.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Module.h"

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// ModulePass Implementation
//===----------------------------------------------------------------------===//

bool ModulePass::run(Operation* op) {
  if (!op) return false;

  // Check if this is a module operation
  if (!canScheduleOn(op)) {
    return false;
  }

  // Create a Module wrapper and run
  Module* module = nullptr;  // TODO: Get module from operation
  runOnModule(module);
  return true;
}

bool ModulePass::canScheduleOn(Operation* op) const {
  if (!op) return false;
  return op->getName() == "builtin.module";
}

//===----------------------------------------------------------------------===//
// FunctionPass Implementation
//===----------------------------------------------------------------------===//

bool FunctionPass::run(Operation* op) {
  if (!op) return false;

  if (!canScheduleOn(op)) {
    return false;
  }

  runOnFunction(op);
  return true;
}

bool FunctionPass::canScheduleOn(Operation* op) const {
  if (!op) return false;
  return op->getName() == "builtin.func";
}

} // namespace mini_mlir
