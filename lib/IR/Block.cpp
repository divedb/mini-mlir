//===- Block.cpp - Basic Block Implementation -----------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Region.h"

#include <iostream>
#include <sstream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Block Implementation
//===----------------------------------------------------------------------===//

Block::~Block() {
  clear();
}

std::vector<Type> Block::getArgumentTypes() const {
  std::vector<Type> types;
  types.reserve(arguments_.size());
  for (const auto& arg : arguments_) {
    types.push_back(arg->getType());
  }
  return types;
}

BlockArgument* Block::addArgument(Type type) {
  auto* storage = new BlockArgumentStorage(type, this);
  auto* arg = new BlockArgument(storage);
  arguments_.emplace_back(arg);
  return arg;
}

Block* BlockArgument::getOwner() const {
  if (!storage_) return nullptr;
  return static_cast<const BlockArgumentStorage*>(storage_)->owner;
}

void Block::addArguments(ArrayRef<Type> types) {
  for (Type type : types) {
    addArgument(type);
  }
}

void Block::push_back(Operation* op) {
  assert(op->getParentBlock() == nullptr && "operation already has a parent block");
  op->parentBlock_ = this;
  operations_.emplace_back(op);
}

void Block::push_front(Operation* op) {
  assert(op->getParentBlock() == nullptr && "operation already has a parent block");
  op->parentBlock_ = this;
  operations_.emplace(operations_.begin(), std::unique_ptr<Operation>(op));
}

void Block::insert(Operation* before, Operation* op) {
  assert(op->getParentBlock() == nullptr && "operation already has a parent block");

  auto it = std::find_if(operations_.begin(), operations_.end(),
                         [before](const std::unique_ptr<Operation>& ptr) {
                           return ptr.get() == before;
                         });

  op->parentBlock_ = this;
  operations_.emplace(it, std::unique_ptr<Operation>(op));
}

Operation* Block::remove(Operation* op) {
  assert(op->getParentBlock() == this && "operation not in this block");

  auto it = std::find_if(operations_.begin(), operations_.end(),
                         [op](const std::unique_ptr<Operation>& ptr) {
                           return ptr.get() == op;
                         });

  if (it != operations_.end()) {
    op->parentBlock_ = nullptr;
    Operation* result = it->release();
    operations_.erase(it);
    return result;
  }
  return nullptr;
}

void Block::erase(Operation* op) {
  Operation* removed = remove(op);
  if (removed) {
    Operation::destroy(removed);
  }
}

void Block::clear() {
  arguments_.clear();
  operations_.clear();
}

bool Block::isEntryBlock() const {
  return parent_ && parent_->getEntryBlock() == this;
}

void Block::print(raw_ostream& os) const {
  if (!label_.empty()) {
    os << "^" << label_;
  } else {
    os << "^bb";
  }

  // Print arguments
  if (!arguments_.empty()) {
    os << "(";
    for (size_t i = 0; i < arguments_.size(); ++i) {
      if (i > 0) os << ", ";
      os << "%arg" << i << " : ";
      arguments_[i]->getType().print(os);
    }
    os << ")";
  }

  os << ":\n";

  // Print operations
  for (const auto& op : operations_) {
    os << "  ";
    op->print(os);
    os << "\n";
  }
}

void Block::dump() const {
  print(std::cerr);
}

unsigned Block::getNumSuccessors() const {
  if (operations_.empty()) return 0;
  return operations_.back()->getNumSuccessors();
}

Block* Block::getSuccessor(unsigned i) const {
  if (operations_.empty()) return nullptr;
  return operations_.back()->getSuccessor(i);
}

//===----------------------------------------------------------------------===//
// BlockArgument Implementation
//===----------------------------------------------------------------------===//

unsigned BlockArgument::getArgNumber() const {
  Block* owner = getOwner();
  if (!owner) return 0;

  const auto& args = owner->getArguments();
  for (size_t i = 0; i < args.size(); ++i) {
    if (args[i].get()->storage_ == this->storage_) {
      return static_cast<unsigned>(i);
    }
  }
  return 0;
}

} // namespace mini_mlir
