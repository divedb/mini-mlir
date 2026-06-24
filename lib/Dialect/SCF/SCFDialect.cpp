#include "mini_mlir/Dialect/SCF/SCFDialect.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"

namespace mini_mlir {

SCFDialect::SCFDialect(MLIRContext* context)
    : Dialect(getDialectNamespace(), context, TypeID::get<SCFDialect>()) {}

Operation* SCFDialect::parseOperation(StringRef name,
                                       ArrayRef<Value> operands,
                                       ArrayRef<Type> resultTypes,
                                       ArrayRef<NamedAttribute> attributes) {
  if (name == "scf.for") {
    unsigned numIterArgs = 0;
    for (const auto& attr : attributes) {
      if (attr.getName() == "num_iter_args") {
        if (auto intAttr = attr.getValue().dyn_cast<IntegerAttr>())
          numIterArgs = static_cast<unsigned>(intAttr.getValue());
        break;
      }
    }

    auto* op = Operation::create(getContext(), name, operands, resultTypes, attributes);

    Type ivType = operands.empty() ? IntegerType::getI32(getContext())
                                    : operands[0].getType();
    auto region = std::make_unique<Region>();
    auto* entryBlock = new Block();
    entryBlock->addArgument(ivType);
    for (unsigned i = 0; i < numIterArgs; ++i)
      entryBlock->addArgument(resultTypes[i]);
    region->push_back(entryBlock);
    op->addRegion(std::move(region));

    return op;
  }

  if (name == "scf.yield") {
    return Operation::create(getContext(), name, operands, resultTypes, attributes);
  }

  return nullptr;
}

void SCFDialect::printOperation(Operation* op, raw_ostream& os) const {
  StringRef name = op->getName();

  StringRef opName = name;
  if (opName.starts_with("scf."))
    opName = opName.drop_front(4);

  os << "scf." << opName;

  if (opName == "for") {
    os << " ";
    op->getResult(0).print(os);
    os << " = ";
    op->getOperand(0).print(os);
    os << " to ";
    op->getOperand(1).print(os);
    os << " step ";
    op->getOperand(2).print(os);

    unsigned numIterArgs = 0;
    Attribute numAttr = op->getAttribute("num_iter_args");
    if (auto intAttr = numAttr.dyn_cast<IntegerAttr>())
      numIterArgs = static_cast<unsigned>(intAttr.getValue());

    if (numIterArgs > 0) {
      os << " iter_args(";
      Block* entry = op->getNumRegions() > 0 ? op->getRegion(0).getEntryBlock() : nullptr;
      for (unsigned i = 0; i < numIterArgs; ++i) {
        if (i > 0) os << ", ";
        if (entry && 1 + i < entry->getNumArguments())
          entry->getArgument(1 + i)->print(os);
        else
          os << "%arg" << i;
        os << " = ";
        op->getOperand(3 + i).print(os);
      }
      os << ")";
    }

    os << " -> ";
    if (op->getNumResults() == 1)
      op->getResultTypes()[0].print(os);
    else if (op->getNumResults() > 1) {
      os << "(";
      for (unsigned i = 0; i < op->getNumResults(); ++i) {
        if (i > 0) os << ", ";
        op->getResultTypes()[i].print(os);
      }
      os << ")";
    }

    if (op->getNumRegions() > 0) {
      os << " {\n";
      Region& region = op->getRegion(0);
      for (auto& block : region.getBlocks()) {
        os << "  ";
        block->print(os);
        os << "\n";
      }
      os << "}";
    }
  } else if (opName == "yield") {
    if (op->getNumOperands() > 0) {
      os << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).print(os);
      }
    }
    if (op->getNumOperands() > 0) {
      os << " : ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).getType().print(os);
      }
    }
  } else {
    if (op->getNumOperands() > 0) {
      os << " ";
      for (unsigned i = 0; i < op->getNumOperands(); ++i) {
        if (i > 0) os << ", ";
        op->getOperand(i).print(os);
      }
    }
  }
}

bool SCFDialect::verifyOperation(Operation* op) const {
  StringRef name = op->getName();

  StringRef opName = name;
  if (opName.starts_with("scf."))
    opName = opName.drop_front(4);

  if (opName == "for") {
    if (op->getNumOperands() < 3) return false;
    return true;
  }

  if (opName == "yield") {
    return true;
  }

  return false;
}

namespace scf {

Value ForOp::getLowerBound() const {
  return operation_->getOperand(0);
}

Value ForOp::getUpperBound() const {
  return operation_->getOperand(1);
}

Value ForOp::getStep() const {
  return operation_->getOperand(2);
}

Region& ForOp::getBody() const {
  return operation_->getRegion(0);
}

Block* ForOp::getEntryBlock() const {
  if (operation_->getNumRegions() == 0) return nullptr;
  return getBody().getEntryBlock();
}

BlockArgument* ForOp::getInductionVar() const {
  Block* entry = getEntryBlock();
  return entry ? entry->getArgument(0) : nullptr;
}

unsigned ForOp::getNumIterArgs() const {
  Attribute numAttr = operation_->getAttribute("num_iter_args");
  if (auto intAttr = numAttr.dyn_cast<IntegerAttr>())
    return static_cast<unsigned>(intAttr.getValue());
  return 0;
}

BlockArgument* ForOp::getIterArg(unsigned i) const {
  Block* entry = getEntryBlock();
  return entry ? entry->getArgument(1 + i) : nullptr;
}

Value ForOp::getInitValue(unsigned i) const {
  return operation_->getOperand(3 + i);
}

Operation* ForOp::create(MLIRContext* ctx, Value lb, Value ub, Value step,
                         ArrayRef<Value> inits,
                         ArrayRef<Type> resultTypes,
                         ArrayRef<NamedAttribute> attrs) {
  SmallVector<Value, 8> operands;
  operands.push_back(lb);
  operands.push_back(ub);
  operands.push_back(step);
  for (Value v : inits)
    operands.push_back(v);

  SmallVector<NamedAttribute, 4> allAttrs;
  for (const auto& attr : attrs)
    allAttrs.push_back(attr);
  allAttrs.emplace_back("num_iter_args",
    IntegerAttr::get(ctx, IntegerType::getI32(ctx), inits.size()));

  auto* op = Operation::create(ctx, getOperationName(), operands, resultTypes, allAttrs);

  Type ivType = lb.getType();
  auto region = std::make_unique<Region>();
  auto* entryBlock = new Block();
  entryBlock->addArgument(ivType);
  for (unsigned i = 0; i < inits.size(); ++i)
    entryBlock->addArgument(inits[i].getType());
  region->push_back(entryBlock);
  op->addRegion(std::move(region));

  return op;
}

ArrayRef<Value> YieldOp::getValues() const {
  return operation_->getOperands();
}

Operation* YieldOp::create(MLIRContext* ctx, ArrayRef<Value> values) {
  return Operation::create(ctx, getOperationName(), values, {});
}

} // namespace scf
} // namespace mini_mlir
