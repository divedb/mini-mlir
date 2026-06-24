//===- main.cpp - MiniMLIR Translate Tool ----------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This is the main entry point for the mini-mlir-translate tool, which
// translates MLIR (LLVM dialect) to LLVM IR assembly.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Module.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/Parser/Parser.h"
#include "mini_mlir/Dialect/LLVM/LLVMDialect.h"
#include "mini_mlir/Dialect/Builtin/BuiltinDialect.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_map>

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// LLVM IR Type Emission
//===----------------------------------------------------------------------===//

static std::string emitLLVMType(Type type) {
  if (auto intType = type.dyn_cast<IntegerType>()) {
    return "i" + std::to_string(intType.getWidth());
  }
  if (auto floatType = type.dyn_cast<FloatType>()) {
    switch (floatType.getFloatSemantics()) {
      case FloatType::FloatSemantics::Float16:  return "half";
      case FloatType::FloatSemantics::Float32:  return "float";
      case FloatType::FloatSemantics::Float64:  return "double";
      case FloatType::FloatSemantics::BFloat16: return "bfloat";
      default: return "double";
    }
  }
  if (auto ptrType = type.dyn_cast<LLVMPointerType>()) {
    return "ptr";
  }
  if (auto funcType = type.dyn_cast<FunctionType>()) {
    std::string s;
    if (funcType.getNumResults() > 0)
      s = emitLLVMType(funcType.getResult(0));
    else
      s = "void";
    s += "(";
    for (unsigned i = 0; i < funcType.getNumInputs(); ++i) {
      if (i > 0) s += ", ";
      s += emitLLVMType(funcType.getInput(i));
    }
    s += ")";
    return s;
  }
  if (type.isa<NoneType>()) return "void";
  return "void";
}

//===----------------------------------------------------------------------===//
// LLVM IR Value Naming
//===----------------------------------------------------------------------===//

static std::string valueName(unsigned index) {
  return "%" + std::to_string(index);
}

//===----------------------------------------------------------------------===//
// LLVM IR Builder
//===----------------------------------------------------------------------===//

class LLVMIRBuilder {
public:
  explicit LLVMIRBuilder(raw_ostream& os) : os_(os) {}

  void emitModule(Module* module) {
    Block* entry = module->getEntryBlock();
    if (!entry) return;

    for (auto& opPtr : entry->getOperations()) {
      visitOperation(opPtr.get());
    }
  }

private:
  // Assign LLVM IR names to all values in a region
  void numberValues(Region& region) {
    for (auto& block : region.getBlocks()) {
      for (auto& opPtr : block->getOperations()) {
        for (unsigned i = 0; i < opPtr->getNumResults(); ++i) {
          Value result = opPtr->getResult(i);
          valueMapping_[result.getAsOpaquePointer()] = nextValueIndex_++;
        }
      }
    }
  }

  // Get LLVM IR name for a value
  std::string getName(Value val) {
    auto it = valueMapping_.find(val.getAsOpaquePointer());
    if (it != valueMapping_.end())
      return valueName(it->second);
    // For block arguments (function params), assign on first reference
    if (val.isa<BlockArgument>()) {
      BlockArgument arg = val.cast<BlockArgument>();
      unsigned idx = nextValueIndex_++;
      valueMapping_[val.getAsOpaquePointer()] = idx;
      return valueName(idx);
    }
    return "%undef";
  }

  void visitOperation(Operation* op) {
    StringRef name = op->getName();
    if (name == "builtin.module") {
      if (op->getNumRegions() > 0)
        visitRegion(op->getRegion(0));
    } else if (name == "llvm.func") {
      emitFuncOp(op);
    } else {
      os_ << "; (unsupported top-level: " << name << ")\n";
    }
  }

  void visitRegion(Region& region) {
    for (auto& block : region.getBlocks())
      numberValues(region); // number all values once

    for (auto& block : region.getBlocks()) {
      Block* b = block.get();
      std::string label = b->getLabel().str();
      if (label.empty())
        label = "bb" + std::to_string(blockIndex_);
      blockIndex_++;

      os_ << "  " << label << ":\n";

      for (auto& opPtr : b->getOperations()) {
        emitOperation(opPtr.get());
      }
    }
  }

  void printValueList(ArrayRef<Value> values, bool withType) {
    for (unsigned i = 0; i < values.size(); ++i) {
      if (i > 0) os_ << ", ";
      if (withType) {
        os_ << emitLLVMType(values[i].getType()) << " ";
      }
      os_ << getName(values[i]);
    }
  }

  void emitOperation(Operation* op) {
    StringRef opName = op->getName();

    if (opName == "llvm.func") {
      emitFuncOp(op);
    } else if (opName == "llvm.mlir.constant") {
      emitConstantOp(op);
    } else if (opName == "llvm.add") {
      emitBinOp(op, "add");
    } else if (opName == "llvm.sub") {
      emitBinOp(op, "sub");
    } else if (opName == "llvm.mul") {
      emitBinOp(op, "mul");
    } else if (opName == "llvm.sdiv") {
      emitBinOp(op, "sdiv");
    } else if (opName == "llvm.return") {
      emitReturnOp(op);
    } else if (opName == "llvm.call") {
      emitCallOp(op);
    } else if (opName == "llvm.br") {
      emitBranchOp(op);
    } else if (opName == "llvm.cond_br") {
      emitCondBranchOp(op);
    } else {
      os_ << ";   (unsupported op: " << opName << ")\n";
    }
  }

  void emitFuncOp(Operation* op) {
    llvm::FuncOp funcOp(op);
    std::string name = funcOp.getName().str();
    FunctionType type = funcOp.getFunctionType();

    // Assign names to function arguments
    if (op->getNumRegions() > 0) {
      Region& body = op->getRegion(0);
      if (!body.getBlocks().empty()) {
        Block* entry = body.getBlocks().begin()->get();
        for (unsigned i = 0; i < entry->getNumArguments(); ++i) {
          Value arg = *entry->getArgument(i);
          valueMapping_[arg.getAsOpaquePointer()] = nextValueIndex_++;
        }
        // Pre-number all values in the body
        numberValues(body);
      }
    }

    // Function header
    os_ << "define ";
    if (type.isValid() && type.getNumResults() > 0)
      os_ << emitLLVMType(type.getResult(0)) << " ";
    else
      os_ << "void ";
    os_ << "@\"" << name << "\"(";

    if (op->getNumRegions() > 0) {
      Region& body = op->getRegion(0);
      if (!body.getBlocks().empty()) {
        Block* entry = body.getBlocks().begin()->get();
        for (unsigned i = 0; i < entry->getNumArguments(); ++i) {
          if (i > 0) os_ << ", ";
          Type argType = entry->getArgument(i)->getType();
          os_ << emitLLVMType(argType) << " " << getName(*entry->getArgument(i));
        }
      }
    }
    os_ << ") {\n";

    // Body
    if (op->getNumRegions() > 0) {
      emitFunctionBody(op->getRegion(0));
    }

    os_ << "}\n\n";

    // Reset for next function
    nextValueIndex_ = 0;
    valueMapping_.clear();
  }

  void emitFunctionBody(Region& region) {
    for (auto& block : region.getBlocks()) {
      Block* b = block.get();
      std::string label = b->getLabel().str();
      if (label.empty())
        label = "bb" + std::to_string(blockIndex_);
      blockIndex_++;

      os_ << ";   " << label << ":\n";

      for (auto& opPtr : b->getOperations()) {
        os_ << "    ";
        emitOperation(opPtr.get());
      }
    }
    blockIndex_ = 0;
  }

  void emitConstantOp(Operation* op) {
    Value result = op->getResult(0);
    Type type = result.getType();
    Attribute valueAttr = op->getAttribute("value");
    std::string valStr = "0";
    if (auto intAttr = valueAttr.dyn_cast<IntegerAttr>())
      valStr = std::to_string(intAttr.getValue());

    os_ << getName(result) << " = add " << emitLLVMType(type)
        << " " << valStr << ", 0\n";
  }

  void emitBinOp(Operation* op, const std::string& llvmOp) {
    Value result = op->getResult(0);
    Type type = result.getType();
    Value lhs = op->getOperand(0);
    Value rhs = op->getOperand(1);

    os_ << getName(result) << " = " << llvmOp << " "
        << emitLLVMType(type) << " " << getName(lhs)
        << ", " << getName(rhs) << "\n";
  }

  void emitReturnOp(Operation* op) {
    if (op->getNumOperands() > 0) {
      Value val = op->getOperand(0);
      os_ << "ret " << emitLLVMType(val.getType()) << " " << getName(val);
    } else {
      os_ << "ret void";
    }
    os_ << "\n";
  }

  void emitCallOp(Operation* op) {
    llvm::CallOp callOp(op);
    std::string callee = callOp.getCallee().str();
    Type resultType = op->getNumResults() > 0 ? op->getResult(0).getType() : Type();

    if (op->getNumResults() > 0) {
      os_ << getName(op->getResult(0)) << " = call "
          << emitLLVMType(resultType) << " ";
    } else {
      os_ << "call void ";
    }
    os_ << "@\"" << callee << "\"(";

    for (unsigned i = 0; i < op->getNumOperands(); ++i) {
      if (i > 0) os_ << ", ";
      Value operand = op->getOperand(i);
      os_ << emitLLVMType(operand.getType()) << " " << getName(operand);
    }
    os_ << ")\n";
  }

  void emitBranchOp(Operation* op) {
    llvm::BranchOp branchOp(op);
    Block* dest = branchOp.getDest();
    std::string label = dest ? dest->getLabel().str() : "bb_end";
    if (label.empty()) label = "bb_end";
    os_ << "br label %" << label << "\n";
  }

  void emitCondBranchOp(Operation* op) {
    llvm::CondBranchOp condBrOp(op);
    Value cond = condBrOp.getCondition();
    Block* trueDest = condBrOp.getTrueDest();
    Block* falseDest = condBrOp.getFalseDest();
    std::string trueLabel = trueDest ? trueDest->getLabel().str() : "bbT";
    std::string falseLabel = falseDest ? falseDest->getLabel().str() : "bbF";
    if (trueLabel.empty()) trueLabel = "bbT";
    if (falseLabel.empty()) falseLabel = "bbF";

    os_ << "br i1 " << getName(cond)
        << ", label %" << trueLabel
        << ", label %" << falseLabel << "\n";
  }

  raw_ostream& os_;
  unsigned nextValueIndex_ = 0;
  unsigned blockIndex_ = 0;
  std::unordered_map<const void*, unsigned> valueMapping_;
};

//===----------------------------------------------------------------------===//
// Entry Point
//===----------------------------------------------------------------------===//

static void printVersion() {
  std::cout << "MiniMLIR Translate Tool v0.1.0\n";
}

static void printHelp() {
  std::cout << "Usage: mini-mlir-translate [options] [file]\n\n";
  std::cout << "Options:\n";
  std::cout << "  -h, --help            Show this help message\n";
  std::cout << "  -v, --version         Show version information\n";
  std::cout << "  -o <file>             Output file (default: stdout)\n";
  std::cout << "  --emit-llvm           Emit LLVM IR (default behavior)\n";
  std::cout << "\n";
  std::cout << "Translates MLIR (LLVM dialect) to LLVM IR assembly.\n";
  std::cout << "If no file is given, input is read from stdin.\n";
}

static std::string readFile(const std::string& path) {
  std::ifstream file(path);
  if (!file.is_open()) {
    std::cerr << "Error: could not open input file '" << path << "'\n";
    std::exit(1);
  }
  std::stringstream ss;
  ss << file.rdbuf();
  return ss.str();
}

static void registerDialects(MLIRContext& ctx) {
  ctx.registerDialect("builtin", [](MLIRContext* c) {
    return std::make_unique<BuiltinDialect>(c);
  });
  ctx.registerDialect("llvm", [](MLIRContext* c) {
    return std::make_unique<LLVMDialect>(c);
  });
}

int main(int argc, char* argv[]) {
  std::string inputFile;
  std::string outputFile;
  bool emitLLVM = false;

  for (int i = 1; i < argc; ++i) {
    std::string arg = argv[i];
    if (arg == "-h" || arg == "--help") {
      printHelp();
      return 0;
    }
    if (arg == "-v" || arg == "--version") {
      printVersion();
      return 0;
    }
    if (arg == "--emit-llvm") {
      emitLLVM = true;
      continue;
    }
    if (arg == "-o") {
      if (i + 1 >= argc) {
        std::cerr << "Error: -o requires a filename argument\n";
        return 1;
      }
      outputFile = argv[++i];
      continue;
    }
    if (arg.starts_with("-")) {
      std::cerr << "Unknown option: " << arg << "\n";
      return 1;
    }
    inputFile = arg;
  }

  std::string source;
  if (!inputFile.empty()) {
    source = readFile(inputFile);
  } else {
    std::stringstream ss;
    ss << std::cin.rdbuf();
    source = ss.str();
  }

  if (source.empty()) {
    std::cerr << "Error: no input\n";
    return 1;
  }

  MLIRContext ctx;
  registerDialects(ctx);

  auto module = parseModule(source, &ctx);
  if (!module) {
    std::cerr << "Error: failed to parse input\n";
    return 1;
  }

  std::ostream* out = outputFile.empty() ? &std::cout : new std::ofstream(outputFile);
  if (!outputFile.empty()) {
    auto* fout = static_cast<std::ofstream*>(out);
    if (!fout->is_open()) {
      std::cerr << "Error: could not open output file '" << outputFile << "'\n";
      return 1;
    }
  }

  *out << "; ModuleID = 'mini-mlir'\n";
  *out << "target triple = \"unknown-unknown-unknown\"\n\n";

  LLVMIRBuilder builder(*out);
  builder.emitModule(module.get());

  if (!outputFile.empty()) {
    delete out;
  }

  return 0;
}
