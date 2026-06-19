//===- ADT.cpp - ADT Implementation -----------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Support/ADT/StringRef.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// StringRef Implementation
//===----------------------------------------------------------------------===//

bool StringRef::equals_lower(StringRef other) const {
  if (size() != other.size()) return false;
  for (size_type i = 0; i < size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(data_[i])) !=
        std::tolower(static_cast<unsigned char>(other.data_[i]))) {
      return false;
    }
  }
  return true;
}

} // namespace mini_mlir
