//===- Diagnostic.h - Diagnostic System -------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the diagnostic system for reporting errors, warnings,
// and notes during compilation.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_DIAGNOSTIC_H
#define MINI_MLIR_SUPPORT_DIAGNOSTIC_H

#include "Platform.h"
#include "ADT/StringRef.h"
#include "ADT/SmallVector.h"
#include "SourceLocation.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// DiagnosticSeverity
//===----------------------------------------------------------------------===//

/// DiagnosticSeverity - The severity level of a diagnostic.
enum class DiagnosticSeverity : uint8_t {
  Note,     // Informational message
  Warning,  // Warning (compilation can continue)
  Error,    // Error (compilation may fail)
  Remark,   // Remark (optimization remark)
};

/// Convert DiagnosticSeverity to a string.
[[nodiscard]] inline StringRef toString(DiagnosticSeverity severity) {
  switch (severity) {
    case DiagnosticSeverity::Note:    return "note";
    case DiagnosticSeverity::Warning: return "warning";
    case DiagnosticSeverity::Error:   return "error";
    case DiagnosticSeverity::Remark:  return "remark";
  }
  return "unknown";
}

/// Convert DiagnosticSeverity to a color prefix (for terminal output).
[[nodiscard]] inline const char* getSeverityColor(DiagnosticSeverity severity) {
  switch (severity) {
    case DiagnosticSeverity::Note:    return "\033[34m";    // Blue
    case DiagnosticSeverity::Warning: return "\033[33m";    // Yellow
    case DiagnosticSeverity::Error:   return "\033[31m";    // Red
    case DiagnosticSeverity::Remark:  return "\033[36m";    // Cyan
  }
  return "";
}

//===----------------------------------------------------------------------===//
// Diagnostic
//===----------------------------------------------------------------------===//

/// Diagnostic - Represents a single diagnostic message.
class Diagnostic {
public:
  /// Note - A note attached to a diagnostic.
  using Note = std::pair<Location, std::string>;

  /// Construct a diagnostic.
  Diagnostic(DiagnosticSeverity severity, Location loc, std::string message = "")
      : severity_(severity), location_(loc), message_(std::move(message)) {}

  /// Move constructor.
  Diagnostic(Diagnostic&&) = default;

  /// Move assignment.
  Diagnostic& operator=(Diagnostic&&) = default;

  /// Destructor.
  ~Diagnostic();

  // Non-copyable
  Diagnostic(const Diagnostic&) = delete;
  Diagnostic& operator=(const Diagnostic&) = delete;

  //===--------------------------------------------------------------------===//
  // Accessors
  //===--------------------------------------------------------------------===//

  [[nodiscard]] DiagnosticSeverity getSeverity() const { return severity_; }
  [[nodiscard]] Location getLocation() const { return location_; }
  [[nodiscard]] StringRef getMessage() const { return message_; }
  [[nodiscard]] const std::vector<Note>& getNotes() const { return notes_; }

  [[nodiscard]] bool isError() const { return severity_ == DiagnosticSeverity::Error; }
  [[nodiscard]] bool isWarning() const { return severity_ == DiagnosticSeverity::Warning; }
  [[nodiscard]] bool isNote() const { return severity_ == DiagnosticSeverity::Note; }

  //===--------------------------------------------------------------------===//
  // Modifiers
  //===--------------------------------------------------------------------===//

  /// Append to the message.
  template <typename T>
  Diagnostic& operator<<(const T& value) {
    std::ostringstream oss;
    oss << value;
    message_ += oss.str();
    return *this;
  }

  /// Specialization for StringRef.
  Diagnostic& operator<<(StringRef value) {
    message_ += value.str();
    return *this;
  }

  /// Specialization for std::string_view.
  Diagnostic& operator<<(std::string_view value) {
    message_.append(value);
    return *this;
  }

  /// Specialization for const char*.
  Diagnostic& operator<<(const char* value) {
    message_ += value;
    return *this;
  }

  /// Attach a note to this diagnostic.
  void attachNote(Location loc, std::string message);

  /// Attach a note at the same location.
  void attachNote(std::string message) {
    attachNote(location_, std::move(message));
  }

private:
  DiagnosticSeverity severity_;
  Location location_;
  std::string message_;
  std::vector<Note> notes_;
};

//===----------------------------------------------------------------------===//
// InFlightDiagnostic
//===----------------------------------------------------------------------===//

// Forward declaration
class DiagnosticEngine;

/// InFlightDiagnostic - A diagnostic that is being constructed.
/// The diagnostic is emitted when this object is destroyed or report() is called.
class InFlightDiagnostic {
public:
  /// Construct an in-flight diagnostic with a specific engine.
  explicit InFlightDiagnostic(DiagnosticEngine* engine, Diagnostic diag)
      : engine_(engine), diagnostic_(std::move(diag)), isActive_(true) {}

  /// Construct an in-flight diagnostic using the global engine.
  explicit InFlightDiagnostic(Diagnostic diag)
      : InFlightDiagnostic(nullptr, std::move(diag)) {}

  /// Move constructor.
  InFlightDiagnostic(InFlightDiagnostic&& other) noexcept
      : engine_(other.engine_), diagnostic_(std::move(other.diagnostic_)), isActive_(other.isActive_) {
    other.isActive_ = false;
  }

  /// Destructor emits the diagnostic if still active.
  ~InFlightDiagnostic();

  // Non-copyable
  InFlightDiagnostic(const InFlightDiagnostic&) = delete;
  InFlightDiagnostic& operator=(const InFlightDiagnostic&) = delete;

  // Move assignment
  InFlightDiagnostic& operator=(InFlightDiagnostic&& other) noexcept {
    if (this != &other) {
      if (isActive_) {
        report();
      }
      engine_ = other.engine_;
      diagnostic_ = std::move(other.diagnostic_);
      isActive_ = other.isActive_;
      other.isActive_ = false;
    }
    return *this;
  }

  //===--------------------------------------------------------------------===//
  // Stream operators
  //===--------------------------------------------------------------------===//

  template <typename T>
  InFlightDiagnostic& operator<<(const T& value) {
    diagnostic_ << value;
    return *this;
  }

  InFlightDiagnostic& operator<<(StringRef value) {
    diagnostic_ << value;
    return *this;
  }

  InFlightDiagnostic& operator<<(std::string_view value) {
    diagnostic_ << value;
    return *this;
  }

  InFlightDiagnostic& operator<<(const char* value) {
    diagnostic_ << value;
    return *this;
  }

  //===--------------------------------------------------------------------===//
  // Notes
  //===--------------------------------------------------------------------===//

  /// Attach a note to this diagnostic.
  InFlightDiagnostic& attachNote(Location loc, std::string message) {
    diagnostic_.attachNote(loc, std::move(message));
    return *this;
  }

  InFlightDiagnostic& attachNote(std::string message) {
    diagnostic_.attachNote(std::move(message));
    return *this;
  }

  //===--------------------------------------------------------------------===//
  // Control
  //===--------------------------------------------------------------------===//

  /// Report the diagnostic immediately.
  void report();

  /// Abandon this diagnostic (don't report it).
  void abandon() { isActive_ = false; }

  /// Check if the diagnostic is still active.
  [[nodiscard]] bool isActive() const { return isActive_; }

  /// Get the underlying diagnostic.
  [[nodiscard]] Diagnostic& getDiagnostic() { return diagnostic_; }
  [[nodiscard]] const Diagnostic& getDiagnostic() const { return diagnostic_; }

private:
  DiagnosticEngine* engine_;  // The engine to report to (nullptr = global engine)
  Diagnostic diagnostic_;
  bool isActive_;
};

//===----------------------------------------------------------------------===//
// Diagnostic Utilities
//===----------------------------------------------------------------------===//

/// Format a location for display.
std::string formatLocation(Location loc, bool showLineCol = true);

} // namespace mini_mlir

#endif // MINI_MLIR_SUPPORT_DIAGNOSTIC_H
