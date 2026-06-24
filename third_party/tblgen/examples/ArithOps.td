//===- ArithOps.td - Arithmetic dialect ops definition -----*- TableGen -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the arithmetic dialect operations using TableGen.
//
//===----------------------------------------------------------------------===//

// Include the MLIR OpBase definitions.
include "../../../include/mini_mlir/IR/OpBase.td"

//===----------------------------------------------------------------------===//
// Arith Dialect
//===----------------------------------------------------------------------===//

def Arith_Dialect : Dialect {
  let name = "arith";
  let summary = "Arithmetic dialect for basic math operations";
}

//===----------------------------------------------------------------------===//
// Arith Operations
//===----------------------------------------------------------------------===//

def AddIOp : Op<Arith_Dialect, "addi"> {
  let summary = "Integer addition";
  let arguments = (ins I32:$lhs, I32:$rhs);
  let results = (outs I32:$result);
}

def SubIOp : Op<Arith_Dialect, "subi"> {
  let summary = "Integer subtraction";
  let arguments = (ins I32:$lhs, I32:$rhs);
  let results = (outs I32:$result);
}

def MulIOp : Op<Arith_Dialect, "muli"> {
  let summary = "Integer multiplication";
  let arguments = (ins I32:$lhs, I32:$rhs);
  let results = (outs I32:$result);
}

def DivIOp : Op<Arith_Dialect, "divi"> {
  let summary = "Integer division";
  let arguments = (ins I32:$lhs, I32:$rhs);
  let results = (outs I32:$result);
}

def AddFOp : Op<Arith_Dialect, "addf"> {
  let summary = "Floating-point addition";
  let arguments = (ins F32:$lhs, F32:$rhs);
  let results = (outs F32:$result);
}

def CmpIOp : Op<Arith_Dialect, "cmpi"> {
  let summary = "Integer comparison";
  let arguments = (ins I32:$lhs, I32:$rhs);
  let results = (outs I1:$result);
  let extraClassDeclaration = [{
    enum class Predicate : unsigned {
      EQ = 0, NE = 1, SLT = 2, SLE = 3, SGT = 4, SGE = 5,
      ULT = 6, ULE = 7, UGT = 8, UGE = 9,
    };
    [[nodiscard]] Predicate getPredicate() const;
    static Operation *create(MLIRContext *ctx, Predicate pred, Value lhs, Value rhs);
  }];
}

def ConstantOp : Op<Arith_Dialect, "constant"> {
  let summary = "Integer constant";
  let arguments = (ins);
  let results = (outs I32:$result);
  let extraClassDeclaration = [{
    [[nodiscard]] int64_t getValue() const;
    [[nodiscard]] Type getType() const { return getResult().getType(); }
    static Operation *create(MLIRContext *ctx, Type type, int64_t value);
  }];
}
