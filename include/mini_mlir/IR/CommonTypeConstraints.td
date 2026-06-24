//===- CommonTypeConstraints.td - Common type constraints ----*- TableGen -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Type class and commonly used type constraints,
// mirroring MLIR's CommonTypeConstraints.td structure.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_COMMON_TYPE_CONSTRAINTS_TD
#define MINI_MLIR_IR_COMMON_TYPE_CONSTRAINTS_TD

include "Constraints.td"
include "DialectBase.td"

//===----------------------------------------------------------------------===//
// Type class
//===----------------------------------------------------------------------===//

class Type<Pred condition, string descr = "",
           string cppType = "::mlir::Type"> :
    TypeConstraint<condition, descr, cppType> {
  string description = "";
  string builderCall = "";
}

class DialectType<Dialect d, Pred condition, string descr = "",
                  string cppType = "::mlir::Type"> :
    Type<condition, descr, cppType> {
  Dialect dialect = d;
}

class Variadic<Type type> : TypeConstraint<type.predicate,
                                           "variadic of " # type.summary,
                                           type.cppType> {
  Type baseType = type;
  int minSize = 0;
}

class Optional<Type type> : TypeConstraint<type.predicate, type.summary,
                                           type.cppType> {
  Type baseType = type;
}

//===----------------------------------------------------------------------===//
// Common type definitions
//===----------------------------------------------------------------------===//

def AnyType : Type<CPred<"true">, "any type">;

def NoneType : Type<CPred<"::llvm::isa<::mlir::NoneType>($_self)">, "none type",
                    "::mlir::NoneType">;

class AnyTypeOf<list<Type> allowedTypeList, string summary = "",
                string cppType = "::mlir::Type"> : Type<
    Or<!foreach(allowedtype, allowedTypeList, allowedtype.predicate)>,
    summary, cppType> {
  list<Type> allowedTypes = allowedTypeList;
}

// Integer types.

def AnyInteger : Type<CPred<"::llvm::isa<::mlir::IntegerType>($_self)">,
                      "integer", "::mlir::IntegerType">;

class I<int width>
    : Type<CPred<"$_self.isSignlessInteger(" # width # ")">,
           width # "-bit signless integer", "::mlir::IntegerType"> {
  int bitwidth = width;
}

def I1  : I<1>;
def I8  : I<8>;
def I16 : I<16>;
def I32 : I<32>;
def I64 : I<64>;

// Float types.

def AnyFloat : Type<CPred<"::llvm::isa<::mlir::FloatType>($_self)">,
                    "floating-point", "::mlir::FloatType">;

class F<int width>
    : Type<CPred<"$_self.isF" # width # "()">,
           width # "-bit float", "::mlir::FloatType"> {
  int bitwidth = width;
}

def F16 : F<16>;
def F32 : F<32>;
def F64 : F<64>;

// Index type.

def Index : Type<CPred<"::llvm::isa<::mlir::IndexType>($_self)">, "index",
                 "::mlir::IndexType">;

// Function type.

def FunctionType : Type<CPred<"::llvm::isa<::mlir::FunctionType>($_self)">,
                        "function type", "::mlir::FunctionType">;

#endif // MINI_MLIR_IR_COMMON_TYPE_CONSTRAINTS_TD
