//===- Operation.cpp - SSA Operation Implementation ----------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/Support/ADT/SmallVector.h"

#include <iostream>
#include <sstream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// ResultStorage Implementation
//===----------------------------------------------------------------------===//

void ResultStorage::init(ArrayRef<Type> types, Operation* owner) {
  types_.assign(types.begin(), types.end());
  resultStorages_.reserve(types.size());
  for (unsigned i = 0; i < types.size(); ++i) {
    resultStorages_.push_back(
        std::make_unique<OpResultStorage>(types[i], owner, i));
  }
}

Value ResultStorage::getResult(unsigned i) const {
  assert(i < resultStorages_.size() && "result index out of range");
  return OpResult::get(resultStorages_[i].get());
}

//===----------------------------------------------------------------------===//
// Operation Implementation
//===----------------------------------------------------------------------===//

Operation* Operation::create(MLIRContext* ctx, StringRef name,
                             ArrayRef<Value> operands,
                             ArrayRef<Type> resultTypes,
                             ArrayRef<NamedAttribute> attributes) {
  // Allocate memory for operation
  void* raw = ::operator new(sizeof(Operation));
  auto* op = new (raw) Operation(ctx, name, resultTypes);

  // Initialize operands
  op->operands_.init(operands);

  // Initialize attributes
  if (!attributes.empty()) {
    op->attributes_ = DictionaryAttr::get(ctx, attributes);
  }

  return op;
}

void Operation::destroy(Operation* op) {
  if (op) {
    op->~Operation();
    ::operator delete(op);
  }
}

Operation::Operation(MLIRContext* ctx, StringRef name,
                     ArrayRef<Type> resultTypes)
    : context_(ctx), name_(ctx->copyString(name)), attributes_() {
  results_.init(resultTypes, this);
}

Operation::~Operation() {
  // Clean up regions
  regions_.clear();
}

void Operation::setOperand(unsigned i, Value value) {
  Value oldValue = operands_.get(i);
  if (oldValue.isValid()) {
    const_cast<ValueStorageBase*>(
      static_cast<const ValueStorageBase*>(oldValue.getAsOpaquePointer())
    )->uses.removeUse(this, i);
  }
  operands_.set(i, value);
  if (value.isValid()) {
    const_cast<ValueStorageBase*>(
      static_cast<const ValueStorageBase*>(value.getAsOpaquePointer())
    )->uses.addUse(this, i);
  }
}

unsigned Operation::getNumAttributes() const {
  if (!attributes_.isValid()) return 0;
  return attributes_.size();
}

Attribute Operation::getAttribute(StringRef name) const {
  if (!attributes_.isValid()) return Attribute();
  return attributes_.get(name);
}

bool Operation::hasAttribute(StringRef name) const {
  if (!attributes_.isValid()) return false;
  return attributes_.contains(name);
}

void Operation::setAttribute(StringRef name, Attribute value) {
  SmallVector<NamedAttribute, 4> newAttrs;
  bool replaced = false;

  if (attributes_.isValid()) {
    auto existing = attributes_.getValues();
    for (const auto& attr : existing) {
      if (attr.getName() == name) {
        newAttrs.push_back(NamedAttribute(name, value));
        replaced = true;
      } else {
        newAttrs.push_back(attr);
      }
    }
  }

  if (!replaced) {
    newAttrs.push_back(NamedAttribute(name, value));
  }

  attributes_ = DictionaryAttr::get(context_, newAttrs);
}

DictionaryAttr Operation::getAttrDictionary() const {
  return attributes_;
}

Region& Operation::getRegion(unsigned i) {
  assert(i < regions_.size() && "region index out of range");
  return *regions_[i];
}

const Region& Operation::getRegion(unsigned i) const {
  assert(i < regions_.size() && "region index out of range");
  return *regions_[i];
}

void Operation::addRegion(std::unique_ptr<Region> region) {
  regions_.push_back(std::move(region));
}

Region* Operation::getParentRegion() const {
  return parentBlock_ ? parentBlock_->getParent() : nullptr;
}

void Operation::remove() {
  if (parentBlock_) {
    parentBlock_->remove(this);
  }
}

void Operation::erase() {
  if (parentBlock_) {
    parentBlock_->erase(this);
  } else {
    destroy(this);
  }
}

void Operation::print(raw_ostream& os) const {
  // Print results
  if (getNumResults() > 0) {
    for (unsigned i = 0; i < getNumResults(); ++i) {
      if (i > 0) os << ", ";
      os << "%result" << i;
    }
    os << " = ";
  }

  // Print operation name
  os << name_;

  // Print operands
  if (getNumOperands() > 0) {
    os << "(";
    for (unsigned i = 0; i < getNumOperands(); ++i) {
      if (i > 0) os << ", ";
      Value operand = getOperand(i);
      if (operand.isValid()) {
        operand.print(os);
      } else {
        os << "<<NULL>>";
      }
    }
    os << ")";
  }

  // Print result types
  if (getNumResults() > 0) {
    os << " : ";
    for (unsigned i = 0; i < getNumResults(); ++i) {
      if (i > 0) os << ", ";
      getResultTypes()[i].print(os);
    }
  }

  // Print attributes
  if (attributes_.isValid() && attributes_.size() > 0) {
    os << " " << attributes_;
  }

  // Print regions
  if (!regions_.empty()) {
    os << " (";
    for (size_t i = 0; i < regions_.size(); ++i) {
      if (i > 0) os << ", ";
      os << "region";
    }
    os << ")";
  }
}

void Operation::dump() const {
  print(std::cerr);
  std::cerr << std::endl;
}

} // namespace mini_mlir
