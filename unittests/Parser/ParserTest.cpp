//===- ParserTest.cpp - Parser Unit Tests ----------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Parser/Lexer.h"
#include "mini_mlir/Parser/Parser.h"
#include "mini_mlir/IR/AsmPrinter.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Module.h"

#include <gtest/gtest.h>

using namespace mini_mlir;

//===----------------------------------------------------------------------===//
// Lexer Tests
//===----------------------------------------------------------------------===//

class LexerTest : public ::testing::Test {
protected:
  void SetUp() override {
    context_ = std::make_unique<MLIRContext>();
  }

  std::unique_ptr<MLIRContext> context_;
};

TEST_F(LexerTest, TokenizeKeywords) {
  StringRef source = "module func return i32 f32 tensor memref";
  Lexer lexer(source, context_.get());

  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::KwModule);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::KwFunc);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::KwReturn);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::KwI32);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::KwF32);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::KwTensor);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::KwMemRef);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::Eof);
}

TEST_F(LexerTest, TokenizeIdentifiers) {
  StringRef source = "foo bar.baz";
  Lexer lexer(source, context_.get());

  Token tok1 = lexer.lexToken();
  EXPECT_EQ(tok1.getKind(), TokenKind::BareIdentifier);
  EXPECT_EQ(tok1.getSpelling(), "foo");

  Token tok2 = lexer.lexToken();
  EXPECT_EQ(tok2.getKind(), TokenKind::BareIdentifier);
  EXPECT_EQ(tok2.getSpelling(), "bar");

  Token tok3 = lexer.lexToken();
  EXPECT_EQ(tok3.getKind(), TokenKind::Dot);

  Token tok4 = lexer.lexToken();
  EXPECT_EQ(tok4.getKind(), TokenKind::BareIdentifier);
  EXPECT_EQ(tok4.getSpelling(), "baz");
}

TEST_F(LexerTest, TokenizeSSAValues) {
  StringRef source = "%0 %arg0 %result";
  Lexer lexer(source, context_.get());

  Token tok1 = lexer.lexToken();
  EXPECT_EQ(tok1.getKind(), TokenKind::PercentIdent);
  EXPECT_EQ(tok1.getSpelling(), "%0");

  Token tok2 = lexer.lexToken();
  EXPECT_EQ(tok2.getKind(), TokenKind::PercentIdent);
  EXPECT_EQ(tok2.getSpelling(), "%arg0");

  Token tok3 = lexer.lexToken();
  EXPECT_EQ(tok3.getKind(), TokenKind::PercentIdent);
  EXPECT_EQ(tok3.getSpelling(), "%result");
}

TEST_F(LexerTest, TokenizeNumbers) {
  StringRef source = "42 0xFF 3.14 1.0e10";
  Lexer lexer(source, context_.get());

  Token tok1 = lexer.lexToken();
  EXPECT_EQ(tok1.getKind(), TokenKind::IntegerLiteral);
  EXPECT_EQ(tok1.getIntValue(), 42);

  Token tok2 = lexer.lexToken();
  EXPECT_EQ(tok2.getKind(), TokenKind::IntegerLiteral);
  EXPECT_EQ(tok2.getIntValue(), 255);

  Token tok3 = lexer.lexToken();
  EXPECT_EQ(tok3.getKind(), TokenKind::FloatLiteral);
  EXPECT_DOUBLE_EQ(tok3.getFloatValue(), 3.14);

  Token tok4 = lexer.lexToken();
  EXPECT_EQ(tok4.getKind(), TokenKind::FloatLiteral);
  EXPECT_DOUBLE_EQ(tok4.getFloatValue(), 1.0e10);
}

TEST_F(LexerTest, TokenizeStrings) {
  StringRef source = R"("hello" "world\n")";
  Lexer lexer(source, context_.get());

  Token tok1 = lexer.lexToken();
  EXPECT_EQ(tok1.getKind(), TokenKind::StringLiteral);
  EXPECT_EQ(tok1.getStringValue(), "hello");

  Token tok2 = lexer.lexToken();
  EXPECT_EQ(tok2.getKind(), TokenKind::StringLiteral);
  EXPECT_EQ(tok2.getStringValue(), "world\n");
}

TEST_F(LexerTest, TokenizePunctuation) {
  StringRef source = "() {} [] <> = : , -> :: . ?";
  Lexer lexer(source, context_.get());

  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::LParen);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::RParen);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::LBrace);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::RBrace);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::LBracket);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::RBracket);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::Less);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::Greater);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::Equal);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::Colon);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::Comma);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::Arrow);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::ColonColon);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::Dot);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::Question);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::Eof);
}

TEST_F(LexerTest, TokenizeSymbols) {
  StringRef source = "@foo $bar #baz ^block !attr";
  Lexer lexer(source, context_.get());

  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::AtIdent);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::DollarIdent);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::HashIdent);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::CaretIdent);
  EXPECT_EQ(lexer.lexToken().getKind(), TokenKind::ExclamationIdent);
}

TEST_F(LexerTest, SkipComments) {
  StringRef source = "i32 // comment\ni64";
  Lexer lexer(source, context_.get());

  Token tok1 = lexer.lexToken();
  EXPECT_EQ(tok1.getKind(), TokenKind::KwI32);

  Token tok2 = lexer.lexToken();
  EXPECT_EQ(tok2.getKind(), TokenKind::KwI64);
}

//===----------------------------------------------------------------------===//
// Type Parser Tests
//===----------------------------------------------------------------------===//

class TypeParserTest : public ::testing::Test {
protected:
  void SetUp() override {
    context_ = std::make_unique<MLIRContext>();
  }

  std::unique_ptr<MLIRContext> context_;
};

TEST_F(TypeParserTest, ParseIntegerTypes) {
  EXPECT_TRUE(parseType("i1", context_.get()).isa<IntegerType>());
  EXPECT_TRUE(parseType("i8", context_.get()).isa<IntegerType>());
  EXPECT_TRUE(parseType("i16", context_.get()).isa<IntegerType>());
  EXPECT_TRUE(parseType("i32", context_.get()).isa<IntegerType>());
  EXPECT_TRUE(parseType("i64", context_.get()).isa<IntegerType>());
}

TEST_F(TypeParserTest, ParseFloatTypes) {
  EXPECT_TRUE(parseType("f16", context_.get()).isa<FloatType>());
  EXPECT_TRUE(parseType("f32", context_.get()).isa<FloatType>());
  EXPECT_TRUE(parseType("f64", context_.get()).isa<FloatType>());
  EXPECT_TRUE(parseType("bf16", context_.get()).isa<FloatType>());
}

TEST_F(TypeParserTest, ParseIndexType) {
  Type type = parseType("index", context_.get());
  EXPECT_TRUE(type.isa<IndexType>());
}

TEST_F(TypeParserTest, ParseNoneType) {
  Type type = parseType("none", context_.get());
  EXPECT_TRUE(type.isa<NoneType>());
}

TEST_F(TypeParserTest, ParseFunctionType) {
  Type type = parseType("(i32, i32) -> i32", context_.get());
  ASSERT_TRUE(type.isa<FunctionType>());

  FunctionType fnType = type.cast<FunctionType>();
  EXPECT_EQ(fnType.getNumInputs(), 2u);
  EXPECT_EQ(fnType.getNumResults(), 1u);
}

TEST_F(TypeParserTest, ParseFunctionTypeMultipleResults) {
  Type type = parseType("(i32) -> (i32, i32)", context_.get());
  ASSERT_TRUE(type.isa<FunctionType>());

  FunctionType fnType = type.cast<FunctionType>();
  EXPECT_EQ(fnType.getNumInputs(), 1u);
  EXPECT_EQ(fnType.getNumResults(), 2u);
}

TEST_F(TypeParserTest, ParseTensorType) {
  Type type = parseType("tensor<2x3xi32>", context_.get());
  ASSERT_TRUE(type.isa<RankedTensorType>());

  RankedTensorType tensorType = type.cast<RankedTensorType>();
  EXPECT_EQ(tensorType.getRank(), 2u);
  EXPECT_EQ(tensorType.getShape()[0], 2);
  EXPECT_EQ(tensorType.getShape()[1], 3);
}

TEST_F(TypeParserTest, ParseMemRefType) {
  Type type = parseType("memref<2x3xf32>", context_.get());
  ASSERT_TRUE(type.isa<MemRefType>());

  MemRefType memRefType = type.cast<MemRefType>();
  EXPECT_EQ(memRefType.getRank(), 2u);
}

TEST_F(TypeParserTest, ParseVectorType) {
  Type type = parseType("vector<4xf32>", context_.get());
  ASSERT_TRUE(type.isa<VectorType>());

  VectorType vecType = type.cast<VectorType>();
  EXPECT_EQ(vecType.getRank(), 1u);
  EXPECT_EQ(vecType.getShape()[0], 4);
}

TEST_F(TypeParserTest, ParseTupleType) {
  Type type = parseType("tuple<i32, f32>", context_.get());
  ASSERT_TRUE(type.isa<TupleType>());

  TupleType tupleType = type.cast<TupleType>();
  EXPECT_EQ(tupleType.size(), 2u);
}

//===----------------------------------------------------------------------===//
// Attribute Parser Tests
//===----------------------------------------------------------------------===//

class AttributeParserTest : public ::testing::Test {
protected:
  void SetUp() override {
    context_ = std::make_unique<MLIRContext>();
  }

  std::unique_ptr<MLIRContext> context_;
};

TEST_F(AttributeParserTest, ParseBoolAttr) {
  Attribute trueAttr = parseAttribute("true", context_.get());
  ASSERT_TRUE(trueAttr.isa<BoolAttr>());
  EXPECT_TRUE(trueAttr.cast<BoolAttr>().getValue());

  Attribute falseAttr = parseAttribute("false", context_.get());
  ASSERT_TRUE(falseAttr.isa<BoolAttr>());
  EXPECT_FALSE(falseAttr.cast<BoolAttr>().getValue());
}

TEST_F(AttributeParserTest, ParseIntegerAttr) {
  Attribute attr = parseAttribute("42", context_.get());
  ASSERT_TRUE(attr.isa<IntegerAttr>());
  EXPECT_EQ(attr.cast<IntegerAttr>().getValue(), 42);
}

TEST_F(AttributeParserTest, ParseFloatAttr) {
  Attribute attr = parseAttribute("3.14", context_.get());
  ASSERT_TRUE(attr.isa<FloatAttr>());
  EXPECT_DOUBLE_EQ(attr.cast<FloatAttr>().getValue(), 3.14);
}

TEST_F(AttributeParserTest, ParseStringAttr) {
  Attribute attr = parseAttribute(R"("hello")", context_.get());
  ASSERT_TRUE(attr.isa<StringAttr>());
  EXPECT_EQ(attr.cast<StringAttr>().getValue(), "hello");
}

//===----------------------------------------------------------------------===//
// Operation Parser Tests
//===----------------------------------------------------------------------===//

class OperationParserTest : public ::testing::Test {
protected:
  void SetUp() override {
    context_ = std::make_unique<MLIRContext>();
  }

  std::unique_ptr<MLIRContext> context_;
};

TEST_F(OperationParserTest, ParseSimpleOperation) {
  StringRef source = "arith.constant {value = 42 : i64} : i64";
  Operation* op = parseOperation(source, context_.get());
  ASSERT_NE(op, nullptr);
  EXPECT_EQ(op->getName(), "arith.constant");
  EXPECT_EQ(op->getNumResults(), 1u);
}

TEST_F(OperationParserTest, ParseOperationWithOperands) {
  // First define a value
  StringRef source1 = "%0 = test.op : i32";
  Operation* op1 = parseOperation(source1, context_.get());
  ASSERT_NE(op1, nullptr);

  // Note: In a real parser, we'd need proper SSA value tracking
  // This is a simplified test
}

TEST_F(OperationParserTest, ParseModule) {
  StringRef source = R"(
    module {
      %0 = test.op : i32
    }
  )";
  auto module = parseModule(source, context_.get());
  ASSERT_NE(module, nullptr);
  // Check that the module body has at least one block
  EXPECT_FALSE(module->getBody().empty());
}

TEST_F(OperationParserTest, ParseModuleWithMultipleOps) {
  StringRef source = R"(
    %0 = test.op1 : i32
    %1 = test.op2 : f32
  )";
  auto module = parseModule(source, context_.get());
  ASSERT_NE(module, nullptr);
  // Check that the module body has at least one block
  EXPECT_FALSE(module->getBody().empty());
}

//===----------------------------------------------------------------------===//
// Round-trip Tests
//===----------------------------------------------------------------------===//

class RoundTripTest : public ::testing::Test {
protected:
  void SetUp() override {
    context_ = std::make_unique<MLIRContext>();
  }

  std::unique_ptr<MLIRContext> context_;
};

TEST_F(RoundTripTest, RoundTripIntegerType) {
  Type type = IntegerType::getI32(context_.get());
  std::string str = printTypeToString(type);
  Type parsed = parseType(str, context_.get());
  EXPECT_TRUE(parsed.isa<IntegerType>());
  EXPECT_EQ(parsed.cast<IntegerType>().getWidth(), 32u);
}

TEST_F(RoundTripTest, RoundTripFloatType) {
  Type type = FloatType::getF32(context_.get());
  std::string str = printTypeToString(type);
  Type parsed = parseType(str, context_.get());
  EXPECT_TRUE(parsed.isa<FloatType>());
  EXPECT_EQ(parsed.cast<FloatType>().getWidth(), 32u);
}

TEST_F(RoundTripTest, RoundTripFunctionType) {
  Type type = FunctionType::get(context_.get(),
                                {IntegerType::getI32(context_.get()),
                                 FloatType::getF32(context_.get())},
                                {IntegerType::getI64(context_.get())});
  std::string str = printTypeToString(type);
  Type parsed = parseType(str, context_.get());
  ASSERT_TRUE(parsed.isa<FunctionType>());

  FunctionType fnType = parsed.cast<FunctionType>();
  EXPECT_EQ(fnType.getNumInputs(), 2u);
  EXPECT_EQ(fnType.getNumResults(), 1u);
}

TEST_F(RoundTripTest, RoundTripBoolAttr) {
  Attribute attr = BoolAttr::get(context_.get(), true);
  std::string str = printAttributeToString(attr);
  Attribute parsed = parseAttribute(str, context_.get());
  ASSERT_TRUE(parsed.isa<BoolAttr>());
  EXPECT_TRUE(parsed.cast<BoolAttr>().getValue());
}

TEST_F(RoundTripTest, RoundTripIntegerAttr) {
  Attribute attr = IntegerAttr::get(context_.get(),
                                    IntegerType::getI64(context_.get()), 42);
  std::string str = printAttributeToString(attr);
  Attribute parsed = parseAttribute(str, context_.get());
  ASSERT_TRUE(parsed.isa<IntegerAttr>());
  EXPECT_EQ(parsed.cast<IntegerAttr>().getValue(), 42);
}

TEST_F(RoundTripTest, RoundTripStringAttr) {
  Attribute attr = StringAttr::get(context_.get(), "hello");
  std::string str = printAttributeToString(attr);
  Attribute parsed = parseAttribute(str, context_.get());
  ASSERT_TRUE(parsed.isa<StringAttr>());
  EXPECT_EQ(parsed.cast<StringAttr>().getValue(), "hello");
}

//===----------------------------------------------------------------------===//
// Custom Parser Tests — func.func, arith.addi, arith.muli, func.return
//===----------------------------------------------------------------------===//

class CustomParserTest : public ::testing::Test {
protected:
  void SetUp() override {
    context_ = std::make_unique<MLIRContext>();
  }

  std::unique_ptr<MLIRContext> context_;
};

TEST_F(CustomParserTest, ParseFuncFuncWithBody) {
  const char* code = R"(
    func.func @compute(%a: i32, %b: i32, %c: i32) -> i32 {
      %0 = arith.addi %a, %b : i32
      %1 = arith.muli %0, %c : i32
      return %1 : i32
    }
  )";

  auto module = parseModule(code, context_.get());
  ASSERT_NE(module, nullptr);

  Block* entry = module->getEntryBlock();
  ASSERT_NE(entry, nullptr);
  ASSERT_GE(entry->getNumOperations(), 1u);

  Operation* funcOp = entry->front();
  ASSERT_EQ(funcOp->getName(), "func.func");

  // Check attributes
  ASSERT_TRUE(funcOp->hasAttribute("sym_name"));
  Attribute symName = funcOp->getAttribute("sym_name");
  ASSERT_TRUE(symName.isa<StringAttr>());
  EXPECT_EQ(symName.cast<StringAttr>().getValue(), "compute");

  ASSERT_TRUE(funcOp->hasAttribute("function_type"));
  Attribute funcType = funcOp->getAttribute("function_type");
  ASSERT_TRUE(funcType.isa<TypeAttr>());
  FunctionType fnType = funcType.cast<TypeAttr>().getValue().cast<FunctionType>();
  EXPECT_EQ(fnType.getNumInputs(), 3u);
  EXPECT_EQ(fnType.getNumResults(), 1u);

  // Check region and block arguments
  ASSERT_EQ(funcOp->getNumRegions(), 1u);
  Region& body = funcOp->getRegion(0);
  ASSERT_FALSE(body.empty());
  Block* funcEntry = body.getEntryBlock();
  ASSERT_EQ(funcEntry->getNumArguments(), 3u);

  // Check body operations
  ASSERT_EQ(funcEntry->getNumOperations(), 3u);
  auto& ops = funcEntry->getOperations();

  EXPECT_EQ(ops[0]->getName(), "arith.addi");
  EXPECT_EQ(ops[1]->getName(), "arith.muli");
  EXPECT_EQ(ops[2]->getName(), "func.return");

  // Check SSA value chain:
  //   %0 = arith.addi %a, %b   (block args -> no defining op)
  EXPECT_EQ(ops[0]->getNumOperands(), 2u);
  EXPECT_EQ(ops[0]->getOperand(0).getDefiningOp(), nullptr);
  EXPECT_EQ(ops[0]->getOperand(1).getDefiningOp(), nullptr);

  //   %1 = arith.muli %0, %c   (%0 is result of ops[0])
  EXPECT_EQ(ops[1]->getNumOperands(), 2u);
  EXPECT_EQ(ops[1]->getOperand(0).getDefiningOp(), ops[0].get());
  EXPECT_EQ(ops[1]->getOperand(1).getDefiningOp(), nullptr);

  //   return %1                 (%1 is result of ops[1])
  EXPECT_EQ(ops[2]->getNumOperands(), 1u);
  EXPECT_EQ(ops[2]->getOperand(0).getDefiningOp(), ops[1].get());
}

TEST_F(CustomParserTest, ParseFuncFuncEmptyBody) {
  const char* code = R"(
    func.func @empty() -> () { }
  )";

  auto module = parseModule(code, context_.get());
  ASSERT_NE(module, nullptr);

  Operation* funcOp = module->getEntryBlock()->front();
  ASSERT_EQ(funcOp->getName(), "func.func");
  ASSERT_EQ(funcOp->getNumRegions(), 1u);
  ASSERT_FALSE(funcOp->getRegion(0).empty());
  EXPECT_EQ(funcOp->getRegion(0).getEntryBlock()->getNumOperations(), 0u);
}

TEST_F(CustomParserTest, ParseFuncFuncWithZeroArgTypes) {
  const char* code = R"(
    func.func @empty() -> i32 {
      %0 = arith.constant {value = 42 : i64} : i64
      return %0 : i32
    }
  )";

  auto module = parseModule(code, context_.get());
  ASSERT_NE(module, nullptr);

  Operation* funcOp = module->getEntryBlock()->front();
  ASSERT_EQ(funcOp->getName(), "func.func");

  // Zero block arguments
  Region& body = funcOp->getRegion(0);
  Block* entry = body.getEntryBlock();
  EXPECT_EQ(entry->getNumArguments(), 0u);
  ASSERT_GE(entry->getNumOperations(), 1u);
  EXPECT_EQ(entry->back()->getName(), "func.return");
}

TEST_F(CustomParserTest, ParseArithAddi) {
  // Need a func.func context to provide %a, %b values
  const char* code = R"(
    func.func @test(%a: i32, %b: i32) -> i32 {
      %0 = arith.addi %a, %b : i32
      return %0 : i32
    }
  )";

  auto module = parseModule(code, context_.get());
  ASSERT_NE(module, nullptr);

  Block* body = module->getEntryBlock()->front()->getRegion(0).getEntryBlock();
  ASSERT_GE(body->getNumOperations(), 1u);

  Operation* addiOp = body->front();
  EXPECT_EQ(addiOp->getName(), "arith.addi");
  EXPECT_EQ(addiOp->getNumOperands(), 2u);
  EXPECT_EQ(addiOp->getNumResults(), 1u);
  EXPECT_TRUE(addiOp->getResultTypes()[0].isa<IntegerType>());
  EXPECT_EQ(addiOp->getResultTypes()[0].cast<IntegerType>().getWidth(), 32u);
}

TEST_F(CustomParserTest, ParseArithMuli) {
  const char* code = R"(
    func.func @test(%a: i32, %b: i32) -> i32 {
      %0 = arith.muli %a, %b : i32
      return %0 : i32
    }
  )";

  auto module = parseModule(code, context_.get());
  ASSERT_NE(module, nullptr);

  Block* body = module->getEntryBlock()->front()->getRegion(0).getEntryBlock();
  ASSERT_GE(body->getNumOperations(), 1u);

  Operation* muliOp = body->front();
  EXPECT_EQ(muliOp->getName(), "arith.muli");
  EXPECT_EQ(muliOp->getNumOperands(), 2u);
  EXPECT_EQ(muliOp->getNumResults(), 1u);
}

TEST_F(CustomParserTest, ParseReturn) {
  const char* code = R"(
    func.func @test(%a: i32) -> i32 {
      return %a : i32
    }
  )";

  auto module = parseModule(code, context_.get());
  ASSERT_NE(module, nullptr);

  Block* body = module->getEntryBlock()->front()->getRegion(0).getEntryBlock();
  ASSERT_GE(body->getNumOperations(), 1u);

  // return should be the last op
  Operation* retOp = body->back();
  EXPECT_EQ(retOp->getName(), "func.return");
  EXPECT_EQ(retOp->getNumOperands(), 1u);
}

TEST_F(CustomParserTest, ParseModuleWithMultipleFunctions) {
  const char* code = R"(
    func.func @add(%a: i32, %b: i32) -> i32 {
      %0 = arith.addi %a, %b : i32
      return %0 : i32
    }
    func.func @mul(%a: i32, %b: i32) -> i32 {
      %0 = arith.muli %a, %b : i32
      return %0 : i32
    }
  )";

  auto module = parseModule(code, context_.get());
  ASSERT_NE(module, nullptr);

  Block* entry = module->getEntryBlock();
  ASSERT_EQ(entry->getNumOperations(), 2u);

  EXPECT_EQ(entry->front()->getName(), "func.func");
  EXPECT_EQ(entry->back()->getName(), "func.func");
}
