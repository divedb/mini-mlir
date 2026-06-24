//===- AsmPrinter.h - MLIR Assembly Printer -------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the AsmPrinter class for printing MLIR IR.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_ASM_PRINTER_H
#define MINI_MLIR_IR_ASM_PRINTER_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/IR/Region.h"  // for raw_ostream

#include <cstdint>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>
#include <unordered_map>

namespace mini_mlir {

class Operation;
class Block;
class Region;
class Module;
class Value;
class Type;
class Attribute;

//===----------------------------------------------------------------------===//
// AsmPrinter - Prints MLIR IR to a stream
//===----------------------------------------------------------------------===//

/// AsmPrinter - Prints MLIR IR in textual form.
class AsmPrinter {
public:
  explicit AsmPrinter(raw_ostream& os) : os_(os) {}

  /// Print a module.
  void printModule(Module* module);

  /// Print an operation.
  void printOperation(Operation* op);

  /// Print a block.
  void printBlock(Block* block);

  /// Print a region.
  void printRegion(Region* region);

  /// Print a value.
  void printValue(Value value);

  /// Print a type.
  void printType(Type type);

  /// Print an attribute.
  void printAttribute(Attribute attr);

  /// Print alias definitions for a module.
  void printAliasDefs(Module* module);

private:
  /// Print indentation.
  void printIndent();

  /// Increase indentation.
  void indent() { indentLevel_ += 2; }

  /// Decrease indentation.
  void dedent() { indentLevel_ -= 2; }

  /// Get or create a SSA value name.
  [[nodiscard]] std::string getOrCreateValueName(Value value);

  /// Get or create a block name.
  [[nodiscard]] std::string getOrCreateBlockName(Block* block);

  /// Reset value numbering for a new region.
  void resetValueNumbering();

  raw_ostream& os_;
  int indentLevel_ = 0;

  // Value numbering
  std::unordered_map<const void*, std::string> valueNames_;
  std::unordered_map<const void*, std::string> blockNames_;
  int nextValueId_ = 0;
  int nextBlockId_ = 0;
};

//===----------------------------------------------------------------------===//
// Print Utilities
//===----------------------------------------------------------------------===//

/// Print a module to a string.
[[nodiscard]] std::string printModuleToString(Module* module);

/// Print an operation to a string.
[[nodiscard]] std::string printOperationToString(Operation* op);

/// Print a type to a string.
[[nodiscard]] std::string printTypeToString(Type type);

/// Print an attribute to a string.
[[nodiscard]] std::string printAttributeToString(Attribute attr);

} // namespace mini_mlir

#endif // MINI_MLIR_IR_ASM_PRINTER_H
