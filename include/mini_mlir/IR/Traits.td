//===- Traits.td - Trait definitions -----------------------*- TableGen -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines trait classes, mirroring MLIR's Traits.td structure.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_TRAITS_TD
#define MINI_MLIR_IR_TRAITS_TD

include "DialectBase.td"

class Trait;

class NativeTrait<string prop, string cppNamespace,
                  code extraDecl = [{}], code extraDef = [{}]> : Trait {
  string property = prop;
  string cppNamespaceProp = cppNamespace;
  code extraDeclaration = extraDecl;
  code extraDefinition = extraDef;
}

class NativeOpTrait<string prop> : NativeTrait<prop, "Op">;

#endif // MINI_MLIR_IR_TRAITS_TD
