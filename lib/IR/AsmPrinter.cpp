//===- AsmPrinter.cpp - MLIR Assembly Printer ------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/AsmPrinter.h"
#include "mini_mlir/IR/Module.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Value.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"

#include <sstream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// AsmPrinter Implementation
//===----------------------------------------------------------------------===//

void AsmPrinter::printIndent() {
  for (int i = 0; i < indentLevel_; ++i) {
    os_ << ' ';
  }
}

void AsmPrinter::printAliasDefs(Module* module) {
  // Print type aliases first
  for (const auto& [name, type] : module->getTypeAliases()) {
    printIndent();
    os_ << "!" << name << " = ";
    printType(type);
    os_ << "\n";
  }
  // Then attribute aliases
  for (const auto& [name, attr] : module->getAttributeAliases()) {
    printIndent();
    os_ << "#" << name << " = ";
    printAttribute(attr);
    os_ << "\n";
  }
}

void AsmPrinter::printModule(Module* module) {
  if (!module) {
    os_ << "<null module>";
    return;
  }

  os_ << "module {\n";
  indent();

  bool hasAliases = !module->getTypeAliases().empty() ||
                    !module->getAttributeAliases().empty();
  if (hasAliases) {
    printAliasDefs(module);
  }

  // Get the module's body region and iterate over blocks
  Region& body = module->getBody();
  for (auto& blockPtr : body.getBlocks()) {
    if (!blockPtr) continue;
    Block* block = blockPtr.get();
    for (auto& opPtr : block->getOperations()) {
      if (opPtr) {
        printOperation(opPtr.get());
        os_ << '\n';
      }
    }
  }

  dedent();
  os_ << "}\n";
}

void AsmPrinter::printOperation(Operation* op) {
  if (!op) {
    os_ << "<null operation>";
    return;
  }

  StringRef opName = op->getName();

  //===--------------------------------------------------------------------===//
  // Custom syntax: builtin.module { ... }
  //===--------------------------------------------------------------------===//
  if (opName == "builtin.module") {
    printIndent();
    os_ << "builtin.module ";
    if (op->getNumRegions() > 0) {
      printRegion(&op->getRegion(0));
    } else {
      os_ << "{}";
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Custom syntax: func.func @name(%args: types) -> results { body }
  //===--------------------------------------------------------------------===//
  if (opName == "func.func") {
    printIndent();

    os_ << "func.func";

    // Print @name
    Attribute symNameAttr = op->getAttribute("sym_name");
    if (auto strAttr = symNameAttr.dyn_cast<StringAttr>()) {
      os_ << " @" << strAttr.getValue();
    }

    // Print function signature
    Attribute funcTypeAttr = op->getAttribute("function_type");
    if (auto typeAttr = funcTypeAttr.dyn_cast<TypeAttr>()) {
      if (auto fnType = typeAttr.getValue().dyn_cast<FunctionType>()) {
        os_ << "(";
        for (unsigned i = 0; i < fnType.getNumInputs(); ++i) {
          if (i > 0) os_ << ", ";
          os_ << "%arg" << i << " : ";
          printType(fnType.getInput(i));
        }
        os_ << ")";

        if (fnType.getNumResults() == 1) {
          os_ << " -> ";
          printType(fnType.getResult(0));
        } else if (fnType.getNumResults() > 1) {
          os_ << " -> (";
          for (unsigned i = 0; i < fnType.getNumResults(); ++i) {
            if (i > 0) os_ << ", ";
            printType(fnType.getResult(i));
          }
          os_ << ")";
        }
      }
    }

    // Print remaining attributes (skip sym_name and function_type — shown above)
    DictionaryAttr attrs = op->getAttrDictionary();
    if (attrs.isValid()) {
      auto values = attrs.getValues();
      bool first = true;
      for (size_t i = 0; i < values.size(); ++i) {
        StringRef name = values[i].getName();
        if (name == "sym_name" || name == "function_type") continue;
        if (first) { os_ << " {"; first = false; }
        else { os_ << ", "; }
        os_ << name << " = ";
        values[i].getValue().print(os_);
      }
      if (!first) os_ << "}";
    }

    // Print body region
    if (op->getNumRegions() > 0) {
      os_ << " ";
      printRegion(&op->getRegion(0));
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Custom syntax: llvm.func @name(%args: types) -> results { body }
  //===--------------------------------------------------------------------===//
  if (opName == "llvm.func") {
    printIndent();
    os_ << "llvm.func";

    // Print @name
    Attribute symNameAttr = op->getAttribute("sym_name");
    if (auto strAttr = symNameAttr.dyn_cast<StringAttr>()) {
      os_ << " @" << strAttr.getValue();
    }

    // Print function signature
    Attribute funcTypeAttr = op->getAttribute("function_type");
    if (auto typeAttr = funcTypeAttr.dyn_cast<TypeAttr>()) {
      if (auto fnType = typeAttr.getValue().dyn_cast<FunctionType>()) {
        os_ << "(";
        for (unsigned i = 0; i < fnType.getNumInputs(); ++i) {
          if (i > 0) os_ << ", ";
          os_ << "%arg" << i << " : ";
          printType(fnType.getInput(i));
        }
        os_ << ")";

        if (fnType.getNumResults() == 1) {
          os_ << " -> ";
          printType(fnType.getResult(0));
        } else if (fnType.getNumResults() > 1) {
          os_ << " -> (";
          for (unsigned i = 0; i < fnType.getNumResults(); ++i) {
            if (i > 0) os_ << ", ";
            printType(fnType.getResult(i));
          }
          os_ << ")";
        }
      }
    }

    // Print remaining attributes (skip sym_name and function_type — shown above)
    DictionaryAttr attrs = op->getAttrDictionary();
    if (attrs.isValid()) {
      auto values = attrs.getValues();
      bool first = true;
      for (size_t i = 0; i < values.size(); ++i) {
        StringRef name = values[i].getName();
        if (name == "sym_name" || name == "function_type") continue;
        if (first) { os_ << " {"; first = false; }
        else { os_ << ", "; }
        os_ << name << " = ";
        values[i].getValue().print(os_);
      }
      if (!first) os_ << "}";
    }

    // Print body region
    if (op->getNumRegions() > 0) {
      os_ << " ";
      printRegion(&op->getRegion(0));
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Custom syntax: arith.constant 42 : i32
  //                arith.constant 3.140000e+00 : f32
  //===--------------------------------------------------------------------===//
  if (opName == "arith.constant") {
    printIndent();
    if (op->getNumResults() > 0)
      os_ << getOrCreateValueName(op->getResult(0)) << " = ";
    os_ << "arith.constant ";

    Attribute valueAttr = op->getAttribute("value");
    if (auto intAttr = valueAttr.dyn_cast<IntegerAttr>())
      os_ << intAttr.getValue();
    else if (auto floatAttr = valueAttr.dyn_cast<FloatAttr>())
      os_ << floatAttr.getValue();
    else
      valueAttr.print(os_);

    if (op->getNumResults() > 0) {
      os_ << " : ";
      printType(op->getResultTypes()[0]);
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Custom syntax: arith.addi/subi/muli/divi %lhs, %rhs : type
  //===--------------------------------------------------------------------===//
  if (opName == "arith.addi" || opName == "arith.subi" ||
      opName == "arith.muli" || opName == "arith.divi") {
    printIndent();

    // Print result names
    if (op->getNumResults() > 0) {
      os_ << getOrCreateValueName(op->getResult(0)) << " = ";
    }

    os_ << opName;

    // Print operands
    if (op->getNumOperands() > 0) {
      os_ << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os_ << ", ";
        printValue(op->getOperand(i));
      }
    }

    // Print result type
    if (op->getNumResults() > 0) {
      os_ << " : ";
      printType(op->getResultTypes()[0]);
    }

    // Print attributes
    DictionaryAttr attrs = op->getAttrDictionary();
    if (attrs.isValid() && !attrs.empty()) {
      os_ << ' ';
      printAttribute(attrs);
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Custom syntax: arith.cmpi "eq" %lhs, %rhs : type
  //===--------------------------------------------------------------------===//
  if (opName == "arith.cmpi") {
    printIndent();
    if (op->getNumResults() > 0)
      os_ << getOrCreateValueName(op->getResult(0)) << " = ";
    os_ << "arith.cmpi ";

    // Print predicate
    Attribute predAttr = op->getAttribute("predicate");
    if (auto predInt = predAttr.dyn_cast<IntegerAttr>()) {
      static const char* predNames[] = {
        "eq", "ne", "slt", "sle", "sgt", "sge", "ult", "ule", "ugt", "uge"
      };
      unsigned p = static_cast<unsigned>(predInt.getValue());
      if (p < 10) {
        os_ << '"' << predNames[p] << '"';
      } else {
        os_ << '"' << p << '"';
      }
    }

    // Print operands
    if (op->getNumOperands() > 0) {
      os_ << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os_ << ", ";
        printValue(op->getOperand(i));
      }
    }

    // Print result type
    if (op->getNumResults() > 0) {
      os_ << " : ";
      printType(op->getResultTypes()[0]);
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Custom syntax: func.return %val, %val, ...
  //===--------------------------------------------------------------------===//
  if (opName == "func.return") {
    printIndent();

    os_ << "return";

    if (op->getNumOperands() > 0) {
      os_ << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os_ << ", ";
        printValue(op->getOperand(i));
      }
    }

    DictionaryAttr attrs = op->getAttrDictionary();
    if (attrs.isValid() && !attrs.empty()) {
      os_ << ' ';
      printAttribute(attrs);
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Custom syntax: scf.for %iv = %lb to %ub step %step iter_args(...) -> type { ... }
  //===--------------------------------------------------------------------===//
  if (opName == "scf.for") {
    printIndent();
    if (op->getNumResults() > 0)
      os_ << getOrCreateValueName(op->getResult(0)) << " = ";
    os_ << "scf.for ";

    // Print induction variable
    if (op->getNumRegions() > 0) {
      Block* entry = op->getRegion(0).getEntryBlock();
      if (entry && entry->getNumArguments() > 0)
        printValue(*entry->getArgument(0));
      else
        os_ << "%iv";
    }

    os_ << " = ";
    printValue(op->getOperand(0));
    os_ << " to ";
    printValue(op->getOperand(1));
    os_ << " step ";
    printValue(op->getOperand(2));

    // Print iter_args
    unsigned numIterArgs = 0;
    Attribute numAttr = op->getAttribute("num_iter_args");
    if (auto intAttr = numAttr.dyn_cast<IntegerAttr>())
      numIterArgs = static_cast<unsigned>(intAttr.getValue());

    if (numIterArgs > 0) {
      os_ << " iter_args(";
      Block* entry = op->getNumRegions() > 0 ? op->getRegion(0).getEntryBlock() : nullptr;
      for (unsigned i = 0; i < numIterArgs; ++i) {
        if (i > 0) os_ << ", ";
        if (entry && 1 + i < entry->getNumArguments())
          printValue(*entry->getArgument(1 + i));
        os_ << " = ";
        printValue(op->getOperand(3 + i));
      }
      os_ << ")";
    }

    // Print result type
    os_ << " -> ";
    if (op->getNumResults() == 1)
      printType(op->getResultTypes()[0]);
    else if (op->getNumResults() > 1) {
      os_ << "(";
      for (unsigned i = 0; i < op->getNumResults(); ++i) {
        if (i > 0) os_ << ", ";
        printType(op->getResultTypes()[i]);
      }
      os_ << ")";
    }

    // Print body
    if (op->getNumRegions() > 0) {
      os_ << " {\n";
      Region& region = op->getRegion(0);
      for (auto& block : region.getBlocks()) {
        for (auto& bodyOp : block->getOperations()) {
          printOperation(bodyOp.get());
          os_ << "\n";
        }
      }
      os_ << "  }";
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Custom syntax: scf.yield %val, %val, ... : type, type, ...
  //===--------------------------------------------------------------------===//
  if (opName == "scf.yield") {
    printIndent();
    os_ << "scf.yield";
    if (op->getNumOperands() > 0) {
      os_ << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os_ << ", ";
        printValue(op->getOperand(i));
      }
    }
    if (op->getNumOperands() > 0) {
      os_ << " : ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os_ << ", ";
        printType(op->getOperand(i).getType());
      }
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Custom syntax: vector.print %val : type
  //===--------------------------------------------------------------------===//
  if (opName == "vector.print") {
    printIndent();
    os_ << "vector.print";
    if (op->getNumOperands() > 0) {
      os_ << " ";
      printValue(op->getOperand(0));
      os_ << " : ";
      printType(op->getOperand(0).getType());
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Custom syntax: func.call @callee(%args) : (input_types) -> result_types
  //===--------------------------------------------------------------------===//
  if (opName == "func.call") {
    printIndent();

    if (op->getNumResults() > 0) {
      os_ << getOrCreateValueName(op->getResult(0)) << " = ";
    }

    os_ << "func.call";

    Attribute callee = op->getAttribute("callee");
    if (auto symRef = callee.dyn_cast<SymbolRefAttr>()) {
      os_ << " @" << symRef.getSymbol();
    }

    os_ << "(";
    for (unsigned i = 0; i < op->getNumOperands(); ++i) {
      if (i > 0) os_ << ", ";
      printValue(op->getOperand(i));
    }
    os_ << ")";

    os_ << " : (";
    for (unsigned i = 0; i < op->getNumOperands(); ++i) {
      if (i > 0) os_ << ", ";
      printType(op->getOperand(i).getType());
    }
    os_ << ") -> ";

    if (op->getNumResults() == 1) {
      printType(op->getResultTypes()[0]);
    } else if (op->getNumResults() > 1) {
      os_ << "(";
      for (unsigned i = 0; i < op->getNumResults(); ++i) {
        if (i > 0) os_ << ", ";
        printType(op->getResultTypes()[i]);
      }
      os_ << ")";
    }

    DictionaryAttr attrs = op->getAttrDictionary();
    if (attrs.isValid() && !attrs.empty()) {
      bool first = true;
      auto values = attrs.getValues();
      for (size_t i = 0; i < values.size(); ++i) {
        StringRef name = values[i].getName();
        if (name == "callee") continue;
        if (first) { os_ << " {"; first = false; }
        else { os_ << ", "; }
        os_ << name << " = ";
        values[i].getValue().print(os_);
      }
      if (!first) os_ << "}";
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Custom syntax: cf.br ^dest(%val, ...)
  //                cf.cond_br %cond, ^true(%val, ...), ^false(%val, ...)
  //                cf.assert %cond, "msg"
  //===--------------------------------------------------------------------===//
  if (opName == "cf.br") {
    printIndent();
    os_ << "cf.br ";
    if (op->getNumSuccessors() > 0) {
      os_ << getOrCreateBlockName(op->getSuccessor(0));
      if (op->getNumOperands() > 0) {
        os_ << "(";
        for (unsigned i = 0; i < op->getNumOperands(); ++i) {
          if (i > 0) os_ << ", ";
          printValue(op->getOperand(i));
        }
        os_ << ")";
      }
    }
    return;
  }

  if (opName == "cf.cond_br") {
    printIndent();
    os_ << "cf.cond_br ";
    if (op->getNumOperands() > 0)
      printValue(op->getOperand(0));
    if (op->getNumSuccessors() > 0) {
      os_ << ", " << getOrCreateBlockName(op->getSuccessor(0));
      unsigned numTrue = 0;
      Attribute attr = op->getAttribute("num_true_operands");
      if (auto intAttr = attr.dyn_cast<IntegerAttr>())
        numTrue = static_cast<unsigned>(intAttr.getValue());
      if (numTrue > 0) {
        os_ << "(";
        for (unsigned i = 0; i < numTrue; ++i) {
          if (i > 0) os_ << ", ";
          printValue(op->getOperand(1 + i));
        }
        os_ << ")";
      }
    }
    if (op->getNumSuccessors() > 1) {
      os_ << ", " << getOrCreateBlockName(op->getSuccessor(1));
      unsigned numTrue = 0;
      Attribute attr = op->getAttribute("num_true_operands");
      if (auto intAttr = attr.dyn_cast<IntegerAttr>())
        numTrue = static_cast<unsigned>(intAttr.getValue());
      unsigned numFalse = op->getNumOperands() > numTrue
                           ? op->getNumOperands() - 1 - numTrue : 0;
      if (numFalse > 0) {
        os_ << "(";
        for (unsigned i = 0; i < numFalse; ++i) {
          if (i > 0) os_ << ", ";
          printValue(op->getOperand(1 + numTrue + i));
        }
        os_ << ")";
      }
    }
    return;
  }

  if (opName == "cf.assert") {
    printIndent();
    os_ << "cf.assert ";
    if (op->getNumOperands() > 0)
      printValue(op->getOperand(0));
    Attribute msg = op->getAttribute("msg");
    if (msg.isValid()) {
      os_ << ", \"";
      if (auto strAttr = msg.dyn_cast<StringAttr>())
        os_ << strAttr.getValue();
      os_ << "\"";
    }
    return;
  }

  //===--------------------------------------------------------------------===//
  // Generic format fallback
  //===--------------------------------------------------------------------===//
  printIndent();

  // Print result names
  if (op->getNumResults() > 0) {
    for (unsigned i = 0; i < op->getNumResults(); ++i) {
      if (i > 0) os_ << ", ";
      os_ << getOrCreateValueName(op->getResult(i));
    }
    os_ << " = ";
  }

  // Print operation name
  os_ << opName;

  // Print operands
  os_ << '(';
  for (unsigned i = 0; i < op->getNumOperands(); ++i) {
    if (i > 0) os_ << ", ";
    printValue(op->getOperand(i));
  }
  os_ << ')';

  // Print attributes (before result types, to match parser order)
  DictionaryAttr attrs = op->getAttrDictionary();
  if (attrs.isValid() && !attrs.empty()) {
    os_ << ' ';
    printAttribute(attrs);
  }

  // Print result types
  if (op->getNumResults() > 0) {
    os_ << " : ";
    if (op->getNumResults() == 1) {
      printType(op->getResultTypes()[0]);
    } else {
      os_ << '(';
      for (unsigned i = 0; i < op->getResultTypes().size(); ++i) {
        if (i > 0) os_ << ", ";
        printType(op->getResultTypes()[i]);
      }
      os_ << ')';
    }
  }

  // Print regions
  for (unsigned i = 0; i < op->getNumRegions(); ++i) {
    os_ << " ";
    printRegion(&op->getRegion(i));
  }
}

void AsmPrinter::printBlock(Block* block) {
  if (!block) {
    os_ << "<null block>";
    return;
  }

  // Print block label
  os_ << getOrCreateBlockName(block);
  if (block->getNumArguments() > 0) {
    os_ << '(';
    for (unsigned i = 0; i < block->getNumArguments(); ++i) {
      if (i > 0) os_ << ", ";
      BlockArgument* arg = block->getArgument(i);
      // BlockArgument inherits from Value, so we can use it as a Value
      Value val = *arg;  // Dereference to get Value
      os_ << getOrCreateValueName(val);
      os_ << " : ";
      printType(arg->getType());
    }
    os_ << ')';
  }
  os_ << ":\n";

  indent();

  // Print operations
  for (auto& opPtr : block->getOperations()) {
    if (opPtr) {
      printOperation(opPtr.get());
      os_ << '\n';
    }
  }

  dedent();
}

void AsmPrinter::printRegion(Region* region) {
  if (!region) {
    os_ << "<null region>";
    return;
  }

  os_ << "{\n";
  indent();

  // Reset value numbering for this region
  resetValueNumbering();

  if (region->empty()) {
    // Empty region
  } else if (region->getNumBlocks() == 1) {
    // Single block region - omit label
    Block* block = region->front();
    for (unsigned i = 0; i < block->getNumArguments(); ++i) {
      BlockArgument* arg = block->getArgument(i);
      Value val = *arg;  // Dereference to get Value
      const void* key = val.getAsOpaquePointer();
      valueNames_[key] = "%arg" + std::to_string(i);
    }
    for (auto& opPtr : block->getOperations()) {
      if (opPtr) {
        printOperation(opPtr.get());
        os_ << '\n';
      }
    }
  } else {
    // Multiple blocks
    for (auto& blockPtr : region->getBlocks()) {
      if (blockPtr) {
        printBlock(blockPtr.get());
      }
    }
  }

  dedent();
  printIndent();
  os_ << "}";
}

void AsmPrinter::printValue(Value value) {
  if (!value.isValid()) {
    os_ << "<null value>";
    return;
  }
  os_ << getOrCreateValueName(value);
}

void AsmPrinter::printType(Type type) {
  if (!type.isValid()) {
    os_ << "<null type>";
    return;
  }

  type.print(os_);
}

void AsmPrinter::printAttribute(Attribute attr) {
  if (!attr.isValid()) {
    os_ << "<null attribute>";
    return;
  }

  attr.print(os_);
}

std::string AsmPrinter::getOrCreateValueName(Value value) {
  if (!value.isValid()) {
    return "<invalid>";
  }

  const void* key = value.getAsOpaquePointer();
  auto it = valueNames_.find(key);
  if (it != valueNames_.end()) {
    return it->second;
  }

  std::string name = "%" + std::to_string(nextValueId_++);
  valueNames_[key] = name;
  return name;
}

std::string AsmPrinter::getOrCreateBlockName(Block* block) {
  if (!block) {
    return "^invalid";
  }

  auto it = blockNames_.find(block);
  if (it != blockNames_.end()) {
    return it->second;
  }

  std::string name = "^bb" + std::to_string(nextBlockId_++);
  blockNames_[block] = name;
  return name;
}

void AsmPrinter::resetValueNumbering() {
  valueNames_.clear();
  nextValueId_ = 0;
}

//===----------------------------------------------------------------------===//
// Print Utilities
//===----------------------------------------------------------------------===//

std::string printModuleToString(Module* module) {
  std::ostringstream os;
  AsmPrinter printer(os);
  printer.printModule(module);
  return os.str();
}

std::string printOperationToString(Operation* op) {
  std::ostringstream os;
  AsmPrinter printer(os);
  printer.printOperation(op);
  return os.str();
}

std::string printTypeToString(Type type) {
  std::ostringstream os;
  AsmPrinter printer(os);
  printer.printType(type);
  return os.str();
}

std::string printAttributeToString(Attribute attr) {
  std::ostringstream os;
  AsmPrinter printer(os);
  printer.printAttribute(attr);
  return os.str();
}

} // namespace mini_mlir
