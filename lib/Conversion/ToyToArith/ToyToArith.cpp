//===- ToyToArith.cpp - Toy to Arith Lowering Patterns ----*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements lowering patterns from the Toy dialect to the Arith dialect.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Conversion/ToyToArith/ToyToArith.h"
#include "mini_mlir/Conversion/DialectConversion.h"
#include "mini_mlir/Dialect/Toy/ToyDialect.h"
#include "mini_mlir/Dialect/Arith/ArithDialect.h"
#include "mini_mlir/Dialect/Func/FuncDialect.h"
#include "mini_mlir/IR/OpBuilder.h"

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// ToyToArith Type Converter
//===----------------------------------------------------------------------===//

class ToyToArithTypeConverter : public TypeConverter {
public:
  ToyToArithTypeConverter() = default;

  Type convertType(Type type) const override {
    // Toy uses tensor types, Arith uses scalar types
    if (auto tensor = type.dyn_cast<RankedTensorType>()) {
      if (tensor.isValid()) {
        return tensor.getElementType();
      }
    }
    return type;
  }
};

//===----------------------------------------------------------------------===//
// Toy Constant -> Arith Constant
//===----------------------------------------------------------------------===//

class ToyConstantToArith : public ConversionPattern {
public:
  ToyConstantToArith(TypeConverter& typeConverter)
      : ConversionPattern(toy::ConstantOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    toy::ConstantOp constOp(op);
    ArrayAttr values = constOp.getValues();
    if (!values.isValid() || values.size() == 0) {
      return failure();
    }

    // Get element type via type converter
    Type resultType = op->getResultTypes()[0];
    Type elementType = getTypeConverter().convertType(resultType);
    if (!elementType.isValid()) {
      return failure();
    }

    // Create arith.constant with the first value
    Attribute firstVal = values.getValue(0);
    Operation* newOp = nullptr;

    if (elementType.isa<FloatType>()) {
      if (auto floatAttr = firstVal.dyn_cast<FloatAttr>()) {
        newOp = Operation::create(op->getContext(), arith::ConstantOp::getOperationName(),
                                  {}, {elementType},
                                  {NamedAttribute("value", floatAttr)});
      }
    } else if (elementType.isa<IntegerType>()) {
      if (auto intAttr = firstVal.dyn_cast<IntegerAttr>()) {
        newOp = arith::ConstantOp::create(op->getContext(), elementType, intAttr.getValue());
      }
    }

    if (!newOp) {
      return failure();
    }

    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Toy Add -> Arith AddF
//===----------------------------------------------------------------------===//

class ToyAddToArith : public ConversionPattern {
public:
  ToyAddToArith(TypeConverter& typeConverter)
      : ConversionPattern(toy::AddOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    if (op->getNumOperands() < 2) {
      return failure();
    }

    Operation* newOp = arith::AddFOp::create(op->getContext(),
                                              op->getOperand(0),
                                              op->getOperand(1));
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Toy Mul -> Arith MulI (no arith.mulf exists yet)
//===----------------------------------------------------------------------===//

class ToyMulToArith : public ConversionPattern {
public:
  ToyMulToArith(TypeConverter& typeConverter)
      : ConversionPattern(toy::MulOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    if (op->getNumOperands() < 2) {
      return failure();
    }

    Operation* newOp = arith::MulIOp::create(op->getContext(),
                                              op->getOperand(0),
                                              op->getOperand(1));
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Toy Func -> Func Func
//===----------------------------------------------------------------------===//

class ToyFuncToFunc : public ConversionPattern {
public:
  ToyFuncToFunc(TypeConverter& typeConverter)
      : ConversionPattern(toy::FuncOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    toy::FuncOp toyFunc(op);
    StringRef name = toyFunc.getName();
    FunctionType funcType = toyFunc.getFunctionType();

    // Convert function type
    SmallVector<Type, 4> convertedInputs;
    SmallVector<Type, 4> convertedResults;
    if (!getTypeConverter().convertTypes(funcType.getInputs(), convertedInputs)) {
      return failure();
    }
    if (!getTypeConverter().convertTypes(funcType.getResults(), convertedResults)) {
      return failure();
    }

    FunctionType convertedType = FunctionType::get(op->getContext(),
                                                    convertedInputs,
                                                    convertedResults);

    // Create new func op without region (we transfer the old one)
    Operation* newOp = Operation::create(op->getContext(), "func.func", {}, {},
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
// Toy Return -> Func Return
//===----------------------------------------------------------------------===//

class ToyReturnToFunc : public ConversionPattern {
public:
  ToyReturnToFunc(TypeConverter& typeConverter)
      : ConversionPattern(toy::ReturnOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    Operation* newOp = func::ReturnOp::create(op->getContext(), op->getOperands());
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Toy GenericCall -> Func Call
//===----------------------------------------------------------------------===//

class ToyGenericCallToFuncCall : public ConversionPattern {
public:
  ToyGenericCallToFuncCall(TypeConverter& typeConverter)
      : ConversionPattern(toy::GenericCallOp::getOperationName(), typeConverter) {}

  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    toy::GenericCallOp callOp(op);
    StringRef callee = callOp.getCallee();

    // Convert result types
    SmallVector<Type, 4> convertedResults;
    if (!getTypeConverter().convertTypes(op->getResultTypes(), convertedResults)) {
      return failure();
    }

    Operation* newOp = func::CallOp::create(op->getContext(), callee,
                                             op->getOperands(), convertedResults);
    rewriter.replaceOp(op, newOp);
    return LogicalResult::success();
  }
};

//===----------------------------------------------------------------------===//
// Pattern Registration
//===----------------------------------------------------------------------===//

void populateToyToArithConversionPatterns(RewritePatternSet& patterns,
                                            TypeConverter& typeConverter) {
  patterns.add(std::make_unique<ToyConstantToArith>(typeConverter));
  patterns.add(std::make_unique<ToyAddToArith>(typeConverter));
  patterns.add(std::make_unique<ToyMulToArith>(typeConverter));
}

void populateToyToFuncConversionPatterns(RewritePatternSet& patterns,
                                           TypeConverter& typeConverter) {
  patterns.add(std::make_unique<ToyFuncToFunc>(typeConverter));
  patterns.add(std::make_unique<ToyReturnToFunc>(typeConverter));
  patterns.add(std::make_unique<ToyGenericCallToFuncCall>(typeConverter));
}

std::unique_ptr<TypeConverter> createToyToArithTypeConverter() {
  return std::make_unique<ToyToArithTypeConverter>();
}

} // namespace mini_mlir