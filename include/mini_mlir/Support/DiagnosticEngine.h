//===- DiagnosticEngine.h - Diagnostic Engine --------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the DiagnosticEngine class, which manages diagnostic
// emission and handling.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_SUPPORT_DIAGNOSTICENGINE_H
#define MINI_MLIR_SUPPORT_DIAGNOSTICENGINE_H

#include "Platform.h"
#include "Diagnostic.h"
#include "ADT/SmallVector.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
  #include <io.h>
#else
  #include <unistd.h>
#endif

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// DiagnosticConsumer - Base class for diagnostic consumers
//===----------------------------------------------------------------------===//

/// DiagnosticConsumer - Interface for consuming diagnostics.
class DiagnosticConsumer {
public:
  virtual ~DiagnosticConsumer() = default;

  /// Handle a diagnostic.
  virtual void handleDiagnostic(const Diagnostic& diag) = 0;

  /// Flush any pending diagnostics.
  virtual void flush() {}
};

//===----------------------------------------------------------------------===//
// StreamDiagnosticConsumer - Consumer that writes to a stream
//===----------------------------------------------------------------------===//

/// StreamDiagnosticConsumer - Consumer that writes diagnostics to an ostream.
class StreamDiagnosticConsumer : public DiagnosticConsumer {
public:
  explicit StreamDiagnosticConsumer(std::ostream& os, bool useColors = true)
      : os_(os), useColors_(useColors) {}

  void handleDiagnostic(const Diagnostic& diag) override {
    // Print location
    if (!diag.getLocation().isUnknown()) {
      os_ << formatLocation(diag.getLocation()) << ": ";
    }

    // Print severity with optional color
    if (useColors_) {
      os_ << getSeverityColor(diag.getSeverity());
    }
    os_ << toString(diag.getSeverity()).str();
    if (useColors_) {
      os_ << "\033[0m";  // Reset color
    }
    os_ << ": ";

    // Print message
    os_ << diag.getMessage().str() << "\n";

    // Print notes
    for (const auto& note : diag.getNotes()) {
      os_ << "  ";
      if (!note.first.isUnknown()) {
        os_ << formatLocation(note.first) << ": ";
      }
      if (useColors_) {
        os_ << getSeverityColor(DiagnosticSeverity::Note);
      }
      os_ << toString(DiagnosticSeverity::Note).str();
      if (useColors_) {
        os_ << "\033[0m";
      }
      os_ << ": " << note.second << "\n";
    }
  }

  void flush() override {
    os_.flush();
  }

private:
  std::ostream& os_;
  bool useColors_;
};

//===----------------------------------------------------------------------===//
// CountingDiagnosticConsumer - Consumer that counts diagnostics
//===----------------------------------------------------------------------===//

/// CountingDiagnosticConsumer - Consumer that counts diagnostics by severity.
class CountingDiagnosticConsumer : public DiagnosticConsumer {
public:
  CountingDiagnosticConsumer() = default;

  void handleDiagnostic(const Diagnostic& diag) override {
    switch (diag.getSeverity()) {
      case DiagnosticSeverity::Error:
        ++numErrors_;
        break;
      case DiagnosticSeverity::Warning:
        ++numWarnings_;
        break;
      case DiagnosticSeverity::Note:
        ++numNotes_;
        break;
      case DiagnosticSeverity::Remark:
        ++numRemarks_;
        break;
    }
  }

  [[nodiscard]] unsigned getNumErrors() const { return numErrors_; }
  [[nodiscard]] unsigned getNumWarnings() const { return numWarnings_; }
  [[nodiscard]] unsigned getNumNotes() const { return numNotes_; }
  [[nodiscard]] unsigned getNumRemarks() const { return numRemarks_; }

  void reset() {
    numErrors_ = 0;
    numWarnings_ = 0;
    numNotes_ = 0;
    numRemarks_ = 0;
  }

private:
  unsigned numErrors_ = 0;
  unsigned numWarnings_ = 0;
  unsigned numNotes_ = 0;
  unsigned numRemarks_ = 0;
};

//===----------------------------------------------------------------------===//
// DiagnosticHandler - Interface for handling diagnostics
//===----------------------------------------------------------------------===//

/// DiagnosticHandler - Interface for custom diagnostic handling.
/// Return true to indicate the diagnostic has been fully handled.
using DiagnosticHandler = std::function<bool(const Diagnostic&)>;

//===----------------------------------------------------------------------===//
// DiagnosticEngine - Central diagnostic management
//===----------------------------------------------------------------------===//

/// DiagnosticEngine - Central manager for diagnostic emission and handling.
class DiagnosticEngine {
public:
  DiagnosticEngine() {
    // Default consumer writes to stderr with colors
    addConsumer(std::make_unique<StreamDiagnosticConsumer>(std::cerr, useColors()));
  }

  ~DiagnosticEngine() = default;

  // Non-copyable
  DiagnosticEngine(const DiagnosticEngine&) = delete;
  DiagnosticEngine& operator=(const DiagnosticEngine&) = delete;

  //===--------------------------------------------------------------------===//
  // Consumer Management
  //===--------------------------------------------------------------------===//

  /// Add a diagnostic consumer.
  void addConsumer(std::unique_ptr<DiagnosticConsumer> consumer) {
    consumers_.push_back(std::move(consumer));
  }

  /// Remove all consumers.
  void clearConsumers() {
    consumers_.clear();
  }

  /// Get the number of consumers.
  [[nodiscard]] std::size_t getNumConsumers() const { return consumers_.size(); }

  //===--------------------------------------------------------------------===//
  // Handler Management
  //===--------------------------------------------------------------------===//

  /// Push a diagnostic handler onto the stack.
  void pushHandler(DiagnosticHandler handler) {
    handlers_.push_back(std::move(handler));
  }

  /// Pop a diagnostic handler from the stack.
  void popHandler() {
    if (!handlers_.empty()) {
      handlers_.pop_back();
    }
  }

  /// Clear all handlers.
  void clearHandlers() {
    handlers_.clear();
  }

  //===--------------------------------------------------------------------===//
  // Diagnostic Emission
  //===--------------------------------------------------------------------===//

  /// Emit a diagnostic.
  void emit(const Diagnostic& diag) {
    // First, try handlers
    for (auto it = handlers_.rbegin(); it != handlers_.rend(); ++it) {
      if ((*it)(diag)) {
        return;  // Handled
      }
    }

    // Then, pass to consumers
    for (const auto& consumer : consumers_) {
      consumer->handleDiagnostic(diag);
    }
  }

  /// Emit an error.
  void emitError(Location loc, std::string message) {
    emit(Diagnostic(DiagnosticSeverity::Error, loc, std::move(message)));
  }

  /// Emit a warning.
  void emitWarning(Location loc, std::string message) {
    emit(Diagnostic(DiagnosticSeverity::Warning, loc, std::move(message)));
  }

  /// Emit a note.
  void emitNote(Location loc, std::string message) {
    emit(Diagnostic(DiagnosticSeverity::Note, loc, std::move(message)));
  }

  /// Emit a remark.
  void emitRemark(Location loc, std::string message) {
    emit(Diagnostic(DiagnosticSeverity::Remark, loc, std::move(message)));
  }

  //===--------------------------------------------------------------------===//
  // InFlightDiagnostic
  //===--------------------------------------------------------------------===//

  /// Create an in-flight diagnostic.
  [[nodiscard]] InFlightDiagnostic emit(DiagnosticSeverity severity, Location loc) {
    return InFlightDiagnostic(this, Diagnostic(severity, loc));
  }

  /// Create an in-flight error.
  [[nodiscard]] InFlightDiagnostic emitError(Location loc) {
    return emit(DiagnosticSeverity::Error, loc);
  }

  /// Create an in-flight warning.
  [[nodiscard]] InFlightDiagnostic emitWarning(Location loc) {
    return emit(DiagnosticSeverity::Warning, loc);
  }

  /// Create an in-flight note.
  [[nodiscard]] InFlightDiagnostic emitNote(Location loc) {
    return emit(DiagnosticSeverity::Note, loc);
  }

  //===--------------------------------------------------------------------===//
  // Utility
  //===--------------------------------------------------------------------===//

  /// Check if we should use colors in output.
  [[nodiscard]] static bool useColors() {
    // Check if stderr is a TTY
    return isatty(2) != 0;
  }

  /// Flush all consumers.
  void flush() {
    for (const auto& consumer : consumers_) {
      consumer->flush();
    }
  }

private:
  std::vector<std::unique_ptr<DiagnosticConsumer>> consumers_;
  std::vector<DiagnosticHandler> handlers_;
};

//===----------------------------------------------------------------------===//
// Global Diagnostic Engine
//===----------------------------------------------------------------------===//

/// Get the global diagnostic engine.
DiagnosticEngine& getGlobalDiagnosticEngine();

/// Set the global diagnostic engine.
void setGlobalDiagnosticEngine(std::unique_ptr<DiagnosticEngine> engine);

} // namespace mini_mlir

#endif // MINI_MLIR_SUPPORT_DIAGNOSTICENGINE_H
