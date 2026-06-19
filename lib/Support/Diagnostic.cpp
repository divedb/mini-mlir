//===- Diagnostic.cpp - Diagnostic Implementation ----------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Support/Diagnostic.h"
#include "mini_mlir/Support/DiagnosticEngine.h"

#include <cstddef>
#include <sstream>
#include <string>
#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Diagnostic Implementation
//===----------------------------------------------------------------------===//

Diagnostic::~Diagnostic() = default;

void Diagnostic::attachNote(Location loc, std::string message) {
  notes_.emplace_back(loc, std::move(message));
}

//===----------------------------------------------------------------------===//
// InFlightDiagnostic Implementation
//===----------------------------------------------------------------------===//

InFlightDiagnostic::~InFlightDiagnostic() {
  if (isActive_) {
    report();
  }
}

void InFlightDiagnostic::report() {
  if (isActive_) {
    if (engine_) {
      engine_->emit(diagnostic_);
    } else {
      getGlobalDiagnosticEngine().emit(diagnostic_);
    }
    isActive_ = false;
  }
}

//===----------------------------------------------------------------------===//
// Diagnostic Utilities
//===----------------------------------------------------------------------===//

std::string formatLocation(Location loc, bool showLineCol) {
  std::ostringstream oss;

  if (loc.isUnknown()) {
    return "<unknown>";
  }

  oss << loc.getFilename();

  if (showLineCol) {
    unsigned line = loc.getLine();
    unsigned column = loc.getColumn();
    if (line != 0) {
      oss << ":" << line;
      if (column != 0) {
        oss << ":" << column;
      }
    }
  }

  return oss.str();
}

//===----------------------------------------------------------------------===//
// Global Diagnostic Engine
//===----------------------------------------------------------------------===//

namespace {

std::unique_ptr<DiagnosticEngine>& getGlobalEngineStorage() {
  static std::unique_ptr<DiagnosticEngine> engine = std::make_unique<DiagnosticEngine>();
  return engine;
}

} // anonymous namespace

DiagnosticEngine& getGlobalDiagnosticEngine() {
  return *getGlobalEngineStorage();
}

void setGlobalDiagnosticEngine(std::unique_ptr<DiagnosticEngine> engine) {
  getGlobalEngineStorage() = std::move(engine);
}

} // namespace mini_mlir
