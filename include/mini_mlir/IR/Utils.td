//===- Utils.td - General utilities -------------------------*- TableGen -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file provides common utilities for TableGen files.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_UTILS_TD
#define MINI_MLIR_IR_UTILS_TD

def ins;
def outs;

class StrFunc<string r> {
  string result = r;
}

class CArg<string ty, string value = ""> {
  string type = ty;
  string defaultValue = value;
}

#endif // MINI_MLIR_IR_UTILS_TD
