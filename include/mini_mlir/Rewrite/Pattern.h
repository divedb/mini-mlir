//===- Pattern.h - Rewrite Patterns -----------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Pattern infrastructure for IR rewrites.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_REWRITE_PATTERN_H
#define MINI_MLIR_REWRITE_PATTERN_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Value.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace mini_mlir {

class Operation;
class Block;
class Region;
class MLIRContext;
class PatternRewriter;
class PatternApplicator;

//===----------------------------------------------------------------------===//
// PatternBenefit - Cost model for patterns
//===----------------------------------------------------------------------===//

/// PatternBenefit - Represents the benefit of applying a pattern.
/// Higher benefit patterns are preferred when multiple patterns match.
class PatternBenefit {
public:
  /// Maximum benefit value.
  static constexpr unsigned MAX_BENEFIT = 65535;

  /// Create a benefit with the given value.
  explicit PatternBenefit(unsigned value = 0) : value_(std::min(value, MAX_BENEFIT)) {}

  /// Get the benefit value.
  [[nodiscard]] unsigned getValue() const { return value_; }

  /// Comparison operators.
  bool operator<(const PatternBenefit& other) const { return value_ < other.value_; }
  bool operator>(const PatternBenefit& other) const { return value_ > other.value_; }
  bool operator<=(const PatternBenefit& other) const { return value_ <= other.value_; }
  bool operator>=(const PatternBenefit& other) const { return value_ >= other.value_; }
  bool operator==(const PatternBenefit& other) const { return value_ == other.value_; }
  bool operator!=(const PatternBenefit& other) const { return value_ != other.value_; }

private:
  unsigned value_;
};

//===----------------------------------------------------------------------===//
// Pattern - Base class for all rewrite patterns
//===----------------------------------------------------------------------===//

/// Pattern - Base class for all rewrite patterns.
///
/// A Pattern describes:
/// - What operations it matches
/// - The benefit (cost) of applying it
/// - How to rewrite matched operations
class Pattern {
public:
  virtual ~Pattern() = default;

  /// Get the root operation kind that this pattern matches.
  /// If empty, matches any operation.
  [[nodiscard]] StringRef getRootKind() const { return rootKind_; }

  /// Get the benefit of this pattern.
  [[nodiscard]] PatternBenefit getBenefit() const { return benefit_; }

  /// Check if this pattern can match the given operation.
  [[nodiscard]] virtual bool canMatch(Operation* op) const { return true; }

  /// Try to match and rewrite the given operation.
  /// Returns true if the pattern was applied successfully.
  virtual bool matchAndRewrite(Operation* op, PatternRewriter& rewriter) const = 0;

  /// Get a human-readable name for this pattern.
  [[nodiscard]] virtual StringRef getName() const { return "Pattern"; }

protected:
  /// Create a pattern that matches operations of the given kind.
  explicit Pattern(StringRef rootKind, PatternBenefit benefit = PatternBenefit(1))
      : rootKind_(rootKind), benefit_(benefit) {}

  /// Create a pattern that matches any operation.
  explicit Pattern(PatternBenefit benefit = PatternBenefit(1))
      : benefit_(benefit) {}

private:
  StringRef rootKind_;
  PatternBenefit benefit_;
};

//===----------------------------------------------------------------------===//
// RewritePattern - A pattern that rewrites operations
//===----------------------------------------------------------------------===//

/// RewritePattern - A pattern that matches and rewrites operations.
///
/// This is the most common pattern type. It provides separate match and
/// rewrite methods for cleaner code organization.
class RewritePattern : public Pattern {
public:
  /// Match the given operation.
  /// Returns success if the pattern matches.
  virtual bool match(Operation* op) const = 0;

  /// Rewrite the matched operation.
  virtual void rewrite(Operation* op, PatternRewriter& rewriter) const = 0;

  /// Match and rewrite in one step (default implementation calls match/rewrite).
  bool matchAndRewrite(Operation* op, PatternRewriter& rewriter) const override {
    if (match(op)) {
      rewrite(op, rewriter);
      return true;
    }
    return false;
  }

protected:
  using Pattern::Pattern;
};

//===----------------------------------------------------------------------===//
// OpRewritePattern - Pattern that matches specific operation type
//===----------------------------------------------------------------------===//

/// OpRewritePattern - A rewrite pattern that matches a specific operation type.
///
/// @tparam OpT The operation type to match.
template <typename OpT>
class OpRewritePattern : public RewritePattern {
public:
  explicit OpRewritePattern(PatternBenefit benefit = PatternBenefit(1))
      : RewritePattern(OpT::getOperationName(), benefit) {}

  /// Match the operation (already typed as OpT).
  virtual bool match(OpT op) const = 0;

  /// Rewrite the matched operation.
  virtual void rewrite(OpT op, PatternRewriter& rewriter) const = 0;

  /// Match any operation (casts to OpT).
  bool match(Operation* op) const override {
    if (op->getName() != OpT::getOperationName()) {
      return false;
    }
    return match(OpT(op));
  }

  /// Rewrite with typed operation.
  void rewrite(Operation* op, PatternRewriter& rewriter) const override {
    rewrite(OpT(op), rewriter);
  }
};

//===----------------------------------------------------------------------===//
// OpConversionPattern - Pattern for dialect conversion
//===----------------------------------------------------------------------===//

/// OpConversionPattern - A pattern for converting operations from one
/// dialect to another.
template <typename SourceOp, typename TargetOp>
class OpConversionPattern : public OpRewritePattern<SourceOp> {
public:
  explicit OpConversionPattern(PatternBenefit benefit = PatternBenefit(1))
      : OpRewritePattern<SourceOp>(benefit) {}

  /// Convert the source operation to the target operation.
  virtual void convert(SourceOp src, PatternRewriter& rewriter) const = 0;

  /// Rewrite just calls convert.
  void rewrite(SourceOp op, PatternRewriter& rewriter) const override {
    convert(op, rewriter);
  }
};

//===----------------------------------------------------------------------===//
// PatternSet - Collection of patterns
//===----------------------------------------------------------------------===//

/// PatternSet - A collection of patterns for use with a pattern applicator.
class PatternSet {
public:
  PatternSet() = default;

  /// Add a pattern to the set.
  PatternSet& add(std::unique_ptr<Pattern> pattern) {
    patterns_.push_back(std::move(pattern));
    return *this;
  }

  /// Add a pattern by type.
  template <typename PatternT, typename... Args>
  PatternSet& add(Args&&... args) {
    patterns_.push_back(std::make_unique<PatternT>(std::forward<Args>(args)...));
    return *this;
  }

  /// Get all patterns.
  [[nodiscard]] const std::vector<std::unique_ptr<Pattern>>& getPatterns() const {
    return patterns_;
  }

  /// Take all patterns (moves them out).
  std::vector<std::unique_ptr<Pattern>> takePatterns() {
    return std::move(patterns_);
  }

  /// Get the number of patterns.
  [[nodiscard]] size_t size() const { return patterns_.size(); }

  /// Check if empty.
  [[nodiscard]] bool empty() const { return patterns_.empty(); }

  /// Clear all patterns.
  void clear() { patterns_.clear(); }

private:
  std::vector<std::unique_ptr<Pattern>> patterns_;
};

//===----------------------------------------------------------------------===//
// PatternInfo - Metadata about a pattern
//===----------------------------------------------------------------------===//

/// PatternInfo - Metadata about a registered pattern.
struct PatternInfo {
  StringRef name;
  StringRef rootKind;
  PatternBenefit benefit;

  PatternInfo(StringRef n, StringRef root, PatternBenefit b)
      : name(n), rootKind(root), benefit(b) {}
};

//===----------------------------------------------------------------------===//
// PatternRegistry - Global registry for patterns
//===----------------------------------------------------------------------===//

/// PatternRegistry - Registry for patterns, used by the greedy rewriter.
class PatternRegistry {
public:
  /// Register a pattern.
  void registerPattern(std::unique_ptr<Pattern> pattern) {
    patterns_.push_back(std::move(pattern));
  }

  /// Register a pattern by type.
  template <typename PatternT, typename... Args>
  void registerPattern(Args&&... args) {
    patterns_.push_back(std::make_unique<PatternT>(std::forward<Args>(args)...));
  }

  /// Get all patterns for a given root kind.
  [[nodiscard]] std::vector<const Pattern*> getPatternsFor(
      StringRef rootKind) const {
    std::vector<const Pattern*> result;
    for (const auto& pattern : patterns_) {
      if (pattern->getRootKind().empty() || pattern->getRootKind() == rootKind) {
        result.push_back(pattern.get());
      }
    }
    return result;
  }

  /// Get all patterns.
  [[nodiscard]] const std::vector<std::unique_ptr<Pattern>>& getAllPatterns() const {
    return patterns_;
  }

  /// Get the global pattern registry.
  static PatternRegistry& getGlobalRegistry() {
    static PatternRegistry registry;
    return registry;
  }

private:
  std::vector<std::unique_ptr<Pattern>> patterns_;
};

//===----------------------------------------------------------------------===//
// Canonicalization Patterns
//===----------------------------------------------------------------------===//

/// GetCanonicalizationPatterns - Get the canonicalization patterns for an
/// operation.
///
/// This is called by the greedy rewriter to get the set of patterns that
/// should be applied to canonicalize an operation.
void getCanonicalizationPatterns(StringRef opName, PatternSet& patterns);

/// RegisterCanonicalizationPattern - Register a canonicalization pattern.
template <typename PatternT, typename... Args>
void registerCanonicalizationPattern(Args&&... args) {
  PatternRegistry::getGlobalRegistry().registerPattern<PatternT>(
      std::forward<Args>(args)...);
}

} // namespace mini_mlir

#endif // MINI_MLIR_REWRITE_PATTERN_H
