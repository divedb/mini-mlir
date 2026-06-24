//===- CommonAttrConstraints.td - Common attribute constraints -*- TableGen -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Attr class and commonly used attribute constraints,
// mirroring MLIR's CommonAttrConstraints.td structure.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_COMMON_ATTR_CONSTRAINTS_TD
#define MINI_MLIR_IR_COMMON_ATTR_CONSTRAINTS_TD

include "CommonTypeConstraints.td"

//===----------------------------------------------------------------------===//
// Attr class
//===----------------------------------------------------------------------===//

class Attr<Pred condition, string descr = "",
           string cppType = "::mlir::Attribute"> :
    AttrConstraint<condition, descr> {
  string description = "";
  string cppType = cppType;
}

//===----------------------------------------------------------------------===//
// Common attribute definitions
//===----------------------------------------------------------------------===//

def AnyAttr : Attr<CPred<"true">, "any attribute">;

def StrAttr  : Attr<CPred<"::llvm::isa<::mlir::StringAttr>($_self)">,
                    "string attribute", "::mlir::StringAttr">;

def I32Attr  : Attr<CPred<"::llvm::isa<::mlir::IntegerAttr>($_self) && "
                          "::llvm::cast<::mlir::IntegerAttr>($_self).getType().isInteger(32)">,
                    "32-bit integer attribute", "::mlir::IntegerAttr">;

def I64Attr  : Attr<CPred<"::llvm::isa<::mlir::IntegerAttr>($_self) && "
                          "::llvm::cast<::mlir::IntegerAttr>($_self).getType().isInteger(64)">,
                    "64-bit integer attribute", "::mlir::IntegerAttr">;

def BoolAttr : Attr<CPred<"::llvm::isa<::mlir::BoolAttr>($_self)">,
                    "bool attribute", "::mlir::BoolAttr">;

class OptionalAttr<Attr base> : Attr<base.predicate,
                                     "optional " # base.summary,
                                     base.cppType>;

//===----------------------------------------------------------------------===//
// Common attribute constraints
//===----------------------------------------------------------------------===//

// A general mechanism to further confine the given `attr` with all of the
// provided constraints. This composes the base attribute predicate with each
// additional constraint predicate.
class ConfinedAttr<Attr attr, list<AttrConstraint> constraints> : Attr<
    And<!listconcat([attr.predicate],
                    !foreach(pred, constraints, pred.predicate))>,
    attr.summary,
    attr.cppType> {
  Attr baseAttr = attr;
  list<AttrConstraint> attrConstraints = constraints;
}

// An AttrConstraint that holds if all attr constraints specified in
// `constraints` hold.
class AllAttrOf<list<AttrConstraint> constraints> : AttrConstraint<
    And<!listconcat([!head(constraints).predicate],
                    !foreach(pred, !tail(constraints), pred.predicate))>,
    !interleave(!foreach(con, constraints, con.summary), " and ")>;

class IntMinValue<int n> : AttrConstraint<
    CPred<"::llvm::cast<::mlir::IntegerAttr>($_self).getInt() >= " # n>,
    "whose minimum value is " # n>;

class IntMaxValue<int n> : AttrConstraint<
    CPred<"::llvm::cast<::mlir::IntegerAttr>($_self).getInt() <= " # n>,
    "whose maximum value is " # n>;

def IntNonNegative : AttrConstraint<
    CPred<"!::llvm::cast<::mlir::IntegerAttr>($_self).getValue().isNegative()">,
    "whose value is non-negative">;

def IntPositive : AttrConstraint<
    CPred<"::llvm::cast<::mlir::IntegerAttr>($_self).getValue().isStrictlyPositive()">,
    "whose value is positive">;

def IntPowerOf2 : AttrConstraint<
    CPred<"::llvm::cast<::mlir::IntegerAttr>($_self).getValue().isPowerOf2()">,
    "whose value is a power of two > 0">;

def IntPositivePowerOf2 : AllAttrOf<[IntPositive, IntPowerOf2]>;

class IntValidAlignment<Attr attr> : ConfinedAttr<attr, [IntPositivePowerOf2]>;

#endif // MINI_MLIR_IR_COMMON_ATTR_CONSTRAINTS_TD
