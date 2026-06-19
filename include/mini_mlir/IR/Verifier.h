//===- Verifier.h - IR Verification ----------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Verifier infrastructure for validating IR correctness.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_VERIFIER_H
#define MINI_MLIR_IR_VERIFIER_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/Support/Diagnostic.h"

#include <memory>
#include <ostream>
#include <string>
#include <utility>
#include <vector>

// Forward declaration for raw_ostream (defined in other IR headers)
using raw_ostream = std::ostream;

namespace mini_mlir {

class Operation;
class Block;
class Region;
class Module;
class MLIRContext;
class Value;

//===----------------------------------------------------------------------===//
// VerifierOptions - Configuration for verification
//===----------------------------------------------------------------------===//

/// VerifierOptions - Controls verification behavior.
struct VerifierOptions {
  /// Verify operation structure (operands, results, attributes).
  bool verifyOperationStructure = true;

  /// Verify type consistency.
  bool verifyTypes = true;

  /// Verify block arguments and CFG.
  bool verifyCFG = true;

  /// Verify use-def chains.
  bool verifyUseDefChains = true;

  /// Verify dominance (requires CFG verification).
  bool verifyDominance = false;  // Disabled by default for simplicity

  /// Emit diagnostics on errors.
  bool emitDiagnostics = true;

  /// Maximum number of errors to report before stopping.
  unsigned maxErrors = 20;
};

//===----------------------------------------------------------------------===//
// VerifierResult - Result of verification
//===----------------------------------------------------------------------===//

/// VerifierResult - Contains the result of IR verification.
class VerifierResult {
public:
  VerifierResult() = default;

  /// Check if verification succeeded.
  [[nodiscard]] bool success() const { return errors_.empty(); }
  [[nodiscard]] bool failed() const { return !errors_.empty(); }
  explicit operator bool() const { return success(); }

  /// Get the number of errors.
  [[nodiscard]] unsigned getNumErrors() const { return static_cast<unsigned>(errors_.size()); }

  /// Add an error message.
  void addError(Location loc, std::string message) {
    errors_.emplace_back(loc, std::move(message));
  }

  /// Get all errors.
  [[nodiscard]] const std::vector<std::pair<Location, std::string>>& getErrors() const {
    return errors_;
  }

  /// Print errors to a stream.
  void printErrors(raw_ostream& os) const;

private:
  std::vector<std::pair<Location, std::string>> errors_;
};

//===----------------------------------------------------------------------===//
// Verifier - Main verification class
//===----------------------------------------------------------------------===//

/// Verifier - Validates IR for correctness.
///
/// The verifier checks:
/// 1. Operation structure (operand/result counts, required attributes)
/// 2. Type consistency (operand types match expected types)
/// 3. Block structure (arguments, terminators)
/// 4. CFG validity (successor/predecessor consistency)
/// 5. Use-def chain integrity
class Verifier {
public:
  /// Create a verifier with the given options.
  explicit Verifier(const VerifierOptions& options = VerifierOptions());

  /// Verify an operation and all its nested regions/blocks.
  VerifierResult verify(Operation* op);

  /// Verify a module.
  VerifierResult verify(Module* module);

  /// Verify a block.
  VerifierResult verify(Block* block);

  /// Verify a region.
  VerifierResult verifyRegion(Region* region);

private:
  //===--------------------------------------------------------------------===//
  // Internal Verification Methods
  //===--------------------------------------------------------------------===//

  /// Verify operation structure (name, operands, results, attributes).
  bool verifyOperationStructure(Operation* op, VerifierResult& result);

  /// Verify operation types (operand and result types).
  bool verifyOperationTypes(Operation* op, VerifierResult& result);

  /// Verify block structure (arguments, terminator).
  bool verifyBlockStructure(Block* block, VerifierResult& result);

  /// Verify CFG (successors, predecessors).
  bool verifyCFG(Block* block, VerifierResult& result);

  /// Verify use-def chains for a value.
  bool verifyUseDefChains(Value value, VerifierResult& result);

  /// Verify all use-def chains in an operation.
  bool verifyAllUseDefChains(Operation* op, VerifierResult& result);

  /// Emit an error (adds to result and optionally emits diagnostic).
  void emitError(Location loc, const std::string& message,
                 VerifierResult& result);

public:
  //===--------------------------------------------------------------------===//
  // Helper Methods (public for testing)
  //===--------------------------------------------------------------------===//

  /// Check if an operation is a terminator.
  static bool isTerminator(Operation* op);

  /// Check if an operation is a valid top-level module operation.
  static bool isValidModuleOp(Operation* op);

private:
  VerifierOptions options_;
  unsigned errorCount_ = 0;
};

//===----------------------------------------------------------------------===//
// Standalone Verification Functions
//===----------------------------------------------------------------------===//

/// Verify an operation and return true if valid.
bool verify(Operation* op, VerifierResult* result = nullptr,
            const VerifierOptions& options = VerifierOptions());

/// Verify a module and return true if valid.
bool verify(Module* module, VerifierResult* result = nullptr,
            const VerifierOptions& options = VerifierOptions());

//===----------------------------------------------------------------------===//
// VerifierPass - A pass that verifies an operation
//===----------------------------------------------------------------------===//

/// VerifierPass - Verifies an operation and emits diagnostics on failure.
/// This can be used as a pass in a pass pipeline.
class VerifierPass {
public:
  explicit VerifierPass(const VerifierOptions& options = VerifierOptions())
      : options_(options) {}

  /// Run the verifier on an operation.
  /// Returns true on success, false on failure.
  bool run(Operation* op);

  /// Get the verification result.
  [[nodiscard]] const VerifierResult& getResult() const { return result_; }

private:
  VerifierOptions options_;
  VerifierResult result_;
};

} // namespace mini_mlir

#endif // MINI_MLIR_IR_VERIFIER_H
