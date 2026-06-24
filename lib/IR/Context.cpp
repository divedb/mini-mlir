//===- Context.cpp - MLIR Context Implementation --------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Type.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/TypeStorage.h"
#include "mini_mlir/IR/Attribute.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/IR/AttributeStorage.h"
#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Dialect.h"

#include <cassert>
#include <cstddef>
#include <cstring>
#include <mutex>
#include <utility>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Helper Functions for Hashing
//===----------------------------------------------------------------------===//

static uint64_t hashTypes(ArrayRef<Type> types) {
  uint64_t h = 0;
  for (const auto& t : types) {
    h ^= reinterpret_cast<uintptr_t>(t.getAsOpaquePointer()) + 0x9e3779b9 + (h << 6) + (h >> 2);
  }
  return h;
}

static uint64_t hashShapeAndType(ArrayRef<int64_t> shape, Type elemType) {
  uint64_t h = reinterpret_cast<uintptr_t>(elemType.getAsOpaquePointer());
  for (int64_t dim : shape) {
    h ^= static_cast<uint64_t>(dim) + 0x9e3779b9 + (h << 6) + (h >> 2);
  }
  return h;
}

//===----------------------------------------------------------------------===//
// MLIRContext Implementation
//===----------------------------------------------------------------------===//

MLIRContext::MLIRContext() = default;

MLIRContext::~MLIRContext() = default;

//===----------------------------------------------------------------------===//
// Integer Type Uniquing
//===----------------------------------------------------------------------===//

TypeStorageBase* MLIRContext::getIntegerTypeStorage(unsigned width, unsigned signedness) {
  std::lock_guard<std::mutex> lock(mutex_);
  uint64_t key = (static_cast<uint64_t>(width) << 32) | signedness;
  auto it = integerTypes_.find(key);
  if (it != integerTypes_.end()) {
    return it->second;
  }

  void* raw = allocator_.allocate(sizeof(IntegerTypeStorage), alignof(IntegerTypeStorage));
  auto* storage = new (raw) IntegerTypeStorage(width, static_cast<IntegerType::SignednessSemantics>(signedness));
  integerTypes_[key] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Float Type Uniquing
//===----------------------------------------------------------------------===//

TypeStorageBase* MLIRContext::getFloatTypeStorage(unsigned semantics) {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = floatTypes_.find(semantics);
  if (it != floatTypes_.end()) {
    return it->second;
  }

  void* raw = allocator_.allocate(sizeof(FloatTypeStorage), alignof(FloatTypeStorage));
  auto* storage = new (raw) FloatTypeStorage(static_cast<FloatType::FloatSemantics>(semantics));
  floatTypes_[semantics] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Singleton Type Uniquing
//===----------------------------------------------------------------------===//

TypeStorageBase* MLIRContext::getIndexTypeStorage() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (indexTypeStorage_) {
    return indexTypeStorage_;
  }

  void* raw = allocator_.allocate(sizeof(TypeStorageBase), alignof(TypeStorageBase));
  indexTypeStorage_ = new (raw) TypeStorageBase(TypeKind::IndexType);
  return indexTypeStorage_;
}

TypeStorageBase* MLIRContext::getNoneTypeStorage() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (noneTypeStorage_) {
    return noneTypeStorage_;
  }

  void* raw = allocator_.allocate(sizeof(TypeStorageBase), alignof(TypeStorageBase));
  noneTypeStorage_ = new (raw) TypeStorageBase(TypeKind::NoneType);
  return noneTypeStorage_;
}

//===----------------------------------------------------------------------===//
// Function Type Uniquing
//===----------------------------------------------------------------------===//

TypeStorageBase* MLIRContext::getFunctionTypeStorage(ArrayRef<Type> inputs, ArrayRef<Type> results) {
  std::lock_guard<std::mutex> lock(mutex_);
  uint64_t h = hashTypes(inputs) ^ (hashTypes(results) << 1);

  auto it = functionTypes_.find(h);
  if (it != functionTypes_.end()) {
    return it->second;
  }

  // Allocate storage with types inline
  size_t size = sizeof(FunctionTypeStorage) +
                (inputs.size() + results.size()) * sizeof(Type);
  void* raw = allocator_.allocate(size, alignof(FunctionTypeStorage));
  auto* storage = new (raw) FunctionTypeStorage(inputs, results);
  functionTypes_[h] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Tuple Type Uniquing
//===----------------------------------------------------------------------===//

TypeStorageBase* MLIRContext::getTupleTypeStorage(ArrayRef<Type> elements) {
  std::lock_guard<std::mutex> lock(mutex_);
  uint64_t h = hashTypes(elements);

  auto it = tupleTypes_.find(h);
  if (it != tupleTypes_.end()) {
    return it->second;
  }

  size_t size = sizeof(TupleTypeStorage) + elements.size() * sizeof(Type);
  void* raw = allocator_.allocate(size, alignof(TupleTypeStorage));
  auto* storage = new (raw) TupleTypeStorage(elements);
  tupleTypes_[h] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Vector Type Uniquing
//===----------------------------------------------------------------------===//

TypeStorageBase* MLIRContext::getVectorTypeStorage(ArrayRef<int64_t> shape, Type elementType) {
  std::lock_guard<std::mutex> lock(mutex_);
  uint64_t h = hashShapeAndType(shape, elementType);

  auto it = vectorTypes_.find(h);
  if (it != vectorTypes_.end()) {
    return it->second;
  }

  size_t size = sizeof(VectorTypeStorage) + shape.size() * sizeof(int64_t);
  void* raw = allocator_.allocate(size, alignof(VectorTypeStorage));
  auto* storage = new (raw) VectorTypeStorage(shape, elementType);
  vectorTypes_[h] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Ranked Tensor Type Uniquing
//===----------------------------------------------------------------------===//

TypeStorageBase* MLIRContext::getRankedTensorTypeStorage(ArrayRef<int64_t> shape, Type elementType) {
  std::lock_guard<std::mutex> lock(mutex_);
  uint64_t h = hashShapeAndType(shape, elementType);

  auto it = rankedTensorTypes_.find(h);
  if (it != rankedTensorTypes_.end()) {
    return it->second;
  }

  size_t size = sizeof(RankedTensorTypeStorage) + shape.size() * sizeof(int64_t);
  void* raw = allocator_.allocate(size, alignof(RankedTensorTypeStorage));
  auto* storage = new (raw) RankedTensorTypeStorage(shape, elementType);
  rankedTensorTypes_[h] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Unranked Tensor Type Uniquing
//===----------------------------------------------------------------------===//

TypeStorageBase* MLIRContext::getUnrankedTensorTypeStorage(Type elementType) {
  std::lock_guard<std::mutex> lock(mutex_);
  const void* key = elementType.getAsOpaquePointer();

  auto it = unrankedTensorTypes_.find(key);
  if (it != unrankedTensorTypes_.end()) {
    return it->second;
  }

  void* raw = allocator_.allocate(sizeof(UnrankedTensorTypeStorage),
                                   alignof(UnrankedTensorTypeStorage));
  auto* storage = new (raw) UnrankedTensorTypeStorage(elementType);
  unrankedTensorTypes_[key] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// MemRef Type Uniquing
//===----------------------------------------------------------------------===//

TypeStorageBase* MLIRContext::getMemRefTypeStorage(ArrayRef<int64_t> shape, Type elementType) {
  std::lock_guard<std::mutex> lock(mutex_);
  uint64_t h = hashShapeAndType(shape, elementType);

  auto it = memRefTypes_.find(h);
  if (it != memRefTypes_.end()) {
    return it->second;
  }

  size_t size = sizeof(MemRefTypeStorage) + shape.size() * sizeof(int64_t);
  void* raw = allocator_.allocate(size, alignof(MemRefTypeStorage));
  auto* storage = new (raw) MemRefTypeStorage(shape, elementType);
  memRefTypes_[h] = storage;
  return storage;
}

TypeStorageBase* MLIRContext::getLLVMPointerTypeStorage(Type elementType) {
  std::lock_guard<std::mutex> lock(mutex_);
  const void* key = elementType.isValid()
                        ? elementType.getAsOpaquePointer()
                        : reinterpret_cast<const void*>(static_cast<uintptr_t>(1));

  auto it = llvmPointerTypes_.find(key);
  if (it != llvmPointerTypes_.end()) {
    return it->second;
  }

  void* raw = allocator_.allocate(sizeof(LLVMPointerTypeStorage),
                                   alignof(LLVMPointerTypeStorage));
  auto* storage = new (raw) LLVMPointerTypeStorage(elementType);
  llvmPointerTypes_[key] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Helper Functions for Attribute Hashing
//===----------------------------------------------------------------------===//

static uint64_t hashAttributes(ArrayRef<Attribute> attrs) {
  uint64_t h = 0;
  for (const auto& a : attrs) {
    h ^= reinterpret_cast<uintptr_t>(a.getAsOpaquePointer()) + 0x9e3779b9 + (h << 6) + (h >> 2);
  }
  return h;
}

static uint64_t hashNamedAttributes(ArrayRef<NamedAttribute> attrs) {
  uint64_t h = 0;
  for (const auto& a : attrs) {
    h ^= std::hash<std::string>{}(std::string(a.getName())) + 0x9e3779b9 + (h << 6) + (h >> 2);
    h ^= reinterpret_cast<uintptr_t>(a.getValue().getAsOpaquePointer()) + 0x9e3779b9 + (h << 6) + (h >> 2);
  }
  return h;
}

//===----------------------------------------------------------------------===//
// Integer Attribute Uniquing
//===----------------------------------------------------------------------===//

AttributeStorageBase* MLIRContext::getIntegerAttrStorage(Type type, int64_t value) {
  std::lock_guard<std::mutex> lock(mutex_);
  uint64_t key = reinterpret_cast<uintptr_t>(type.getAsOpaquePointer()) ^
                 (static_cast<uint64_t>(value) * 0x9e3779b9);

  auto it = integerAttrs_.find(key);
  if (it != integerAttrs_.end()) {
    return it->second;
  }

  void* raw = allocator_.allocate(sizeof(IntegerAttrStorage), alignof(IntegerAttrStorage));
  auto* storage = new (raw) IntegerAttrStorage(type, value);
  integerAttrs_[key] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Float Attribute Uniquing
//===----------------------------------------------------------------------===//

AttributeStorageBase* MLIRContext::getFloatAttrStorage(Type type, double value) {
  std::lock_guard<std::mutex> lock(mutex_);
  uint64_t key = reinterpret_cast<uintptr_t>(type.getAsOpaquePointer()) ^
                 (std::hash<double>{}(value) * 0x9e3779b9);

  auto it = floatAttrs_.find(key);
  if (it != floatAttrs_.end()) {
    return it->second;
  }

  void* raw = allocator_.allocate(sizeof(FloatAttrStorage), alignof(FloatAttrStorage));
  auto* storage = new (raw) FloatAttrStorage(type, value);
  floatAttrs_[key] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Bool Attribute Uniquing
//===----------------------------------------------------------------------===//

AttributeStorageBase* MLIRContext::getBoolAttrStorage(bool value) {
  std::lock_guard<std::mutex> lock(mutex_);
  AttributeStorageBase*& storage = value ? trueAttrStorage_ : falseAttrStorage_;
  if (storage) {
    return storage;
  }

  void* raw = allocator_.allocate(sizeof(BoolAttrStorage), alignof(BoolAttrStorage));
  storage = new (raw) BoolAttrStorage(value);
  return storage;
}

//===----------------------------------------------------------------------===//
// String Attribute Uniquing
//===----------------------------------------------------------------------===//

AttributeStorageBase* MLIRContext::getStringAttrStorage(StringRef value) {
  std::lock_guard<std::mutex> lock(mutex_);
  std::string key(value);

  auto it = stringAttrs_.find(key);
  if (it != stringAttrs_.end()) {
    return it->second;
  }

  size_t size = sizeof(StringAttrStorage) + value.size() + 1;
  void* raw = allocator_.allocate(size, alignof(StringAttrStorage));
  auto* storage = new (raw) StringAttrStorage(value);
  stringAttrs_[key] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Type Attribute Uniquing
//===----------------------------------------------------------------------===//

AttributeStorageBase* MLIRContext::getTypeAttrStorage(Type value) {
  std::lock_guard<std::mutex> lock(mutex_);
  const void* key = value.getAsOpaquePointer();

  auto it = typeAttrs_.find(key);
  if (it != typeAttrs_.end()) {
    return it->second;
  }

  void* raw = allocator_.allocate(sizeof(TypeAttrStorage), alignof(TypeAttrStorage));
  auto* storage = new (raw) TypeAttrStorage(value);
  typeAttrs_[key] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Array Attribute Uniquing
//===----------------------------------------------------------------------===//

AttributeStorageBase* MLIRContext::getArrayAttrStorage(ArrayRef<Attribute> values) {
  std::lock_guard<std::mutex> lock(mutex_);
  uint64_t h = hashAttributes(values);

  auto it = arrayAttrs_.find(h);
  if (it != arrayAttrs_.end()) {
    return it->second;
  }

  size_t size = sizeof(ArrayAttrStorage) + values.size() * sizeof(Attribute);
  void* raw = allocator_.allocate(size, alignof(ArrayAttrStorage));
  auto* storage = new (raw) ArrayAttrStorage(values);
  arrayAttrs_[h] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Dictionary Attribute Uniquing
//===----------------------------------------------------------------------===//

AttributeStorageBase* MLIRContext::getDictionaryAttrStorage(ArrayRef<NamedAttribute> values) {
  std::lock_guard<std::mutex> lock(mutex_);
  uint64_t h = hashNamedAttributes(values);

  auto it = dictionaryAttrs_.find(h);
  if (it != dictionaryAttrs_.end()) {
    return it->second;
  }

  size_t size = sizeof(DictionaryAttrStorage) + values.size() * sizeof(NamedAttribute);
  void* raw = allocator_.allocate(size, alignof(DictionaryAttrStorage));
  auto* storage = new (raw) DictionaryAttrStorage(values);
  dictionaryAttrs_[h] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Symbol Reference Attribute Uniquing
//===----------------------------------------------------------------------===//

AttributeStorageBase* MLIRContext::getSymbolRefAttrStorage(StringRef symbol) {
  std::lock_guard<std::mutex> lock(mutex_);
  std::string key(symbol);

  auto it = symbolRefAttrs_.find(key);
  if (it != symbolRefAttrs_.end()) {
    return it->second;
  }

  size_t size = sizeof(SymbolRefAttrStorage) + symbol.size() + 1;
  void* raw = allocator_.allocate(size, alignof(SymbolRefAttrStorage));
  auto* storage = new (raw) SymbolRefAttrStorage(symbol);
  symbolRefAttrs_[key] = storage;
  return storage;
}

//===----------------------------------------------------------------------===//
// Dialect Management
//===----------------------------------------------------------------------===//

Dialect* MLIRContext::loadDialect(StringRef name) {
  std::lock_guard<std::mutex> lock(mutex_);

  // Check if already loaded
  auto it = loadedDialects_.find(std::string(name));
  if (it != loadedDialects_.end()) {
    return it->second.get();
  }

  // Find factory
  auto factoryIt = dialectFactories_.find(std::string(name));
  if (factoryIt == dialectFactories_.end()) {
    return nullptr;
  }

  // Create and load dialect
  auto dialect = factoryIt->second(this);
  Dialect* result = dialect.get();
  loadedDialects_[std::string(name)] = std::move(dialect);

  // Initialize the dialect
  result->initialize();

  return result;
}

Dialect* MLIRContext::getLoadedDialect(StringRef name) const {
  auto it = loadedDialects_.find(std::string(name));
  return it != loadedDialects_.end() ? it->second.get() : nullptr;
}

std::vector<Dialect*> MLIRContext::getLoadedDialects() const {
  std::vector<Dialect*> result;
  for (const auto& pair : loadedDialects_) {
    result.push_back(pair.second.get());
  }
  return result;
}

void MLIRContext::registerDialect(
    StringRef name,
    std::function<std::unique_ptr<Dialect>(MLIRContext*)> factory) {
  std::lock_guard<std::mutex> lock(mutex_);
  dialectFactories_[std::string(name)] = std::move(factory);
}

} // namespace mini_mlir
