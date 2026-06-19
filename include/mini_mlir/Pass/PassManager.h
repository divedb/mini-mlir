//===- PassManager.h - Pass Manager -----------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the PassManager which orchestrates pass execution.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_PASS_PASSMANAGER_H
#define MINI_MLIR_PASS_PASSMANAGER_H

#include "mini_mlir/Pass/Pass.h"
#include "mini_mlir/Support/ADT/SmallVector.h"

#include <cassert>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace mini_mlir {

class Operation;
class Module;
class MLIRContext;
class AnalysisManager;
class PassExecutionListener;

//===----------------------------------------------------------------------===//
// PassManagerOptions - Configuration for pass manager
//===----------------------------------------------------------------------===//

/// PassManagerOptions - Controls pass manager behavior.
struct PassManagerOptions {
  /// Print IR before each pass.
  bool printBeforeAll = false;

  /// Print IR after each pass.
  bool printAfterAll = false;

  /// Print IR only on failure.
  bool printAfterOnChange = false;

  /// Verify IR after each pass.
  bool verifyAfterEachPass = true;

  /// Stop on first failure.
  bool stopOnFailure = true;

  /// Enable timing statistics.
  bool enableTiming = false;

  /// Enable pass statistics.
  bool enableStatistics = false;

  /// Maximum number of passes to run (0 = unlimited).
  unsigned maxPasses = 0;
};

//===----------------------------------------------------------------------===//
// PassManager - Manages pass execution
//===----------------------------------------------------------------------===//

/// PassManager - Orchestrates execution of passes on IR.
///
/// The PassManager:
/// - Holds a sequence of passes
/// - Executes passes in order
/// - Handles pass dependencies
/// - Provides verification between passes
/// - Collects statistics
class PassManager {
public:
  /// Create a pass manager for the given context.
  explicit PassManager(MLIRContext* ctx,
                       const PassManagerOptions& options = PassManagerOptions());

  ~PassManager() = default;

  // Non-copyable
  PassManager(const PassManager&) = delete;
  PassManager& operator=(const PassManager&) = delete;

  // Movable
  PassManager(PassManager&&) = default;
  PassManager& operator=(PassManager&&) = default;

  //===--------------------------------------------------------------------===//
  // Pass Pipeline Construction
  //===--------------------------------------------------------------------===//

  /// Add a pass to the pipeline.
  void addPass(std::unique_ptr<Pass> pass);

  /// Add a pass by type.
  template <typename PassT, typename... Args>
  PassT* addPass(Args&&... args) {
    auto pass = std::make_unique<PassT>(std::forward<Args>(args)...);
    PassT* ptr = pass.get();
    addPass(std::move(pass));
    return ptr;
  }

  /// Add a pass by name (must be registered).
  bool addPass(StringRef name);

  /// Add passes from another pass manager.
  void addPassesFrom(const PassManager& other);

  /// Clear all passes.
  void clear() { passes_.clear(); }

  /// Get the number of passes.
  [[nodiscard]] size_t size() const { return passes_.size(); }

  /// Check if the pass manager is empty.
  [[nodiscard]] bool empty() const { return passes_.empty(); }

  //===--------------------------------------------------------------------===//
  // Execution
  //===--------------------------------------------------------------------===//

  /// Run all passes on the given operation.
  /// Returns true if all passes succeeded.
  bool run(Operation* op);

  /// Run all passes on the given module.
  /// Returns true if all passes succeeded.
  bool run(Module* module);

  //===--------------------------------------------------------------------===//
  // Listeners
  //===--------------------------------------------------------------------===//

  /// Add a pass execution listener.
  void addListener(std::unique_ptr<PassExecutionListener> listener) {
    listeners_.push_back(std::move(listener));
  }

  /// Add a pass execution listener by type.
  template <typename ListenerT, typename... Args>
  ListenerT* addListener(Args&&... args) {
    auto listener = std::make_unique<ListenerT>(std::forward<Args>(args)...);
    ListenerT* ptr = listener.get();
    listeners_.push_back(std::move(listener));
    return ptr;
  }

  /// Clear all listeners.
  void clearListeners() { listeners_.clear(); }

  //===--------------------------------------------------------------------===//
  // Options
  //===--------------------------------------------------------------------===//

  /// Get the options.
  [[nodiscard]] const PassManagerOptions& getOptions() const { return options_; }

  /// Set the options.
  void setOptions(const PassManagerOptions& options) { options_ = options; }

  /// Get the context.
  [[nodiscard]] MLIRContext* getContext() const { return context_; }

  //===--------------------------------------------------------------------===//
  // Statistics
  //===--------------------------------------------------------------------===//

  /// Get the number of passes that have been run.
  [[nodiscard]] unsigned getNumPassesRun() const { return passesRun_; }

  /// Get the number of passes that failed.
  [[nodiscard]] unsigned getNumPassesFailed() const { return passesFailed_; }

  /// Reset statistics.
  void resetStatistics() {
    passesRun_ = 0;
    passesFailed_ = 0;
  }

private:
  /// Run a single pass.
  bool runPass(Pass* pass, Operation* op);

  /// Print IR before a pass.
  void printBeforePass(Pass* pass, Operation* op);

  /// Print IR after a pass.
  void printAfterPass(Pass* pass, Operation* op, bool changed);

  /// Verify IR after a pass.
  bool verifyAfterPass(Pass* pass, Operation* op);

  /// Notify listeners before pass execution.
  void notifyBeforePass(Pass* pass, Operation* op);

  /// Notify listeners after pass execution.
  void notifyAfterPass(Pass* pass, Operation* op, bool success);

  MLIRContext* context_;
  PassManagerOptions options_;
  std::vector<std::unique_ptr<Pass>> passes_;
  std::vector<std::unique_ptr<PassExecutionListener>> listeners_;

  unsigned passesRun_ = 0;
  unsigned passesFailed_ = 0;
};

//===----------------------------------------------------------------------===//
// PassManagerBuilder - Helper for building pass pipelines
//===----------------------------------------------------------------------===//

/// PassManagerBuilder - Helper class for building pass pipelines.
class PassManagerBuilder {
public:
  PassManagerBuilder() = default;

  /// Add a pass to the builder.
  PassManagerBuilder& addPass(std::unique_ptr<Pass> pass) {
    passes_.push_back(std::move(pass));
    return *this;
  }

  /// Add a pass by type.
  template <typename PassT, typename... Args>
  PassManagerBuilder& addPass(Args&&... args) {
    passes_.push_back(std::make_unique<PassT>(std::forward<Args>(args)...));
    return *this;
  }

  /// Build a pass manager.
  std::unique_ptr<PassManager> build(MLIRContext* ctx,
                                     const PassManagerOptions& options = {}) {
    auto pm = std::make_unique<PassManager>(ctx, options);
    for (auto& pass : passes_) {
      pm->addPass(std::move(pass));
    }
    return pm;
  }

  /// Build and populate an existing pass manager.
  void populate(PassManager& pm) {
    for (auto& pass : passes_) {
      pm.addPass(std::move(pass));
    }
    passes_.clear();
  }

private:
  std::vector<std::unique_ptr<Pass>> passes_;
};

//===----------------------------------------------------------------------===//
// VerifierPassWrapper - A pass that verifies the IR
//===----------------------------------------------------------------------===//

/// VerifierPassWrapper - A pass that runs the verifier on an operation.
class VerifierPassWrapper : public Pass {
public:
  [[nodiscard]] StringRef getName() const override { return "Verifier"; }
  [[nodiscard]] StringRef getArgument() const override { return "verify"; }
  [[nodiscard]] StringRef getDescription() const override {
    return "Verify the IR structure";
  }

  bool run(Operation* op) override;
};

//===----------------------------------------------------------------------===//
// PrintIRPass - A pass that prints the IR
//===----------------------------------------------------------------------===//

/// PrintIRPass - A pass that prints the IR for debugging.
class PrintIRPass : public Pass {
public:
  explicit PrintIRPass(const std::string& message = "") : message_(message) {}

  [[nodiscard]] StringRef getName() const override { return "PrintIR"; }
  [[nodiscard]] StringRef getArgument() const override { return "print-ir"; }
  [[nodiscard]] StringRef getDescription() const override {
    return "Print the IR for debugging";
  }

  bool run(Operation* op) override;

private:
  std::string message_;
};

} // namespace mini_mlir

#endif // MINI_MLIR_PASS_PASSMANAGER_H
