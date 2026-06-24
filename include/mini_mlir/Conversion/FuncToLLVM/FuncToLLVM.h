//===- FuncToLLVM.h - Func to LLVM Lowering Patterns ----------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines lowering patterns from the Func dialect to the LLVM dialect.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_CONVERSION_FUNCTOLLVM_H
#define MINI_MLIR_CONVERSION_FUNCTOLLVM_H

#include "mini_mlir/Conversion/DialectConversion.h"

namespace mini_mlir {

/// Populate patterns for converting func operations to llvm operations.
void populateFuncToLLVMConversionPatterns(RewritePatternSet& patterns,
                                           TypeConverter& typeConverter);

/// Populate patterns for converting arith operations to llvm operations.
void populateArithToLLVMConversionPatterns(RewritePatternSet& patterns,
                                            TypeConverter& typeConverter);

/// Populate patterns for converting cf operations to llvm operations.
void populateCFToLLVMConversionPatterns(RewritePatternSet& patterns,
                                         TypeConverter& typeConverter);

/// Create a type converter for Func to LLVM conversion.
std::unique_ptr<TypeConverter> createFuncToLLVMTypeConverter();

} // namespace mini_mlir

#endif // MINI_MLIR_CONVERSION_FUNCTOLLVM_H
