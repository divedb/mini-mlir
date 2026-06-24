//===- BuiltinOps.td - Builtin dialect ops definition ------*- TableGen -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Builtin dialect operations using TableGen.
//
//===----------------------------------------------------------------------===//

include "../../IR/OpBase.td"

//===----------------------------------------------------------------------===//
// Builtin Dialect
//===----------------------------------------------------------------------===//

def Builtin_Dialect : Dialect {
  let name = "builtin";
  let summary = "Builtin dialect for core operations";
}

//===----------------------------------------------------------------------===//
// Builtin Operations
//===----------------------------------------------------------------------===//

def ModuleOp : Op<Builtin_Dialect, "module"> {
  let summary = "Top-level module operation";
  let arguments = (ins);
  let results = (outs);
  let extraClassDeclaration = [{
    [[nodiscard]] Region &getBody();
    [[nodiscard]] MLIRContext *getContext() const;
    void print(raw_ostream &os) const;
  }];
}

def FuncOp : Op<Builtin_Dialect, "func"> {
  let summary = "Define a function";
  let arguments = (ins);
  let results = (outs);
  let extraClassDeclaration = [{
    [[nodiscard]] StringRef getName() const;
    [[nodiscard]] FunctionType getFunctionType() const;
    [[nodiscard]] Region &getBody();
    [[nodiscard]] unsigned getNumArguments() const;
    [[nodiscard]] BlockArgument *getArgument(unsigned i) const;
  }];
}

def ReturnOp : Op<Builtin_Dialect, "return"> {
  let summary = "Return from a function";
  let arguments = (ins);
  let results = (outs);
  let extraClassDeclaration = [{
    [[nodiscard]] ArrayRef<Value> getOperands() const;
  }];
}
