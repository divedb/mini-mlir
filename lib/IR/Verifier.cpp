//===- Verifier.cpp - IR Verification --------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the Verifier infrastructure.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Verifier.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Module.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Value.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/Support/DiagnosticEngine.h"

#include <unordered_set>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// VerifierResult Implementation
//===----------------------------------------------------------------------===//

void VerifierResult::printErrors(raw_ostream& os) const {
  for (const auto& [loc, msg] : errors_) {
    if (!loc.isUnknown()) {
      os << formatLocation(loc) << ": ";
    }
    os << "error: " << msg << "\n";
  }
}

//===----------------------------------------------------------------------===//
// Verifier Implementation
//===----------------------------------------------------------------------===//

Verifier::Verifier(const VerifierOptions& options) : options_(options) {}

VerifierResult Verifier::verify(Operation* op) {
  VerifierResult result;
  errorCount_ = 0;

  if (!op) {
    result.addError(Location{}, "operation is null");
    return result;
  }

  // Verify operation structure
  if (options_.verifyOperationStructure) {
    verifyOperationStructure(op, result);
  }

  // Verify types
  if (options_.verifyTypes) {
    verifyOperationTypes(op, result);
  }

  // Verify use-def chains
  if (options_.verifyUseDefChains) {
    verifyAllUseDefChains(op, result);
  }

  // Verify all nested regions
  for (unsigned i = 0; i < op->getNumRegions(); ++i) {
    Region& region = op->getRegion(i);
    if (options_.verifyCFG) {
      for (auto& blockPtr : region.getBlocks()) {
        Block* block = blockPtr.get();
        verifyBlockStructure(block, result);
        verifyCFG(block, result);
      }
    }
    // Verify operations in each block
    for (auto& blockPtr : region.getBlocks()) {
      for (auto& opPtr : blockPtr->getOperations()) {
        verify(opPtr.get());
      }
    }
  }

  return result;
}

VerifierResult Verifier::verify(Module* module) {
  if (!module) {
    VerifierResult result;
    result.addError(Location{}, "module is null");
    return result;
  }
  return verify(module->getOperation());
}

VerifierResult Verifier::verify(Block* block) {
  VerifierResult result;
  if (!block) {
    result.addError(Location{}, "block is null");
    return result;
  }

  if (options_.verifyCFG) {
    verifyBlockStructure(block, result);
    verifyCFG(block, result);
  }

  // Verify all operations in the block
  for (auto& opPtr : block->getOperations()) {
    VerifierResult opResult = verify(opPtr.get());
    for (const auto& error : opResult.getErrors()) {
      result.addError(error.first, error.second);
    }
  }

  return result;
}

VerifierResult Verifier::verifyRegion(Region* region) {
  VerifierResult result;
  if (!region) {
    result.addError(Location{}, "region is null");
    return result;
  }

  // Verify all blocks in the region
  for (auto& blockPtr : region->getBlocks()) {
    Block* block = blockPtr.get();
    VerifierResult blockResult = verify(block);
    for (const auto& error : blockResult.getErrors()) {
      result.addError(error.first, error.second);
    }
  }

  return result;
}

//===----------------------------------------------------------------------===//
// Operation Verification
//===----------------------------------------------------------------------===//

bool Verifier::verifyOperationStructure(Operation* op, VerifierResult& result) {
  assert(op && "operation is null");

  Location loc; // TODO: Get location from operation

  // 1. Verify operation name
  StringRef name = op->getName();
  if (name.empty()) {
    emitError(loc, "operation has empty name", result);
    return false;
  }

  // 2. Verify operands are valid values
  for (unsigned i = 0; i < op->getNumOperands(); ++i) {
    Value operand = op->getOperand(i);
    if (operand.isInvalid()) {
      emitError(loc, "operand #" + std::to_string(i) + " is invalid", result);
    }
  }

  // 3. Verify with dialect-specific verifier
  MLIRContext* ctx = op->getContext();
  if (ctx) {
    // Get the dialect from the operation name
    StringRef dialectName = name;
    size_t dotPos = name.find('.');
    if (dotPos != StringRef::npos) {
      dialectName = name.substr(0, dotPos);
    }

    Dialect* dialect = ctx->getLoadedDialect(dialectName);
    if (dialect) {
      if (!dialect->verifyOperation(op)) {
        emitError(loc, "operation '" + name.str() + "' failed dialect verification",
                  result);
      }
    }
  }

  return result.success();
}

bool Verifier::verifyOperationTypes(Operation* op, VerifierResult& result) {
  assert(op && "operation is null");

  Location loc; // TODO: Get location from operation

  // 1. Verify operand types are valid
  for (unsigned i = 0; i < op->getNumOperands(); ++i) {
    Value operand = op->getOperand(i);
    if (operand.isValid()) {
      Type operandType = operand.getType();
      if (!operandType.isValid()) {
        emitError(loc, "operand #" + std::to_string(i) + " has invalid type",
                  result);
      }
    }
  }

  // 2. Verify result types are valid
  for (unsigned i = 0; i < op->getNumResults(); ++i) {
    Type resultType = op->getResultTypes()[i];
    if (!resultType.isValid()) {
      emitError(loc, "result #" + std::to_string(i) + " has invalid type",
                result);
    }
  }

  return result.success();
}

//===----------------------------------------------------------------------===//
// Block Verification
//===----------------------------------------------------------------------===//

bool Verifier::verifyBlockStructure(Block* block, VerifierResult& result) {
  assert(block && "block is null");

  Location loc; // TODO: Get block location

  // 1. Verify block arguments
  for (unsigned i = 0; i < block->getNumArguments(); ++i) {
    BlockArgument* arg = block->getArgument(i);
    if (!arg) {
      emitError(loc, "block argument #" + std::to_string(i) + " is null", result);
      continue;
    }

    Type argType = arg->getType();
    if (!argType.isValid()) {
      emitError(loc, "block argument #" + std::to_string(i) + " has invalid type",
                result);
    }
  }

  // 2. Check terminator for non-empty blocks
  if (!block->empty()) {
    Operation* terminator = block->back();
    if (!isTerminator(terminator)) {
      // Only warn for now - this might be OK during construction
      // emitError(loc, "block does not end with a terminator", result);
    }
  }

  return result.success();
}

bool Verifier::verifyCFG(Block* block, VerifierResult& result) {
  assert(block && "block is null");

  Location loc; // TODO: Get block location

  // Get all blocks in the parent region
  Region* parentRegion = block->getParent();
  if (!parentRegion) {
    return result.success();  // No parent region, nothing to check
  }

  std::unordered_set<Block*> blocksInRegion;
  for (auto& blockPtr : parentRegion->getBlocks()) {
    blocksInRegion.insert(blockPtr.get());
  }

  // Check that all successors are in the same region
  for (unsigned i = 0; i < block->getNumSuccessors(); ++i) {
    Block* successor = block->getSuccessor(i);
    if (successor && blocksInRegion.find(successor) == blocksInRegion.end()) {
      emitError(loc, "block successor #" + std::to_string(i) +
                " is not in the same region", result);
    }
  }

  return result.success();
}

//===----------------------------------------------------------------------===//
// Use-Def Chain Verification
//===----------------------------------------------------------------------===//

bool Verifier::verifyUseDefChains(Value value, VerifierResult& result) {
  if (value.isInvalid()) {
    return true;  // Invalid values are handled elsewhere
  }

  // Verify the type is valid
  Type type = value.getType();
  if (!type.isValid()) {
    Location loc;
    emitError(loc, "value has invalid type in use-def chain", result);
    return false;
  }

  return true;
}

bool Verifier::verifyAllUseDefChains(Operation* op, VerifierResult& result) {
  assert(op && "operation is null");

  // Verify all operands
  for (unsigned i = 0; i < op->getNumOperands(); ++i) {
    verifyUseDefChains(op->getOperand(i), result);
  }

  // Verify all results
  for (unsigned i = 0; i < op->getNumResults(); ++i) {
    verifyUseDefChains(op->getResult(i), result);
  }

  return result.success();
}

//===----------------------------------------------------------------------===//
// Helper Methods
//===----------------------------------------------------------------------===//

void Verifier::emitError(Location loc, const std::string& message,
                         VerifierResult& result) {
  ++errorCount_;
  result.addError(loc, message);

  // Also emit to diagnostic engine if enabled
  if (options_.emitDiagnostics) {
    DiagnosticEngine& engine = getGlobalDiagnosticEngine();
    engine.emitError(loc, message);
  }
}

bool Verifier::isTerminator(Operation* op) {
  if (!op) return false;

  StringRef name = op->getName();

  // Known terminator operations
  return name == "builtin.return" ||
         name == "builtin.func.return" ||
         name == "cf.br" ||
         name == "cf.cond_br" ||
         name == "func.return";
}

bool Verifier::isValidModuleOp(Operation* op) {
  if (!op) return false;
  return op->getName() == "builtin.module";
}

//===----------------------------------------------------------------------===//
// Standalone Verification Functions
//===----------------------------------------------------------------------===//

bool verify(Operation* op, VerifierResult* result,
            const VerifierOptions& options) {
  Verifier verifier(options);
  VerifierResult res = verifier.verify(op);

  if (result) {
    *result = std::move(res);
  }

  return res.success();
}

bool verify(Module* module, VerifierResult* result,
            const VerifierOptions& options) {
  Verifier verifier(options);
  VerifierResult res = verifier.verify(module);

  if (result) {
    *result = std::move(res);
  }

  return res.success();
}

//===----------------------------------------------------------------------===//
// VerifierPass Implementation
//===----------------------------------------------------------------------===//

bool VerifierPass::run(Operation* op) {
  Verifier verifier(options_);
  result_ = verifier.verify(op);
  return result_.success();
}

} // namespace mini_mlir
