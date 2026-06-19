#ifndef MINI_MLIR_DIALECT_VECTOR_VECTORDIALECT_H
#define MINI_MLIR_DIALECT_VECTOR_VECTORDIALECT_H

#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Value.h"

namespace mini_mlir {

class VectorDialect : public Dialect {
public:
  explicit VectorDialect(MLIRContext* context);

  static StringRef getDialectNamespace() { return "vector"; }

  Operation* parseOperation(StringRef name,
                            ArrayRef<Value> operands,
                            ArrayRef<Type> resultTypes,
                            ArrayRef<NamedAttribute> attributes) override;

  void printOperation(Operation* op, raw_ostream& os) const override;

  bool verifyOperation(Operation* op) const override;
};

namespace vector {

class PrintOp {
public:
  explicit PrintOp(Operation* op) : operation_(op) {}

  [[nodiscard]] Operation* getOperation() const { return operation_; }

  [[nodiscard]] Value getValue() const;

  static constexpr StringRef getOperationName() { return "vector.print"; }

  static Operation* create(MLIRContext* ctx, Value value);

private:
  Operation* operation_;
};

} // namespace vector
} // namespace mini_mlir

#endif
