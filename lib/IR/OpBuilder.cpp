//===- OpBuilder.cpp - Operation Builder Implementation --------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the OpBuilder class.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/OpBuilder.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Module.h"

#include <cassert>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// OpBuilder Implementation
//===----------------------------------------------------------------------===//

OpBuilder::OpBuilder(MLIRContext* ctx) : context_(ctx) {
  assert(ctx && "context cannot be null");
}

OpBuilder::OpBuilder(MLIRContext* ctx, const InsertPoint& ip)
    : context_(ctx), insertionPoint_(ip) {
  assert(ctx && "context cannot be null");
}

OpBuilder::OpBuilder(MLIRContext* ctx, Block* block)
    : context_(ctx), insertionPoint_(block) {
  assert(ctx && "context cannot be null");
  assert(block && "block cannot be null");
}

//===----------------------------------------------------------------------===//
// Insertion Point Management
//===----------------------------------------------------------------------===//

void OpBuilder::setInsertionPoint(Operation* op) {
  assert(op && "expected valid operation");
  Block* block = op->getParentBlock();
  assert(block && "expected operation to be in a block");
  insertionPoint_ = InsertPoint(block, op);
}

void OpBuilder::setInsertionPointAfter(Operation* op) {
  assert(op && "expected valid operation");
  Block* block = op->getParentBlock();
  assert(block && "expected operation to be in a block");
  insertionPoint_ = InsertPoint(block, op->getNextNode());
}

void OpBuilder::setInsertionPointToStart(Block* block) {
  assert(block && "expected valid block");
  Operation* firstOp = block->front();
  insertionPoint_ = InsertPoint(block, firstOp);
}

void OpBuilder::setInsertionPointToEnd(Block* block) {
  assert(block && "expected valid block");
  insertionPoint_ = InsertPoint(block, nullptr);  // nullptr means end of block
}

//===----------------------------------------------------------------------===//
// Operation Creation
//===----------------------------------------------------------------------===//

Operation* OpBuilder::create(StringRef name,
                             ArrayRef<Value> operands,
                             ArrayRef<Type> resultTypes,
                             ArrayRef<NamedAttribute> attributes) {
  Operation* op = Operation::create(context_, name, operands, resultTypes, attributes);
  insert(op);
  notifyListeners(op);
  return op;
}

Operation* OpBuilder::create(StringRef name,
                             ArrayRef<Value> operands,
                             Type resultType,
                             ArrayRef<NamedAttribute> attributes) {
  return create(name, operands, ArrayRef<Type>{resultType}, attributes);
}

Operation* OpBuilder::createAtEnd(Block* block, StringRef name,
                                  ArrayRef<Value> operands,
                                  ArrayRef<Type> resultTypes,
                                  ArrayRef<NamedAttribute> attributes) {
  assert(block && "expected valid block");
  Operation* op = Operation::create(block->getParent() ?
                                      block->getParent()->getParentOp() ?
                                      block->getParent()->getParentOp()->getContext() : nullptr : nullptr,
                                  name, operands, resultTypes, attributes);
  block->push_back(op);
  return op;
}

void OpBuilder::insert(Operation* op) {
  if (!insertionPoint_.isValid()) {
    // No insertion point, operation is created but not inserted
    return;
  }

  Block* block = insertionPoint_.getBlock();
  Operation* insertBefore = insertionPoint_.getInsertBefore();

  if (insertBefore) {
    block->insert(insertBefore, op);
  } else {
    block->push_back(op);
  }
}

void OpBuilder::notifyListeners(Operation* op) {
  for (auto& listener : listeners_) {
    listener(op);
  }
}

//===----------------------------------------------------------------------===//
// Type Creation
//===----------------------------------------------------------------------===//

IntegerType OpBuilder::getIntegerType(unsigned width) const {
  return IntegerType::get(context_, width);
}

IntegerType OpBuilder::getIntegerType(unsigned width, IntegerType::SignednessSemantics signedness) const {
  return IntegerType::get(context_, width, signedness);
}

IntegerType OpBuilder::getSignedIntegerType(unsigned width) const {
  return getIntegerType(width, IntegerType::SignednessSemantics::Signed);
}

IntegerType OpBuilder::getUnsignedIntegerType(unsigned width) const {
  return getIntegerType(width, IntegerType::SignednessSemantics::Unsigned);
}

FloatType OpBuilder::getFloatType(FloatType::FloatSemantics semantics) const {
  return FloatType::get(context_, semantics);
}

IndexType OpBuilder::getIndexType() const {
  return IndexType::get(context_);
}

NoneType OpBuilder::getNoneType() const {
  return NoneType::get(context_);
}

FunctionType OpBuilder::getFunctionType(ArrayRef<Type> inputs,
                                        ArrayRef<Type> results) const {
  return FunctionType::get(context_, inputs, results);
}

TupleType OpBuilder::getTupleType(ArrayRef<Type> elements) const {
  return TupleType::get(context_, elements);
}

VectorType OpBuilder::getVectorType(ArrayRef<int64_t> shape, Type elementType) const {
  return VectorType::get(context_, shape, elementType);
}

RankedTensorType OpBuilder::getRankedTensorType(ArrayRef<int64_t> shape,
                                                Type elementType) const {
  return RankedTensorType::get(context_, shape, elementType);
}

UnrankedTensorType OpBuilder::getUnrankedTensorType(Type elementType) const {
  return UnrankedTensorType::get(context_, elementType);
}

MemRefType OpBuilder::getMemRefType(ArrayRef<int64_t> shape, Type elementType) const {
  return MemRefType::get(context_, shape, elementType);
}

//===----------------------------------------------------------------------===//
// Attribute Creation
//===----------------------------------------------------------------------===//

BoolAttr OpBuilder::getBoolAttr(bool value) const {
  return BoolAttr::get(context_, value);
}

IntegerAttr OpBuilder::getIntegerAttr(Type type, int64_t value) const {
  return IntegerAttr::get(context_, type, value);
}

FloatAttr OpBuilder::getFloatAttr(Type type, double value) const {
  return FloatAttr::get(context_, type, value);
}

StringAttr OpBuilder::getStringAttr(StringRef value) const {
  return StringAttr::get(context_, value);
}

TypeAttr OpBuilder::getTypeAttr(Type type) const {
  return TypeAttr::get(context_, type);
}

ArrayAttr OpBuilder::getArrayAttr(ArrayRef<Attribute> values) const {
  return ArrayAttr::get(context_, values);
}

DictionaryAttr OpBuilder::getDictionaryAttr(ArrayRef<NamedAttribute> values) const {
  return DictionaryAttr::get(context_, values);
}

NamedAttribute OpBuilder::getNamedAttr(StringRef name, Attribute value) const {
  return NamedAttribute(name, value);
}

//===----------------------------------------------------------------------===//
// Block Creation
//===----------------------------------------------------------------------===//

Block* OpBuilder::createBlock(Region* parent, ArrayRef<Type> argTypes) {
  assert(parent && "expected valid parent region");

  Block* block = new Block();
  for (Type type : argTypes) {
    block->addArgument(type);
  }

  parent->push_back(block);
  return block;
}

Block* OpBuilder::createBlock(Block* insertBefore, ArrayRef<Type> argTypes) {
  assert(insertBefore && "expected valid insert before block");

  Region* parent = insertBefore->getParent();
  assert(parent && "expected block to have parent region");

  Block* block = new Block();
  for (Type type : argTypes) {
    block->addArgument(type);
  }

  parent->insert(insertBefore, block);
  return block;
}

} // namespace mini_mlir
