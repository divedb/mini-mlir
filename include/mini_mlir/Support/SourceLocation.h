//===- SourceLocation.h - Source Location -----------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines source location tracking utilities.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_SOURCELOCATION_H
#define MINI_MLIR_SUPPORT_SOURCELOCATION_H

#include "Platform.h"
#include "ADT/StringRef.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// SMLoc - A simple source location
//===----------------------------------------------------------------------===//

/// SMLoc - A simple source location. This represents an offset into a source
/// buffer. It is intentionally lightweight so it can be stored efficiently.
class SMLoc {
public:
  SMLoc() : ptr_(nullptr) {}
  explicit SMLoc(const void* ptr) : ptr_(ptr) {}

  /// Create an SMLoc from a pointer.
  static SMLoc getFromPointer(const void* ptr) { return SMLoc(ptr); }

  [[nodiscard]] bool isValid() const { return ptr_ != nullptr; }
  [[nodiscard]] bool isInvalid() const { return ptr_ == nullptr; }

  [[nodiscard]] const void* getPointer() const { return ptr_; }

  [[nodiscard]] const char* getPointerAsChar() const {
    return static_cast<const char*>(ptr_);
  }

  bool operator==(const SMLoc& other) const { return ptr_ == other.ptr_; }
  bool operator!=(const SMLoc& other) const { return ptr_ != other.ptr_; }
  bool operator<(const SMLoc& other) const { return ptr_ < other.ptr_; }

private:
  const void* ptr_;
};

//===----------------------------------------------------------------------===//
// SMRange - A range of source locations
//===----------------------------------------------------------------------===//

/// SMRange - A range of source locations.
struct SMRange {
  SMLoc start;
  SMLoc end;

  SMRange() = default;
  SMRange(SMLoc s, SMLoc e) : start(s), end(e) {}

  [[nodiscard]] bool isValid() const { return start.isValid() && end.isValid(); }
  [[nodiscard]] bool isInvalid() const { return !isValid(); }
};

//===----------------------------------------------------------------------===//
// Location - Represents a source location with file/line/column info
//===----------------------------------------------------------------------===//

/// Location - Represents a source location in a file.
/// This is a simplified version that stores all info inline for simplicity.
class Location {
public:
  /// Create an unknown location.
  static Location getUnknown() {
    return Location();
  }

  /// Create a file/line/column location.
  static Location getFileLineCol(StringRef filename, unsigned line, unsigned column) {
    return Location(filename.str(), line, column);
  }

  /// Default constructor creates an unknown location.
  Location() : line_(0), column_(0) {}

  /// Constructor for a file/line/column location.
  Location(std::string filename, unsigned line, unsigned column)
      : filename_(std::move(filename)), line_(line), column_(column) {}

  [[nodiscard]] bool isUnknown() const { return filename_.empty(); }
  [[nodiscard]] bool isValid() const { return !isUnknown(); }

  [[nodiscard]] StringRef getFilename() const { return filename_; }
  [[nodiscard]] unsigned getLine() const { return line_; }
  [[nodiscard]] unsigned getColumn() const { return column_; }

  bool operator==(const Location& other) const {
    return filename_ == other.filename_ &&
           line_ == other.line_ &&
           column_ == other.column_;
  }

  bool operator!=(const Location& other) const { return !(*this == other); }

private:
  std::string filename_;
  unsigned line_;
  unsigned column_;
};

//===----------------------------------------------------------------------===//
// Inline stream operator for Location
//===----------------------------------------------------------------------===//

inline std::ostream& operator<<(std::ostream& os, const Location& loc) {
  if (loc.isUnknown()) {
    os << "<unknown>";
  } else {
    os << loc.getFilename();
    if (loc.getLine() != 0) {
      os << ":" << loc.getLine();
      if (loc.getColumn() != 0) {
        os << ":" << loc.getColumn();
      }
    }
  }
  return os;
}

} // namespace mini_mlir

#endif // MINI_MLIR_SUPPORT_SOURCELOCATION_H
