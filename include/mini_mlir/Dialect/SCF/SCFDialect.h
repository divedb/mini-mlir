#ifndef MINI_MLIR_DIALECT_SCF_SCFDIALECT_H
#define MINI_MLIR_DIALECT_SCF_SCFDIALECT_H

#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Value.h"

namespace mini_mlir {

class Block;
class Region;

class SCFDialect : public Dialect {
public:
  explicit SCFDialect(MLIRContext* context);

  static StringRef getDialectNamespace() { return "scf"; }

  Operation* parseOperation(StringRef name,
                            ArrayRef<Value> operands,
                            ArrayRef<Type> resultTypes,
                            ArrayRef<NamedAttribute> attributes) override;

  void printOperation(Operation* op, raw_ostream& os) const override;

  bool verifyOperation(Operation* op) const override;
};

namespace scf {

class ForOp {
public:
  explicit ForOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }

  [[nodiscard]] Value getLowerBound() const;
  [[nodiscard]] Value getUpperBound() const;
  [[nodiscard]] Value getStep() const;
  [[nodiscard]] Region& getBody() const;
  [[nodiscard]] Block* getEntryBlock() const;
  [[nodiscard]] BlockArgument* getInductionVar() const;
  [[nodiscard]] unsigned getNumIterArgs() const;
  [[nodiscard]] BlockArgument* getIterArg(unsigned i) const;
  [[nodiscard]] Value getInitValue(unsigned i) const;

  static constexpr StringRef getOperationName() { return "scf.for"; }

  static Operation* create(MLIRContext* ctx, Value lb, Value ub, Value step,
                          ArrayRef<Value> inits,
                          ArrayRef<Type> resultTypes,
                          ArrayRef<NamedAttribute> attrs = {});

private:
  Operation* operation_;
};

class YieldOp {
public:
  explicit YieldOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }

  [[nodiscard]] ArrayRef<Value> getValues() const;

  static constexpr StringRef getOperationName() { return "scf.yield"; }

  static Operation* create(MLIRContext* ctx, ArrayRef<Value> values = {});

private:
  Operation* operation_;
};

} // namespace scf
} // namespace mini_mlir

#endif
