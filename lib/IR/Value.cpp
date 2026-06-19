//===- Value.cpp - SSA Value Implementation -------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Value.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"

#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Value Implementation
//===----------------------------------------------------------------------===//

Type Value::getType() const {
  if (!storage_) return Type();
  return static_cast<const ValueStorageBase*>(storage_)->type;
}

ValueKind Value::getKind() const {
  if (!storage_) return ValueKind::BlockArgument;
  return static_cast<const ValueStorageBase*>(storage_)->kind;
}

Operation* Value::getDefiningOp() const {
  if (!storage_) return nullptr;
  if (isa<OpResult>()) {
    return static_cast<const OpResultStorage*>(storage_)->owner;
  }
  return nullptr;
}

Block* Value::getParentBlock() const {
  if (!storage_) return nullptr;
  if (isa<BlockArgument>()) {
    return static_cast<const BlockArgumentStorage*>(storage_)->owner;
  }
  if (isa<OpResult>()) {
    Operation* op = static_cast<const OpResultStorage*>(storage_)->owner;
    return op ? op->getParentBlock() : nullptr;
  }
  return nullptr;
}

void Value::replaceAllUsesWith(Value newValue) {
  if (!storage_) return;
  static_cast<ValueStorageBase*>(storage_)->uses.replaceAllUsesWith(newValue);
}

bool Value::isUsed() const {
  if (!storage_) return false;
  return !static_cast<const ValueStorageBase*>(storage_)->uses.empty();
}

unsigned Value::getNumUses() const {
  if (!storage_) return 0;
  return static_cast<const ValueStorageBase*>(storage_)->uses.size();
}

void Value::print(raw_ostream& os) const {
  if (!storage_) {
    os << "<<NULL VALUE>>";
    return;
  }

  if (isa<BlockArgument>()) {
    BlockArgument arg = cast<BlockArgument>();
    os << "%arg" << arg.getArgNumber();
  } else if (isa<OpResult>()) {
    OpResult result = cast<OpResult>();
    os << "%res" << result.getResultNumber();
  } else {
    os << "<<UNKNOWN VALUE>>";
  }
}

void Value::dump() const {
  print(std::cerr);
  std::cerr << std::endl;
}

//===----------------------------------------------------------------------===//
// UseList Implementation
//===----------------------------------------------------------------------===//

void UseList::addUse(Operation* op, unsigned operandIndex) {
  uses_.emplace_back(op, operandIndex);
}

void UseList::removeUse(Operation* op, unsigned operandIndex) {
  auto it = std::find(uses_.begin(), uses_.end(), std::make_pair(op, operandIndex));
  if (it != uses_.end()) {
    uses_.erase(it);
  }
}

void UseList::replaceAllUsesWith(Value newValue) {
  for (auto& use : uses_) {
    Operation* op = use.first;
    unsigned index = use.second;
    op->setOperand(index, newValue);
  }
  uses_.clear();
}

//===----------------------------------------------------------------------===//
// OpResult Implementation
//===----------------------------------------------------------------------===//

Operation* OpResult::getOwner() const {
  if (!storage_) return nullptr;
  return static_cast<const OpResultStorage*>(storage_)->owner;
}

unsigned OpResult::getResultNumber() const {
  if (!storage_) return 0;
  return static_cast<const OpResultStorage*>(storage_)->resultNumber;
}

} // namespace mini_mlir
