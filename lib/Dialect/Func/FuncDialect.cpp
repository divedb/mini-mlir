//===- FuncDialect.cpp - Function Dialect Implementation ------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the Func dialect.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Dialect/Func/FuncDialect.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"

#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// FuncDialect Implementation
//===----------------------------------------------------------------------===//

FuncDialect::FuncDialect(MLIRContext* context)
    : Dialect(getDialectNamespace(), context, TypeID::get<FuncDialect>()) {
  // Register operations
}

Operation* FuncDialect::parseOperation(StringRef name,
                                       ArrayRef<Value> operands,
                                       ArrayRef<Type> resultTypes,
                                       ArrayRef<NamedAttribute> attributes) {
  if (name == "func.func") {
    return func::FuncOp::create(getContext(), "", FunctionType(), attributes);
  }
  if (name == "func.return") {
    return func::ReturnOp::create(getContext(), operands);
  }
  if (name == "func.call") {
    StringRef calleeName = "";
    for (const auto& attr : attributes) {
      if (attr.getName() == "callee") {
        if (auto symRef = attr.getValue().dyn_cast<SymbolRefAttr>()) {
          calleeName = symRef.getSymbol();
        }
        break;
      }
    }
    return func::CallOp::create(getContext(), calleeName, operands, resultTypes);
  }
  if (name == "func.constant") {
    return func::ConstantOp::create(getContext(), "", Type());
  }
  if (name == "func.call_indirect") {
    if (operands.empty()) return nullptr;
    return func::CallIndirectOp::create(getContext(), operands[0],
                                        operands.drop_front(), resultTypes);
  }
  return nullptr;
}

void FuncDialect::printOperation(Operation* op, raw_ostream& os) const {
  StringRef name = op->getName();

  // Strip dialect prefix
  StringRef opName = name;
  if (opName.starts_with("func.")) {
    opName = opName.drop_front(5);
  }

  // Print operation name
  os << "func." << opName;

  // Handle specific operations
  if (opName == "func") {
    // func.func @name(%args: types) -> (result_types) { ... }
    Attribute symName = op->getAttribute("sym_name");
    if (auto strAttr = symName.dyn_cast<StringAttr>()) {
      os << " @" << strAttr.getValue();
    }

    // Print function type
    Attribute funcType = op->getAttribute("function_type");
    if (funcType.isValid()) {
      os << " : ";
      funcType.print(os);
    }

    // Print body if present
    if (op->getNumRegions() > 0) {
      os << " {\n";
      Region& region = op->getRegion(0);
      for (auto& block : region.getBlocks()) {
        os << "  ";
        block->print(os);
        os << "\n";
      }
      os << "}";
    }
  } else if (opName == "return") {
    // func.return %values...
    if (op->getNumOperands() > 0) {
      os << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).print(os);
      }
    }
  } else if (opName == "call") {
    // func.call @callee(%args...) : (arg_types) -> (result_types)
    Attribute callee = op->getAttribute("callee");
    if (auto symRef = callee.dyn_cast<SymbolRefAttr>()) {
      os << " @" << symRef.getSymbol();
    }

    if (op->getNumOperands() > 0) {
      os << "(";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).print(os);
      }
      os << ")";
    }

    // Print function type
    os << " : (";

    for (unsigned i = 0; i < op->getNumOperands(); ++i) {
      if (i > 0) os << ", ";
      op->getOperand(i).getType().print(os);
    }

    os << ") -> (";

    for (unsigned i = 0; i < op->getNumResults(); ++i) {
      if (i > 0) os << ", ";
      op->getResultTypes()[i].print(os);
    }

    os << ")";
  } else if (opName == "constant") {
    // func.constant @symbol : type
    Attribute symbol = op->getAttribute("symbol");
    if (auto symRef = symbol.dyn_cast<SymbolRefAttr>()) {
      os << " @" << symRef.getSymbol();
    }
    os << " : ";
    op->getResultTypes()[0].print(os);
  } else if (opName == "call_indirect") {
    // func.call_indirect %callee(%args...) : (arg_types) -> (result_types)
    if (op->getNumOperands() > 0) {
      op->getOperand(0).print(os);
      os << "(";
      for (unsigned i = 1; i < op->getNumOperands(); ++i) {
        if (i > 1) os << ", ";
        op->getOperand(i).print(os);
      }
      os << ")";
    }
    os << " : () -> ()";
  } else {
    // Generic printing
    if (op->getNumOperands() > 0) {
      os << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).print(os);
      }
    }
  }
}

bool FuncDialect::verifyOperation(Operation* op) const {
  StringRef name = op->getName();

  // Strip dialect prefix
  StringRef opName = name;
  if (opName.starts_with("func.")) {
    opName = opName.drop_front(5);
  }

  if (opName == "func") {
    // FuncOp verification
    if (!op->hasAttribute("sym_name")) return false;
    if (!op->hasAttribute("function_type")) return false;

    // Verify function type
    Attribute typeAttr = op->getAttribute("function_type");
    if (!typeAttr.isa<TypeAttr>()) return false;

    // Verify body if present
    if (op->getNumRegions() > 0) {
      Region& region = op->getRegion(0);
      if (!region.empty()) {
        // Verify entry block arguments match function type
        Block* entry = region.getEntryBlock();
        // In a full implementation, verify argument types
      }
    }
    return true;
  }

  if (opName == "return") {
    // ReturnOp verification
    // Verify return types match function return types
    return true;
  }

  if (opName == "call") {
    // CallOp verification
    if (!op->hasAttribute("callee")) return false;
    return true;
  }

  if (opName == "constant") {
    // ConstantOp verification
    if (!op->hasAttribute("symbol")) return false;
    if (op->getNumResults() != 1) return false;
    return true;
  }

  if (opName == "call_indirect") {
    // CallIndirectOp verification
    if (op->getNumOperands() < 1) return false;
    return true;
  }

  return false;
}

//===----------------------------------------------------------------------===//
// FuncOp Implementation
//===----------------------------------------------------------------------===//

namespace func {

StringRef FuncOp::getName() const {
  Attribute symName = operation_->getAttribute("sym_name");
  if (auto strAttr = symName.dyn_cast<StringAttr>()) {
    return strAttr.getValue();
  }
  return "";
}

FunctionType FuncOp::getFunctionType() const {
  Attribute typeAttr = operation_->getAttribute("function_type");
  if (auto t = typeAttr.dyn_cast<TypeAttr>()) {
    return t.getValue().dyn_cast<FunctionType>();
  }
  return FunctionType();
}

Region& FuncOp::getBody() const {
  return operation_->getRegion(0);
}

Block* FuncOp::getEntryBlock() const {
  if (operation_->getNumRegions() == 0) return nullptr;
  return getBody().getEntryBlock();
}

unsigned FuncOp::getNumArguments() const {
  Block* entry = getEntryBlock();
  return entry ? entry->getNumArguments() : 0;
}

BlockArgument* FuncOp::getArgument(unsigned index) const {
  Block* entry = getEntryBlock();
  return entry ? entry->getArgument(index) : nullptr;
}

std::vector<BlockArgument*> FuncOp::getArguments() const {
  std::vector<BlockArgument*> args;
  Block* entry = getEntryBlock();
  if (entry) {
    for (unsigned i = 0; i < entry->getNumArguments(); ++i) {
      args.push_back(entry->getArgument(i));
    }
  }
  return args;
}

unsigned FuncOp::getNumResults() const {
  FunctionType type = getFunctionType();
  return type.isValid() ? type.getNumResults() : 0;
}

Type FuncOp::getResultType(unsigned index) const {
  FunctionType type = getFunctionType();
  if (type.isValid() && index < type.getNumResults()) {
    return type.getResult(index);
  }
  return Type();
}

bool FuncOp::isExternal() const {
  return operation_->getNumRegions() == 0 ||
         getBody().empty();
}

bool FuncOp::isPrivate() const {
  Attribute vis = operation_->getAttribute("sym_visibility");
  if (auto strAttr = vis.dyn_cast<StringAttr>()) {
    return strAttr.getValue() == "private";
  }
  return false;
}

bool FuncOp::isPublic() const {
  Attribute vis = operation_->getAttribute("sym_visibility");
  if (auto strAttr = vis.dyn_cast<StringAttr>()) {
    return strAttr.getValue() == "public";
  }
  return true;  // Default is public
}

BlockArgument* FuncOp::addArgument(Type type) {
  Block* entry = getEntryBlock();
  if (!entry) return nullptr;
  return entry->addArgument(type);
}

Operation* FuncOp::create(MLIRContext* ctx, StringRef name,
                         FunctionType type,
                         ArrayRef<NamedAttribute> attrs) {
  SmallVector<Type, 4> resultTypes;

  auto* op = Operation::create(ctx, getOperationName(), {}, resultTypes);

  // Set symbol name
  op->setAttribute("sym_name", StringAttr::get(ctx, name));

  // Set function type
  op->setAttribute("function_type", TypeAttr::get(ctx, type));

  // Add additional attributes
  for (const auto& attr : attrs) {
    op->setAttribute(attr.getName(), attr.getValue());
  }

  // Create an empty region for the body
  op->addRegion(std::make_unique<Region>());
  Block* entryBlock = new Block();
  op->getRegion(0).push_back(entryBlock);

  // Add block arguments for function arguments
  for (unsigned i = 0; i < type.getNumInputs(); ++i) {
    entryBlock->addArgument(type.getInput(i));
  }

  return op;
}

Operation* FuncOp::createExternal(MLIRContext* ctx, StringRef name,
                                  FunctionType type,
                                  ArrayRef<NamedAttribute> attrs) {
  SmallVector<Type, 4> resultTypes;

  auto* op = Operation::create(ctx, getOperationName(), {}, resultTypes);

  // Set symbol name
  op->setAttribute("sym_name", StringAttr::get(ctx, name));

  // Set function type
  op->setAttribute("function_type", TypeAttr::get(ctx, type));

  // Add additional attributes
  for (const auto& attr : attrs) {
    op->setAttribute(attr.getName(), attr.getValue());
  }

  // No region for external functions
  return op;
}

//===----------------------------------------------------------------------===//
// ReturnOp Implementation
//===----------------------------------------------------------------------===//

ArrayRef<Value> ReturnOp::getOperands() const {
  return operation_->getOperands();
}

std::vector<Type> ReturnOp::getOperandTypes() const {
  std::vector<Type> types;
  for (unsigned i = 0; i < operation_->getNumOperands(); ++i) {
    types.push_back(operation_->getOperand(i).getType());
  }
  return types;
}

Operation* ReturnOp::create(MLIRContext* ctx, ArrayRef<Value> values) {
  return Operation::create(ctx, getOperationName(), values, {});
}

//===----------------------------------------------------------------------===//
// CallOp Implementation
//===----------------------------------------------------------------------===//

StringRef CallOp::getCallee() const {
  Attribute callee = operation_->getAttribute("callee");
  if (auto symRef = callee.dyn_cast<SymbolRefAttr>()) {
    return symRef.getSymbol();
  }
  return "";
}

FunctionType CallOp::getFunctionType() const {
  Attribute typeAttr = operation_->getAttribute("function_type");
  if (auto t = typeAttr.dyn_cast<TypeAttr>()) {
    return t.getValue().dyn_cast<FunctionType>();
  }
  return FunctionType();
}

ArrayRef<Value> CallOp::getArgOperands() const {
  return operation_->getOperands();
}

unsigned CallOp::getNumArgOperands() const {
  return operation_->getNumOperands();
}

Value CallOp::getArgOperand(unsigned index) const {
  return operation_->getOperand(index);
}

ArrayRef<Value> CallOp::getResults() const {
  // In a full implementation, return actual results
  return {};
}

unsigned CallOp::getNumResults() const {
  return operation_->getNumResults();
}

Value CallOp::getResult(unsigned index) const {
  return operation_->getResult(index);
}

Operation* CallOp::create(MLIRContext* ctx, StringRef callee,
                         ArrayRef<Value> args,
                         ArrayRef<Type> resultTypes) {
  auto* op = Operation::create(ctx, getOperationName(), args, resultTypes);

  // Set callee
  op->setAttribute("callee", SymbolRefAttr::get(ctx, callee));

  return op;
}

//===----------------------------------------------------------------------===//
// ConstantOp Implementation
//===----------------------------------------------------------------------===//

StringRef ConstantOp::getSymbol() const {
  Attribute symbol = operation_->getAttribute("symbol");
  if (auto symRef = symbol.dyn_cast<SymbolRefAttr>()) {
    return symRef.getSymbol();
  }
  return "";
}

Type ConstantOp::getType() const {
  if (operation_->getNumResults() > 0) {
    return operation_->getResultTypes()[0];
  }
  return Type();
}

Value ConstantOp::getResult() const {
  if (operation_->getNumResults() > 0) {
    return operation_->getResult(0);
  }
  return Value();
}

Operation* ConstantOp::create(MLIRContext* ctx, StringRef symbol, Type type) {
  auto* op = Operation::create(ctx, getOperationName(), {}, {type});

  // Set symbol
  op->setAttribute("symbol", SymbolRefAttr::get(ctx, symbol));

  return op;
}

//===----------------------------------------------------------------------===//
// CallIndirectOp Implementation
//===----------------------------------------------------------------------===//

Value CallIndirectOp::getCallee() const {
  if (operation_->getNumOperands() > 0) {
    return operation_->getOperand(0);
  }
  return Value();
}

ArrayRef<Value> CallIndirectOp::getArgOperands() const {
  if (operation_->getNumOperands() > 1) {
    return operation_->getOperands().drop_front();
  }
  return {};
}

FunctionType CallIndirectOp::getFunctionType() const {
  Attribute typeAttr = operation_->getAttribute("function_type");
  if (auto t = typeAttr.dyn_cast<TypeAttr>()) {
    return t.getValue().dyn_cast<FunctionType>();
  }
  return FunctionType();
}

ArrayRef<Value> CallIndirectOp::getResults() const {
  return {};
}

Operation* CallIndirectOp::create(MLIRContext* ctx, Value callee,
                                  ArrayRef<Value> args,
                                  ArrayRef<Type> resultTypes) {
  SmallVector<Value, 8> allOperands;
  allOperands.push_back(callee);
  for (Value arg : args) {
    allOperands.push_back(arg);
  }

  auto* op = Operation::create(ctx, getOperationName(), allOperands, resultTypes);

  return op;
}

} // namespace func

//===----------------------------------------------------------------------===//
// Helper Functions
//===----------------------------------------------------------------------===//

std::vector<func::FuncOp> getModuleFunctions(Operation* module) {
  std::vector<func::FuncOp> functions;

  if (!module || module->getNumRegions() == 0) return functions;

  Region& region = module->getRegion(0);
  for (auto& block : region.getBlocks()) {
    for (auto& op : block->getOperations()) {
      if (op->getName() == func::FuncOp::getOperationName()) {
        functions.push_back(func::FuncOp(op.get()));
      }
    }
  }

  return functions;
}

func::FuncOp lookupFunction(Operation* module, StringRef name) {
  auto functions = getModuleFunctions(module);
  for (auto& func : functions) {
    if (func.getName() == name) {
      return func;
    }
  }
  return func::FuncOp(nullptr);
}

bool hasFunction(Operation* module, StringRef name) {
  return lookupFunction(module, name).getOperation() != nullptr;
}

} // namespace mini_mlir
