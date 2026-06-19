//===- Pass.h - Pass Infrastructure ----------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Pass infrastructure for IR transformations.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_PASS_PASS_H
#define MINI_MLIR_PASS_PASS_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/IR/Operation.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace mini_mlir {

class Operation;
class Block;
class Region;
class Module;
class MLIRContext;
class PassManager;
class AnalysisManager;

//===----------------------------------------------------------------------===//
// Pass - Base class for all passes
//===----------------------------------------------------------------------===//

/// Pass - Base class for all transformation passes.
///
/// A pass represents a single transformation or analysis pass that operates
/// on the IR. Passes can be:
/// - Operation passes: operate on a specific operation type
/// - Module passes: operate on the top-level module
class Pass {
public:
  virtual ~Pass() = default;

  /// Get the name of this pass.
  [[nodiscard]] virtual StringRef getName() const = 0;

  /// Get the argument for this pass (for command-line).
  [[nodiscard]] virtual StringRef getArgument() const { return ""; }

  /// Get the description of this pass.
  [[nodiscard]] virtual StringRef getDescription() const { return ""; }

  /// Run this pass on the given operation.
  /// Returns true if the pass succeeded, false otherwise.
  virtual bool run(Operation* op) = 0;

  /// Check if this pass can be scheduled on the given operation.
  [[nodiscard]] virtual bool canScheduleOn(Operation* op) const { return true; }

protected:
  Pass() = default;

  // Non-copyable
  Pass(const Pass&) = delete;
  Pass& operator=(const Pass&) = delete;
};

//===----------------------------------------------------------------------===//
// OperationPass - Pass that operates on a specific operation type
//===----------------------------------------------------------------------===//

/// OperationPass - A pass that operates on operations of a specific type.
///
/// @tparam OpT The operation type this pass operates on.
template <typename OpT>
class OperationPass : public Pass {
public:
  /// Run the pass on the given operation.
  /// This will cast the operation to OpT and call runOnOperation.
  bool run(Operation* op) override {
    if (!op) return false;

    // Check if this is the right operation type
    if (!canScheduleOn(op)) {
      return false;
    }

    // Run the pass
    runOnOperation(op);
    return true;
  }

  /// Check if this pass can be scheduled on the given operation.
  [[nodiscard]] bool canScheduleOn(Operation* op) const override {
    // Default implementation checks operation name
    return op && op->getName() == OpT::getOperationName();
  }

protected:
  OperationPass() = default;

  /// Run the pass on the operation.
  /// Subclasses should override this method.
  virtual void runOnOperation(Operation* op) = 0;
};

//===----------------------------------------------------------------------===//
// ModulePass - Pass that operates on a module
//===----------------------------------------------------------------------===//

/// ModulePass - A pass that operates on a module operation.
class ModulePass : public Pass {
public:
  bool run(Operation* op) override;

  [[nodiscard]] bool canScheduleOn(Operation* op) const override;

protected:
  ModulePass() = default;

  /// Run the pass on the module.
  virtual void runOnModule(Module* module) = 0;
};

//===----------------------------------------------------------------------===//
// FunctionPass - Pass that operates on functions
//===----------------------------------------------------------------------===//

/// FunctionPass - A pass that operates on function operations.
class FunctionPass : public Pass {
public:
  bool run(Operation* op) override;

  [[nodiscard]] bool canScheduleOn(Operation* op) const override;

protected:
  FunctionPass() = default;

  /// Run the pass on the function.
  virtual void runOnFunction(Operation* func) = 0;
};

//===----------------------------------------------------------------------===//
// PassRegistry - Registry for passes
//===----------------------------------------------------------------------===//

/// PassFactory - Function type for creating passes.
using PassFactory = std::unique_ptr<Pass>(*)();

/// PassRegistry - Registry for available passes.
class PassRegistry {
public:
  /// Register a pass with a factory function.
  void registerPass(StringRef name, PassFactory factory) {
    factories_[name.str()] = factory;
  }

  /// Register a pass type.
  template <typename PassT>
  void registerPass() {
    registerPass(PassT::getArgument(),
                 []() -> std::unique_ptr<Pass> {
                   return std::make_unique<PassT>();
                 });
  }

  /// Create a pass by name.
  std::unique_ptr<Pass> createPass(StringRef name) const {
    auto it = factories_.find(name.str());
    if (it != factories_.end()) {
      return it->second();
    }
    return nullptr;
  }

  /// Check if a pass is registered.
  [[nodiscard]] bool hasPass(StringRef name) const {
    return factories_.find(name.str()) != factories_.end();
  }

  /// Get all registered pass names.
  [[nodiscard]] std::vector<StringRef> getRegisteredPasses() const {
    std::vector<StringRef> names;
    for (const auto& pair : factories_) {
      names.push_back(pair.first);
    }
    return names;
  }

  /// Get the global pass registry.
  static PassRegistry& getGlobalRegistry() {
    static PassRegistry registry;
    return registry;
  }

private:
  std::unordered_map<std::string, PassFactory> factories_;
};

//===----------------------------------------------------------------------===//
// PassRegistration - Helper for static pass registration
//===----------------------------------------------------------------------===//

/// PassRegistration - Helper class for registering passes.
template <typename PassT>
struct PassRegistration {
  PassRegistration() {
    PassRegistry::getGlobalRegistry().registerPass<PassT>();
  }
};

//===----------------------------------------------------------------------===//
// Pass Statistics
//===----------------------------------------------------------------------===//

/// PassStatistic - A single statistic for a pass.
struct PassStatistic {
  std::string name;
  std::string description;
  uint64_t value = 0;

  PassStatistic(std::string n, std::string desc)
      : name(std::move(n)), description(std::move(desc)) {}

  void increment(uint64_t delta = 1) { value += delta; }
  void decrement(uint64_t delta = 1) { value -= delta; }
  void set(uint64_t v) { value = v; }
};

//===----------------------------------------------------------------------===//
// Pass Execution Listener
//===----------------------------------------------------------------------===//

/// PassExecutionListener - Interface for listening to pass execution.
class PassExecutionListener {
public:
  virtual ~PassExecutionListener() = default;

  /// Called before a pass runs.
  virtual void passBeforeExecution(Pass* pass, Operation* op) {}

  /// Called after a pass runs.
  virtual void passAfterExecution(Pass* pass, Operation* op, bool success) {}

  /// Called when a pass fails.
  virtual void passFailed(Pass* pass, Operation* op, const std::string& error) {}
};

} // namespace mini_mlir

#endif // MINI_MLIR_PASS_PASS_H
