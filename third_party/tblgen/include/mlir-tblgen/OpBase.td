//===- OpBase.td - Base definitions for MLIR dialect/ops ----*- TableGen -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the base classes used to describe MLIR dialects and
// operations via TableGen.  It is analogous to MLIR's OpBase.td.
//
//===----------------------------------------------------------------------===//

//===----------------------------------------------------------------------===//
// Sentinel dag operators used to mark operand/result lists.
//===----------------------------------------------------------------------===//
def ins;
def outs;

//===----------------------------------------------------------------------===//
// Type base class
//===----------------------------------------------------------------------===//
class Type<string name> {
  string type_name = name;
  string summary = "";
  string description = "";
}

//===----------------------------------------------------------------------===//
// Attribute base class
//===----------------------------------------------------------------------===//
class Attr<string name> {
  string attr_name = name;
  string summary = "";
  string description = "";
}

//===----------------------------------------------------------------------===//
// Dialect base class
//===----------------------------------------------------------------------===//
class Dialect {
  string name = ?;          // dialect namespace, e.g. "arith"
  string summary = "";
  string description = "";
  code extraClassDeclaration = "";
}

//===----------------------------------------------------------------------===//
// Op base class
//
//   def AddIOp : Op<Arith_Dialect, "addi"> {
//     let summary = "Integer addition";
//     let arguments = (ins I32:$lhs, I32:$rhs);
//     let results = (outs I32:$result);
//   }
//
// The `arguments` dag uses `ins` as its operator; each element is a
// type-reference named with `$name`.  Attributes may be modelled the
// same way with a named Attr record.
//===----------------------------------------------------------------------===//
class Op<Dialect dialect, string mnemonic> {
  // The owning dialect record.
  Dialect dialect = dialect;

  // Mnemonic (without the dialect prefix), e.g. "addi".
  string op_mnemonic = mnemonic;

  // Human-readable description.
  string summary = "";
  string description = "";

  // Arguments (operands + attributes) described as a dag:
  //   (ins I32:$lhs, I32:$rhs, OptionalAttr<I32>:$someAttr)
  dag arguments = (ins);

  // Results described as a dag:
  //   (outs I32:$result)
  dag results = (outs);

  // Traits encoded as a list of strings (e.g. "SameTypeOperands").
  list<string> traits = [];

  // Optional custom printer, parser, verifier.
  code hasCustomPrinter = "";
  code hasCustomParser  = "";
  code verifier         = "";

  // Extra C++ code injected into the generated op class.
  code extraClassDeclaration = "";
}

//===----------------------------------------------------------------------===//
// Common type definitions (a small sample for the mini-mlir project).
//===----------------------------------------------------------------------===//

// Integer types.
def I1  : Type<"i1">;
def I8  : Type<"i8">;
def I16 : Type<"i16">;
def I32 : Type<"i32">;
def I64 : Type<"i64">;

// Floating-point types.
def F16 : Type<"f16">;
def F32 : Type<"f32">;
def F64 : Type<"f64">;

// Index type.
def Index  : Type<"index">;

//===----------------------------------------------------------------------===//
// Common attribute definitions
//===----------------------------------------------------------------------===//

def StrAttr  : Attr<"string">;
def I32Attr  : Attr<"i32">;
def I64Attr  : Attr<"i64">;
def BoolAttr : Attr<"bool">;

//===----------------------------------------------------------------------===//
// Helper for optional attributes.
//===----------------------------------------------------------------------===//
class OptionalAttr<Attr base> : Attr<base.attr_name> {
  let summary = "optional " # base.summary;
}
