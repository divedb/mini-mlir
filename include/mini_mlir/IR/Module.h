//===- Module.h - Module ---------------------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Module class, which represents a top-level module.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_MODULE_H
#define MINI_MLIR_IR_MODULE_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Attribute.h"
#include "mini_mlir/IR/Type.h"

#include <memory>
#include <string>
#include <unordered_map>

namespace mini_mlir {

class MLIRContext;
class Operation;
class Block;

//===----------------------------------------------------------------------===//
// Module - Top-level container for IR
//===----------------------------------------------------------------------===//

/// Module - Represents a top-level module in the IR.
/// A Module contains:
/// - A single region with blocks
/// - A reference to the MLIRContext
///
/// The module is the top-level container for all IR.
class Module {
public:
  /// Create a new module.
  explicit Module(MLIRContext* ctx);

  /// Destroy the module.
  ~Module();

  // Non-copyable
  Module(const Module&) = delete;
  Module& operator=(const Module&) = delete;

  // Movable
  Module(Module&&) = default;
  Module& operator=(Module&&) = default;

  /// Get the MLIR context.
  [[nodiscard]] MLIRContext* getContext() const { return context_; }

  /// Get the module's region.
  [[nodiscard]] Region& getBody() { return moduleOp_->getRegion(0); }
  [[nodiscard]] const Region& getBody() const { return moduleOp_->getRegion(0); }

  /// Get the module's entry block (creates one if needed).
  [[nodiscard]] Block* getEntryBlock();

  /// Get the module operation (if any).
  [[nodiscard]] Operation* getOperation() const { return moduleOp_; }

  /// Push an operation to the module.
  void push_back(Operation* op);

  /// Print the module.
  void print(raw_ostream& os) const;
  void dump() const;

  /// Attribute aliases (for printer round-trip).
  void setAttributeAliases(const std::unordered_map<std::string, Attribute>& aliases) {
    attributeAliases_ = aliases;
  }
  [[nodiscard]] const std::unordered_map<std::string, Attribute>& getAttributeAliases() const {
    return attributeAliases_;
  }

  /// Type aliases (for printer round-trip).
  void setTypeAliases(const std::unordered_map<std::string, Type>& aliases) {
    typeAliases_ = aliases;
  }
  [[nodiscard]] const std::unordered_map<std::string, Type>& getTypeAliases() const {
    return typeAliases_;
  }

private:
  MLIRContext* context_;
  Operation* moduleOp_ = nullptr;
  std::unordered_map<std::string, Attribute> attributeAliases_;
  std::unordered_map<std::string, Type> typeAliases_;
};

//===----------------------------------------------------------------------===//
// ModuleOp - The module operation
//===----------------------------------------------------------------------===//

/// ModuleOp - A convenience class for working with module operations.
class ModuleOp {
public:
  explicit ModuleOp(Operation* op) : op_(op) {}

  [[nodiscard]] Operation* getOperation() const { return op_; }

  /// Get the module's region.
  [[nodiscard]] Region& getBody();

  /// Get the context.
  [[nodiscard]] MLIRContext* getContext() const;

  /// Print the module.
  void print(raw_ostream& os) const;

  static StringRef getOperationName() {
    return "builtin.module";
  }

private:
  Operation* op_;
};

} // namespace mini_mlir

#endif // MINI_MLIR_IR_MODULE_H
