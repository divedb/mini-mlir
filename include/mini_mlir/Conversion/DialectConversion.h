//===- DialectConversion.h - Dialect Conversion Framework --*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the dialect conversion framework for lowering operations.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_CONVERSION_DIALECTCONVERSION_H
#define MINI_MLIR_CONVERSION_DIALECTCONVERSION_H

#include "mini_mlir/Rewrite/Pattern.h"
#include "mini_mlir/Rewrite/PatternRewriter.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Value.h"
#include "mini_mlir/Support/Result.h"

#include <cassert>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace mini_mlir {

class Operation;
class Block;
class Region;
class Module;
class MLIRContext;
class ConversionPatternRewriter;
class TypeConverter;

//===----------------------------------------------------------------------===//
// TypeConverter - Converts types between dialects
//===----------------------------------------------------------------------===//

/// TypeConverter - Converts types from one dialect to another.
class TypeConverter {
public:
  TypeConverter() = default;
  virtual ~TypeConverter() = default;

  /// Convert a type to the target dialect.
  /// Returns the converted type, or an invalid type if conversion failed.
  virtual Type convertType(Type type) const { return type; }

  /// Convert a set of types.
  /// Returns true if all types were converted successfully.
  template <typename SmallVectorT>
  bool convertTypes(ArrayRef<Type> types, SmallVectorT& result) const {
    for (Type type : types) {
      Type converted = convertType(type);
      if (!converted.isValid()) {
        return false;
      }
      result.push_back(converted);
    }
    return true;
  }

  /// Signature for materializing a conversion from one type to another.
  using MaterializationCallback =
      std::function<std::optional<Value>(ConversionPatternRewriter& rewriter,
                                         Value value, Type type)>;

  /// Add a materialization callback.
  void addMaterialization(MaterializationCallback callback) {
    materializationCallbacks_.push_back(std::move(callback));
  }

  /// Materialize a conversion from one type to another.
  std::optional<Value> materializeConversion(ConversionPatternRewriter& rewriter,
                                             Value value, Type type) const;

  /// Callback for converting block arguments.
  using ArgConverterCallback =
      std::function<void(BlockArgument* arg, Type type)>;

  /// Set the argument converter callback.
  void setArgConverter(ArgConverterCallback callback) {
    argConverter_ = std::move(callback);
  }

  /// Convert a block argument.
  void convertBlockArgument(BlockArgument* arg, Type type) const {
    if (argConverter_) {
      argConverter_(arg, type);
    }
  }

protected:
  std::vector<MaterializationCallback> materializationCallbacks_;
  ArgConverterCallback argConverter_;
};

//===----------------------------------------------------------------------===//
// ConversionPatternRewriter - Rewriter for dialect conversion
//===----------------------------------------------------------------------===//

/// ConversionPatternRewriter - A rewriter specialized for dialect conversion.
class ConversionPatternRewriter : public RewriterBase {
public:
  explicit ConversionPatternRewriter(MLIRContext* ctx,
                                     const TypeConverter* typeConverter = nullptr)
      : RewriterBase(ctx), typeConverter_(typeConverter) {}

  /// Convert a type using the type converter.
  Type convertType(Type type) const;

  /// Convert a set of types.
  template <typename SmallVectorT>
  bool convertTypes(ArrayRef<Type> types, SmallVectorT& result) const {
    if (typeConverter_) {
      return typeConverter_->convertTypes(types, result);
    }
    for (Type type : types) {
      result.push_back(type);
    }
    return true;
  }

  /// Convert the signature of a block.
  bool convertBlockSignature(Block* block);

  /// Get the original type of a block argument before conversion.
  [[nodiscard]] Type getOriginalBlockArgumentType(BlockArgument* arg) const;

private:
  const TypeConverter* typeConverter_;
  std::unordered_map<BlockArgument*, Type> originalArgTypes_;
};

//===----------------------------------------------------------------------===//
// ConversionPattern - Pattern for dialect conversion
//===----------------------------------------------------------------------===//

/// ConversionPattern - A pattern that converts operations from one dialect to another.
class ConversionPattern : public Pattern {
public:
  explicit ConversionPattern(StringRef rootKind, TypeConverter& typeConverter,
                             PatternBenefit benefit = PatternBenefit(1))
      : Pattern(rootKind, benefit), typeConverter_(typeConverter) {}

  /// Get the type converter.
  [[nodiscard]] TypeConverter& getTypeConverter() const { return typeConverter_; }

  /// Match and rewrite the operation.
  virtual LogicalResult matchAndRewrite(Operation* op,
                                        ConversionPatternRewriter& rewriter) const = 0;

  // Override from Pattern
  bool matchAndRewrite(Operation* op, PatternRewriter& rewriter) const override;

private:
  TypeConverter& typeConverter_;
};

//===----------------------------------------------------------------------===//
// OpConversionPattern - Conversion pattern for specific operation type
//===----------------------------------------------------------------------===//

/// ConversionOpPattern - A conversion pattern for a specific operation type.
/// This is similar to OpConversionPattern in Pattern.h but with type converter support.
template <typename SourceOp>
class ConversionOpPattern : public ConversionPattern {
public:
  explicit ConversionOpPattern(TypeConverter& typeConverter,
                               PatternBenefit benefit = PatternBenefit(1))
      : ConversionPattern(SourceOp::getOperationName(), typeConverter, benefit) {}

  /// Match and rewrite the operation.
  LogicalResult matchAndRewrite(Operation* op,
                                ConversionPatternRewriter& rewriter) const override {
    return matchAndRewrite(SourceOp(op), rewriter);
  }

  /// Match and rewrite the source operation.
  virtual LogicalResult matchAndRewrite(SourceOp op,
                                         ConversionPatternRewriter& rewriter) const {
    if (failed(match(op))) {
      return failure();
    }
    rewrite(op, rewriter);
    return success();
  }

  /// Match the operation.
  virtual LogicalResult match(SourceOp op) const { return success(); }

  /// Rewrite the operation.
  virtual void rewrite(SourceOp op, ConversionPatternRewriter& rewriter) const {}

protected:
  static LogicalResult success() { return LogicalResult::success(); }
  static LogicalResult failure() { return LogicalResult::failure(); }
  static bool failed(LogicalResult result) { return result.failed(); }
  static bool succeeded(LogicalResult result) { return result.succeeded(); }
};

//===----------------------------------------------------------------------===//
// RewritePatternSet - Set of patterns for conversion
//===----------------------------------------------------------------------===//

/// RewritePatternSet - A set of patterns for dialect conversion.
class RewritePatternSet {
public:
  RewritePatternSet() = default;

  /// Add a pattern.
  RewritePatternSet& add(std::unique_ptr<Pattern> pattern) {
    patterns_.push_back(std::move(pattern));
    return *this;
  }

  /// Add a pattern by type.
  template <typename PatternT, typename... Args>
  RewritePatternSet& add(Args&&... args) {
    patterns_.push_back(std::make_unique<PatternT>(std::forward<Args>(args)...));
    return *this;
  }

  /// Get all patterns.
  [[nodiscard]] const std::vector<std::unique_ptr<Pattern>>& getPatterns() const {
    return patterns_;
  }

  /// Take all patterns.
  std::vector<std::unique_ptr<Pattern>> takePatterns() {
    return std::move(patterns_);
  }

private:
  std::vector<std::unique_ptr<Pattern>> patterns_;
};

//===----------------------------------------------------------------------===//
// ConversionTarget - Describes the target dialect for conversion
//===----------------------------------------------------------------------===//

/// ConversionTarget - Describes what operations are legal after conversion.
class ConversionTarget {
public:
  explicit ConversionTarget(MLIRContext* ctx) : context_(ctx) {}

  /// Legality callback for an operation.
  using LegalityCallback = std::function<bool(Operation*)>;

  /// Mark a dialect as legal.
  void addLegalDialect(StringRef dialectName) {
    legalDialects_.insert(dialectName.str());
  }

  /// Mark a dialect as legal by type.
  template <typename DialectT>
  void addLegalDialect() {
    addLegalDialect(DialectT::getDialectNamespace());
  }

  /// Mark all dialects as legal.
  void addLegalDialects() { allDialectsLegal_ = true; }

  /// Mark an operation as legal.
  void addLegalOp(StringRef opName) {
    legalOps_.insert(opName.str());
  }

  /// Mark an operation as legal by type.
  template <typename OpT>
  void addLegalOp() {
    addLegalOp(OpT::getOperationName());
  }

  /// Mark an operation as illegal.
  void addIllegalOp(StringRef opName) {
    illegalOps_.insert(opName.str());
  }

  /// Mark an operation as illegal by type.
  template <typename OpT>
  void addIllegalOp() {
    addIllegalOp(OpT::getOperationName());
  }

  /// Mark an operation as dynamically legal.
  void addDynamicallyLegalOp(StringRef opName, LegalityCallback callback) {
    dynamicLegalOps_[opName.str()] = std::move(callback);
  }

  /// Mark an operation as dynamically legal by type.
  template <typename OpT>
  void addDynamicallyLegalOp(LegalityCallback callback) {
    addDynamicallyLegalOp(OpT::getOperationName(), std::move(callback));
  }

  /// Check if an operation is legal.
  [[nodiscard]] bool isLegal(Operation* op) const;

  /// Check if a dialect is legal.
  [[nodiscard]] bool isDialectLegal(StringRef dialectName) const {
    return allDialectsLegal_ || legalDialects_.count(dialectName.str());
  }

  /// Get the context.
  [[nodiscard]] MLIRContext* getContext() const { return context_; }

private:
  MLIRContext* context_;
  bool allDialectsLegal_ = false;
  std::unordered_set<std::string> legalDialects_;
  std::unordered_set<std::string> legalOps_;
  std::unordered_set<std::string> illegalOps_;
  std::unordered_map<std::string, LegalityCallback> dynamicLegalOps_;
};

//===----------------------------------------------------------------------===//
// DialectConversionDriver - Applies dialect conversion
//===----------------------------------------------------------------------===//

/// DialectConversionDriver - Applies dialect conversion to an operation.
class DialectConversionDriver {
public:
  explicit DialectConversionDriver(const ConversionTarget& target,
                                   const TypeConverter& typeConverter,
                                   const std::vector<const Pattern*>& patterns);

  /// Run the conversion on the given operation.
  LogicalResult run(Operation* op);

private:
  LogicalResult convertOperation(Operation* op);
  LogicalResult convertRegion(Region& region);
  void convertBlockSignatures(Region& region);

  const ConversionTarget& target_;
  const TypeConverter& typeConverter_;
  std::vector<const Pattern*> patterns_;
  ConversionPatternRewriter rewriter_;
};

//===----------------------------------------------------------------------===//
// Helper Functions
//===----------------------------------------------------------------------===//

/// Apply a full dialect conversion.
LogicalResult applyFullConversion(Operation* op,
                                  const ConversionTarget& target,
                                  const TypeConverter& typeConverter,
                                  const RewritePatternSet& patterns);

/// Apply a partial dialect conversion (allows remaining illegal ops).
LogicalResult applyPartialConversion(Operation* op,
                                    const ConversionTarget& target,
                                    const TypeConverter& typeConverter,
                                    const RewritePatternSet& patterns);

} // namespace mini_mlir

#endif // MINI_MLIR_CONVERSION_DIALECTCONVERSION_H
