//===- Dialect.h - Dialect ------------------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Dialect class, which represents a dialect in the IR.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_DIALECT_H
#define MINI_MLIR_IR_DIALECT_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/Support/ADT/ArrayRef.h"
#include "mini_mlir/Support/TypeID.h"
#include "mini_mlir/IR/Type.h"
#include "mini_mlir/IR/Attribute.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/IR/Value.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace mini_mlir {

class MLIRContext;
class Operation;

//===----------------------------------------------------------------------===//
// Dialect - Base class for all dialects
//===----------------------------------------------------------------------===//

/// Dialect - Represents a dialect in the IR.
/// A dialect is a namespace for operations, types, and attributes.
/// Examples: "builtin", "arith", "scf", "func"
class Dialect {
public:
  virtual ~Dialect() = default;

  /// Get the dialect namespace (e.g., "arith").
  [[nodiscard]] StringRef getNamespace() const { return namespace_; }

  /// Get the MLIR context.
  [[nodiscard]] MLIRContext* getContext() const { return context_; }

  /// Return a unique identifier for the concrete dialect type.
  [[nodiscard]] TypeID getTypeID() const { return typeID_; }

  /// Parse an operation in this dialect.
  /// Returns nullptr if the operation is not recognized.
  virtual Operation* parseOperation(StringRef name,
                                    ArrayRef<Value> operands,
                                    ArrayRef<Type> resultTypes,
                                    ArrayRef<NamedAttribute> attributes) {
    return nullptr;
  }

  /// Check if this dialect allows unknown operations.
  [[nodiscard]] virtual bool allowsUnknownOperations() const { return false; }

  /// Check if this dialect allows unknown types.
  [[nodiscard]] virtual bool allowsUnknownTypes() const { return false; }

  /// Print an operation in this dialect.
  virtual void printOperation(Operation* op, raw_ostream& os) const {}

  /// Verify an operation in this dialect.
  virtual bool verifyOperation(Operation* op) const { return true; }

  /// Called when the dialect is loaded into a context.
  virtual void initialize() {}

protected:
  explicit Dialect(StringRef namespace_, MLIRContext* context,
                   TypeID typeID = TypeID::get<Dialect>());

  StringRef namespace_;
  TypeID typeID_;
  MLIRContext* context_;

  friend class MLIRContext;
};

//===----------------------------------------------------------------------===//
// DialectRegistry - Registry for dialects
//===----------------------------------------------------------------------===//

/// DialectRegistry - Manages registration of dialects.
class DialectRegistry {
public:
  using DialectFactory = std::function<std::unique_ptr<Dialect>(MLIRContext*)>;

  DialectRegistry() = default;

  /// Register a dialect with a factory function.
  void addDialect(StringRef name, DialectFactory factory) {
    addDialect(TypeID::get<void>(), name, std::move(factory));
  }

  /// Register a dialect with a type ID and factory function.
  void addDialect(TypeID typeID, StringRef name, DialectFactory factory) {
    auto key = std::string(name);
    auto it = factories_.find(key);
    assert((it == factories_.end() || it->second.first == typeID) &&
           "trying to register different dialects for the same namespace");
    factories_[std::move(key)] = {typeID, std::move(factory)};
  }

  /// Register a dialect type.
  template <typename DialectT>
  void addDialect() {
    addDialect(TypeID::get<DialectT>(), DialectT::getDialectNamespace(),
               [](MLIRContext* ctx) -> std::unique_ptr<Dialect> {
                 return std::make_unique<DialectT>(ctx);
               });
  }

  /// Check if a dialect is registered.
  [[nodiscard]] bool hasDialect(StringRef name) const {
    return factories_.find(std::string(name)) != factories_.end();
  }

  /// Create a dialect instance.
  std::unique_ptr<Dialect> createDialect(StringRef name, MLIRContext* ctx) const {
    auto it = factories_.find(std::string(name));
    if (it != factories_.end()) {
      return it->second.second(ctx);
    }
    return nullptr;
  }

  /// Get the registered type ID for a dialect namespace.
  [[nodiscard]] TypeID getDialectTypeID(StringRef name) const {
    auto it = factories_.find(std::string(name));
    return it != factories_.end() ? it->second.first : TypeID();
  }

  /// Get all registered dialect names.
  [[nodiscard]] std::vector<StringRef> getRegisteredDialects() const {
    std::vector<StringRef> names;
    for (const auto& pair : factories_) {
      names.push_back(pair.first);
    }
    return names;
  }

private:
  std::unordered_map<std::string, std::pair<TypeID, DialectFactory>> factories_;
};

//===----------------------------------------------------------------------===//
// OperationDefinition - Describes an operation
//===----------------------------------------------------------------------===//

/// OperationDefinition - Describes the definition of an operation.
struct OperationDefinition {
  StringRef name;                    // Full operation name (e.g., "arith.addi")
  StringRef summary;                 // Brief description
  StringRef description;             // Detailed description
  std::vector<Type> operandTypes;    // Expected operand types
  std::vector<Type> resultTypes;     // Expected result types
  std::vector<StringRef> attributes; // Required attribute names

  OperationDefinition(StringRef name, StringRef summary, StringRef description)
      : name(name), summary(summary), description(description) {}
};

//===----------------------------------------------------------------------===//
// DialectRegistration - Helper for static dialect registration
//===----------------------------------------------------------------------===//

/// DialectRegistration - Helper class for registering dialects.
template <typename DialectT>
struct DialectRegistration {
  DialectRegistration() {
    // Registration happens through the registry
  }

  /// Get the dialect namespace.
  static StringRef getNamespace() {
    return DialectT::getDialectNamespace();
  }
};

} // namespace mini_mlir

#endif // MINI_MLIR_IR_DIALECT_H
