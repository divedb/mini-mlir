//===- OpBase.td - Base definitions for MLIR dialect/ops ----*- TableGen -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file provides the base definitions for describing MLIR dialects and
// operations via TableGen, mirroring MLIR's OpBase.td structure.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_OP_BASE_TD
#define MINI_MLIR_IR_OP_BASE_TD

include "CommonAttrConstraints.td"
include "Traits.td"

//===----------------------------------------------------------------------===//
// Op base class
//===----------------------------------------------------------------------===//

class Op<Dialect dialect, string mnemonic> {
  Dialect dialect = dialect;
  string op_mnemonic = mnemonic;
  string summary = "";
  string description = "";
  dag arguments = (ins);
  dag results = (outs);
  list<string> traits = [];
  code hasCustomPrinter = "";
  code hasCustomParser  = "";
  code verifier         = "";
  code extraClassDeclaration = "";
}

#endif // MINI_MLIR_IR_OP_BASE_TD
