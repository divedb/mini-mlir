//===- DialectConversion.cpp - Dialect Conversion Framework ----*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the dialect conversion framework.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Conversion/DialectConversion.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// TypeConverter Implementation
//===----------------------------------------------------------------------===//

std::optional<Value> TypeConverter::materializeConversion(
    ConversionPatternRewriter& rewriter, Value value, Type type) const {
  for (const auto& callback : materializationCallbacks_) {
    if (auto result = callback(rewriter, value, type)) {
      return result;
    }
  }
  return std::nullopt;
}

//===----------------------------------------------------------------------===//
// ConversionPatternRewriter Implementation
//===----------------------------------------------------------------------===//

Type ConversionPatternRewriter::convertType(Type type) const {
  if (typeConverter_) {
    return typeConverter_->convertType(type);
  }
  return type;
}

bool ConversionPatternRewriter::convertBlockSignature(Block* block) {
  if (!typeConverter_) {
    return false;
  }

  bool modified = false;
  for (unsigned i = 0; i < block->getNumArguments(); ++i) {
    BlockArgument* arg = block->getArgument(i);
    Type originalType = arg->getType();
    Type convertedType = typeConverter_->convertType(originalType);

    if (convertedType.isValid() && convertedType != originalType) {
      // Store original type
      originalArgTypes_[arg] = originalType;

      // Convert the argument type
      typeConverter_->convertBlockArgument(arg, convertedType);
      modified = true;
    }
  }

  return modified;
}

Type ConversionPatternRewriter::getOriginalBlockArgumentType(
    BlockArgument* arg) const {
  auto it = originalArgTypes_.find(arg);
  if (it != originalArgTypes_.end()) {
    return it->second;
  }
  return arg->getType();
}

//===----------------------------------------------------------------------===//
// ConversionPattern Implementation
//===----------------------------------------------------------------------===//

bool ConversionPattern::matchAndRewrite(Operation* op,
                                        PatternRewriter& rewriter) const {
  // Try to cast to ConversionPatternRewriter  
  if (auto* convRewriter = dynamic_cast<ConversionPatternRewriter*>(&rewriter)) {
    return succeeded(matchAndRewrite(op, *convRewriter));
  }
  return false;
}

//===----------------------------------------------------------------------===//
// ConversionTarget Implementation
//===----------------------------------------------------------------------===//

bool ConversionTarget::isLegal(Operation* op) const {
  StringRef opName = op->getName();

  // Check if explicitly marked illegal
  if (illegalOps_.count(opName.str())) {
    return false;
  }

  // Check if explicitly marked legal
  if (legalOps_.count(opName.str())) {
    return true;
  }

  // Check for dynamic legality
  auto it = dynamicLegalOps_.find(opName.str());
  if (it != dynamicLegalOps_.end()) {
    return it->second(op);
  }

  // Check dialect legality
  size_t dotPos = opName.find('.');
  if (dotPos != StringRef::npos) {
    StringRef dialectName = opName.substr(0, dotPos);
    if (isDialectLegal(dialectName)) {
      return true;
    }
  }

  // Default: illegal
  return false;
}

//===----------------------------------------------------------------------===//
// DialectConversionDriver Implementation
//===----------------------------------------------------------------------===//

DialectConversionDriver::DialectConversionDriver(
    const ConversionTarget& target, const TypeConverter& typeConverter,
    const std::vector<const Pattern*>& patterns)
    : target_(target), typeConverter_(typeConverter), patterns_(patterns),
      rewriter_(target.getContext(), &typeConverter) {}

LogicalResult DialectConversionDriver::convertRegion(Region& region) {
  // Process blocks in the region
  for (auto& blockPtr : region.getBlocks()) {
    Block* block = blockPtr.get();
    // Process nested regions within this block's operations first (post-order)
    for (unsigned i = 0; i < block->getOperations().size(); ++i) {
      auto& opPtr = block->getOperations()[i];
      Operation* op = opPtr.get();
      for (unsigned r = 0; r < op->getNumRegions(); ++r) {
        convertRegion(op->getRegion(r));
      }
      // Now try to convert this operation
      if (!target_.isLegal(op)) {
        if (failed(convertOperation(op))) {
          // Failed to convert
        }
      }
    }
  }
  return success();
}

LogicalResult DialectConversionDriver::convertOperation(Operation* op) {
  StringRef opName = op->getName();
  // Find a matching pattern
  for (const Pattern* pattern : patterns_) {
    // Skip if this pattern's root kind doesn't match the op
    StringRef rootKind = pattern->getRootKind();
    if (!rootKind.empty() && rootKind != opName) {
      continue;
    }

    // Try as ConversionPattern first
    if (auto* convPattern = dynamic_cast<const ConversionPattern*>(pattern)) {
      ConversionPatternRewriter rewriter(op->getContext(), &typeConverter_);
      if (succeeded(convPattern->matchAndRewrite(op, rewriter))) {
        return success();
      }
      continue;
    }

    // Try as regular Pattern
    PatternRewriter rewriter(op->getContext());
    if (pattern->matchAndRewrite(op, rewriter)) {
      return success();
    }
  }

  // No pattern found
  return failure();
}

void DialectConversionDriver::convertBlockSignatures(Region& region) {
  for (auto& block : region.getBlocks()) {
    rewriter_.convertBlockSignature(block.get());
  }
}

LogicalResult DialectConversionDriver::run(Operation* op) {
  // Walk the operation tree in post-order, converting illegal ops
  for (unsigned i = 0; i < op->getNumRegions(); ++i) {
    if (failed(convertRegion(op->getRegion(i)))) {
      return failure();
    }
  }

  // Convert block signatures
  for (unsigned i = 0; i < op->getNumRegions(); ++i) {
    convertBlockSignatures(op->getRegion(i));
  }

  return success();
}

//===----------------------------------------------------------------------===//
// Helper Functions Implementation
//===----------------------------------------------------------------------===//

LogicalResult applyFullConversion(Operation* op, const ConversionTarget& target,
                                  const TypeConverter& typeConverter,
                                  const RewritePatternSet& patterns) {
  // Get raw pattern pointers
  std::vector<const Pattern*> patternPtrs;
  for (const auto& pattern : patterns.getPatterns()) {
    patternPtrs.push_back(pattern.get());
  }

  DialectConversionDriver driver(target, typeConverter, patternPtrs);
  LogicalResult result = driver.run(op);

  if (failed(result)) {
    return failure();
  }

  // Verify all operations are now legal
  bool allLegal = true;
  op->walk([&](Operation* current) {
    if (!target.isLegal(current)) {
      allLegal = false;
    }
  });

  return allLegal ? success() : failure();
}

LogicalResult applyPartialConversion(Operation* op, const ConversionTarget& target,
                                     const TypeConverter& typeConverter,
                                     const RewritePatternSet& patterns) {
  // Get raw pattern pointers
  std::vector<const Pattern*> patternPtrs;
  for (const auto& pattern : patterns.getPatterns()) {
    patternPtrs.push_back(pattern.get());
  }

  DialectConversionDriver driver(target, typeConverter, patternPtrs);
  return driver.run(op);
}

} // namespace mini_mlir
