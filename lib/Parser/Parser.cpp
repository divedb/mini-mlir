//===- Parser.cpp - MLIR Parser Implementation -----------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Parser/Parser.h"
#include "mini_mlir/IR/Context.h"
#include "mini_mlir/IR/Operation.h"
#include "mini_mlir/IR/Block.h"
#include "mini_mlir/IR/Region.h"
#include "mini_mlir/IR/Types.h"
#include "mini_mlir/IR/Attributes.h"
#include "mini_mlir/Dialect/Func/FuncDialect.h"

#include <memory>
#include <sstream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Parser Implementation
//===----------------------------------------------------------------------===//

Parser::Parser(StringRef source, MLIRContext* context)
    : lexer_(source, context), curToken_(lexer_.lexToken()), context_(context) {}

ParseResult Parser::expectToken(TokenKind kind, const std::string& message) {
  if (curToken_.isNot(kind)) {
    emitError("expected " + message + ", got '" +
              curToken_.getSpelling().str() + "'");
    return ParseResult::failure();
  }
  consumeToken();
  return ParseResult::success();
}

ParseResult Parser::emitError(const std::string& message) {
  lexer_.emitError(curToken_.getLocation(), message);
  return ParseResult::failure();
}

ParseResult Parser::emitError(SMLoc loc, const std::string& message) {
  lexer_.emitError(loc, message);
  return ParseResult::failure();
}

std::unique_ptr<Module> Parser::parseModule() {
  auto module = std::make_unique<Module>(context_);

  // Parse module header (optional)
  if (consumeIf(TokenKind::KwModule)) {
    if (curToken_.is(TokenKind::LBrace)) {
      consumeToken();
    }
  }

  // Parse operations until end of file
  while (curToken_.isNot(TokenKind::Eof)) {
    if (curToken_.is(TokenKind::RBrace)) {
      consumeToken();
      break;
    }

    Operation* op = parseOperation();
    if (!op) {
      return nullptr;
    }

    module->push_back(op);
  }

  return module;
}

Operation* Parser::parseOperation() {
  // Parse result identifiers if present
  std::vector<std::string> resultNames = parseResultList();

  // Expect '=' if we have results
  if (!resultNames.empty()) {
    if (expectToken(TokenKind::Equal, "'='").failed()) {
      return nullptr;
    }
  }

  // Parse operation name
  StringRef opName = parseOperationName();
  if (opName.empty()) {
    return nullptr;
  }

  // Try custom parser first
  Operation* op = parseCustomOperation(opName);

  if (!op) {
    // Fall back to generic format:  "opname"(%operands) {attrs} : result_types
    // Parse operands
    std::vector<Value> operands;
    if (consumeIf(TokenKind::LParen)) {
      operands = parseOperandList();
      if (expectToken(TokenKind::RParen, "')'").failed()) {
        return nullptr;
      }
    }

    // Parse attributes (optional)
    DictionaryAttr attrs;
    if (curToken_.is(TokenKind::LBrace)) {
      consumeToken();
      attrs = parseAttributeDict();
      if (expectToken(TokenKind::RBrace, "'}'").failed()) {
        return nullptr;
      }
    }

    // Parse result types
    std::vector<Type> resultTypes;
    if (consumeIf(TokenKind::Colon)) {
      resultTypes = parseTypeList();
    }

    // Create operation
    std::vector<NamedAttribute> namedAttrs;
    if (attrs.isValid()) {
      for (unsigned i = 0; i < attrs.size(); ++i) {
        namedAttrs.push_back(NamedAttribute(attrs.getValues()[i].getName(),
                                            attrs.getValues()[i].getValue()));
      }
    }

    op = Operation::create(context_, opName, operands, resultTypes,
                                    namedAttrs);
  }

  // Register result values
  for (size_t i = 0; i < resultNames.size() && i < op->getNumResults(); ++i) {
    Value result = op->getResult(static_cast<unsigned>(i));
    valueTable_[resultNames[i]] = result;
  }

  return op;
}

StringRef Parser::parseOperationName() {
  StringRef opName;

  // Parse dialect prefix if present — accepts identifiers and keywords
  // (e.g. "func" in "func.func" is lexed as KwFunc).
  auto isNameComponent = [&] {
    return curToken_.isAnyIdentifier() || curToken_.isKeyword();
  };

  if (isNameComponent()) {
    opName = curToken_.getSpelling();
    consumeToken();

    // Check for dialect separator
    if (consumeIf(TokenKind::Dot)) {
      if (isNameComponent()) {
        opName = StringRef(opName.data(), opName.size() + 1 +
                       curToken_.getSpelling().size());
        consumeToken();
      }
    }
  } else {
    emitError("expected operation name");
    return "";
  }

  return opName;
}

Operation* Parser::parseCustomOperation(StringRef opName) {
  // func.func @name(%args: types) -> result_types { body }
  if (opName == "func.func") {
    // Parse @function_name
    if (curToken_.isNot(TokenKind::AtIdent)) {
      emitError("expected function name after func.func");
      return nullptr;
    }
    std::string funcName = curToken_.getIdentifier().str();
    consumeToken();

    // Parse (%a: i32, %b: i32, ...)
    std::vector<std::string> argNames;
    std::vector<Type> argTypes;
    if (curToken_.is(TokenKind::LParen)) {
      consumeToken();
      do {
        if (curToken_.isNot(TokenKind::PercentIdent)) break;
        argNames.push_back(curToken_.getSpelling().str());
        consumeToken();
        if (expectToken(TokenKind::Colon, "':' after argument type").failed())
          return nullptr;
        Type type = parseType();
        if (!type.isValid()) return nullptr;
        argTypes.push_back(type);
      } while (consumeIf(TokenKind::Comma));
      if (expectToken(TokenKind::RParen, "')'").failed())
        return nullptr;
    }

    // Parse -> result_types
    std::vector<Type> resultTypes;
    if (consumeIf(TokenKind::Arrow)) {
      if (curToken_.is(TokenKind::LParen)) {
        consumeToken();
        // Handle empty parens () — no results
        if (curToken_.isNot(TokenKind::RParen)) {
          resultTypes = parseTypeList();
        }
        if (expectToken(TokenKind::RParen, "')'").failed())
          return nullptr;
      } else {
        Type type = parseType();
        if (type.isValid()) resultTypes.push_back(type);
      }
    }

    // Build function_type attribute
    Type funcType = FunctionType::get(context_, argTypes, resultTypes);

    std::vector<NamedAttribute> attrs;
    attrs.emplace_back("sym_name", StringAttr::get(context_, funcName));
    attrs.emplace_back("function_type", TypeAttr::get(context_, funcType));

    Operation* op = Operation::create(context_, opName, {}, {}, attrs);

    // Create entry block with block arguments
    auto region = std::make_unique<Region>();
    auto* entryBlock = new Block();
    for (size_t i = 0; i < argNames.size(); ++i) {
      BlockArgument* arg = entryBlock->addArgument(argTypes[i]);
      valueTable_[argNames[i]] = *arg;
    }
    region->push_back(entryBlock);
    op->addRegion(std::move(region));

    // Parse body { ... }
    if (curToken_.is(TokenKind::LBrace)) {
      consumeToken();

      Region* savedRegion = currentRegion_;
      currentRegion_ = &op->getRegion(0);

      while (curToken_.isNot(TokenKind::RBrace) &&
             curToken_.isNot(TokenKind::Eof)) {
        Operation* bodyOp = parseOperation();
        if (!bodyOp) {
          Operation::destroy(op);
          return nullptr;
        }
        entryBlock->push_back(bodyOp);
      }

      if (expectToken(TokenKind::RBrace, "'}'").failed()) {
        Operation::destroy(op);
        return nullptr;
      }

      currentRegion_ = savedRegion;
    }

    return op;
  }

  // arith.constant 42 : i32   (value literal with optional type)
  if (opName == "arith.constant") {
    Type type;
    Attribute valueAttr;

    if (curToken_.is(TokenKind::IntegerLiteral)) {
      int64_t val = curToken_.getIntValue();
      consumeToken();
      type = IntegerType::getI64(context_);
      if (consumeIf(TokenKind::Colon))
        type = parseType();
      valueAttr = IntegerAttr::get(context_, type, val);
    } else if (curToken_.is(TokenKind::FloatLiteral)) {
      double val = curToken_.getFloatValue();
      consumeToken();
      type = FloatType::getF64(context_);
      if (consumeIf(TokenKind::Colon))
        type = parseType();
      valueAttr = FloatAttr::get(context_, type, val);
    } else {
      emitError("expected constant value");
      return nullptr;
    }

    return Operation::create(context_, opName, {}, {type},
                            {NamedAttribute("value", valueAttr)});
  }

  // arith.addi/subi/muli/divi %a, %b : i32   (operands without parens, single trailing type)
  if (opName == "arith.addi" || opName == "arith.subi" ||
      opName == "arith.muli" || opName == "arith.divi") {
    std::vector<Value> operands;
    if (curToken_.is(TokenKind::PercentIdent)) {
      operands.push_back(parseValueIdentifier());
      while (consumeIf(TokenKind::Comma)) {
        if (curToken_.is(TokenKind::PercentIdent))
          operands.push_back(parseValueIdentifier());
      }
    }

    std::vector<Type> resultTypes;
    if (consumeIf(TokenKind::Colon))
      resultTypes.push_back(parseType());

    return Operation::create(context_, opName, operands, resultTypes, {});
  }

  // arith.cmpi "pred" %a, %b : i32   (predicate string + operands + type)
  if (opName == "arith.cmpi") {
    if (curToken_.isNot(TokenKind::StringLiteral)) {
      emitError("expected predicate string in arith.cmpi");
      return nullptr;
    }
    std::string predStr = parseStringLiteral();
    unsigned predValue = 0;
    if (predStr == "eq") predValue = 0;
    else if (predStr == "ne") predValue = 1;
    else if (predStr == "slt") predValue = 2;
    else if (predStr == "sle") predValue = 3;
    else if (predStr == "sgt") predValue = 4;
    else if (predStr == "sge") predValue = 5;
    else if (predStr == "ult") predValue = 6;
    else if (predStr == "ule") predValue = 7;
    else if (predStr == "ugt") predValue = 8;
    else if (predStr == "uge") predValue = 9;
    else {
      emitError("unknown predicate '" + predStr + "'");
      return nullptr;
    }

    std::vector<Value> operands;
    if (curToken_.is(TokenKind::PercentIdent)) {
      operands.push_back(parseValueIdentifier());
      while (consumeIf(TokenKind::Comma)) {
        if (curToken_.is(TokenKind::PercentIdent))
          operands.push_back(parseValueIdentifier());
      }
    }

    std::vector<Type> resultTypes;
    if (consumeIf(TokenKind::Colon))
      resultTypes.push_back(parseType());

    Type i32Type = IntegerType::getI32(context_);
    auto predAttr = IntegerAttr::get(context_, i32Type, predValue);
    return Operation::create(context_, opName, operands, resultTypes,
                            {NamedAttribute("predicate", predAttr)});
  }

  // func.call @callee(%args) : (input_types) -> result_types
  if (opName == "func.call") {
    if (curToken_.isNot(TokenKind::AtIdent)) {
      emitError("expected callee name after func.call");
      return nullptr;
    }
    StringRef calleeName = curToken_.getSpelling().drop_front(1);
    consumeToken();

    std::vector<Value> operands;
    if (curToken_.is(TokenKind::LParen)) {
      consumeToken();
      operands = parseOperandList();
      if (expectToken(TokenKind::RParen, "')'").failed())
        return nullptr;
    }

    std::vector<Type> resultTypes;
    if (consumeIf(TokenKind::Colon)) {
      Type ft = parseFunctionType();
      if (auto fnType = ft.dyn_cast<FunctionType>()) {
        for (unsigned i = 0; i < fnType.getNumResults(); ++i)
          resultTypes.push_back(fnType.getResult(i));
      }
    }

    return func::CallOp::create(context_, calleeName, operands, resultTypes);
  }

  // return %0 : i32   (operands without parens, optional type annotation)
  // 'return' keyword is MLIR shorthand for 'func.return'
  if (opName == "func.return" || opName == "return") {
    std::vector<Value> operands;
    if (curToken_.is(TokenKind::PercentIdent)) {
      operands.push_back(parseValueIdentifier());
      while (consumeIf(TokenKind::Comma)) {
        if (curToken_.is(TokenKind::PercentIdent))
          operands.push_back(parseValueIdentifier());
      }
    }

    // Skip optional type annotation (return ops never produce results)
    if (curToken_.is(TokenKind::Colon)) {
      consumeToken();
      parseType();
    }

    return Operation::create(context_, "func.return", operands, {}, {});
  }

  // scf.for %iv = %lb to %ub step %step iter_args(%arg = %init, ...) -> type { ... }
  if (opName == "scf.for") {
    std::string ivName;
    if (curToken_.is(TokenKind::PercentIdent)) {
      ivName = curToken_.getSpelling().str();
      consumeToken();
    }

    if (expectToken(TokenKind::Equal, "'=' after induction variable").failed())
      return nullptr;

    Value lb = parseValueIdentifier();
    if (!lb.isValid()) return nullptr;

    if (curToken_.isNot(TokenKind::BareIdentifier) ||
        curToken_.getIdentifier() != "to") {
      emitError("expected 'to'");
      return nullptr;
    }
    consumeToken();

    Value ub = parseValueIdentifier();
    if (!ub.isValid()) return nullptr;

    if (curToken_.isNot(TokenKind::BareIdentifier) ||
        curToken_.getIdentifier() != "step") {
      emitError("expected 'step'");
      return nullptr;
    }
    consumeToken();

    Value step = parseValueIdentifier();
    if (!step.isValid()) return nullptr;

    std::vector<Value> operands = {lb, ub, step};
    std::vector<std::string> iterArgNames;

    if (curToken_.is(TokenKind::BareIdentifier) &&
        curToken_.getIdentifier() == "iter_args") {
      consumeToken();

      if (expectToken(TokenKind::LParen, "'(' after iter_args").failed())
        return nullptr;

      do {
        if (curToken_.isNot(TokenKind::PercentIdent)) {
          emitError("expected iter_arg name");
          return nullptr;
        }
        iterArgNames.push_back(curToken_.getSpelling().str());
        consumeToken();

        if (expectToken(TokenKind::Equal, "'=' after iter_arg name").failed())
          return nullptr;

        Value init = parseValueIdentifier();
        if (!init.isValid()) return nullptr;
        operands.push_back(init);
      } while (consumeIf(TokenKind::Comma));

      if (expectToken(TokenKind::RParen, "')' after iter_args").failed())
        return nullptr;
    }

    std::vector<Type> resultTypes;
    if (consumeIf(TokenKind::Arrow)) {
      if (curToken_.is(TokenKind::LParen)) {
        consumeToken();
        if (curToken_.isNot(TokenKind::RParen))
          resultTypes = parseTypeList();
        if (expectToken(TokenKind::RParen, "')'").failed())
          return nullptr;
      } else {
        Type type = parseType();
        if (type.isValid()) resultTypes.push_back(type);
      }
    }

    unsigned numIterArgs = static_cast<unsigned>(iterArgNames.size());
    std::vector<NamedAttribute> attrs;
    attrs.emplace_back("num_iter_args",
      IntegerAttr::get(context_, IntegerType::getI32(context_), numIterArgs));

    Operation* op = Operation::create(context_, opName, operands, resultTypes, attrs);

    Type ivType = lb.getType().isValid() ? lb.getType() : IntegerType::getI64(context_);
    auto region = std::make_unique<Region>();
    auto* entryBlock = new Block();

    BlockArgument* ivArg = entryBlock->addArgument(ivType);
    valueTable_[ivName] = *ivArg;

    for (size_t i = 0; i < iterArgNames.size(); ++i) {
      BlockArgument* arg = entryBlock->addArgument(operands[3 + i].getType());
      valueTable_[iterArgNames[i]] = *arg;
    }

    region->push_back(entryBlock);
    op->addRegion(std::move(region));

    // Parse body { ... }
    if (curToken_.is(TokenKind::LBrace)) {
      consumeToken();

      Region* savedRegion = currentRegion_;
      currentRegion_ = &op->getRegion(0);

      while (curToken_.isNot(TokenKind::RBrace) &&
             curToken_.isNot(TokenKind::Eof)) {
        Operation* bodyOp = parseOperation();
        if (!bodyOp) {
          Operation::destroy(op);
          return nullptr;
        }
        entryBlock->push_back(bodyOp);
      }

      if (expectToken(TokenKind::RBrace, "'}'").failed()) {
        Operation::destroy(op);
        return nullptr;
      }

      currentRegion_ = savedRegion;
    }

    return op;
  }

  // vector.print %val : type   (print a value)
  if (opName == "vector.print") {
    Value val;
    if (curToken_.is(TokenKind::PercentIdent))
      val = parseValueIdentifier();

    if (curToken_.is(TokenKind::Colon)) {
      consumeToken();
      parseType();
    }

    std::vector<Value> operands;
    if (val.isValid()) operands.push_back(val);
    return Operation::create(context_, opName, operands, {}, {});
  }

  // scf.yield %val, %val, ... : type, type, ...
  if (opName == "scf.yield") {
    std::vector<Value> operands;
    if (curToken_.is(TokenKind::PercentIdent)) {
      operands.push_back(parseValueIdentifier());
      while (consumeIf(TokenKind::Comma)) {
        if (curToken_.is(TokenKind::PercentIdent))
          operands.push_back(parseValueIdentifier());
      }
    }

    if (curToken_.is(TokenKind::Colon)) {
      consumeToken();
      parseTypeList();
    }

    return Operation::create(context_, "scf.yield", operands, {}, {});
  }

  // cf.br ^dest(%val, ...)
  if (opName == "cf.br") {
    Block* dest = nullptr;
    if (curToken_.is(TokenKind::CaretIdent))
      dest = parseBlockLabel();

    std::vector<Value> operands;
    if (curToken_.is(TokenKind::LParen)) {
      consumeToken();
      operands = parseOperandList();
      if (expectToken(TokenKind::RParen, "')'").failed())
        return nullptr;
    }

    auto* op = Operation::create(context_, opName, operands, {}, {});
    if (dest) op->addSuccessor(dest);
    return op;
  }

  // cf.cond_br %cond, ^true(%val, ...), ^false(%val, ...)
  if (opName == "cf.cond_br") {
    Value cond;
    if (curToken_.is(TokenKind::PercentIdent))
      cond = parseValueIdentifier();

    if (expectToken(TokenKind::Comma, "',' after condition").failed())
      return nullptr;

    Block* trueDest = nullptr;
    if (curToken_.is(TokenKind::CaretIdent))
      trueDest = parseBlockLabel();

    std::vector<Value> trueOperands;
    if (curToken_.is(TokenKind::LParen)) {
      consumeToken();
      trueOperands = parseOperandList();
      if (expectToken(TokenKind::RParen, "')'").failed())
        return nullptr;
    }

    if (expectToken(TokenKind::Comma, "',' after true dest").failed())
      return nullptr;

    Block* falseDest = nullptr;
    if (curToken_.is(TokenKind::CaretIdent))
      falseDest = parseBlockLabel();

    std::vector<Value> falseOperands;
    if (curToken_.is(TokenKind::LParen)) {
      consumeToken();
      falseOperands = parseOperandList();
      if (expectToken(TokenKind::RParen, "')'").failed())
        return nullptr;
    }

    std::vector<Value> operands;
    operands.push_back(cond);
    operands.insert(operands.end(), trueOperands.begin(), trueOperands.end());
    operands.insert(operands.end(), falseOperands.begin(), falseOperands.end());

    Type i32Type = IntegerType::getI32(context_);
    std::vector<NamedAttribute> attrs;
    attrs.emplace_back("num_true_operands",
      IntegerAttr::get(context_, i32Type, trueOperands.size()));

    auto* op = Operation::create(context_, opName, operands, {}, attrs);
    if (trueDest) op->addSuccessor(trueDest);
    if (falseDest) op->addSuccessor(falseDest);
    return op;
  }

  // cf.assert %cond, "msg"
  if (opName == "cf.assert") {
    Value cond;
    if (curToken_.is(TokenKind::PercentIdent))
      cond = parseValueIdentifier();

    std::string msg = "assertion failed";
    if (consumeIf(TokenKind::Comma)) {
      if (curToken_.is(TokenKind::StringLiteral))
        msg = parseStringLiteral();
    }

    auto* op = Operation::create(context_, opName, {cond}, {},
      {NamedAttribute("msg", StringAttr::get(context_, msg))});
    return op;
  }

  return nullptr;
}

void Parser::parseBlockArgumentList(Block* block) {
  // Parse: %name : type, %name : type, ...
  do {
    if (curToken_.isNot(TokenKind::PercentIdent)) {
      emitError("expected block argument name");
      return;
    }

    std::string name = curToken_.getSpelling().str();
    consumeToken();

    if (expectToken(TokenKind::Colon, "':' after block argument name").failed())
      return;

    Type type = parseType();
    if (!type.isValid()) return;

    BlockArgument* arg = block->addArgument(type);
    valueTable_[name] = *arg;

  } while (consumeIf(TokenKind::Comma));
}

std::vector<std::string> Parser::parseResultList() {
  std::vector<std::string> names;

  if (curToken_.is(TokenKind::PercentIdent)) {
    names.push_back(curToken_.getSpelling().str());
    consumeToken();

    while (consumeIf(TokenKind::Comma)) {
      if (curToken_.is(TokenKind::PercentIdent)) {
        names.push_back(curToken_.getSpelling().str());
        consumeToken();
      }
    }
  }

  return names;
}

std::vector<Value> Parser::parseOperandList() {
  std::vector<Value> operands;

  if (curToken_.is(TokenKind::PercentIdent)) {
    Value val = parseValueIdentifier();
    if (val.isValid()) {
      operands.push_back(val);
    }

    while (consumeIf(TokenKind::Comma)) {
      if (curToken_.is(TokenKind::PercentIdent)) {
        val = parseValueIdentifier();
        if (val.isValid()) {
          operands.push_back(val);
        }
      }
    }
  }

  return operands;
}

std::vector<Type> Parser::parseTypeList() {
  std::vector<Type> types;

  Type type = parseType();
  if (type.isValid()) {
    types.push_back(type);

    while (consumeIf(TokenKind::Comma)) {
      type = parseType();
      if (type.isValid()) {
        types.push_back(type);
      }
    }
  }

  return types;
}

Value Parser::parseValueIdentifier() {
  if (curToken_.isNot(TokenKind::PercentIdent)) {
    emitError("expected SSA value");
    return Value();
  }

  std::string name = curToken_.getSpelling().str();
  consumeToken();

  auto it = valueTable_.find(name);
  if (it == valueTable_.end()) {
    emitError("use of undeclared SSA value '" + name + "'");
    return Value();
  }

  return it->second;
}

Type Parser::parseType() {
  return parseBuiltinType();
}

Type Parser::parseBuiltinType() {
  Token token = getCurrentToken();

  // Integer types
  if (token.is(TokenKind::KwI1)) {
    consumeToken();
    return IntegerType::getI1(context_);
  }
  if (token.is(TokenKind::KwI8)) {
    consumeToken();
    return IntegerType::getI8(context_);
  }
  if (token.is(TokenKind::KwI16)) {
    consumeToken();
    return IntegerType::getI16(context_);
  }
  if (token.is(TokenKind::KwI32)) {
    consumeToken();
    return IntegerType::getI32(context_);
  }
  if (token.is(TokenKind::KwI64)) {
    consumeToken();
    return IntegerType::getI64(context_);
  }

  // Float types
  if (token.is(TokenKind::KwF16)) {
    consumeToken();
    return FloatType::getF16(context_);
  }
  if (token.is(TokenKind::KwF32)) {
    consumeToken();
    return FloatType::getF32(context_);
  }
  if (token.is(TokenKind::KwF64)) {
    consumeToken();
    return FloatType::getF64(context_);
  }
  if (token.is(TokenKind::KwBF16)) {
    consumeToken();
    return FloatType::getBF16(context_);
  }

  // Index type
  if (token.is(TokenKind::KwIndex)) {
    consumeToken();
    return IndexType::get(context_);
  }

  // None type
  if (token.is(TokenKind::KwNone)) {
    consumeToken();
    return NoneType::get(context_);
  }

  // Tensor type
  if (token.is(TokenKind::KwTensor)) {
    return parseTensorType();
  }

  // MemRef type
  if (token.is(TokenKind::KwMemRef)) {
    return parseMemRefType();
  }

  // Vector type
  if (token.is(TokenKind::KwVector)) {
    return parseVectorType();
  }

  // Tuple type
  if (token.is(TokenKind::KwTuple)) {
    return parseTupleType();
  }

  // Function type (starts with '(')
  if (token.is(TokenKind::LParen)) {
    return parseFunctionType();
  }

  emitError("expected type");
  return Type();
}

Type Parser::parseFunctionType() {
  if (expectToken(TokenKind::LParen, "'('").failed()) {
    return Type();
  }

  std::vector<Type> inputs = parseTypeList();

  if (expectToken(TokenKind::RParen, "')'").failed()) {
    return Type();
  }

  std::vector<Type> results;
  if (consumeIf(TokenKind::Arrow)) {
    if (consumeIf(TokenKind::LParen)) {
      results = parseTypeList();
      if (expectToken(TokenKind::RParen, "')'").failed()) {
        return Type();
      }
    } else {
      Type result = parseType();
      if (result.isValid()) {
        results.push_back(result);
      }
    }
  }

  return FunctionType::get(context_, inputs, results);
}

Type Parser::parseTensorType() {
  consumeToken(); // 'tensor'

  if (expectToken(TokenKind::Less, "'<'").failed()) {
    return Type();
  }

  std::vector<int64_t> dims = parseDimensionList();

  // Parse element type
  Type elementType = parseType();
  if (!elementType.isValid()) {
    return Type();
  }

  if (expectToken(TokenKind::Greater, "'>'").failed()) {
    return Type();
  }

  return RankedTensorType::get(context_, dims, elementType);
}

Type Parser::parseMemRefType() {
  consumeToken(); // 'memref'

  if (expectToken(TokenKind::Less, "'<'").failed()) {
    return Type();
  }

  std::vector<int64_t> dims = parseDimensionList();

  // Parse element type
  Type elementType = parseType();
  if (!elementType.isValid()) {
    return Type();
  }

  if (expectToken(TokenKind::Greater, "'>'").failed()) {
    return Type();
  }

  return MemRefType::get(context_, dims, elementType);
}

Type Parser::parseVectorType() {
  consumeToken(); // 'vector'

  if (expectToken(TokenKind::Less, "'<'").failed()) {
    return Type();
  }

  std::vector<int64_t> dims = parseDimensionList();

  // Parse element type
  Type elementType = parseType();
  if (!elementType.isValid()) {
    return Type();
  }

  if (expectToken(TokenKind::Greater, "'>'").failed()) {
    return Type();
  }

  return VectorType::get(context_, dims, elementType);
}

Type Parser::parseTupleType() {
  consumeToken(); // 'tuple'

  if (expectToken(TokenKind::Less, "'<'").failed()) {
    return Type();
  }

  std::vector<Type> elements = parseTypeList();

  if (expectToken(TokenKind::Greater, "'>'").failed()) {
    return Type();
  }

  return TupleType::get(context_, elements);
}

std::vector<int64_t> Parser::parseDimensionList() {
  std::vector<int64_t> dims;

  while (true) {
    if (curToken_.is(TokenKind::IntegerLiteral)) {
      dims.push_back(curToken_.getIntValue());
      consumeToken();

      // Skip 'x' separator
      if (curToken_.is(TokenKind::X)) {
        consumeToken();
      }
    } else if (curToken_.is(TokenKind::Question)) {
      dims.push_back(-1); // Dynamic dimension
      consumeToken();

      if (curToken_.is(TokenKind::X)) {
        consumeToken();
      }
    } else {
      break;
    }
  }

  return dims;
}

Attribute Parser::parseAttribute() {
  // Boolean attributes
  if (curToken_.is(TokenKind::KwTrue)) {
    consumeToken();
    return BoolAttr::get(context_, true);
  }
  if (curToken_.is(TokenKind::KwFalse)) {
    consumeToken();
    return BoolAttr::get(context_, false);
  }

  // Integer attribute (with optional type)
  if (curToken_.is(TokenKind::IntegerLiteral)) {
    int64_t value = curToken_.getIntValue();
    consumeToken();

    // Parse optional type
    Type type = IntegerType::getI64(context_);
    if (consumeIf(TokenKind::Colon)) {
      type = parseType();
      if (!type.isValid()) {
        return Attribute();
      }
    }
    return IntegerAttr::get(context_, type, value);
  }

  // Float attribute (with optional type)
  if (curToken_.is(TokenKind::FloatLiteral)) {
    double value = curToken_.getFloatValue();
    consumeToken();

    // Parse optional type
    Type type = FloatType::getF64(context_);
    if (consumeIf(TokenKind::Colon)) {
      type = parseType();
      if (!type.isValid()) {
        return Attribute();
      }
    }
    return FloatAttr::get(context_, type, value);
  }

  // String attribute
  if (curToken_.is(TokenKind::StringLiteral)) {
    std::string value = curToken_.getStringValue();
    consumeToken();
    return StringAttr::get(context_, value);
  }

  // Symbol reference attribute: @name
  if (curToken_.is(TokenKind::AtIdent)) {
    StringRef symbol = curToken_.getSpelling().drop_front(1);
    consumeToken();
    return SymbolRefAttr::get(context_, symbol);
  }

  // Type attribute
  if (curToken_.isAnyIdentifier() || curToken_.is(TokenKind::LParen)) {
    Type type = parseType();
    if (type.isValid()) {
      return TypeAttr::get(context_, type);
    }
  }

  return Attribute();
}

DictionaryAttr Parser::parseAttributeDict() {
  std::vector<NamedAttribute> attrs;

  while (curToken_.isNot(TokenKind::RBrace)) {
    NamedAttribute attr = parseNamedAttribute();
    if (attr.getValue().isValid()) {
      attrs.push_back(attr);
    }

    if (!consumeIf(TokenKind::Comma)) {
      break;
    }
  }

  return DictionaryAttr::get(context_, attrs);
}

NamedAttribute Parser::parseNamedAttribute() {
  StringRef name = parseIdentifier();

  if (expectToken(TokenKind::Equal, "'='").failed()) {
    return NamedAttribute("", Attribute());
  }

  Attribute value = parseAttribute();
  return NamedAttribute(name, value);
}

StringRef Parser::parseIdentifier() {
  if (curToken_.isAnyIdentifier()) {
    StringRef spelling = curToken_.getIdentifier();
    consumeToken();
    return spelling;
  }
  emitError("expected identifier");
  return "";
}

//===----------------------------------------------------------------------===//
// Block / Region Parsing
//===----------------------------------------------------------------------===//

Block* Parser::parseBlockLabel() {
  if (curToken_.isNot(TokenKind::CaretIdent)) {
    emitError("expected block label like ^bb1");
    return nullptr;
  }
  std::string name = curToken_.getSpelling().str();
  consumeToken();

  // Check if already registered (forward reference)
  auto it = blockTable_.find(name);
  if (it != blockTable_.end())
    return it->second;

  // Create new block and register
  auto* block = new Block();
  blockTable_[name] = block;
  return block;
}

Block* Parser::parseBlock() {
  Block* block = nullptr;

  // Check for optional block label
  if (curToken_.is(TokenKind::CaretIdent)) {
    block = parseBlockLabel();
    if (!block) return nullptr;
    if (expectToken(TokenKind::Colon, "':' after block label").failed())
      return nullptr;
  } else {
    // Unnamed entry block
    block = new Block();
  }

  // Parse block arguments  (e.g. (%a: i32, %b: i32))
  if (curToken_.is(TokenKind::LParen)) {
    consumeToken();
    parseBlockArgumentList(block);
    if (expectToken(TokenKind::RParen, "')'").failed())
      return nullptr;
  }

  // Parse operations until next block label, end of region, or eof
  while (curToken_.isNot(TokenKind::RBrace) &&
         curToken_.isNot(TokenKind::Eof) &&
         curToken_.isNot(TokenKind::CaretIdent)) {
    Operation* op = parseOperation();
    if (!op) return nullptr;
    block->push_back(op);
  }

  return block;
}

Region* Parser::parseRegion() {
  if (expectToken(TokenKind::LBrace, "'{'").failed())
    return nullptr;

  auto region = std::make_unique<Region>();
  Region* savedRegion = currentRegion_;
  currentRegion_ = region.get();

  // Parse blocks until '}'
  while (curToken_.isNot(TokenKind::RBrace) &&
         curToken_.isNot(TokenKind::Eof)) {
    Block* block = parseBlock();
    if (!block) {
      return nullptr;
    }
    region->push_back(block);
  }

  if (expectToken(TokenKind::RBrace, "'}'").failed())
    return nullptr;

  currentRegion_ = savedRegion;
  return region.release();
}

//===----------------------------------------------------------------------===//
// Parse Utilities
//===----------------------------------------------------------------------===//

std::string Parser::parseStringLiteral() {
  if (curToken_.is(TokenKind::StringLiteral)) {
    std::string value = curToken_.getStringValue();
    consumeToken();
    return value;
  }
  emitError("expected string literal");
  return "";
}

std::unique_ptr<Module> parseModule(StringRef source, MLIRContext* context) {
  Parser parser(source, context);
  return parser.parseModule();
}

Operation* parseOperation(StringRef source, MLIRContext* context) {
  Parser parser(source, context);
  return parser.parseOperation();
}

Type parseType(StringRef source, MLIRContext* context) {
  Parser parser(source, context);
  return parser.parseType();
}

Attribute parseAttribute(StringRef source, MLIRContext* context) {
  Parser parser(source, context);
  return parser.parseAttribute();
}

} // namespace mini_mlir
