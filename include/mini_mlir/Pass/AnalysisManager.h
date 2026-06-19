//===- AnalysisManager.h - Analysis Manager --------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the AnalysisManager which manages analysis passes.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_PASS_ANALYSISMANAGER_H
#define MINI_MLIR_PASS_ANALYSISMANAGER_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <typeindex>
#include <type_traits>
#include <unordered_map>

namespace mini_mlir {

class Operation;
class Block;
class Value;
class Module;
class MLIRContext;

//===----------------------------------------------------------------------===//
// Analysis - Base class for all analyses
//===----------------------------------------------------------------------===//

/// Analysis - Base class for analysis results.
/// Analyses are cached and invalidated based on dependencies.
class Analysis {
public:
  virtual ~Analysis() = default;

  /// Mark this analysis as invalid.
  void invalidate() { valid_ = false; }

  /// Check if this analysis is valid.
  [[nodiscard]] bool isValid() const { return valid_; }

protected:
  Analysis() = default;
  bool valid_ = true;
};

//===----------------------------------------------------------------------===//
// AnalysisKey - Key for identifying analyses
//===----------------------------------------------------------------------===//

/// AnalysisKey - Type-erased key for analysis identification.
struct AnalysisKey {
  std::type_index typeIndex;

  explicit AnalysisKey(std::type_index idx) : typeIndex(idx) {}

  bool operator==(const AnalysisKey& other) const {
    return typeIndex == other.typeIndex;
  }
};

/// Hash function for AnalysisKey.
struct AnalysisKeyHash {
  size_t operator()(const AnalysisKey& key) const {
    return key.typeIndex.hash_code();
  }
};

//===----------------------------------------------------------------------===//
// AnalysisManager - Manages analysis results
//===----------------------------------------------------------------------===//

/// AnalysisManager - Manages cached analysis results for an operation.
///
/// The AnalysisManager:
/// - Caches analysis results
/// - Tracks analysis dependencies
/// - Invalidates analyses when IR changes
class AnalysisManager {
public:
  /// Create an analysis manager for the given operation.
  explicit AnalysisManager(Operation* op);

  ~AnalysisManager() = default;

  // Non-copyable
  AnalysisManager(const AnalysisManager&) = delete;
  AnalysisManager& operator=(const AnalysisManager&) = delete;

  // Movable
  AnalysisManager(AnalysisManager&&) = default;
  AnalysisManager& operator=(AnalysisManager&&) = default;

  //===--------------------------------------------------------------------===//
  // Analysis Access
  //===--------------------------------------------------------------------===//

  /// Get or compute an analysis.
  /// If the analysis is already cached, returns the cached result.
  /// Otherwise, computes and caches the analysis.
  template <typename AnalysisT>
  AnalysisT* getAnalysis() {
    AnalysisKey key(typeid(AnalysisT));

    // Check cache
    auto it = analyses_.find(key);
    if (it != analyses_.end()) {
      return static_cast<AnalysisT*>(it->second.get());
    }

    // Compute analysis
    auto analysis = std::make_unique<AnalysisT>();
    analysis->compute(this);

    AnalysisT* ptr = analysis.get();
    analyses_[key] = std::move(analysis);
    return ptr;
  }

  /// Get an analysis if it's cached.
  /// Returns nullptr if not cached.
  template <typename AnalysisT>
  [[nodiscard]] AnalysisT* getCachedAnalysis() const {
    AnalysisKey key(typeid(AnalysisT));
    auto it = analyses_.find(key);
    if (it != analyses_.end()) {
      return static_cast<AnalysisT*>(it->second.get());
    }
    return nullptr;
  }

  /// Check if an analysis is cached.
  template <typename AnalysisT>
  [[nodiscard]] bool hasAnalysis() const {
    AnalysisKey key(typeid(AnalysisT));
    return analyses_.find(key) != analyses_.end();
  }

  /// Invalidate a specific analysis.
  template <typename AnalysisT>
  void invalidateAnalysis() {
    AnalysisKey key(typeid(AnalysisT));
    auto it = analyses_.find(key);
    if (it != analyses_.end()) {
      it->second->invalidate();
      analyses_.erase(it);
    }
  }

  /// Invalidate all analyses.
  void invalidateAllAnalyses() {
    for (auto& pair : analyses_) {
      pair.second->invalidate();
    }
    analyses_.clear();
  }

  //===--------------------------------------------------------------------===//
  // Child Analysis Managers
  //===--------------------------------------------------------------------===//

  /// Get the analysis manager for a child operation.
  AnalysisManager getChildAnalysisManager(Operation* child);

  /// Get the analysis manager for the parent operation.
  [[nodiscard]] AnalysisManager* getParentAnalysisManager();

  //===--------------------------------------------------------------------===//
  // Operation Access
  //===--------------------------------------------------------------------===//

  /// Get the operation this analysis manager is for.
  [[nodiscard]] Operation* getOperation() const { return operation_; }

  /// Get the context.
  [[nodiscard]] MLIRContext* getContext() const;

private:
  Operation* operation_;
  std::unordered_map<AnalysisKey, std::unique_ptr<Analysis>,
                     AnalysisKeyHash> analyses_;
};

//===----------------------------------------------------------------------===//
// Common Analyses
//===----------------------------------------------------------------------===//

/// DominanceInfo - Dominance analysis for CFG.
class DominanceInfo : public Analysis {
public:
  /// Compute dominance information.
  void compute(AnalysisManager* am);

  /// Check if block A dominates block B.
  [[nodiscard]] bool dominates(Block* a, Block* b) const;

  /// Check if a value dominates a use.
  [[nodiscard]] bool dominates(Value value, Operation* use) const;

  /// Invalidate the analysis.
  void invalidate() {
    valid_ = false;
    // Clear internal data
  }

private:
  // Simplified dominance info
  // In a full implementation, this would store dominator trees
};

/// SymbolTableInfo - Symbol table analysis.
class SymbolTableInfo : public Analysis {
public:
  /// Compute symbol table information.
  void compute(AnalysisManager* am);

  /// Look up a symbol by name.
  [[nodiscard]] Operation* lookup(StringRef name) const;

  /// Add a symbol to the table.
  void addSymbol(Operation* op);

  /// Remove a symbol from the table.
  void removeSymbol(Operation* op);

private:
  std::unordered_map<std::string, Operation*> symbols_;
};

} // namespace mini_mlir

#endif // MINI_MLIR_PASS_ANALYSISMANAGER_H
