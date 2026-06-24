//===- Dialect.cpp - Dialect Implementation -------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Context.h"

#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Dialect Implementation
//===----------------------------------------------------------------------===//

Dialect::Dialect(StringRef namespace_, MLIRContext* context, TypeID typeID)
    : namespace_(context->copyString(namespace_)), typeID_(typeID),
      context_(context) {
}

//===----------------------------------------------------------------------===//
// DialectRegistry Implementation
//===----------------------------------------------------------------------===//

// Registry methods are inline in the header

} // namespace mini_mlir
