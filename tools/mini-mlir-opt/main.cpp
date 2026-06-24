//===- main.cpp - MiniMLIR Opt Tool -----------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This is the main entry point for the mini-mlir-opt tool, which is similar
// to LLVM's mlir-opt. It parses MLIR IR, optionally runs verification,
// and prints the result.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Module.h"
#include "mini_mlir/IR/Verifier.h"
#include "mini_mlir/Parser/Parser.h"
#include "mini_mlir/Dialect/Arith/ArithDialect.h"
#include "mini_mlir/Dialect/Func/FuncDialect.h"
#include "mini_mlir/Dialect/Builtin/BuiltinDialect.h"
#include "mini_mlir/Dialect/SCF/SCFDialect.h"
#include "mini_mlir/Dialect/Vector/VectorDialect.h"
#include "mini_mlir/Dialect/CF/CFDialect.h"
#include "mini_mlir/Dialect/Toy/ToyDialect.h"
#include "mini_mlir/Dialect/LLVM/LLVMDialect.h"
#include "mini_mlir/Conversion/SCFToCF/SCFToCF.h"
#include "mini_mlir/Conversion/ToyToArith/ToyToArith.h"
#include "mini_mlir/Conversion/FuncToLLVM/FuncToLLVM.h"
#include "mini_mlir/Conversion/DialectConversion.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

using namespace mini_mlir;

static void printVersion() {
  std::cout << "MiniMLIR Opt Tool v0.1.0\n";
}

static void printHelp() {
  std::cout << "Usage: mini-mlir-opt [options] [file]\n\n";
  std::cout << "Options:\n";
  std::cout << "  -h, --help           Show this help message\n";
  std::cout << "  -v, --version        Show version information\n";
  std::cout << "  -o <file>            Output file (default: stdout)\n";
  std::cout << "  --verify             Run the verifier before printing\n";
  std::cout << "  --convert-scf-to-cf  Convert scf.for to cf.br/cf.cond_br\n";
  std::cout << "  --toy-to-arith      Lower Toy dialect to Arith + Func\n";
  std::cout << "  --func-to-llvm      Lower Func/Arith/CF to LLVM dialect\n";
  std::cout << "\n";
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
  ctx.registerDialect("arith", [](MLIRContext* c) {
    return std::make_unique<ArithDialect>(c);
  });
  ctx.registerDialect("func", [](MLIRContext* c) {
    return std::make_unique<FuncDialect>(c);
  });
  ctx.registerDialect("builtin", [](MLIRContext* c) {
    return std::make_unique<BuiltinDialect>(c);
  });
  ctx.registerDialect("scf", [](MLIRContext* c) {
    return std::make_unique<SCFDialect>(c);
  });
  ctx.registerDialect("vector", [](MLIRContext* c) {
    return std::make_unique<VectorDialect>(c);
  });
  ctx.registerDialect("cf", [](MLIRContext* c) {
    return std::make_unique<CFDialect>(c);
  });
  ctx.registerDialect("toy", [](MLIRContext* c) {
    return std::make_unique<ToyDialect>(c);
  });
  ctx.registerDialect("llvm", [](MLIRContext* c) {
    return std::make_unique<LLVMDialect>(c);
  });
}

int main(int argc, char* argv[]) {
  std::string inputFile;
  std::string outputFile;
  bool shouldVerify = false;
  bool convertSCFToCFFlag = false;
  bool toyToArithFlag = false;
  bool funcToLLVMFlag = false;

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
    if (arg == "--verify") {
      shouldVerify = true;
      continue;
    }
    if (arg == "--convert-scf-to-cf") {
      convertSCFToCFFlag = true;
      continue;
    }
    if (arg == "--toy-to-arith") {
      toyToArithFlag = true;
      continue;
    }
    if (arg == "--func-to-llvm") {
      funcToLLVMFlag = true;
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

  // Read input
  std::string source;
  if (!inputFile.empty()) {
    source = readFile(inputFile);
  } else {
    // Read from stdin
    std::stringstream ss;
    ss << std::cin.rdbuf();
    source = ss.str();
  }

  if (source.empty()) {
    std::cerr << "Error: no input\n";
    return 1;
  }

  // Set up context and parse
  MLIRContext ctx;
  registerDialects(ctx);

  auto module = parseModule(source, &ctx);
  if (!module) {
    std::cerr << "Error: failed to parse input\n";
    return 1;
  }

  // Verify if requested
  if (shouldVerify) {
    VerifierResult result;
    if (!verify(module.get(), &result)) {
      std::cerr << "Error: verification failed\n";
      result.printErrors(std::cerr);
      return 1;
    }
  }

  // Run SCF to CF conversion if requested
  if (convertSCFToCFFlag) {
    if (!convertSCFToCF(module.get())) {
      std::cerr << "Error: SCF to CF conversion failed\n";
      return 1;
    }
  }

  // Run Toy to Arith conversion if requested
  if (toyToArithFlag) {
    auto typeConverter = createToyToArithTypeConverter();

    ConversionTarget target(&ctx);
    target.addLegalDialect("arith");
    target.addLegalDialect("func");
    target.addLegalDialect("builtin");

    RewritePatternSet patterns;
    populateToyToArithConversionPatterns(patterns, *typeConverter);
    populateToyToFuncConversionPatterns(patterns, *typeConverter);

    if (failed(applyFullConversion(module->getOperation(), target,
                                   *typeConverter, patterns))) {
      std::cerr << "Error: Toy to Arith conversion failed\n";
      return 1;
    }
  }

  // Run Func/Arith/CF to LLVM conversion if requested
  if (funcToLLVMFlag) {
    auto typeConverter = createFuncToLLVMTypeConverter();

    ConversionTarget target(&ctx);
    target.addLegalDialect("llvm");
    target.addLegalDialect("builtin");

    RewritePatternSet patterns;
    populateFuncToLLVMConversionPatterns(patterns, *typeConverter);
    populateArithToLLVMConversionPatterns(patterns, *typeConverter);
    populateCFToLLVMConversionPatterns(patterns, *typeConverter);

    if (failed(applyFullConversion(module->getOperation(), target,
                                   *typeConverter, patterns))) {
      std::cerr << "Error: Func to LLVM conversion failed\n";
      return 1;
    }
  }

  // Print output
  if (!outputFile.empty()) {
    std::ofstream out(outputFile);
    if (!out.is_open()) {
      std::cerr << "Error: could not open output file '" << outputFile << "'\n";
      return 1;
    }
    module->print(out);
  } else {
    module->print(std::cout);
  }

  return 0;
}
