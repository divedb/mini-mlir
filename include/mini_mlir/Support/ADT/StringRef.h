//===- StringRef.h - String Reference -----------------*- C++ -*-=============//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the StringRef class, which is a lightweight reference to
// a string. It does not own the underlying string data.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_ADT_STRINGREF_H
#define MINI_MLIR_SUPPORT_ADT_STRINGREF_H

#include "../Platform.h"

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstring>
#include <iostream>
#include <limits>
#include <string>
#include <string_view>
#include <compare>

namespace mini_mlir {

/// StringRef - A lightweight reference to a substring of a larger string.
///
/// This class does not own the string data, it only holds a pointer and a
/// length. It is designed to be efficient for passing strings around without
/// copying.
class StringRef {
public:
  using size_type = std::size_t;
  using const_iterator = const char*;
  using iterator = const_iterator;

  static constexpr size_type npos = ~size_type(0);

  //===--------------------------------------------------------------------===//
  // Constructors
  //===--------------------------------------------------------------------===//

  /// Construct an empty StringRef.
  constexpr StringRef() : data_(nullptr), length_(0) {}

  /// Construct a StringRef from a pointer and length.
  constexpr StringRef(const char* data, size_type length)
      : data_(data), length_(length) {}

  /// Construct a StringRef from a C string.
  /*implicit*/ constexpr StringRef(const char* str)
      : data_(str), length_(str ? std::char_traits<char>::length(str) : 0) {}

  /// Construct a StringRef from a std::string.
  /*implicit*/ constexpr StringRef(const std::string& str)
      : data_(str.data()), length_(str.size()) {}

  /// Construct a StringRef from a std::string_view.
  /*implicit*/ constexpr StringRef(std::string_view sv)
      : data_(sv.data()), length_(sv.size()) {}

  //===--------------------------------------------------------------------===//
  // Iterators
  //===--------------------------------------------------------------------===//

  constexpr iterator begin() const { return data_; }
  constexpr iterator end() const { return data_ + length_; }

  //===--------------------------------------------------------------------===//
  // Capacity
  //===--------------------------------------------------------------------===//

  [[nodiscard]] constexpr bool empty() const { return length_ == 0; }
  [[nodiscard]] constexpr size_type size() const { return length_; }
  [[nodiscard]] constexpr size_type length() const { return length_; }

  //===--------------------------------------------------------------------===//
  // Element Access
  //===--------------------------------------------------------------------===//

  constexpr char operator[](size_type index) const {
    assert(index < length_ && "Index out of bounds");
    return data_[index];
  }

  constexpr char front() const {
    assert(!empty() && "Called front on empty StringRef");
    return data_[0];
  }

  constexpr char back() const {
    assert(!empty() && "Called back on empty StringRef");
    return data_[length_ - 1];
  }

  constexpr const char* data() const { return data_; }

  //===--------------------------------------------------------------------===//
  // Modifiers
  //===--------------------------------------------------------------------===//

  /// Remove the first N characters.
  constexpr void remove_prefix(size_type n) {
    assert(n <= length_ && "Removing too many characters");
    data_ += n;
    length_ -= n;
  }

  /// Remove the last N characters.
  constexpr void remove_suffix(size_type n) {
    assert(n <= length_ && "Removing too many characters");
    length_ -= n;
  }

  /// Drop the first N characters.
  [[nodiscard]] constexpr StringRef drop_front(size_type n = 1) const {
    if (n >= length_) return StringRef();
    return StringRef(data_ + n, length_ - n);
  }

  /// Drop the last N characters.
  [[nodiscard]] constexpr StringRef drop_back(size_type n = 1) const {
    if (n >= length_) return StringRef();
    return StringRef(data_, length_ - n);
  }

  /// Take the first N characters.
  [[nodiscard]] constexpr StringRef take_front(size_type n = 1) const {
    if (n >= length_) return *this;
    return StringRef(data_, n);
  }

  /// Take the last N characters.
  [[nodiscard]] constexpr StringRef take_back(size_type n = 1) const {
    if (n >= length_) return *this;
    return StringRef(data_ + length_ - n, n);
  }

  //===--------------------------------------------------------------------===//
  // String Operations
  //===--------------------------------------------------------------------===//

  /// Check if this string starts with the given prefix.
  [[nodiscard]] constexpr bool starts_with(StringRef prefix) const {
    return length_ >= prefix.length_ &&
           std::char_traits<char>::compare(data_, prefix.data_, prefix.length_) == 0;
  }

  [[nodiscard]] constexpr bool starts_with(char c) const {
    return !empty() && front() == c;
  }

  /// Check if this string ends with the given suffix.
  [[nodiscard]] constexpr bool ends_with(StringRef suffix) const {
    return length_ >= suffix.length_ &&
           std::char_traits<char>::compare(data_ + length_ - suffix.length_,
                                           suffix.data_, suffix.length_) == 0;
  }

  [[nodiscard]] constexpr bool ends_with(char c) const {
    return !empty() && back() == c;
  }

  /// Find the first occurrence of a character.
  [[nodiscard]] constexpr size_type find(char c, size_type from = 0) const {
    if (from >= length_) return npos;
    const char* found = static_cast<const char*>(
        std::memchr(data_ + from, c, length_ - from));
    return found ? static_cast<size_type>(found - data_) : npos;
  }

  /// Find the first occurrence of a substring.
  [[nodiscard]] size_type find(StringRef str, size_type from = 0) const {
    if (from > length_) return npos;
    if (str.empty()) return from;
    if (str.length_ > length_) return npos;

    // Simple substring search (not Boyer-Moore)
    for (size_type i = from; i <= length_ - str.length_; ++i) {
      if (std::char_traits<char>::compare(data_ + i, str.data_, str.length_) == 0) {
        return i;
      }
    }
    return npos;
  }

  /// Find the last occurrence of a character.
  [[nodiscard]] constexpr size_type rfind(char c, size_type from = npos) const {
    from = std::min(from, length_);
    for (size_type i = from; i > 0; --i) {
      if (data_[i - 1] == c) return i - 1;
    }
    return npos;
  }

  /// Check if this string contains the given character.
  [[nodiscard]] constexpr bool contains(char c) const { return find(c) != npos; }

  /// Check if this string contains the given substring.
  [[nodiscard]] bool contains(StringRef other) const { return find(other) != npos; }

  /// Split the string into two parts at the first occurrence of the separator.
  [[nodiscard]] std::pair<StringRef, StringRef> split(char separator) const {
    size_type pos = find(separator);
    if (pos == npos) return {*this, StringRef()};
    return {StringRef(data_, pos), StringRef(data_ + pos + 1, length_ - pos - 1)};
  }

  /// Split the string into two parts at the first occurrence of the separator.
  [[nodiscard]] std::pair<StringRef, StringRef> split(StringRef separator) const {
    size_type pos = find(separator);
    if (pos == npos) return {*this, StringRef()};
    return {StringRef(data_, pos),
            StringRef(data_ + pos + separator.length_, length_ - pos - separator.length_)};
  }

  /// Return a substring.
  [[nodiscard]] constexpr StringRef substr(size_type start, size_type n = npos) const {
    if (start >= length_) return StringRef();
    return StringRef(data_ + start, std::min(n, length_ - start));
  }

  /// Compare two strings.
  [[nodiscard]] int compare(StringRef other) const {
    size_type min_len = std::min(length_, other.length_);
    int result = std::char_traits<char>::compare(data_, other.data_, min_len);
    if (result != 0) return result;
    if (length_ == other.length_) return 0;
    return length_ < other.length_ ? -1 : 1;
  }

  /// Check if two strings are equal.
  [[nodiscard]] constexpr bool equals(StringRef other) const {
    return length_ == other.length_ &&
           (length_ == 0 || std::char_traits<char>::compare(data_, other.data_, length_) == 0);
  }

  /// Check if two strings are equal (case-insensitive).
  [[nodiscard]] bool equals_lower(StringRef other) const;

  /// Check if this string is less than another (for sorting).
  [[nodiscard]] bool less(StringRef other) const {
    return compare(other) < 0;
  }

  //===--------------------------------------------------------------------===//
  // Conversion
  //===--------------------------------------------------------------------===//

  /// Convert to std::string.
  [[nodiscard]] std::string str() const {
    return std::string(data_, length_);
  }

  /// Convert to std::string_view.
  [[nodiscard]] constexpr operator std::string_view() const {
    return std::string_view(data_, length_);
  }

  //===--------------------------------------------------------------------===//
  // Comparison Operators
  //===--------------------------------------------------------------------===//

  constexpr bool operator==(StringRef other) const { return equals(other); }
  constexpr bool operator!=(StringRef other) const { return !equals(other); }
  constexpr bool operator<(StringRef other) const { return compare(other) < 0; }
  constexpr bool operator<=(StringRef other) const { return compare(other) <= 0; }
  constexpr bool operator>(StringRef other) const { return compare(other) > 0; }
  constexpr bool operator>=(StringRef other) const { return compare(other) >= 0; }

  // Comparison with std::string
  friend bool operator==(const std::string& lhs, StringRef rhs) { return StringRef(lhs).equals(rhs); }
  friend bool operator!=(const std::string& lhs, StringRef rhs) { return !StringRef(lhs).equals(rhs); }

  //===--------------------------------------------------------------------===//
  // Trimming
  //===--------------------------------------------------------------------===//

  /// Return a string with leading whitespace removed.
  [[nodiscard]] StringRef ltrim(StringRef chars = " \t\n\v\f\r") const {
    return drop_front(std::min(length_, find_first_not_of(chars)));
  }

  /// Return a string with trailing whitespace removed.
  [[nodiscard]] StringRef rtrim(StringRef chars = " \t\n\v\f\r") const {
    return drop_back(length_ - std::min(length_, find_last_not_of(chars) + 1));
  }

  /// Return a string with leading and trailing whitespace removed.
  [[nodiscard]] StringRef trim(StringRef chars = " \t\n\v\f\r") const {
    return ltrim(chars).rtrim(chars);
  }

private:
  [[nodiscard]] size_type find_first_not_of(StringRef chars) const {
    for (size_type i = 0; i < length_; ++i) {
      if (!chars.contains(data_[i])) return i;
    }
    return npos;
  }

  [[nodiscard]] size_type find_last_not_of(StringRef chars) const {
    for (size_type i = length_; i > 0; --i) {
      if (!chars.contains(data_[i - 1])) return i - 1;
    }
    return npos;
  }

  const char* data_;
  size_type length_;
};

//===----------------------------------------------------------------------===//
// Hash Support
//===----------------------------------------------------------------------===//

/// Hash function for StringRef.
struct StringRefHash {
  std::size_t operator()(StringRef str) const noexcept {
    // FNV-1a hash
    std::size_t hash = 14695981039346656037ULL;
    for (char c : str) {
      hash ^= static_cast<std::size_t>(c);
      hash *= 1099511628211ULL;
    }
    return hash;
  }
};

//===----------------------------------------------------------------------===//
// Stream Output
//===----------------------------------------------------------------------===//

/// Output stream operator for StringRef.
inline std::ostream& operator<<(std::ostream& os, StringRef str) {
  return os.write(str.data(), static_cast<std::streamsize>(str.size()));
}

} // namespace mini_mlir

//===----------------------------------------------------------------------===//
// std::hash Specialization
//===----------------------------------------------------------------------===//

namespace std {

template <>
struct hash<mini_mlir::StringRef> : mini_mlir::StringRefHash {};

} // namespace std

#endif // MINI_MLIR_SUPPORT_ADT_STRINGREF_H
