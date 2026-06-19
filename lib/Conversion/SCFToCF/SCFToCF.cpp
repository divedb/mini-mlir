//===- SCFToCF.cpp - SCF to CF Conversion ---------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file implements the SCF to CF conversion pass.
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Conversion/SCFToCF/SCFToCF.h"
#include "mini_mlir/Dialect/SCF/SCFDialect.h"
#include "mini_mlir/Dialect/CF/CFDialect.h"
#include "mini_mlir/IR/Module.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/OpBuilder.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/IR/Value.h"
#include "mini_mlir/Support/ADT/SmallVector.h"

#include <cassert>
#include <vector>

namespace mini_mlir {

/// Collect all operations in a region (flattened).
static void collectAllOps(Region& region, std::vector<Operation*>& out) {
  for (auto& block : region.getBlocks())
    for (auto& op : block->getOperations())
      out.push_back(op.get());
}

/// Replace all uses of the for op's results with the given replacements.
static void replaceForOpResults(Operation* forOp,
                                ArrayRef<Value> replacements) {
  Block* parentBlock = forOp->getParentBlock();
  Region* region = parentBlock ? parentBlock->getParent() : nullptr;
  if (!region) return;

  std::vector<Operation*> allOps;
  collectAllOps(*region, allOps);

  for (unsigned i = 0; i < forOp->getNumResults(); ++i) {
    Value oldResult = forOp->getResult(i);
    Value newResult = replacements[i];
    for (Operation* op : allOps) {
      for (unsigned j = 0; j < op->getNumOperands(); ++j) {
        if (op->getOperand(j).getAsOpaquePointer() ==
            oldResult.getAsOpaquePointer())
          op->setOperand(j, newResult);
      }
    }
  }
}

/// Walk all operations in a module's regions and collect scf.for ops.
static void collectForOps(Module* module,
                          std::vector<Operation*>& forOps,
                          Region& region) {
  for (auto& block : region.getBlocks()) {
    for (auto& op : block->getOperations()) {
      Operation* opPtr = op.get();
      if (opPtr->getName() == "scf.for")
        forOps.push_back(opPtr);
      for (unsigned r = 0; r < opPtr->getNumRegions(); ++r)
        collectForOps(module, forOps, opPtr->getRegion(r));
    }
  }
}

static bool convertForOp(Operation* forOp) {
  MLIRContext* ctx = forOp->getContext();
  scf::ForOp forOpWrap(forOp);

  Block* parentBlock = forOp->getParentBlock();
  Region* parentRegion = parentBlock ? parentBlock->getParent() : nullptr;
  if (!parentBlock || !parentRegion)
    return false;

  Value lb = forOpWrap.getLowerBound();
  Value ub = forOpWrap.getUpperBound();
  Value step = forOpWrap.getStep();
  unsigned numIterArgs = forOpWrap.getNumIterArgs();

  SmallVector<Type, 4> resultTypes;
  for (unsigned i = 0; i < forOp->getNumResults(); ++i)
    resultTypes.push_back(forOp->getResultTypes()[i]);

  SmallVector<Value, 4> initValues;
  for (unsigned i = 0; i < numIterArgs; ++i)
    initValues.push_back(forOpWrap.getInitValue(i));

  Type ivType = lb.getType();
  Type i1Type = IntegerType::getI1(ctx);
  Type i32Type = IntegerType::getI32(ctx);

  // Find the for op in the parent block and collect ops after it
  std::vector<Operation*> afterOps;
  {
    auto& ops = parentBlock->getOperations();
    for (auto it = ops.begin(); it != ops.end(); ++it) {
      if (it->get() == forOp) {
        for (++it; it != ops.end(); ++it)
          afterOps.push_back(it->get());
        break;
      }
    }
  }

  auto* exitBlock = new Block();
  for (unsigned i = 0; i < numIterArgs; ++i)
    exitBlock->addArgument(resultTypes[i]);

  for (Operation* op : afterOps)
    exitBlock->push_back(parentBlock->remove(op));

  // Build mapping from old for-body block arguments to new body block arguments
  std::unordered_map<const void*, Value> argMap;
  Block* forBodyBlock = forOpWrap.getEntryBlock();

  // Collect body ops and yield values from the for body
  std::vector<Operation*> bodyOps;
  SmallVector<Value, 4> yieldValues;
  Operation* yieldOp = nullptr;
  if (forBodyBlock) {
    for (auto& opPtr : forBodyBlock->getOperations()) {
      if (opPtr) {
        if (opPtr->getName() == "scf.yield") {
          yieldOp = opPtr.get();
          for (unsigned i = 0; i < yieldOp->getNumOperands(); ++i)
            yieldValues.push_back(yieldOp->getOperand(i));
        } else {
          bodyOps.push_back(opPtr.get());
        }
      }
    }
  }

  // Create body block with remapped arguments
  auto* bodyBlock = new Block();
  BlockArgument* bodyIv = bodyBlock->addArgument(ivType);
  if (forBodyBlock && forBodyBlock->getNumArguments() > 0)
    argMap[forBodyBlock->getArgument(0)->getAsOpaquePointer()] = *bodyIv;

  SmallVector<BlockArgument*, 4> bodyIterArgs;
  for (unsigned i = 0; i < numIterArgs; ++i) {
    bodyIterArgs.push_back(bodyBlock->addArgument(resultTypes[i]));
    if (forBodyBlock && 1 + i < forBodyBlock->getNumArguments())
      argMap[forBodyBlock->getArgument(1 + i)->getAsOpaquePointer()] = *bodyIterArgs[i];
  }

  // Move body ops, remapping their operands
  for (Operation* bodyOp : bodyOps) {
    for (unsigned j = 0; j < bodyOp->getNumOperands(); ++j) {
      auto it = argMap.find(bodyOp->getOperand(j).getAsOpaquePointer());
      if (it != argMap.end())
        bodyOp->setOperand(j, it->second);
    }
    if (forBodyBlock) {
      forBodyBlock->remove(bodyOp);
      bodyBlock->push_back(bodyOp);
    }
  }

  // Create header block
  auto* headerBlock = new Block();
  headerBlock->addArgument(ivType);
  SmallVector<BlockArgument*, 4> headerIterArgs;
  for (unsigned i = 0; i < numIterArgs; ++i)
    headerIterArgs.push_back(headerBlock->addArgument(resultTypes[i]));

  // Insert blocks into parent region
  parentRegion->push_back(headerBlock);
  parentRegion->push_back(bodyBlock);
  parentRegion->push_back(exitBlock);

  // Replace uses of for op results with exit block args
  if (numIterArgs > 0) {
    SmallVector<Value, 4> exitReplacements;
    for (unsigned i = 0; i < numIterArgs; ++i)
      exitReplacements.push_back(*exitBlock->getArgument(i));
    replaceForOpResults(forOp, exitReplacements);
  }

  // Create preheader branch: cf.br ^header(lb, inits...)
  SmallVector<Value, 4> preheaderOperands;
  preheaderOperands.push_back(lb);
  for (Value v : initValues)
    preheaderOperands.push_back(v);

  auto* brToHeader = Operation::create(ctx, "cf.br",
                                       preheaderOperands, {});
  brToHeader->addSuccessor(headerBlock);
  parentBlock->push_back(brToHeader);
  forOp->remove();
  Operation::destroy(forOp);

  // Populate header block
  OpBuilder builder(ctx);
  builder.setInsertionPointToEnd(headerBlock);

  auto* cmpOp = builder.create("arith.cmpi",
    {*headerBlock->getArgument(0), ub}, i1Type,
    {NamedAttribute("predicate",
      IntegerAttr::get(ctx, i32Type, 2))}); // slt

  SmallVector<Value, 4> condBrOperands;
  condBrOperands.push_back(cmpOp->getResult(0));
  for (unsigned i = 0; i < numIterArgs; ++i)
    condBrOperands.push_back(*headerIterArgs[i]);
  for (unsigned i = 0; i < numIterArgs; ++i)
    condBrOperands.push_back(*headerIterArgs[i]);

  auto* condBrOp = Operation::create(ctx, "cf.cond_br", condBrOperands, {},
    {NamedAttribute("num_true_operands",
      IntegerAttr::get(ctx, i32Type, numIterArgs))});
  condBrOp->addSuccessor(bodyBlock);
  condBrOp->addSuccessor(exitBlock);
  builder.getBlock()->push_back(condBrOp);

  // Populate body block with addi and back-edge branch
  builder.setInsertionPointToEnd(bodyBlock);

  auto* nextIvOp = builder.create("arith.addi",
    {*bodyBlock->getArgument(0), step}, ivType, {});

  SmallVector<Value, 4> backEdgeOperands;
  backEdgeOperands.push_back(nextIvOp->getResult(0));
  for (Value v : yieldValues)
    backEdgeOperands.push_back(v);

  auto* backEdgeBr = Operation::create(ctx, "cf.br",
                                       backEdgeOperands, {});
  backEdgeBr->addSuccessor(headerBlock);
  builder.getBlock()->push_back(backEdgeBr);

  return true;
}

bool convertSCFToCF(Module* module) {
  if (!module)
    return false;

  std::vector<Operation*> forOps;
  collectForOps(module, forOps, module->getBody());

  // Process in reverse order so inner loops are converted first
  for (auto it = forOps.rbegin(); it != forOps.rend(); ++it) {
    if (!convertForOp(*it))
      return false;
  }

  return true;
}

} // namespace mini_mlir
