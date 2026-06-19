//===- SourceMgr.h - Source Manager ---------------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the SourceMgr class, which manages source buffers and
// provides utilities for source location lookup.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_SOURCEMGR_H
#define MINI_MLIR_SUPPORT_SOURCEMGR_H

#include "Platform.h"
#include "ADT/StringRef.h"
#include "ADT/SmallVector.h"
#include "SourceLocation.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// SourceBuffer - A buffer containing source code
//===----------------------------------------------------------------------===//

/// SourceBuffer - A buffer containing source code.
class SourceBuffer {
public:
  /// Create a SourceBuffer from a string.
  static std::unique_ptr<SourceBuffer> getNewBuffer(std::string data) {
    return std::unique_ptr<SourceBuffer>(new SourceBuffer(std::move(data)));
  }

  /// Create a SourceBuffer from a memory buffer (takes ownership).
  static std::unique_ptr<SourceBuffer> getMemBuffer(std::unique_ptr<std::string> data) {
    return std::unique_ptr<SourceBuffer>(new SourceBuffer(std::move(*data)));
  }

  /// Get the buffer identifier (filename or "<buffer>").
  [[nodiscard]] StringRef getBufferIdentifier() const { return identifier_; }
  void setBufferIdentifier(StringRef id) { identifier_ = id.str(); }

  /// Get the buffer contents.
  [[nodiscard]] StringRef getBuffer() const { return buffer_; }

  /// Get the start of the buffer.
  [[nodiscard]] const char* getBufferStart() const { return buffer_.data(); }

  /// Get the end of the buffer.
  [[nodiscard]] const char* getBufferEnd() const { return buffer_.data() + buffer_.size(); }

  /// Get the buffer size.
  [[nodiscard]] std::size_t getBufferSize() const { return buffer_.size(); }

private:
  explicit SourceBuffer(std::string data)
      : buffer_(std::move(data)), identifier_("<buffer>") {}

  std::string buffer_;
  std::string identifier_;
};

//===----------------------------------------------------------------------===//
// SourceMgr - Source Manager
//===----------------------------------------------------------------------===//

/// SourceMgr - Manages source buffers and provides utilities for source
/// location lookup and message emission.
class SourceMgr {
public:
  using BufferID = unsigned;

  static constexpr BufferID InvalidBufferID = ~0u;

  /// Create an empty SourceMgr.
  SourceMgr() = default;

  /// Create a SourceMgr with a single buffer.
  explicit SourceMgr(std::unique_ptr<SourceBuffer> buffer) {
    addNewSourceBuffer(std::move(buffer));
  }

  // Non-copyable
  SourceMgr(const SourceMgr&) = delete;
  SourceMgr& operator=(const SourceMgr&) = delete;

  // Movable
  SourceMgr(SourceMgr&&) = default;
  SourceMgr& operator=(SourceMgr&&) = default;

  //===--------------------------------------------------------------------===//
  // Buffer Management
  //===--------------------------------------------------------------------===//

  /// Add a new source buffer. Returns the buffer ID.
  BufferID addNewSourceBuffer(std::unique_ptr<SourceBuffer> buffer) {
    BufferID id = static_cast<BufferID>(buffers_.size());
    buffers_.push_back(std::move(buffer));
    return id;
  }

  /// Add a new source buffer from a string.
  BufferID addNewSourceBuffer(std::string data, StringRef identifier = "<buffer>") {
    auto buffer = SourceBuffer::getNewBuffer(std::move(data));
    buffer->setBufferIdentifier(identifier);
    return addNewSourceBuffer(std::move(buffer));
  }

  /// Get the number of buffers.
  [[nodiscard]] std::size_t getNumBuffers() const { return buffers_.size(); }

  /// Get a buffer by ID.
  [[nodiscard]] const SourceBuffer* getBuffer(BufferID id) const {
    if (id >= buffers_.size()) return nullptr;
    return buffers_[id].get();
  }

  /// Get a buffer by ID (mutable).
  [[nodiscard]] SourceBuffer* getBuffer(BufferID id) {
    if (id >= buffers_.size()) return nullptr;
    return buffers_[id].get();
  }

  /// Get the main buffer (first buffer).
  [[nodiscard]] const SourceBuffer* getMainBuffer() const {
    return buffers_.empty() ? nullptr : buffers_[0].get();
  }

  //===--------------------------------------------------------------------===//
  // Source Location Lookup
  //===--------------------------------------------------------------------===//

  /// Find the buffer containing a source location.
  [[nodiscard]] BufferID findBufferContainingLoc(SMLoc loc) const {
    if (!loc.isValid()) return InvalidBufferID;

    const char* ptr = loc.getPointerAsChar();
    for (BufferID i = 0; i < buffers_.size(); ++i) {
      const SourceBuffer* buf = buffers_[i].get();
      if (ptr >= buf->getBufferStart() && ptr < buf->getBufferEnd()) {
        return i;
      }
    }
    return InvalidBufferID;
  }

  /// Get the line and column for a source location.
  [[nodiscard]] std::pair<unsigned, unsigned> getLineAndColumn(SMLoc loc) const {
    BufferID bufferId = findBufferContainingLoc(loc);
    if (bufferId == InvalidBufferID) {
      return {0, 0};
    }

    const SourceBuffer* buffer = getBuffer(bufferId);
    return getLineAndColumn(loc, buffer->getBuffer());
  }

  /// Get the line and column for a source location in a specific buffer.
  [[nodiscard]] std::pair<unsigned, unsigned> getLineAndColumn(
      SMLoc loc, StringRef buffer) const {
    if (!loc.isValid()) return {0, 0};

    const char* ptr = loc.getPointerAsChar();
    const char* start = buffer.data();

    if (ptr < start || ptr > start + buffer.size()) {
      return {0, 0};
    }

    unsigned line = 1;
    unsigned column = 1;

    // Count lines and columns
    for (const char* p = start; p < ptr; ++p) {
      if (*p == '\n') {
        ++line;
        column = 1;
      } else if (*p == '\r') {
        // Handle CR and CRLF
        if (p + 1 < ptr && *(p + 1) == '\n') {
          continue;  // Skip CR in CRLF
        }
        ++line;
        column = 1;
      } else if (*p == '\t') {
        // Tab to next 8-column boundary
        column = ((column - 1) / 8 + 1) * 8 + 1;
      } else {
        ++column;
      }
    }

    return {line, column};
  }

  /// Get a source line by line number.
  [[nodiscard]] StringRef getSourceLine(BufferID bufferId, unsigned line) const {
    const SourceBuffer* buffer = getBuffer(bufferId);
    if (!buffer) return {};

    StringRef content = buffer->getBuffer();
    unsigned currentLine = 1;
    std::size_t lineStart = 0;

    for (std::size_t i = 0; i < content.size(); ++i) {
      if (currentLine == line) {
        // Found the line, find the end
        std::size_t lineEnd = content.find('\n', i);
        if (lineEnd == StringRef::npos) {
          lineEnd = content.size();
        }
        return content.substr(i, lineEnd - i);
      }

      if (content[i] == '\n') {
        ++currentLine;
        lineStart = i + 1;
      }
    }

    return {};
  }

  /// Get the source location for a position in a buffer.
  [[nodiscard]] SMLoc getSMLoc(BufferID bufferId, std::size_t offset) const {
    const SourceBuffer* buffer = getBuffer(bufferId);
    if (!buffer || offset >= buffer->getBufferSize()) {
      return SMLoc();
    }
    return SMLoc(buffer->getBufferStart() + offset);
  }

  /// Get the range of a source line.
  [[nodiscard]] std::pair<SMLoc, SMLoc> getSourceRange(BufferID bufferId, unsigned line) const {
    const SourceBuffer* buffer = getBuffer(bufferId);
    if (!buffer) return {SMLoc(), SMLoc()};

    StringRef content = buffer->getBuffer();
    unsigned currentLine = 1;

    for (std::size_t i = 0; i < content.size(); ++i) {
      if (currentLine == line) {
        // Found the line, find the end
        std::size_t lineEnd = content.find('\n', i);
        if (lineEnd == StringRef::npos) {
          lineEnd = content.size();
        }
        return {SMLoc(content.data() + i), SMLoc(content.data() + lineEnd)};
      }

      if (content[i] == '\n') {
        ++currentLine;
      }
    }

    return {SMLoc(), SMLoc()};
  }

  /// Create a Location from an SMLoc.
  [[nodiscard]] Location getLocation(SMLoc loc) const {
    if (!loc.isValid()) return Location::getUnknown();

    BufferID bufferId = findBufferContainingLoc(loc);
    if (bufferId == InvalidBufferID) return Location::getUnknown();

    const SourceBuffer* buffer = getBuffer(bufferId);
    auto [line, column] = getLineAndColumn(loc, buffer->getBuffer());

    return Location::getFileLineCol(buffer->getBufferIdentifier(), line, column);
  }

  //===--------------------------------------------------------------------===//
  // Include Stack
  //===--------------------------------------------------------------------===//

  /// IncludeLoc - Information about an include location.
  struct IncludeLoc {
    BufferID includedFrom;  // Buffer that contains the include
    SMLoc includeLoc;       // Location of the include directive
  };

  /// Set the include location for a buffer.
  void setIncludeLoc(BufferID child, IncludeLoc parentLoc) {
    if (child >= includeStack_.size()) {
      includeStack_.resize(child + 1);
    }
    includeStack_[child] = parentLoc;
  }

  /// Get the include location for a buffer.
  [[nodiscard]] std::optional<IncludeLoc> getIncludeLoc(BufferID bufferId) const {
    if (bufferId >= includeStack_.size()) return std::nullopt;
    return includeStack_[bufferId];
  }

  /// Get the include stack for a buffer.
  [[nodiscard]] SmallVector<IncludeLoc, 4> getIncludeStack(BufferID bufferId) const {
    SmallVector<IncludeLoc, 4> stack;
    while (bufferId < includeStack_.size()) {
      auto optLoc = includeStack_[bufferId];
      if (!optLoc.has_value()) break;
      IncludeLoc loc = *optLoc;
      if (!loc.includeLoc.isValid()) break;
      stack.push_back(loc);
      bufferId = loc.includedFrom;
    }
    return stack;
  }

private:
  std::vector<std::unique_ptr<SourceBuffer>> buffers_;
  std::vector<std::optional<IncludeLoc>> includeStack_;
};

} // namespace mini_mlir

#endif // MINI_MLIR_SUPPORT_SOURCEMGR_H
