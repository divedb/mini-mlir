//===- TypeID.h - TypeID RTTI class -----------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines a small RTTI-free type identifier, modeled after MLIR's
// TypeID facility.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_TYPEID_H
#define MINI_MLIR_SUPPORT_TYPEID_H

#include "mini_mlir/Support/ADT/DenseMap.h"

#include <cstddef>
#include <functional>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// TypeID
//===----------------------------------------------------------------------===//

/// An efficient unique identifier for a C++ type.
///
/// This is intentionally much smaller than upstream MLIR's TypeID: each type is
/// identified by the address of a private static object. That gives stable
/// identity within a linked program without relying on C++ RTTI.
class TypeID {
public:
  TypeID() : storage_(nullptr) {}

  template <typename T>
  static TypeID get() {
    static const Storage storage;
    return TypeID(&storage);
  }

  [[nodiscard]] const void* getAsOpaquePointer() const { return storage_; }

  explicit operator bool() const { return storage_ != nullptr; }

  bool operator==(TypeID other) const { return storage_ == other.storage_; }
  bool operator!=(TypeID other) const { return !(*this == other); }
  bool operator<(TypeID other) const { return storage_ < other.storage_; }

private:
  struct alignas(8) Storage {};

  explicit TypeID(const Storage* storage) : storage_(storage) {}

  const Storage* storage_;
};

template <>
struct DenseMapInfo<TypeID> {
  static inline TypeID getEmptyKey() {
    return TypeID::get<EmptyKey>();
  }

  static inline TypeID getTombstoneKey() {
    return TypeID::get<TombstoneKey>();
  }

  static inline std::size_t getHashValue(TypeID value) {
    return std::hash<const void*>{}(value.getAsOpaquePointer());
  }

  static inline bool isEqual(TypeID lhs, TypeID rhs) {
    return lhs == rhs;
  }

private:
  struct EmptyKey;
  struct TombstoneKey;
};

} // namespace mini_mlir

#endif // MINI_MLIR_SUPPORT_TYPEID_H
