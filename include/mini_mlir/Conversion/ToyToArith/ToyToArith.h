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

} // namespace mini_mlir

#endif // MINI_MLIR_CONVERSION_TOYTOARITH_H
