//===- PassManager.cpp - Pass Manager Implementation -----------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the PassManager class.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Pass/PassManager.h"
#include "mini_mlir/Pass/AnalysisManager.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Module.h"
#include "mini_mlir/IR/Verifier.h"

#include <iostream>
#include <sstream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// PassManager Implementation
//===----------------------------------------------------------------------===//

PassManager::PassManager(MLIRContext* ctx, const PassManagerOptions& options)
    : context_(ctx), options_(options) {
  assert(ctx && "context cannot be null");
}

bool PassManager::run(Operation* op) {
  if (!op) return false;

  // Run each pass in order
  for (auto& pass : passes_) {
    // Check max passes limit
    if (options_.maxPasses > 0 && passesRun_ >= options_.maxPasses) {
      break;
    }

    // Check if pass can be scheduled
    if (!pass->canScheduleOn(op)) {
      continue;
    }

    // Print before if requested
    if (options_.printBeforeAll) {
      printBeforePass(pass.get(), op);
    }

    // Notify listeners
    notifyBeforePass(pass.get(), op);

    // Run the pass
    bool success = runPass(pass.get(), op);
    passesRun_++;

    if (!success) {
      passesFailed_++;
    }

    // Notify listeners
    notifyAfterPass(pass.get(), op, success);

    // Print after if requested
    if (options_.printAfterAll ||
        (options_.printAfterOnChange && success)) {
      printAfterPass(pass.get(), op, success);
    }

    // Verify after if requested
    if (options_.verifyAfterEachPass && success) {
      if (!verifyAfterPass(pass.get(), op)) {
        std::cerr << "Verification failed after pass: "
                  << pass->getName().str() << "\n";
        passesFailed_++;
        if (options_.stopOnFailure) {
          return false;
        }
      }
    }

    // Stop on failure if requested
    if (!success && options_.stopOnFailure) {
      return false;
    }
  }

  return passesFailed_ == 0;
}

bool PassManager::run(Module* module) {
  if (!module) return false;
  return run(module->getOperation());
}

bool PassManager::runPass(Pass* pass, Operation* op) {
  assert(pass && "pass cannot be null");
  assert(op && "operation cannot be null");

  try {
    return pass->run(op);
  } catch (const std::exception& e) {
    std::cerr << "Pass '" << pass->getName().str() << "' failed: "
              << e.what() << "\n";
    return false;
  } catch (...) {
    std::cerr << "Pass '" << pass->getName().str()
              << "' failed with unknown error\n";
    return false;
  }
}

void PassManager::printBeforePass(Pass* pass, Operation* op) {
  std::cout << "// -----// IR Before: " << pass->getName().str() << " //----- //\n";
  op->print(std::cout);
  std::cout << "\n";
}

void PassManager::printAfterPass(Pass* pass, Operation* op, bool changed) {
  std::cout << "// -----// IR After: " << pass->getName().str()
            << (changed ? " (changed)" : " (unchanged)")
            << " //----- //\n";
  op->print(std::cout);
  std::cout << "\n";
}

bool PassManager::verifyAfterPass(Pass* pass, Operation* op) {
  VerifierOptions options;
  options.emitDiagnostics = false;

  Verifier verifier(options);
  VerifierResult result = verifier.verify(op);

  if (result.failed()) {
    std::cerr << "Verification failed after pass '"
              << pass->getName().str() << "':\n";
    result.printErrors(std::cerr);
    return false;
  }

  return true;
}

void PassManager::notifyBeforePass(Pass* pass, Operation* op) {
  for (auto& listener : listeners_) {
    listener->passBeforeExecution(pass, op);
  }
}

void PassManager::notifyAfterPass(Pass* pass, Operation* op, bool success) {
  for (auto& listener : listeners_) {
    listener->passAfterExecution(pass, op, success);
  }
}

void PassManager::addPass(std::unique_ptr<Pass> pass) {
  passes_.push_back(std::move(pass));
}

bool PassManager::addPass(StringRef name) {
  auto pass = PassRegistry::getGlobalRegistry().createPass(name);
  if (!pass) {
    return false;
  }
  addPass(std::move(pass));
  return true;
}

void PassManager::addPassesFrom(const PassManager& other) {
  for (const auto& pass : other.passes_) {
    // Note: This requires passes to be cloneable, which they're not
    // in this simplified implementation.
    // For now, we just skip this functionality.
  }
}

//===----------------------------------------------------------------------===//
// VerifierPassWrapper Implementation
//===----------------------------------------------------------------------===//

bool VerifierPassWrapper::run(Operation* op) {
  if (!op) return false;

  VerifierOptions options;
  Verifier verifier(options);
  VerifierResult result = verifier.verify(op);

  if (result.failed()) {
    result.printErrors(std::cerr);
    return false;
  }

  return true;
}

//===----------------------------------------------------------------------===//
// PrintIRPass Implementation
//===----------------------------------------------------------------------===//

bool PrintIRPass::run(Operation* op) {
  if (!op) return false;

  if (!message_.empty()) {
    std::cout << "// " << message_ << "\n";
  }
  op->print(std::cout);
  std::cout << "\n";

  return true;
}

} // namespace mini_mlir
