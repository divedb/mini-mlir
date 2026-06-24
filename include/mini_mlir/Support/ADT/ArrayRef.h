//===- ArrayRef.h - Array Reference ---------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the ArrayRef class, which is a lightweight reference to
// an array. It does not own the underlying data.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_ADT_ARRAYREF_H
#define MINI_MLIR_SUPPORT_ADT_ARRAYREF_H

#include "../Platform.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <vector>

namespace mini_mlir {

/// ArrayRef - A lightweight reference to an array.
/// This class does not own the data, it only holds a pointer and a length.
template <typename T>
class ArrayRef {
public:
  using value_type = T;
  using pointer = const T*;
  using const_pointer = const T*;
  using reference = const T&;
  using const_reference = const T&;
  using const_iterator = const T*;
  using iterator = const_iterator;
  using const_reverse_iterator = std::reverse_iterator<const_iterator>;
  using reverse_iterator = const_reverse_iterator;
  using size_type = size_t;
  using difference_type = ptrdiff_t;

  static constexpr size_type npos = ~size_type(0);

  //===--------------------------------------------------------------------===//
  // Constructors
  //===--------------------------------------------------------------------===//

  /// Construct an empty ArrayRef.
  constexpr ArrayRef() : data_(nullptr), length_(0) {}

  /// Construct an ArrayRef from a pointer and length.
  constexpr ArrayRef(const T* data, size_type length)
      : data_(data), length_(length) {}

  /// Construct an ArrayRef from a range.
  constexpr ArrayRef(const T* begin, const T* end)
      : data_(begin), length_(end - begin) {}

  /// Construct an ArrayRef from a C array.
  template <size_t N>
  constexpr ArrayRef(const T (&arr)[N]) : data_(arr), length_(N) {}

  /// Construct an ArrayRef from a std::array.
  template <size_t N>
  constexpr ArrayRef(const std::array<T, N>& arr)
      : data_(arr.data()), length_(N) {}

  /// Construct an ArrayRef from a std::vector.
  constexpr ArrayRef(const std::vector<T>& vec)
      : data_(vec.data()), length_(vec.size()) {}

  /// Construct an ArrayRef from an initializer list.
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winit-list-lifetime"
#endif
  constexpr ArrayRef(std::initializer_list<T> il)
      : data_(il.begin()), length_(il.size()) {}
#if defined(__GNUC__) && !defined(__clang__)
#pragma GCC diagnostic pop
#endif

  /// Construct an ArrayRef from a SmallVector.
  /// This is defined as a template to avoid including SmallVector.h here.
  template <typename Container>
  constexpr ArrayRef(const Container& container,
                     typename std::enable_if<
                         std::is_same<decltype(container.data()), const T*>::value &&
                         std::is_same<decltype(container.size()), typename Container::size_type>::value
                     >::type* = nullptr)
      : data_(container.data()), length_(container.size()) {}

  //===--------------------------------------------------------------------===//
  // Iterators
  //===--------------------------------------------------------------------===//

  constexpr iterator begin() const { return data_; }
  constexpr iterator end() const { return data_ + length_; }

  constexpr const_iterator cbegin() const { return data_; }
  constexpr const_iterator cend() const { return data_ + length_; }

  constexpr reverse_iterator rbegin() const { return reverse_iterator(end()); }
  constexpr reverse_iterator rend() const { return reverse_iterator(begin()); }

  //===--------------------------------------------------------------------===//
  // Capacity
  //===--------------------------------------------------------------------===//

  [[nodiscard]] constexpr bool empty() const { return length_ == 0; }
  [[nodiscard]] constexpr size_type size() const { return length_; }

  //===--------------------------------------------------------------------===//
  // Element Access
  //===--------------------------------------------------------------------===//

  constexpr const T& operator[](size_type index) const {
    assert(index < length_ && "Index out of bounds");
    return data_[index];
  }

  constexpr const T& front() const {
    assert(!empty() && "Called front on empty ArrayRef");
    return data_[0];
  }

  constexpr const T& back() const {
    assert(!empty() && "Called back on empty ArrayRef");
    return data_[length_ - 1];
  }

  constexpr const T* data() const { return data_; }

  //===--------------------------------------------------------------------===//
  // Modifiers
  //===--------------------------------------------------------------------===//

  /// Drop the first N elements.
  [[nodiscard]] constexpr ArrayRef drop_front(size_type n = 1) const {
    assert(n <= length_ && "Dropping too many elements");
    return ArrayRef(data_ + n, length_ - n);
  }

  /// Drop the last N elements.
  [[nodiscard]] constexpr ArrayRef drop_back(size_type n = 1) const {
    assert(n <= length_ && "Dropping too many elements");
    return ArrayRef(data_, length_ - n);
  }

  /// Take the first N elements.
  [[nodiscard]] constexpr ArrayRef take_front(size_type n = 1) const {
    if (n >= length_) return *this;
    return ArrayRef(data_, n);
  }

  /// Take the last N elements.
  [[nodiscard]] constexpr ArrayRef take_back(size_type n = 1) const {
    if (n >= length_) return *this;
    return ArrayRef(data_ + length_ - n, n);
  }

  /// Return a slice of the array.
  [[nodiscard]] constexpr ArrayRef slice(size_type start, size_type n = npos) const {
    assert(start <= length_ && "Slice start out of bounds");
    return ArrayRef(data_ + start, std::min(n, length_ - start));
  }

  //===--------------------------------------------------------------------===//
  // Comparison
  //===--------------------------------------------------------------------===//

  /// Check if two ArrayRefs are equal.
  [[nodiscard]] constexpr bool equals(ArrayRef other) const {
    if (length_ != other.length_) return false;
    for (size_type i = 0; i < length_; ++i) {
      if (!(data_[i] == other.data_[i])) return false;
    }
    return true;
  }

  constexpr bool operator==(ArrayRef other) const { return equals(other); }
  constexpr bool operator!=(ArrayRef other) const { return !equals(other); }

  //===--------------------------------------------------------------------===//
  // Conversion
  //===--------------------------------------------------------------------===//

  /// Convert to std::vector.
  [[nodiscard]] std::vector<T> vec() const {
    return std::vector<T>(data_, data_ + length_);
  }

private:
  const T* data_;
  size_type length_;
};

//===----------------------------------------------------------------------===//
// Deduction Guides
//===----------------------------------------------------------------------===//

template <typename T>
ArrayRef(const T*, size_t) -> ArrayRef<T>;

template <typename T>
ArrayRef(const T*, const T*) -> ArrayRef<T>;

template <typename T, size_t N>
ArrayRef(const T (&)[N]) -> ArrayRef<T>;

template <typename T, size_t N>
ArrayRef(const std::array<T, N>&) -> ArrayRef<T>;

template <typename T>
ArrayRef(const std::vector<T>&) -> ArrayRef<T>;

} // namespace mini_mlir

#endif // MINI_MLIR_SUPPORT_ADT_ARRAYREF_H
