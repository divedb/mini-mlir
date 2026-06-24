//===- ToyToArith.h - Toy to Arith Lowering Patterns --*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines lowering patterns from the Toy dialect to the Arith dialect.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_CONVERSION_TOYTOARITH_H
#define MINI_MLIR_CONVERSION_TOYTOARITH_H

#include "mini_mlir/Conversion/DialectConversion.h"

namespace mini_mlir {

/// Create the Toy to Arith conversion patterns.
void populateToyToArithConversionPatterns(RewritePatternSet& patterns,
                                            TypeConverter& typeConverter);

/// Create the Toy to Func conversion patterns.
void populateToyToFuncConversionPatterns(RewritePatternSet& patterns,
                                           TypeConverter& typeConverter);

/// Create a ToyToArith type converter that converts tensor types to element types.
std::unique_ptr<TypeConverter> createToyToArithTypeConverter();

} // namespace mini_mlir

#endif // MINI_MLIR_CONVERSION_TOYTOARITH_H
