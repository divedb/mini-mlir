//===- SmallVector.h - Optimized Small Vector -------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the SmallVector class, which is a vector that contains
// inline storage for a small number of elements. If more elements are needed,
// it falls back to heap allocation.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_ADT_SMALLVECTOR_H
#define MINI_MLIR_SUPPORT_ADT_SMALLVECTOR_H

#include "../Platform.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace mini_mlir {

/// SmallVector - A vector with inline storage for N elements.
/// This is a simplified implementation that handles both small and large
/// vectors in a single class for clarity.
template <typename T, std::size_t N>
class SmallVector {
public:
  using value_type = T;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using reference = T&;
  using const_reference = const T&;
  using pointer = T*;
  using const_pointer = const T*;
  using iterator = T*;
  using const_iterator = const T*;

private:
  alignas(T) unsigned char inlineStorage_[sizeof(T) * N];
  T* begin_;
  T* end_;
  T* capacityEnd_;

  [[nodiscard]] T* inlineBegin() {
    return reinterpret_cast<T*>(inlineStorage_);
  }

  [[nodiscard]] const T* inlineBegin() const {
    return reinterpret_cast<const T*>(inlineStorage_);
  }

  [[nodiscard]] bool isSmall() const {
    return begin_ == inlineBegin();
  }

  void initializeEmpty() {
    begin_ = inlineBegin();
    end_ = begin_;
    capacityEnd_ = begin_ + N;
  }

  void destroyElements(T* first, T* last) {
    for (; first != last; ++first) {
      first->~T();
    }
  }

  void grow(size_type minCapacity = 0) {
    size_type curSize = size();
    size_type newCapacity = capacity() * 2;
    if (newCapacity < minCapacity) newCapacity = minCapacity;
    if (newCapacity < 4) newCapacity = 4;

    T* newBegin = static_cast<T*>(std::malloc(newCapacity * sizeof(T)));
    if (!newBegin) throw std::bad_alloc();

    // Move existing elements
    for (size_type i = 0; i < curSize; ++i) {
      ::new (newBegin + i) T(std::move(begin_[i]));
    }

    // Destroy old elements and free memory if not small
    destroyElements(begin_, end_);
    if (!isSmall()) {
      std::free(begin_);
    }

    begin_ = newBegin;
    end_ = begin_ + curSize;
    capacityEnd_ = begin_ + newCapacity;
  }

public:
  //===--------------------------------------------------------------------===//
  // Constructors and Destructor
  //===--------------------------------------------------------------------===//

  SmallVector() { initializeEmpty(); }

  explicit SmallVector(size_type count, const T& value = T()) {
    initializeEmpty();
    reserve(count);
    for (size_type i = 0; i < count; ++i) {
      push_back(value);
    }
  }

  SmallVector(std::initializer_list<T> list) {
    initializeEmpty();
    reserve(list.size());
    for (const auto& item : list) {
      push_back(item);
    }
  }

  SmallVector(const SmallVector& other) {
    initializeEmpty();
    reserve(other.size());
    for (const auto& item : other) {
      push_back(item);
    }
  }

  SmallVector(SmallVector&& other) noexcept {
    if (other.isSmall()) {
      // Move elements from inline storage
      initializeEmpty();
      for (auto& item : other) {
        push_back(std::move(item));
      }
      other.clear();
    } else {
      // Steal the heap allocation
      begin_ = other.begin_;
      end_ = other.end_;
      capacityEnd_ = other.capacityEnd_;
      other.initializeEmpty();
    }
  }

  ~SmallVector() {
    destroyElements(begin_, end_);
    if (!isSmall()) {
      std::free(begin_);
    }
  }

  //===--------------------------------------------------------------------===//
  // Assignment
  //===--------------------------------------------------------------------===//

  SmallVector& operator=(const SmallVector& other) {
    if (this != &other) {
      clear();
      reserve(other.size());
      for (const auto& item : other) {
        push_back(item);
      }
    }
    return *this;
  }

  SmallVector& operator=(SmallVector&& other) noexcept {
    if (this != &other) {
      clear();
      if (!isSmall()) {
        std::free(begin_);
      }

      if (other.isSmall()) {
        initializeEmpty();
        for (auto& item : other) {
          push_back(std::move(item));
        }
        other.clear();
      } else {
        begin_ = other.begin_;
        end_ = other.end_;
        capacityEnd_ = other.capacityEnd_;
        other.initializeEmpty();
      }
    }
    return *this;
  }

  //===--------------------------------------------------------------------===//
  // Iterators
  //===--------------------------------------------------------------------===//

  iterator begin() { return begin_; }
  iterator end() { return end_; }
  const_iterator begin() const { return begin_; }
  const_iterator end() const { return end_; }
  const_iterator cbegin() const { return begin_; }
  const_iterator cend() const { return end_; }

  //===--------------------------------------------------------------------===//
  // Capacity
  //===--------------------------------------------------------------------===//

  [[nodiscard]] bool empty() const { return begin_ == end_; }
  [[nodiscard]] size_type size() const { return end_ - begin_; }
  [[nodiscard]] size_type capacity() const { return capacityEnd_ - begin_; }

  void reserve(size_type n) {
    if (n > capacity()) {
      grow(n);
    }
  }

  //===--------------------------------------------------------------------===//
  // Element Access
  //===--------------------------------------------------------------------===//

  reference operator[](size_type idx) {
    assert(idx < size() && "Index out of bounds");
    return begin_[idx];
  }

  const_reference operator[](size_type idx) const {
    assert(idx < size() && "Index out of bounds");
    return begin_[idx];
  }

  reference front() {
    assert(!empty() && "Called front on empty vector");
    return *begin_;
  }

  const_reference front() const {
    assert(!empty() && "Called front on empty vector");
    return *begin_;
  }

  reference back() {
    assert(!empty() && "Called back on empty vector");
    return *(end_ - 1);
  }

  const_reference back() const {
    assert(!empty() && "Called back on empty vector");
    return *(end_ - 1);
  }

  pointer data() { return begin_; }
  const_pointer data() const { return begin_; }

  //===--------------------------------------------------------------------===//
  // Modifiers
  //===--------------------------------------------------------------------===//

  void clear() {
    destroyElements(begin_, end_);
    if (!isSmall()) {
      std::free(begin_);
    }
    initializeEmpty();
  }

  void push_back(const T& value) {
    if (end_ >= capacityEnd_) [[unlikely]]
      grow();
    ::new (end_) T(value);
    ++end_;
  }

  void push_back(T&& value) {
    if (end_ >= capacityEnd_) [[unlikely]]
      grow();
    ::new (end_) T(std::move(value));
    ++end_;
  }

  template <typename... Args>
  reference emplace_back(Args&&... args) {
    if (end_ >= capacityEnd_) [[unlikely]]
      grow();
    ::new (end_) T(std::forward<Args>(args)...);
    return *end_++;
  }

  void pop_back() {
    assert(!empty() && "Called pop_back on empty vector");
    --end_;
    end_->~T();
  }

  void resize(size_type n) {
    if (n < size()) {
      destroyElements(begin_ + n, end_);
      end_ = begin_ + n;
    } else if (n > size()) {
      reserve(n);
      for (; size() < n; ++end_) {
        ::new (end_) T();
      }
    }
  }

  void resize(size_type n, const T& value) {
    if (n < size()) {
      destroyElements(begin_ + n, end_);
      end_ = begin_ + n;
    } else if (n > size()) {
      reserve(n);
      for (; size() < n; ++end_) {
        ::new (end_) T(value);
      }
    }
  }

  iterator insert(const_iterator pos, const T& value) {
    size_type offset = pos - begin_;
    if (end_ >= capacityEnd_) [[unlikely]]
      grow();
    pos = begin_ + offset;

    // Move elements to make room
    ::new (end_) T(std::move(back()));
    for (T* p = end_; p > pos; --p) {
      *p = std::move(*(p - 1));
    }

    const_cast<T&>(*pos) = value;
    ++end_;
    return const_cast<iterator>(pos);
  }

  iterator insert(const_iterator pos, T&& value) {
    size_type offset = pos - begin_;
    if (end_ >= capacityEnd_) [[unlikely]]
      grow();
    pos = begin_ + offset;

    // Move elements to make room
    ::new (end_) T(std::move(back()));
    for (T* p = end_; p > pos; --p) {
      *p = std::move(*(p - 1));
    }

    const_cast<T&>(*pos) = std::move(value);
    ++end_;
    return const_cast<iterator>(pos);
  }

  iterator erase(const_iterator pos) {
    assert(pos >= begin() && pos < end() && "Iterator out of bounds");
    iterator newPos = const_cast<iterator>(pos);
    std::move(newPos + 1, end(), newPos);
    pop_back();
    return newPos;
  }

  iterator erase(const_iterator first, const_iterator last) {
    if (first == last) return const_cast<iterator>(first);

    iterator newFirst = const_cast<iterator>(first);
    iterator newLast = const_cast<iterator>(last);
    iterator newEnd = std::move(newLast, end(), newFirst);
    destroyElements(newEnd, end());
    end_ = newEnd;
    return newFirst;
  }

  template <typename It>
  void append(It start, It end) {
    size_type num = std::distance(start, end);
    if (num == 0) return;
    reserve(size() + num);
    for (; start != end; ++start) {
      push_back(*start);
    }
  }

  template <typename It>
  void assign(It start, It end) {
    clear();
    append(start, end);
  }

  void swap(SmallVector& other) noexcept {
    if (this == &other) return;

    if (isSmall() && other.isSmall()) {
      // Both small - swap elements
      SmallVector tmp(std::move(*this));
      *this = std::move(other);
      other = std::move(tmp);
    } else if (!isSmall() && !other.isSmall()) {
      // Both large - swap pointers
      std::swap(begin_, other.begin_);
      std::swap(end_, other.end_);
      std::swap(capacityEnd_, other.capacityEnd_);
    } else if (isSmall()) {
      // This is small, other is large
      T* otherBegin = other.begin_;
      T* otherEnd = other.end_;
      T* otherCap = other.capacityEnd_;

      other.begin_ = other.inlineBegin();
      for (auto& item : *this) {
        other.push_back(std::move(item));
      }

      begin_ = otherBegin;
      end_ = otherEnd;
      capacityEnd_ = otherCap;
      destroyElements(inlineBegin(), inlineBegin() + N);
    } else {
      // This is large, other is small
      other.swap(*this);
    }
  }
};

/// Specialization for N=0 (no inline storage).
template <typename T>
class SmallVector<T, 0> {
public:
  using value_type = T;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;
  using reference = T&;
  using const_reference = const T&;
  using pointer = T*;
  using const_pointer = const T*;
  using iterator = T*;
  using const_iterator = const T*;

private:
  T* begin_;
  T* end_;
  T* capacityEnd_;

  void initializeEmpty() {
    begin_ = nullptr;
    end_ = nullptr;
    capacityEnd_ = nullptr;
  }

  void destroyElements(T* first, T* last) {
    for (; first != last; ++first) {
      first->~T();
    }
  }

  void grow(size_type minCapacity = 0) {
    size_type curSize = size();
    size_type newCapacity = capacity() * 2;
    if (newCapacity < minCapacity) newCapacity = minCapacity;
    if (newCapacity < 4) newCapacity = 4;

    T* newBegin = static_cast<T*>(std::malloc(newCapacity * sizeof(T)));
    if (!newBegin) throw std::bad_alloc();

    for (size_type i = 0; i < curSize; ++i) {
      ::new (newBegin + i) T(std::move(begin_[i]));
    }

    destroyElements(begin_, end_);
    std::free(begin_);

    begin_ = newBegin;
    end_ = begin_ + curSize;
    capacityEnd_ = begin_ + newCapacity;
  }

public:
  SmallVector() : begin_(nullptr), end_(nullptr), capacityEnd_(nullptr) {}

  explicit SmallVector(size_type count, const T& value = T())
      : begin_(nullptr), end_(nullptr), capacityEnd_(nullptr) {
    reserve(count);
    for (size_type i = 0; i < count; ++i) {
      push_back(value);
    }
  }

  SmallVector(std::initializer_list<T> list)
      : begin_(nullptr), end_(nullptr), capacityEnd_(nullptr) {
    reserve(list.size());
    for (const auto& item : list) {
      push_back(item);
    }
  }

  SmallVector(const SmallVector& other)
      : begin_(nullptr), end_(nullptr), capacityEnd_(nullptr) {
    reserve(other.size());
    for (const auto& item : other) {
      push_back(item);
    }
  }

  SmallVector(SmallVector&& other) noexcept
      : begin_(other.begin_), end_(other.end_), capacityEnd_(other.capacityEnd_) {
    other.begin_ = nullptr;
    other.end_ = nullptr;
    other.capacityEnd_ = nullptr;
  }

  ~SmallVector() {
    destroyElements(begin_, end_);
    std::free(begin_);
  }

  SmallVector& operator=(const SmallVector& other) {
    if (this != &other) {
      clear();
      reserve(other.size());
      for (const auto& item : other) {
        push_back(item);
      }
    }
    return *this;
  }

  SmallVector& operator=(SmallVector&& other) noexcept {
    if (this != &other) {
      destroyElements(begin_, end_);
      std::free(begin_);
      begin_ = other.begin_;
      end_ = other.end_;
      capacityEnd_ = other.capacityEnd_;
      other.begin_ = nullptr;
      other.end_ = nullptr;
      other.capacityEnd_ = nullptr;
    }
    return *this;
  }

  iterator begin() { return begin_; }
  iterator end() { return end_; }
  const_iterator begin() const { return begin_; }
  const_iterator end() const { return end_; }
  const_iterator cbegin() const { return begin_; }
  const_iterator cend() const { return end_; }

  [[nodiscard]] bool empty() const { return begin_ == end_; }
  [[nodiscard]] size_type size() const { return end_ - begin_; }
  [[nodiscard]] size_type capacity() const { return capacityEnd_ - begin_; }

  void reserve(size_type n) {
    if (n > capacity()) {
      grow(n);
    }
  }

  reference operator[](size_type idx) { return begin_[idx]; }
  const_reference operator[](size_type idx) const { return begin_[idx]; }
  reference front() { return *begin_; }
  const_reference front() const { return *begin_; }
  reference back() { return *(end_ - 1); }
  const_reference back() const { return *(end_ - 1); }
  pointer data() { return begin_; }
  const_pointer data() const { return begin_; }

  void clear() {
    destroyElements(begin_, end_);
    std::free(begin_);
    begin_ = nullptr;
    end_ = nullptr;
    capacityEnd_ = nullptr;
  }

  void push_back(const T& value) {
    if (end_ >= capacityEnd_) [[unlikely]]
      grow();
    ::new (end_) T(value);
    ++end_;
  }

  void push_back(T&& value) {
    if (end_ >= capacityEnd_) [[unlikely]]
      grow();
    ::new (end_) T(std::move(value));
    ++end_;
  }

  template <typename... Args>
  reference emplace_back(Args&&... args) {
    if (end_ >= capacityEnd_) [[unlikely]]
      grow();
    ::new (end_) T(std::forward<Args>(args)...);
    return *end_++;
  }

  void pop_back() {
    assert(!empty());
    --end_;
    end_->~T();
  }

  void resize(size_type n) {
    if (n < size()) {
      destroyElements(begin_ + n, end_);
      end_ = begin_ + n;
    } else if (n > size()) {
      reserve(n);
      for (; size() < n; ++end_) {
        ::new (end_) T();
      }
    }
  }
};

/// SmallVectorImpl - Base class for SmallVector with any size.
/// This is useful for function parameters that accept any SmallVector.
template <typename T>
using SmallVectorImpl = SmallVector<T, 0>;

} // namespace mini_mlir

#endif // MINI_MLIR_SUPPORT_ADT_SMALLVECTOR_H
