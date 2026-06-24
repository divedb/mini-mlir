//===- DialectBase.td - Base Dialect definition ------------*- TableGen -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Dialect class, mirroring MLIR's DialectBase.td.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_DIALECT_BASE_TD
#define MINI_MLIR_IR_DIALECT_BASE_TD

include "Constraints.td"

class Dialect {
  string name = ?;
  string summary = ?;
  string description = ?;
  list<string> dependentDialects = [];
  string cppNamespace = name;
  code extraClassDeclaration = "";
}

#endif // MINI_MLIR_IR_DIALECT_BASE_TD
