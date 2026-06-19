//===- Allocator.h - Memory Allocators --------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines memory allocators used throughout the project.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_MEMORY_ALLOCATOR_H
#define MINI_MLIR_SUPPORT_MEMORY_ALLOCATOR_H

#include "../Platform.h"
#include "../ADT/SmallVector.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// BumpPtrAllocator - Fast linear allocator
//===----------------------------------------------------------------------===//

/// BumpPtrAllocator - A fast allocator that allocates memory in slabs and
/// never frees individual allocations. All memory is freed when the allocator
/// is destroyed.
///
/// This is ideal for IR nodes and other long-lived structures that have the
/// same lifetime.
class BumpPtrAllocator {
public:
  /// Default slab size (4KB)
  static constexpr std::size_t kDefaultSlabSize = 4096;
  /// Minimum alignment (8 bytes)
  static constexpr std::size_t kMinAlign = 8;

private:
  /// Slab - A chunk of memory
  struct Slab {
    Slab* next;
    std::size_t size;
    char data[1];  // Flexible array member
  };

  Slab* curSlab_;        // Current slab being used
  char* curPtr_;         // Current pointer in the slab
  char* end_;            // End of the current slab
  std::size_t slabSize_; // Size of each slab
  std::size_t numBytesAllocated_; // Total bytes allocated
  std::size_t numSlabs_;  // Number of slabs allocated

public:
  explicit BumpPtrAllocator(std::size_t slabSize = kDefaultSlabSize)
      : curSlab_(nullptr), curPtr_(nullptr), end_(nullptr),
        slabSize_(slabSize), numBytesAllocated_(0), numSlabs_(0) {}

  BumpPtrAllocator(const BumpPtrAllocator&) = delete;
  BumpPtrAllocator& operator=(const BumpPtrAllocator&) = delete;

  BumpPtrAllocator(BumpPtrAllocator&& other) noexcept
      : curSlab_(other.curSlab_), curPtr_(other.curPtr_), end_(other.end_),
        slabSize_(other.slabSize_), numBytesAllocated_(other.numBytesAllocated_),
        numSlabs_(other.numSlabs_) {
    other.curSlab_ = nullptr;
    other.curPtr_ = nullptr;
    other.end_ = nullptr;
    other.numBytesAllocated_ = 0;
    other.numSlabs_ = 0;
  }

  BumpPtrAllocator& operator=(BumpPtrAllocator&& other) noexcept {
    if (this != &other) {
      destroy();
      curSlab_ = other.curSlab_;
      curPtr_ = other.curPtr_;
      end_ = other.end_;
      slabSize_ = other.slabSize_;
      numBytesAllocated_ = other.numBytesAllocated_;
      numSlabs_ = other.numSlabs_;
      other.curSlab_ = nullptr;
      other.curPtr_ = nullptr;
      other.end_ = nullptr;
      other.numBytesAllocated_ = 0;
      other.numSlabs_ = 0;
    }
    return *this;
  }

  ~BumpPtrAllocator() { destroy(); }

  /// Allocate memory of the given size and alignment.
  [[nodiscard]] void* allocate(std::size_t size, std::size_t align = kMinAlign) {
    if (size == 0) return nullptr;

    // Align the size
    size = alignTo(size, align);
    numBytesAllocated_ += size;

    // Check if we have enough space in the current slab
    char* alignedPtr = alignPtr(curPtr_, align);
    if (alignedPtr + size <= end_) {
      curPtr_ = alignedPtr + size;
      return alignedPtr;
    }

    // Need a new slab
    return allocateFromNewSlab(size, align);
  }

  /// Allocate and construct an object of type T.
  template <typename T, typename... Args>
  [[nodiscard]] T* allocate(Args&&... args) {
    void* mem = allocate(sizeof(T), alignof(T));
    return ::new (mem) T(std::forward<Args>(args)...);
  }

  /// Allocate an array of objects of type T.
  template <typename T>
  [[nodiscard]] T* allocateArray(std::size_t count) {
    if (count == 0) return nullptr;
    void* mem = allocate(sizeof(T) * count, alignof(T));
    return static_cast<T*>(mem);
  }

  /// Allocate and construct an array of objects of type T.
  template <typename T>
  [[nodiscard]] T* allocateArrayConstruct(std::size_t count) {
    if (count == 0) return nullptr;
    T* arr = allocateArray<T>(count);
    for (std::size_t i = 0; i < count; ++i) {
      ::new (arr + i) T();
    }
    return arr;
  }

  /// Get the total number of bytes allocated.
  [[nodiscard]] std::size_t getBytesAllocated() const { return numBytesAllocated_; }

  /// Get the total number of slabs allocated.
  [[nodiscard]] std::size_t getNumSlabs() const { return numSlabs_; }

  /// Reset the allocator, freeing all memory except the first slab.
  void reset() {
    if (!curSlab_) return;

    // Keep the first slab, free the rest
    Slab* slab = curSlab_->next;
    while (slab) {
      Slab* next = slab->next;
      std::free(slab);
      slab = next;
    }

    curSlab_->next = nullptr;
    curPtr_ = curSlab_->data;
    end_ = curSlab_->data + curSlab_->size;
    numBytesAllocated_ = 0;
    numSlabs_ = 1;
  }

private:
  void destroy() {
    Slab* slab = curSlab_;
    while (slab) {
      Slab* next = slab->next;
      std::free(slab);
      slab = next;
    }
    curSlab_ = nullptr;
    curPtr_ = nullptr;
    end_ = nullptr;
    numBytesAllocated_ = 0;
    numSlabs_ = 0;
  }

  [[nodiscard]] void* allocateFromNewSlab(std::size_t size, std::size_t align) {
    // Allocate a new slab that's large enough
    std::size_t newSlabSize = std::max(slabSize_, size + align + sizeof(Slab));

    // Allocate the slab
    void* mem = std::malloc(newSlabSize);
    if (!mem) {
      throw std::bad_alloc();
    }

    // Initialize the slab
    Slab* newSlab = static_cast<Slab*>(mem);
    newSlab->size = newSlabSize - sizeof(Slab) + 1;
    newSlab->next = curSlab_;
    curSlab_ = newSlab;
    ++numSlabs_;

    // Set up pointers
    curPtr_ = newSlab->data;
    end_ = newSlab->data + newSlab->size;

    // Allocate from the new slab
    char* alignedPtr = alignPtr(curPtr_, align);
    curPtr_ = alignedPtr + size;
    return alignedPtr;
  }

  static constexpr std::size_t alignTo(std::size_t size, std::size_t align) {
    return (size + align - 1) & ~(align - 1);
  }

  static char* alignPtr(char* ptr, std::size_t align) {
    return reinterpret_cast<char*>(
        (reinterpret_cast<std::uintptr_t>(ptr) + align - 1) & ~(align - 1));
  }
};

//===----------------------------------------------------------------------===//
// SpecificBumpPtrAllocator - Type-specific bump allocator
//===----------------------------------------------------------------------===//

/// SpecificBumpPtrAllocator - A type-specific bump allocator that calls
/// destructors on allocated objects.
template <typename T>
class SpecificBumpPtrAllocator {
  BumpPtrAllocator allocator_;
  std::vector<T*> allocated_;

public:
  SpecificBumpPtrAllocator() = default;
  SpecificBumpPtrAllocator(const SpecificBumpPtrAllocator&) = delete;
  SpecificBumpPtrAllocator& operator=(const SpecificBumpPtrAllocator&) = delete;

  ~SpecificBumpPtrAllocator() {
    // Call destructors on all allocated objects
    for (T* ptr : allocated_) {
      ptr->~T();
    }
  }

  /// Allocate and construct an object of type T.
  template <typename... Args>
  [[nodiscard]] T* allocate(Args&&... args) {
    void* mem = allocator_.allocate(sizeof(T), alignof(T));
    T* obj = ::new (mem) T(std::forward<Args>(args)...);
    allocated_.push_back(obj);
    return obj;
  }

  /// Get the underlying allocator.
  BumpPtrAllocator& getAllocator() { return allocator_; }
  const BumpPtrAllocator& getAllocator() const { return allocator_; }
};

//===----------------------------------------------------------------------===//
// IntrusiveRefCntPtr - Intrusive reference counting pointer
//===----------------------------------------------------------------------===//

/// RefCountedBase - Base class for reference-counted objects.
template <typename Derived>
class RefCountedBase {
  mutable unsigned refCount_ = 0;

public:
  RefCountedBase() = default;
  RefCountedBase(const RefCountedBase&) : refCount_(0) {}
  RefCountedBase& operator=(const RefCountedBase&) { return *this; }

  void retain() const { ++refCount_; }
  void release() const {
    if (--refCount_ == 0) {
      delete static_cast<const Derived*>(this);
    }
  }

  [[nodiscard]] unsigned getRefCount() const { return refCount_; }
};

/// IntrusiveRefCntPtr - A smart pointer for reference-counted objects.
template <typename T>
class IntrusiveRefCntPtr {
  T* ptr_;

public:
  using element_type = T;

  IntrusiveRefCntPtr() : ptr_(nullptr) {}
  IntrusiveRefCntPtr(std::nullptr_t) : ptr_(nullptr) {}

  explicit IntrusiveRefCntPtr(T* ptr) : ptr_(ptr) {
    if (ptr_) ptr_->retain();
  }

  IntrusiveRefCntPtr(const IntrusiveRefCntPtr& other) : ptr_(other.ptr_) {
    if (ptr_) ptr_->retain();
  }

  IntrusiveRefCntPtr(IntrusiveRefCntPtr&& other) noexcept : ptr_(other.ptr_) {
    other.ptr_ = nullptr;
  }

  template <typename U>
    requires std::convertible_to<U*, T*>
  IntrusiveRefCntPtr(const IntrusiveRefCntPtr<U>& other) : ptr_(other.get()) {
    if (ptr_) ptr_->retain();
  }

  template <typename U>
    requires std::convertible_to<U*, T*>
  IntrusiveRefCntPtr(IntrusiveRefCntPtr<U>&& other) : ptr_(other.get()) {
    other.release();
  }

  ~IntrusiveRefCntPtr() {
    if (ptr_) ptr_->release();
  }

  IntrusiveRefCntPtr& operator=(const IntrusiveRefCntPtr& other) {
    if (this != &other) {
      if (ptr_) ptr_->release();
      ptr_ = other.ptr_;
      if (ptr_) ptr_->retain();
    }
    return *this;
  }

  IntrusiveRefCntPtr& operator=(IntrusiveRefCntPtr&& other) noexcept {
    if (this != &other) {
      if (ptr_) ptr_->release();
      ptr_ = other.ptr_;
      other.ptr_ = nullptr;
    }
    return *this;
  }

  IntrusiveRefCntPtr& operator=(std::nullptr_t) {
    reset();
    return *this;
  }

  void reset() {
    if (ptr_) {
      ptr_->release();
      ptr_ = nullptr;
    }
  }

  void reset(T* ptr) {
    if (ptr != ptr_) {
      if (ptr_) ptr_->release();
      ptr_ = ptr;
      if (ptr_) ptr_->retain();
    }
  }

  [[nodiscard]] T* get() const { return ptr_; }
  [[nodiscard]] T* operator->() const { return ptr_; }
  [[nodiscard]] T& operator*() const { return *ptr_; }

  [[nodiscard]] explicit operator bool() const { return ptr_ != nullptr; }

  void swap(IntrusiveRefCntPtr& other) noexcept {
    T* tmp = ptr_;
    ptr_ = other.ptr_;
    other.ptr_ = tmp;
  }

private:
  void release() { ptr_ = nullptr; }
};

template <typename T>
bool operator==(const IntrusiveRefCntPtr<T>& lhs, const IntrusiveRefCntPtr<T>& rhs) {
  return lhs.get() == rhs.get();
}

template <typename T>
bool operator==(const IntrusiveRefCntPtr<T>& lhs, std::nullptr_t) {
  return lhs.get() == nullptr;
}

template <typename T>
bool operator==(std::nullptr_t, const IntrusiveRefCntPtr<T>& rhs) {
  return nullptr == rhs.get();
}

//===----------------------------------------------------------------------===//
// PointerIntPair - Pack a pointer and a small integer into one word
//===----------------------------------------------------------------------===//

/// PointerIntPair - A pair of a pointer and a small integer that are stored
/// in the same word. The integer can have between 1 and 15 bits.
template <typename PointerT, unsigned IntBits, typename IntT = unsigned>
class PointerIntPair {
  using IntPtr = std::uintptr_t;
  static constexpr IntPtr kPointerMask = ~(static_cast<IntPtr>(~0) << IntBits);
  static constexpr IntPtr kIntShift = 0;

  IntPtr value_;

  static_assert(IntBits > 0 && IntBits < 16, "IntBits must be between 1 and 15");
  static_assert(alignof(PointerT) >= (1 << IntBits),
                "Pointer type does not support required alignment");

public:
  PointerIntPair() : value_(0) {}

  PointerIntPair(PointerT* ptr, IntT intValue = 0)
      : value_(reinterpret_cast<IntPtr>(ptr) |
               (static_cast<IntPtr>(intValue) & kPointerMask)) {}

  [[nodiscard]] PointerT* getPointer() const {
    return reinterpret_cast<PointerT*>(value_ & ~kPointerMask);
  }

  [[nodiscard]] IntT getInt() const {
    return static_cast<IntT>(value_ & kPointerMask);
  }

  void setPointer(PointerT* ptr) {
    value_ = reinterpret_cast<IntPtr>(ptr) | (value_ & kPointerMask);
  }

  void setInt(IntT intValue) {
    value_ = (value_ & ~kPointerMask) | (static_cast<IntPtr>(intValue) & kPointerMask);
  }

  void setPointerAndInt(PointerT* ptr, IntT intValue) {
    value_ = reinterpret_cast<IntPtr>(ptr) |
             (static_cast<IntPtr>(intValue) & kPointerMask);
  }

  [[nodiscard]] bool operator==(const PointerIntPair& other) const {
    return value_ == other.value_;
  }

  [[nodiscard]] bool operator!=(const PointerIntPair& other) const {
    return value_ != other.value_;
  }
};

//===----------------------------------------------------------------------===//
// PointerUnion - A tagged union of pointer types
//===----------------------------------------------------------------------===//

namespace detail {

template <typename... Ts>
struct PointerUnionMembers;

template <typename T>
struct PointerUnionMembers<T> {
  using Type = T;
  static constexpr int NumTypes = 1;
};

template <typename T, typename... Ts>
struct PointerUnionMembers<T, Ts...> {
  using FirstType = T;
  using Rest = PointerUnionMembers<Ts...>;
  static constexpr int NumTypes = 1 + Rest::NumTypes;
};

} // namespace detail

/// PointerUnion - A tagged union of two or more pointer types.
template <typename... PTs>
class PointerUnion {
  static constexpr int NumTypes = detail::PointerUnionMembers<PTs...>::NumTypes;
  static_assert(NumTypes >= 2 && NumTypes <= 4,
                "PointerUnion supports 2-4 pointer types");

  void* ptr_;
  int tag_;

  template <typename T>
  static constexpr int getTypeIndex() {
    int idx = 0;
    bool found = ((std::is_same_v<T, PTs> ? true : (++idx, false)) || ...);
    return found ? idx : -1;
  }

public:
  PointerUnion() : ptr_(nullptr), tag_(0) {}

  template <typename T>
    requires (std::is_same_v<T, PTs> || ...)
  PointerUnion(T* ptr) : ptr_(const_cast<std::remove_const_t<T>*>(ptr)), tag_(getTypeIndex<T>()) {}

  template <typename T>
    requires (std::is_same_v<T, PTs> || ...)
  [[nodiscard]] bool is() const {
    return tag_ == getTypeIndex<T>();
  }

  template <typename T>
    requires (std::is_same_v<T, PTs> || ...)
  [[nodiscard]] T* get() const {
    return is<T>() ? static_cast<T*>(ptr_) : nullptr;
  }

  template <typename T>
    requires (std::is_same_v<T, PTs> || ...)
  T* dyn_cast() const {
    return is<T>() ? static_cast<T*>(ptr_) : nullptr;
  }

  template <typename T>
    requires (std::is_same_v<T, PTs> || ...)
  T* cast() const {
    assert(is<T>() && "Invalid cast");
    return static_cast<T*>(ptr_);
  }

  template <typename T>
    requires (std::is_same_v<T, PTs> || ...)
  PointerUnion& operator=(T* ptr) {
    ptr_ = const_cast<std::remove_const_t<T>*>(ptr);
    tag_ = getTypeIndex<T>();
    return *this;
  }

  [[nodiscard]] explicit operator bool() const { return ptr_ != nullptr; }

  [[nodiscard]] bool operator==(const PointerUnion& other) const {
    return ptr_ == other.ptr_ && tag_ == other.tag_;
  }

  [[nodiscard]] bool operator!=(const PointerUnion& other) const {
    return !(*this == other);
  }

  [[nodiscard]] int getTag() const { return tag_; }
};

} // namespace mini_mlir

#endif // MINI_MLIR_SUPPORT_MEMORY_ALLOCATOR_H
