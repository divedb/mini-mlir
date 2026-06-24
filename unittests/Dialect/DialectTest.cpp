//===- DialectTest.cpp - Dialect Unit Tests -------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include <gtest/gtest.h>

#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/Dialect/Builtin/BuiltinDialect.h"
#include "mini_mlir/Dialect/Arith/ArithDialect.h"

#include <memory>
#include <sstream>

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// Test Fixture
//===----------------------------------------------------------------------===//

class DialectTest : public ::testing::Test {
protected:
  void SetUp() override {
    context_ = std::make_unique<MLIRContext>();
  }

  void TearDown() override {
    context_.reset();
  }

  std::unique_ptr<MLIRContext> context_;
};

//===----------------------------------------------------------------------===//
// Dialect Registry Tests
//===----------------------------------------------------------------------===//

class DialectRegistryTest : public DialectTest {};

TEST_F(DialectRegistryTest, EmptyRegistry) {
  DialectRegistry registry;
  EXPECT_FALSE(registry.hasDialect("builtin"));
  EXPECT_EQ(registry.getRegisteredDialects().size(), 0u);
}

TEST_F(DialectRegistryTest, RegisterDialect) {
  DialectRegistry registry;
  registry.addDialect<BuiltinDialect>();

  EXPECT_TRUE(registry.hasDialect("builtin"));
  EXPECT_EQ(registry.getRegisteredDialects().size(), 1u);
  EXPECT_EQ(registry.getDialectTypeID("builtin"), TypeID::get<BuiltinDialect>());
}

TEST_F(DialectRegistryTest, CreateDialect) {
  DialectRegistry registry;
  registry.addDialect<BuiltinDialect>();

  auto dialect = registry.createDialect("builtin", context_.get());
  EXPECT_TRUE(dialect != nullptr);
  EXPECT_EQ(dialect->getNamespace(), "builtin");
  EXPECT_EQ(dialect->getTypeID(), TypeID::get<BuiltinDialect>());
}

//===----------------------------------------------------------------------===//
// Builtin Dialect Tests
//===----------------------------------------------------------------------===//

class BuiltinDialectTest : public DialectTest {};

TEST_F(BuiltinDialectTest, LoadDialect) {
  context_->registerDialect("builtin", [](MLIRContext* ctx) {
    return std::make_unique<BuiltinDialect>(ctx);
  });

  Dialect* dialect = context_->loadDialect("builtin");
  EXPECT_TRUE(dialect != nullptr);
  EXPECT_EQ(dialect->getNamespace(), "builtin");
}

TEST_F(BuiltinDialectTest, GetLoadedDialect) {
  context_->registerDialect("builtin", [](MLIRContext* ctx) {
    return std::make_unique<BuiltinDialect>(ctx);
  });

  EXPECT_FALSE(context_->isDialectLoaded("builtin"));

  context_->loadDialect("builtin");

  EXPECT_TRUE(context_->isDialectLoaded("builtin"));
  Dialect* dialect = context_->getLoadedDialect("builtin");
  EXPECT_TRUE(dialect != nullptr);
}

//===----------------------------------------------------------------------===//
// Arith Dialect Tests
//===----------------------------------------------------------------------===//

class ArithDialectTest : public DialectTest {};

TEST_F(ArithDialectTest, LoadDialect) {
  context_->registerDialect("arith", [](MLIRContext* ctx) {
    return std::make_unique<ArithDialect>(ctx);
  });

  Dialect* dialect = context_->loadDialect("arith");
  EXPECT_TRUE(dialect != nullptr);
  EXPECT_EQ(dialect->getNamespace(), "arith");
}

TEST_F(ArithDialectTest, CreateAddIOp) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  // Create two constant values
  Operation* const1 = arith::ConstantOp::create(context_.get(), i32, 42);
  Operation* const2 = arith::ConstantOp::create(context_.get(), i32, 10);

  EXPECT_TRUE(const1 != nullptr);
  EXPECT_TRUE(const2 != nullptr);
  EXPECT_EQ(const1->getName(), "arith.constant");
  EXPECT_EQ(const2->getName(), "arith.constant");

  // Get the results
  Value val1 = const1->getResult(0);
  Value val2 = const2->getResult(0);

  // Create an add operation
  Operation* addOp = arith::AddIOp::create(context_.get(), val1, val2);

  EXPECT_TRUE(addOp != nullptr);
  EXPECT_EQ(addOp->getName(), "arith.addi");
  EXPECT_EQ(addOp->getNumOperands(), 2u);
  EXPECT_EQ(addOp->getNumResults(), 1u);

  // Cleanup
  Operation::destroy(const1);
  Operation::destroy(const2);
  Operation::destroy(addOp);
}

TEST_F(ArithDialectTest, CreateMulIOp) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  Operation* const1 = arith::ConstantOp::create(context_.get(), i32, 5);
  Operation* const2 = arith::ConstantOp::create(context_.get(), i32, 7);

  Value val1 = const1->getResult(0);
  Value val2 = const2->getResult(0);

  Operation* mulOp = arith::MulIOp::create(context_.get(), val1, val2);

  EXPECT_TRUE(mulOp != nullptr);
  EXPECT_EQ(mulOp->getName(), "arith.muli");

  // Cleanup
  Operation::destroy(const1);
  Operation::destroy(const2);
  Operation::destroy(mulOp);
}

TEST_F(ArithDialectTest, CreateCmpIOp) {
  IntegerType i32 = IntegerType::getI32(context_.get());

  Operation* const1 = arith::ConstantOp::create(context_.get(), i32, 10);
  Operation* const2 = arith::ConstantOp::create(context_.get(), i32, 20);

  Value val1 = const1->getResult(0);
  Value val2 = const2->getResult(0);

  Operation* cmpOp = arith::CmpIOp::create(context_.get(),
                                          arith::CmpIOp::Predicate::SLT,
                                          val1, val2);

  EXPECT_TRUE(cmpOp != nullptr);
  EXPECT_EQ(cmpOp->getName(), "arith.cmpi");
  EXPECT_EQ(cmpOp->getNumResults(), 1u);

  // Result should be i1
  Type resultType = cmpOp->getResultTypes()[0];
  EXPECT_TRUE(resultType.isa<IntegerType>());
  EXPECT_EQ(resultType.cast<IntegerType>().getWidth(), 1u);

  // Cleanup
  Operation::destroy(const1);
  Operation::destroy(const2);
  Operation::destroy(cmpOp);
}

TEST_F(ArithDialectTest, PrintOperation) {
  context_->registerDialect("arith", [](MLIRContext* ctx) {
    return std::make_unique<ArithDialect>(ctx);
  });
  context_->loadDialect("arith");

  IntegerType i32 = IntegerType::getI32(context_.get());

  Operation* constOp = arith::ConstantOp::create(context_.get(), i32, 42);

  std::ostringstream oss;
  constOp->print(oss);

  EXPECT_TRUE(oss.str().find("arith.constant") != std::string::npos);

  // Cleanup
  Operation::destroy(constOp);
}

//===----------------------------------------------------------------------===//
// Builtin Operation Tests
//===----------------------------------------------------------------------===//

class BuiltinOpsTest : public DialectTest {};

TEST_F(BuiltinOpsTest, CreateModuleOp) {
  Operation* op = Operation::create(context_.get(), "builtin.module", {}, {});
  EXPECT_TRUE(op != nullptr);
  EXPECT_EQ(op->getName(), "builtin.module");
  EXPECT_EQ(op->getNumOperands(), 0u);
  EXPECT_EQ(op->getNumResults(), 0u);
  EXPECT_EQ(op->getNumRegions(), 0u);
  Operation::destroy(op);
}

TEST_F(BuiltinOpsTest, CreateModuleOpWithRegion) {
  Operation* op = Operation::create(context_.get(), "builtin.module", {}, {});
  auto region = std::make_unique<Region>();
  auto block = std::make_unique<Block>();
  region->push_back(std::move(block));
  op->addRegion(std::move(region));
  EXPECT_EQ(op->getNumRegions(), 1u);
  Operation::destroy(op);
}

TEST_F(BuiltinOpsTest, CreateFuncOp) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  FunctionType funcType = FunctionType::get(context_.get(), {i32}, {i32});
  StringAttr nameAttr = StringAttr::get(context_.get(), "test_func");
  TypeAttr typeAttr = TypeAttr::get(context_.get(), funcType);

  Operation* op = Operation::create(context_.get(), "builtin.func", {}, {},
    {NamedAttribute("sym_name", nameAttr),
     NamedAttribute("function_type", typeAttr)});

  EXPECT_TRUE(op != nullptr);
  EXPECT_EQ(op->getName(), "builtin.func");
  EXPECT_TRUE(op->hasAttribute("sym_name"));
  EXPECT_TRUE(op->hasAttribute("function_type"));

  StringAttr symName = op->getAttribute("sym_name").dyn_cast<StringAttr>();
  EXPECT_TRUE(symName.isValid());
  EXPECT_EQ(symName.getValue(), "test_func");

  // Add a region with a block with arguments
  auto region = std::make_unique<Region>();
  auto block = std::make_unique<Block>();
  block->addArgument(i32);
  region->push_back(std::move(block));
  op->addRegion(std::move(region));

  EXPECT_EQ(op->getNumRegions(), 1u);
  EXPECT_EQ(op->getRegion(0).getEntryBlock()->getNumArguments(), 1u);

  Operation::destroy(op);
}

TEST_F(BuiltinOpsTest, CreateReturnOp) {
  IntegerType i32 = IntegerType::getI32(context_.get());
  Operation* constOp = arith::ConstantOp::create(context_.get(), i32, 42);

  Operation* retOp = Operation::create(context_.get(), "builtin.return",
                                       {constOp->getResult(0)}, {});
  EXPECT_TRUE(retOp != nullptr);
  EXPECT_EQ(retOp->getName(), "builtin.return");
  EXPECT_EQ(retOp->getNumOperands(), 1u);
  EXPECT_EQ(retOp->getNumResults(), 0u);

  Operation::destroy(retOp);
  Operation::destroy(constOp);
}

TEST_F(BuiltinOpsTest, VerifyModuleOp) {
  context_->registerDialect("builtin", [](MLIRContext* ctx) {
    return std::make_unique<BuiltinDialect>(ctx);
  });
  context_->loadDialect("builtin");

  Operation* op = Operation::create(context_.get(), "builtin.module", {}, {});
  Dialect* dialect = context_->getLoadedDialect("builtin");
  EXPECT_TRUE(dialect != nullptr);
  EXPECT_TRUE(dialect->verifyOperation(op));
  Operation::destroy(op);
}

TEST_F(BuiltinOpsTest, BuiltinOpNamesMatch) {
  EXPECT_EQ(builtin::ModuleOp::getOperationName(), "builtin.module");
  EXPECT_EQ(builtin::FuncOp::getOperationName(), "builtin.func");
  EXPECT_EQ(builtin::ReturnOp::getOperationName(), "builtin.return");
}

//===----------------------------------------------------------------------===//
// Dialect Integration Tests
//===----------------------------------------------------------------------===//

class DialectIntegrationTest : public DialectTest {};

TEST_F(DialectIntegrationTest, MultipleDialects) {
  // Register both dialects
  context_->registerDialect("builtin", [](MLIRContext* ctx) {
    return std::make_unique<BuiltinDialect>(ctx);
  });
  context_->registerDialect("arith", [](MLIRContext* ctx) {
    return std::make_unique<ArithDialect>(ctx);
  });

  // Load both dialects
  Dialect* builtin = context_->loadDialect("builtin");
  Dialect* arith = context_->loadDialect("arith");

  EXPECT_TRUE(builtin != nullptr);
  EXPECT_TRUE(arith != nullptr);

  // Both should be loaded
  auto loadedDialects = context_->getLoadedDialects();
  EXPECT_EQ(loadedDialects.size(), 2u);
}

TEST_F(DialectIntegrationTest, DialectInBlock) {
  context_->registerDialect("arith", [](MLIRContext* ctx) {
    return std::make_unique<ArithDialect>(ctx);
  });
  context_->loadDialect("arith");

  IntegerType i32 = IntegerType::getI32(context_.get());

  // Create a block
  Block block;
  block.addArgument(i32);
  block.addArgument(i32);

  // Create operations
  Operation* addOp = arith::AddIOp::create(context_.get(),
                                           *block.getArgument(0),
                                           *block.getArgument(1));

  block.push_back(addOp);

  EXPECT_EQ(block.getNumOperations(), 1u);
  EXPECT_EQ(block.back(), addOp);

  // Cleanup is handled by block destructor
}
