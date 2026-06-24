//===- FuncToLLVM.cpp - Func to LLVM Lowering Patterns --------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements lowering patterns from Func/Arith/CF to LLVM dialect.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Conversion/FuncToLLVM/FuncToLLVM.h"
#include "mini_mlir/Conversion/DialectConversion.h"
#include "mini_mlir/Dialect/LLVM/LLVMDialect.h"
#include "mini_mlir/Dialect/Func/FuncDialect.h"
#include "mini_mlir/Dialect/Arith/ArithDialect.h"
#include "mini_mlir/Dialect/CF/CFDialect.h"
#include "mini_mlir/IR/OpBuilder.h"

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// FuncToLLVM Type Converter
//===----------------------------------------------------------------------===//

class FuncToLLVMTypeConverter : public TypeConverter {
public:
  FuncToLLVMTypeConverter() = default;

  Type convertType(Type type) const override {
    // Integer and float types pass through as-is.
    // Function types pass through as-is.
    return type;
  }
};

//===----------------------------------------------------------------------===//
// Func Func -> LLVM Func
//===----------------------------------------------------------------------===//

class FuncOpToLLVM : public ConversionPattern {
public:
  FuncOpToLLVM(TypeConverter& typeConverter)
      : ConversionPattern(func::FuncOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    func::FuncOp funcOp(op);
    StringRef name = funcOp.getName();
    FunctionType funcType = funcOp.getFunctionType();

    // Convert function type
    SmallVector<Type, 4> convertedInputs;
    SmallVector<Type, 4> convertedResults;
    if (!getTypeConverter().convertTypes(funcType.getInputs(), convertedInputs))
      return failure();
    if (!getTypeConverter().convertTypes(funcType.getResults(), convertedResults))
      return failure();

    FunctionType convertedType = FunctionType::get(op->getContext(),
                                                    convertedInputs,
                                                    convertedResults);

    // Create llvm.func with same attributes
    Operation* newOp = Operation::create(op->getContext(), "llvm.func", {}, {},
        {NamedAttribute("sym_name", StringAttr::get(op->getContext(), name)),
         NamedAttribute("function_type", TypeAttr::get(op->getContext(), convertedType))});

    // Transfer region from old op to new op
    if (op->getNumRegions() > 0) {
      newOp->addRegion(std::make_unique<Region>(std::move(op->getRegion(0))));
    }

    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Func Return -> LLVM Return
//===----------------------------------------------------------------------===//

class ReturnOpToLLVM : public ConversionPattern {
public:
  ReturnOpToLLVM(TypeConverter& typeConverter)
      : ConversionPattern(func::ReturnOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    Operation* newOp = llvm::ReturnOp::create(op->getContext(), op->getOperands());
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Func Call -> LLVM Call
//===----------------------------------------------------------------------===//

class CallOpToLLVM : public ConversionPattern {
public:
  CallOpToLLVM(TypeConverter& typeConverter)
      : ConversionPattern(func::CallOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    func::CallOp callOp(op);
    StringRef callee = callOp.getCallee();

    // Convert result types
    SmallVector<Type, 4> convertedResults;
    if (!getTypeConverter().convertTypes(op->getResultTypes(), convertedResults))
      return failure();

    Operation* newOp = llvm::CallOp::create(op->getContext(), callee,
                                             op->getOperands(), convertedResults);
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Arith Constant -> LLVM Constant
//===----------------------------------------------------------------------===//

class ConstantOpToLLVM : public ConversionPattern {
public:
  ConstantOpToLLVM(TypeConverter& typeConverter)
      : ConversionPattern(arith::ConstantOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    arith::ConstantOp constOp(op);
    int64_t value = constOp.getValue();
    Type resultType = op->getResultTypes()[0];
    Type convertedType = getTypeConverter().convertType(resultType);
    if (!convertedType.isValid()) return failure();

    Operation* newOp = llvm::ConstantOp::create(op->getContext(), convertedType, value);
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Arith AddI -> LLVM Add
//===----------------------------------------------------------------------===//

class AddIOpToLLVM : public ConversionPattern {
public:
  AddIOpToLLVM(TypeConverter& typeConverter)
      : ConversionPattern(arith::AddIOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    Operation* newOp = llvm::AddOp::create(op->getContext(),
                                            op->getOperand(0),
                                            op->getOperand(1));
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Arith SubI -> LLVM Sub
//===----------------------------------------------------------------------===//

class SubIOpToLLVM : public ConversionPattern {
public:
  SubIOpToLLVM(TypeConverter& typeConverter)
      : ConversionPattern(arith::SubIOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    Operation* newOp = llvm::SubOp::create(op->getContext(),
                                            op->getOperand(0),
                                            op->getOperand(1));
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Arith MulI -> LLVM Mul
//===----------------------------------------------------------------------===//

class MulIOpToLLVM : public ConversionPattern {
public:
  MulIOpToLLVM(TypeConverter& typeConverter)
      : ConversionPattern(arith::MulIOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    Operation* newOp = llvm::MulOp::create(op->getContext(),
                                            op->getOperand(0),
                                            op->getOperand(1));
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Arith DivI -> LLVM SDiv
//===----------------------------------------------------------------------===//

class DivIOpToLLVM : public ConversionPattern {
public:
  DivIOpToLLVM(TypeConverter& typeConverter)
      : ConversionPattern(arith::DivIOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    Operation* newOp = llvm::SDivOp::create(op->getContext(),
                                             op->getOperand(0),
                                             op->getOperand(1));
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Arith AddF -> LLVM Add (same op name for float vs int in LLVM IR)
//===----------------------------------------------------------------------===//

class AddFOpToLLVM : public ConversionPattern {
public:
  AddFOpToLLVM(TypeConverter& typeConverter)
      : ConversionPattern(arith::AddFOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    Operation* newOp = llvm::AddOp::create(op->getContext(),
                                            op->getOperand(0),
                                            op->getOperand(1));
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// CF Branch -> LLVM Branch
//===----------------------------------------------------------------------===//

class BranchOpToLLVM : public ConversionPattern {
public:
  BranchOpToLLVM(TypeConverter& typeConverter)
      : ConversionPattern(cf::BranchOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    cf::BranchOp branchOp(op);
    Block* dest = branchOp.getDest();
    ArrayRef<Value> destOps = branchOp.getDestOperands();

    Operation* newOp = llvm::BranchOp::create(op->getContext(), dest, destOps);
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// CF CondBranch -> LLVM CondBranch
//===----------------------------------------------------------------------===//

class CondBranchOpToLLVM : public ConversionPattern {
public:
  CondBranchOpToLLVM(TypeConverter& typeConverter)
      : ConversionPattern(cf::CondBranchOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    cf::CondBranchOp condBrOp(op);
    Value condition = condBrOp.getCondition();
    Block* trueDest = condBrOp.getTrueDest();
    Block* falseDest = condBrOp.getFalseDest();
    ArrayRef<Value> trueOperands = condBrOp.getTrueDestOperands();
    ArrayRef<Value> falseOperands = condBrOp.getFalseDestOperands();

    Operation* newOp = llvm::CondBranchOp::create(op->getContext(), condition,
                                                   trueDest, trueOperands,
                                                   falseDest, falseOperands);
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Pattern Registration
//===----------------------------------------------------------------------===//

void populateFuncToLLVMConversionPatterns(RewritePatternSet& patterns,
                                           TypeConverter& typeConverter) {
  patterns.add(std::make_unique<FuncOpToLLVM>(typeConverter));
  patterns.add(std::make_unique<ReturnOpToLLVM>(typeConverter));
  patterns.add(std::make_unique<CallOpToLLVM>(typeConverter));
}

void populateArithToLLVMConversionPatterns(RewritePatternSet& patterns,
                                            TypeConverter& typeConverter) {
  patterns.add(std::make_unique<ConstantOpToLLVM>(typeConverter));
  patterns.add(std::make_unique<AddIOpToLLVM>(typeConverter));
  patterns.add(std::make_unique<SubIOpToLLVM>(typeConverter));
  patterns.add(std::make_unique<MulIOpToLLVM>(typeConverter));
  patterns.add(std::make_unique<DivIOpToLLVM>(typeConverter));
  patterns.add(std::make_unique<AddFOpToLLVM>(typeConverter));
}

void populateCFToLLVMConversionPatterns(RewritePatternSet& patterns,
                                         TypeConverter& typeConverter) {
  patterns.add(std::make_unique<BranchOpToLLVM>(typeConverter));
  patterns.add(std::make_unique<CondBranchOpToLLVM>(typeConverter));
}

std::unique_ptr<TypeConverter> createFuncToLLVMTypeConverter() {
  return std::make_unique<FuncToLLVMTypeConverter>();
}

} // namespace mini_mlir
