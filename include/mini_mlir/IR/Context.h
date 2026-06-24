//===- Context.h - MLIR Context -------------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the MLIRContext class, which manages the global state
// for the IR including type uniquing.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_IR_CONTEXT_H
#define MINI_MLIR_IR_CONTEXT_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/Support/ADT/ArrayRef.h"
#include "mini_mlir/Support/Memory/Allocator.h"
#include "mini_mlir/IR/Type.h"
#include "mini_mlir/IR/Attribute.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace mini_mlir {

class Type;
class Attribute;
class Dialect;

//===----------------------------------------------------------------------===//
// NamedAttribute - Forward declaration
//===----------------------------------------------------------------------===//

class NamedAttribute;

//===----------------------------------------------------------------------===//
// TypeStorageBase - Base class for type storage
//===----------------------------------------------------------------------===//

struct TypeStorageBase {
  TypeKind kind;

  explicit TypeStorageBase(TypeKind k) : kind(k) {}
  virtual ~TypeStorageBase() = default;
};

//===----------------------------------------------------------------------===//
// AttributeStorageBase - Base class for attribute storage
//===----------------------------------------------------------------------===//

struct AttributeStorageBase {
  AttributeKind kind;

  explicit AttributeStorageBase(AttributeKind k) : kind(k) {}
  virtual ~AttributeStorageBase() = default;
};

//===----------------------------------------------------------------------===//
// MLIRContext - Main context for MLIR
//===----------------------------------------------------------------------===//

class MLIRContext {
public:
  MLIRContext();
  ~MLIRContext();

  // Non-copyable, non-movable
  MLIRContext(const MLIRContext&) = delete;
  MLIRContext& operator=(const MLIRContext&) = delete;

  //===--------------------------------------------------------------------===//
  // Type Uniquing
  //===--------------------------------------------------------------------===//

  // Integer type storage
  TypeStorageBase* getIntegerTypeStorage(unsigned width, unsigned signedness);

  // Float type storage
  TypeStorageBase* getFloatTypeStorage(unsigned semantics);

  // Singleton type storage
  TypeStorageBase* getIndexTypeStorage();
  TypeStorageBase* getNoneTypeStorage();

  // Function type storage
  TypeStorageBase* getFunctionTypeStorage(ArrayRef<Type> inputs, ArrayRef<Type> results);

  // Tuple type storage
  TypeStorageBase* getTupleTypeStorage(ArrayRef<Type> elements);

  // Vector type storage
  TypeStorageBase* getVectorTypeStorage(ArrayRef<int64_t> shape, Type elementType);

  // Tensor type storage
  TypeStorageBase* getRankedTensorTypeStorage(ArrayRef<int64_t> shape, Type elementType);
  TypeStorageBase* getUnrankedTensorTypeStorage(Type elementType);

  // MemRef type storage
  TypeStorageBase* getMemRefTypeStorage(ArrayRef<int64_t> shape, Type elementType);

  TypeStorageBase* getLLVMPointerTypeStorage(Type elementType);

  //===--------------------------------------------------------------------===//
  // Attribute Uniquing
  //===--------------------------------------------------------------------===//

  // Integer attribute storage
  AttributeStorageBase* getIntegerAttrStorage(Type type, int64_t value);

  // Float attribute storage
  AttributeStorageBase* getFloatAttrStorage(Type type, double value);

  // Bool attribute storage (singleton for true/false)
  AttributeStorageBase* getBoolAttrStorage(bool value);

  // String attribute storage
  AttributeStorageBase* getStringAttrStorage(StringRef value);

  // Type attribute storage
  AttributeStorageBase* getTypeAttrStorage(Type value);

  // Array attribute storage
  AttributeStorageBase* getArrayAttrStorage(ArrayRef<Attribute> values);

  // Dictionary attribute storage
  AttributeStorageBase* getDictionaryAttrStorage(ArrayRef<NamedAttribute> values);

  // Symbol reference attribute storage
  AttributeStorageBase* getSymbolRefAttrStorage(StringRef symbol);

  //===--------------------------------------------------------------------===//
  // String Management
  //===--------------------------------------------------------------------===//

  StringRef copyString(StringRef str) {
    if (str.empty()) return StringRef();

    // TODO(gc): why need to lock here? We should be able to do this without locking since the allocator is thread-safe and we don't need to uniquing strings.
    // std::lock_guard<std::mutex> lock(mutex_);

    char* data = static_cast<char*>(allocator_.allocate(str.size() + 1, 1));
    std::memcpy(data, str.data(), str.size());
    data[str.size()] = '\0';
    return StringRef(data, str.size());
  }

  //===--------------------------------------------------------------------===//
  // Allocator Access
  //===--------------------------------------------------------------------===//

  BumpPtrAllocator& getAllocator() { return allocator_; }

  //===--------------------------------------------------------------------===//
  // Dialect Management
  //===--------------------------------------------------------------------===//

  /// Load a dialect by name. Returns nullptr if not registered.
  Dialect* loadDialect(StringRef name);

  /// Load a dialect by type.
  template <typename DialectT>
  DialectT* loadDialect() {
    return static_cast<DialectT*>(loadDialect(DialectT::getDialectNamespace()));
  }

  /// Get a loaded dialect by name. Returns nullptr if not loaded.
  [[nodiscard]] Dialect* getLoadedDialect(StringRef name) const;

  /// Get a loaded dialect by type. Returns nullptr if not loaded.
  template <typename DialectT>
  [[nodiscard]] DialectT* getLoadedDialect() const {
    return static_cast<DialectT*>(getLoadedDialect(DialectT::getDialectNamespace()));
  }

  /// Check if a dialect is loaded.
  [[nodiscard]] bool isDialectLoaded(StringRef name) const {
    return getLoadedDialect(name) != nullptr;
  }

  /// Get all loaded dialects.
  [[nodiscard]] std::vector<Dialect*> getLoadedDialects() const;

  /// Register a dialect factory.
  void registerDialect(StringRef name,
                       std::function<std::unique_ptr<Dialect>(MLIRContext*)> factory);

private:
  BumpPtrAllocator allocator_;

  // Singleton storages (types)
  TypeStorageBase* indexTypeStorage_ = nullptr;
  TypeStorageBase* noneTypeStorage_ = nullptr;

  // Singleton storages (attributes)
  AttributeStorageBase* trueAttrStorage_ = nullptr;
  AttributeStorageBase* falseAttrStorage_ = nullptr;

  // Type uniquing maps
  std::unordered_map<uint64_t, TypeStorageBase*> integerTypes_;
  std::unordered_map<unsigned, TypeStorageBase*> floatTypes_;
  std::unordered_map<uint64_t, TypeStorageBase*> functionTypes_;
  std::unordered_map<uint64_t, TypeStorageBase*> tupleTypes_;
  std::unordered_map<uint64_t, TypeStorageBase*> vectorTypes_;
  std::unordered_map<uint64_t, TypeStorageBase*> rankedTensorTypes_;
  std::unordered_map<const void*, TypeStorageBase*> unrankedTensorTypes_;
  std::unordered_map<uint64_t, TypeStorageBase*> memRefTypes_;
  std::unordered_map<const void*, TypeStorageBase*> llvmPointerTypes_;

  // Attribute uniquing maps
  std::unordered_map<uint64_t, AttributeStorageBase*> integerAttrs_;
  std::unordered_map<uint64_t, AttributeStorageBase*> floatAttrs_;
  std::unordered_map<std::string, AttributeStorageBase*> stringAttrs_;
  std::unordered_map<const void*, AttributeStorageBase*> typeAttrs_;
  std::unordered_map<uint64_t, AttributeStorageBase*> arrayAttrs_;
  std::unordered_map<uint64_t, AttributeStorageBase*> dictionaryAttrs_;
  std::unordered_map<std::string, AttributeStorageBase*> symbolRefAttrs_;

  // Dialect management
  std::unordered_map<std::string, std::unique_ptr<Dialect>> loadedDialects_;
  std::unordered_map<std::string, std::function<std::unique_ptr<Dialect>(MLIRContext*)>> dialectFactories_;

  std::mutex mutex_;
};

} // namespace mini_mlir

#endif // MINI_MLIR_IR_CONTEXT_H
