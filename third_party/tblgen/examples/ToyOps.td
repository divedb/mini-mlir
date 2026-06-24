//===- ToyOps.td - Toy dialect ops definition ---------------*- TableGen -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Toy dialect operations using TableGen.
//
//===----------------------------------------------------------------------===//

include "../../../include/mini_mlir/IR/OpBase.td"

//===----------------------------------------------------------------------===//
// Toy Dialect
//===----------------------------------------------------------------------===//

def Toy_Dialect : Dialect {
  let name = "toy";
  let summary = "Toy dialect for demonstration";
}

//===----------------------------------------------------------------------===//
// Toy Operations
//===----------------------------------------------------------------------===//

def AddOp : Op<Toy_Dialect, "add"> {
  let summary = "Element-wise tensor addition";
  let arguments = (ins F64:$lhs, F64:$rhs);
  let results = (outs F64:$result);
}

def ConstantOp : Op<Toy_Dialect, "constant"> {
  let summary = "Create a constant tensor";
  let arguments = (ins);
  let results = (outs F64:$result);
  let extraClassDeclaration = [{
    [[nodiscard]] ArrayAttr getValues() const;
    static Operation *create(MLIRContext *ctx, ArrayRef<double> values,
                             ArrayRef<int64_t> shape);
  }];
}

def FuncOp : Op<Toy_Dialect, "func"> {
  let summary = "Define a toy function";
  let arguments = (ins);
  let results = (outs);
  let extraClassDeclaration = [{
    [[nodiscard]] StringRef getName() const;
    [[nodiscard]] FunctionType getFunctionType() const;
    [[nodiscard]] Region &getBody() const;
    static Operation *create(MLIRContext *ctx, StringRef name,
                             FunctionType type);
  }];
}

def GenericCallOp : Op<Toy_Dialect, "generic_call"> {
  let summary = "Call a function by name";
  let arguments = (ins F64:$callee);
  let results = (outs F64:$result);
  let extraClassDeclaration = [{
    [[nodiscard]] StringRef getCallee() const;
    [[nodiscard]] ArrayRef<Value> getArgOperands() const;
    static Operation *create(MLIRContext *ctx, StringRef callee,
                             ArrayRef<Value> args, ArrayRef<Type> resultTypes);
  }];
}

def MulOp : Op<Toy_Dialect, "mul"> {
  let summary = "Element-wise tensor multiplication";
  let arguments = (ins F64:$lhs, F64:$rhs);
  let results = (outs F64:$result);
}

def PrintOp : Op<Toy_Dialect, "print"> {
  let summary = "Print a value for debugging";
  let arguments = (ins F64:$input);
  let results = (outs);
}

def ReshapeOp : Op<Toy_Dialect, "reshape"> {
  let summary = "Reshape a tensor";
  let arguments = (ins F64:$input);
  let results = (outs F64:$result);
  let extraClassDeclaration = [{
    [[nodiscard]] ArrayRef<int64_t> getNewShape() const;
    static Operation *create(MLIRContext *ctx, Value input,
                             ArrayRef<int64_t> newShape);
  }];
}

def ReturnOp : Op<Toy_Dialect, "return"> {
  let summary = "Return from a toy function";
  let arguments = (ins);
  let results = (outs);
}

def TransposeOp : Op<Toy_Dialect, "transpose"> {
  let summary = "Transpose a 2D tensor";
  let arguments = (ins F64:$input);
  let results = (outs F64:$result);
}
