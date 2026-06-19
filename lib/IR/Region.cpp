//===- Region.cpp - Region Implementation ---------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Operation.h"

#include <iostream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Region Implementation
//===----------------------------------------------------------------------===//

Region::~Region() {
  clear();
}

void Region::push_back(Block* block) {
  assert(block->getParent() == nullptr && "block already has a parent region");
  block->parent_ = this;
  blocks_.emplace_back(block);
}

void Region::push_front(Block* block) {
  assert(block->getParent() == nullptr && "block already has a parent region");
  block->parent_ = this;
  blocks_.emplace(blocks_.begin(), std::unique_ptr<Block>(block));
}

void Region::insert(Block* before, Block* block) {
  assert(block->getParent() == nullptr && "block already has a parent region");

  auto it = std::find_if(blocks_.begin(), blocks_.end(),
                         [before](const std::unique_ptr<Block>& ptr) {
                           return ptr.get() == before;
                         });

  block->parent_ = this;
  blocks_.emplace(it, std::unique_ptr<Block>(block));
}

Block* Region::remove(Block* block) {
  assert(block->getParent() == this && "block not in this region");

  auto it = std::find_if(blocks_.begin(), blocks_.end(),
                         [block](const std::unique_ptr<Block>& ptr) {
                           return ptr.get() == block;
                         });

  if (it != blocks_.end()) {
    block->parent_ = nullptr;
    Block* result = it->release();
    blocks_.erase(it);
    return result;
  }
  return nullptr;
}

void Region::erase(Block* block) {
  Block* removed = remove(block);
  delete removed;
}

void Region::clear() {
  blocks_.clear();
}

void Region::print(raw_ostream& os) const {
  os << "{\n";
  for (const auto& block : blocks_) {
    block->print(os);
  }
  os << "}\n";
}

void Region::dump() const {
  print(std::cerr);
}

} // namespace mini_mlir
