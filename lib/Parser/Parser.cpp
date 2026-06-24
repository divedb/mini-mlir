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
#include "mini_mlir/IR/Dialect.h"
#include "mini_mlir/Dialect/Func/FuncDialect.h"
#include "mini_mlir/Dialect/CF/CFDialect.h"

#include <cassert>
#include <memory>
#include <sstream>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Parser Implementation
//===----------------------------------------------------------------------===//

Parser::Parser(StringRef source, MLIRContext* context)
    : lexer_(source, context), curToken_(lexer_.lexToken()), context_(context) {
  hadError_ |= lexer_.hasError();
}

class Parser::RegionParserScope {
public:
  RegionParserScope(Parser& parser, Region* region)
      : parser_(parser), savedRegion_(parser.currentRegion_),
        savedBlockTable_(std::move(parser.blockTable_)),
        savedDefinedBlocks_(std::move(parser.definedBlocks_)),
        savedValueTable_(parser.valueTable_),
        savedValueDefinitionLocs_(parser.valueDefinitionLocs_),
        savedValueUseLocs_(parser.valueUseLocs_) {
    parser_.blockTable_.clear();
    parser_.definedBlocks_.clear();
    parser_.currentRegion_ = region;
  }

  ~RegionParserScope() {
    parser_.currentRegion_ = savedRegion_;
    parser_.blockTable_ = std::move(savedBlockTable_);
    parser_.definedBlocks_ = std::move(savedDefinedBlocks_);
    parser_.valueTable_ = savedValueTable_;
    parser_.valueDefinitionLocs_ = savedValueDefinitionLocs_;
    parser_.valueUseLocs_ = savedValueUseLocs_;
  }

  RegionParserScope(const RegionParserScope&) = delete;
  RegionParserScope& operator=(const RegionParserScope&) = delete;

private:
  Parser& parser_;
  Region* savedRegion_;
  std::unordered_map<std::string, Block*> savedBlockTable_;
  std::unordered_set<std::string> savedDefinedBlocks_;
  std::unordered_map<std::string, Value> savedValueTable_;
  std::unordered_map<std::string, SMLoc> savedValueDefinitionLocs_;
  std::vector<std::pair<std::string, SMLoc>> savedValueUseLocs_;
};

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
  hadError_ = true;
  lexer_.emitError(curToken_.getLocation(), message);
  return ParseResult::failure();
}

ParseResult Parser::emitError(SMLoc loc, const std::string& message) {
  hadError_ = true;
  lexer_.emitError(loc, message);
  return ParseResult::failure();
}

std::unique_ptr<Module> Parser::parseModule() {
  auto module = std::make_unique<Module>(context_);

  // Parse legacy module wrapper syntax:
  //
  //   module {
  //     ...
  //   }
  //
  // The IR module itself is already represented by a builtin.module operation.
  if (consumeIf(TokenKind::KwModule)) {
    if (expectToken(TokenKind::LBrace, "'{' after module").failed())
      return nullptr;

    if (parseTopLevel(module->getEntryBlock(), /*stopAtRBrace=*/true).failed())
      return nullptr;

    if (expectToken(TokenKind::RBrace, "'}' to close module").failed())
      return nullptr;
    if (curToken_.isNot(TokenKind::Eof)) {
      emitError("expected end of file after module");
      return nullptr;
    }

    if (finalizeTopLevel().failed())
      return nullptr;
    if (hadError_)
      return nullptr;
    module->setAttributeAliases(attributeAliases_);
    module->setTypeAliases(typeAliases_);
    return module;
  }

  if (parseTopLevel(module->getEntryBlock()).failed())
    return nullptr;

  if (hadError_)
    return nullptr;

  module->setAttributeAliases(attributeAliases_);
  module->setTypeAliases(typeAliases_);
  return module;
}

ParseResult Parser::parseTopLevel(Block* topLevelBlock, bool stopAtRBrace) {
  while (true) {
    switch (curToken_.getKind()) {
    case TokenKind::Eof:
      return finalizeTopLevel();

    case TokenKind::Error:
      return ParseResult::failure();

    case TokenKind::RBrace:
      if (stopAtRBrace)
        return ParseResult::success();
      return emitError("unexpected '}' at top level");

    case TokenKind::HashIdent:
      if (parseAttributeAliasDef().failed())
        return ParseResult::failure();
      break;

    case TokenKind::ExclamationIdent:
      if (parseTypeAliasDef().failed())
        return ParseResult::failure();
      break;

    default: {
      Operation* op = parseOperation();
      if (!op)
        return ParseResult::failure();
      topLevelBlock->push_back(op);
      break;
    }
    }
  }
}

ParseResult Parser::finalizeTopLevel() {
  for (const auto& entry : blockTable_) {
    if (!definedBlocks_.count(entry.first))
      return emitError("reference to undefined block label '" + entry.first +
                       "'");
  }

  return ParseResult::success();
}

ParseResult Parser::parseAttributeAliasDef() {
  assert(curToken_.is(TokenKind::HashIdent));

  SMLoc loc = curToken_.getLocation();
  StringRef aliasName = curToken_.getIdentifier();
  if (aliasName.contains('.'))
    return emitError(loc, "attribute names with a '.' are reserved for "
                          "dialect-defined names");

  std::string aliasKey = aliasName.str();
  if (attributeAliases_.count(aliasKey))
    return emitError(loc, "redefinition of attribute alias id '" + aliasKey +
                              "'");

  consumeToken();
  if (expectToken(TokenKind::Equal, "'=' in attribute alias definition")
          .failed())
    return ParseResult::failure();

  Attribute attr = parseAttribute();
  if (!attr.isValid())
    return emitError("expected attribute value in attribute alias definition");

  attributeAliases_[aliasKey] = attr;
  attributeAliasLocs_[aliasKey] = loc;
  return ParseResult::success();
}

ParseResult Parser::parseTypeAliasDef() {
  assert(curToken_.is(TokenKind::ExclamationIdent));

  SMLoc loc = curToken_.getLocation();
  StringRef aliasName = curToken_.getIdentifier();
  if (aliasName.contains('.'))
    return emitError(loc, "type names with a '.' are reserved for "
                          "dialect-defined names");

  std::string aliasKey = aliasName.str();
  if (typeAliases_.count(aliasKey))
    return emitError(loc, "redefinition of type alias id '" + aliasKey + "'");

  consumeToken();
  if (expectToken(TokenKind::Equal, "'=' in type alias definition").failed())
    return ParseResult::failure();

  Type type = parseType();
  if (!type.isValid())
    return emitError("expected type in type alias definition");

  typeAliases_[aliasKey] = type;
  typeAliasLocs_[aliasKey] = loc;
  return ParseResult::success();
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
  parsedQuotedOperationName_ = false;
  StringRef opName = parseOperationName();
  if (opName.empty()) {
    return nullptr;
  }

  // Try custom parser first
  customOperationParserHandled_ = false;
  Operation* op = parsedQuotedOperationName_ ? nullptr
                                             : parseCustomOperation(opName);
  if (hadError_) {
    if (op)
      Operation::destroy(op);
    return nullptr;
  }
  if (!op && customOperationParserHandled_)
    return nullptr;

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

    std::vector<std::unique_ptr<Region>> regions;
    if (curToken_.is(TokenKind::LParen)) {
      consumeToken();
      if (curToken_.is(TokenKind::LBrace)) {
        do {
          auto region = parseBracedRegion({}, {});
          if (!region)
            return nullptr;
          regions.push_back(std::move(region));
        } while (consumeIf(TokenKind::Comma));
      }
      if (expectToken(TokenKind::RParen, "')' after generic regions").failed())
        return nullptr;
    }

    std::vector<Block*> successors;
    if (curToken_.is(TokenKind::LBracket)) {
      consumeToken();
      if (curToken_.isNot(TokenKind::RBracket)) {
        do {
          if (curToken_.isNot(TokenKind::CaretIdent)) {
            emitError("expected successor block label");
            return nullptr;
          }
          successors.push_back(parseBlockLabel());
        } while (consumeIf(TokenKind::Comma));
      }
      if (expectToken(TokenKind::RBracket, "']' after successors").failed())
        return nullptr;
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
      if (curToken_.is(TokenKind::LParen)) {
        Type ft = parseFunctionType();
        if (auto fnType = ft.dyn_cast<FunctionType>()) {
          for (unsigned i = 0; i < fnType.getNumResults(); ++i)
            resultTypes.push_back(fnType.getResult(i));
        }
      } else {
        resultTypes = parseTypeList();
      }
    }

    if (curToken_.is(TokenKind::BareIdentifier) &&
        curToken_.getIdentifier() == "loc")
      parseTrailingLocation();

    // Create operation
    std::vector<NamedAttribute> namedAttrs;
    if (attrs.isValid()) {
      for (unsigned i = 0; i < attrs.size(); ++i) {
        namedAttrs.push_back(NamedAttribute(attrs.getValues()[i].getName(),
                                            attrs.getValues()[i].getValue()));
      }
    }

    // Try dialect-specific parseOperation
    size_t dotPos = opName.find('.');
    if (dotPos != StringRef::npos) {
      StringRef dialectName = opName.substr(0, dotPos);
      Dialect* dialect = context_->getLoadedDialect(dialectName);
      if (!dialect) {
        dialect = context_->loadDialect(dialectName);
      }
      if (dialect) {
        op = dialect->parseOperation(opName, operands, resultTypes, namedAttrs);
      }
    }

    if (!op) {
      op = Operation::create(context_, opName, operands, resultTypes,
                                      namedAttrs);
    }

    for (auto& region : regions)
      op->addRegion(std::move(region));
    for (Block* successor : successors)
      op->addSuccessor(successor);
  }

  if (hadError_) {
    Operation::destroy(op);
    return nullptr;
  }

  // Register result values
  for (size_t i = 0; i < resultNames.size() && i < op->getNumResults(); ++i) {
    Value result = op->getResult(static_cast<unsigned>(i));
    SMLoc loc = i < pendingResultLocs_.size() ? pendingResultLocs_[i] : SMLoc();
    if (registerResultValue(resultNames[i], result, loc).failed()) {
      Operation::destroy(op);
      return nullptr;
    }
  }

  return op;
}

ParseResult Parser::registerResultValue(const std::string& name, Value value,
                                        SMLoc loc) {
  if (valueTable_.count(name)) {
    if (loc.isValid())
      return emitError(loc, "redefinition of SSA value '" + name + "'");
    return emitError("redefinition of SSA value '" + name + "'");
  }

  valueTable_[name] = value;
  valueDefinitionLocs_[name] = loc;
  return ParseResult::success();
}

StringRef Parser::parseOperationName() {
  StringRef opName;

  if (curToken_.is(TokenKind::StringLiteral)) {
    std::string name = curToken_.getStringValue();
    consumeToken();
    parsedQuotedOperationName_ = true;
    return context_->copyString(StringRef(name));
  }

  // Parse dialect prefix if present — accepts identifiers and keywords
  // (e.g. "func" in "func.func" is lexed as KwFunc).
  auto isNameComponent = [&] {
    return curToken_.isAnyIdentifier() || curToken_.isKeyword();
  };

  if (isNameComponent()) {
    opName = curToken_.getSpelling();
    consumeToken();

    // Handle multi-level dots: e.g. "llvm.mlir.constant"
    while (consumeIf(TokenKind::Dot)) {
      if (isNameComponent()) {
        opName = StringRef(opName.data(), opName.size() + 1 +
                       curToken_.getSpelling().size());
        consumeToken();
      } else {
        break;
      }
    }
  } else {
    emitError("expected operation name");
    return "";
  }

  return opName;
}

Operation* Parser::parseCustomOperation(StringRef opName) {
  if (auto* op = parseBuiltinOperation(opName))
    return op;
  if (customOperationParserHandled_)
    return nullptr;

  if (auto* op = parseFuncOperation(opName))
    return op;
  if (customOperationParserHandled_)
    return nullptr;

  if (auto* op = parseVectorOperation(opName))
    return op;
  if (customOperationParserHandled_)
    return nullptr;

  if (auto* op = parseArithOperation(opName))
    return op;
  if (customOperationParserHandled_)
    return nullptr;

  if (auto* op = parseSCFOperation(opName))
    return op;
  if (customOperationParserHandled_)
    return nullptr;

  if (auto* op = parseCFOperation(opName))
    return op;
  if (customOperationParserHandled_)
    return nullptr;

  if (auto* op = parseLLVMOperation(opName))
    return op;
  if (customOperationParserHandled_)
    return nullptr;

  return nullptr;
}

Operation* Parser::parseBuiltinOperation(StringRef opName) {
  // builtin.module { ... }
  if (opName == "builtin.module") {
    customOperationParserHandled_ = true;
    auto* op = Operation::create(context_, opName, {}, {}, {});

    auto region = parseBracedRegion({}, {});
    if (!region) {
      Operation::destroy(op);
      return nullptr;
    }
    op->addRegion(std::move(region));
    return op;
  }

  return nullptr;
}

Operation* Parser::parseVectorOperation(StringRef opName) {
  // vector.print %val : type   (print a value)
  if (opName == "vector.print") {
    customOperationParserHandled_ = true;
    Value val;
    if (curToken_.is(TokenKind::PercentIdent))
      val = parseValueIdentifier();

    if (curToken_.is(TokenKind::Colon)) {
      consumeToken();
      (void)parseType();
    }

    std::vector<Value> operands;
    if (val.isValid()) operands.push_back(val);
    return Operation::create(context_, opName, operands, {}, {});
  }

  return nullptr;
}

Operation* Parser::parseArithOperation(StringRef opName) {
  // arith.constant 42 : i32   (value literal with optional type)
  if (opName == "arith.constant") {
    customOperationParserHandled_ = true;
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

    std::vector<Type> resultTypes = {type};
    std::vector<NamedAttribute> attrs = {
        NamedAttribute("value", valueAttr)};
    return Operation::create(context_, opName, {}, resultTypes, attrs);
  }

  // arith.addi/subi/muli/divi/addf %a, %b : i32
  if (opName == "arith.addi" || opName == "arith.subi" ||
      opName == "arith.muli" || opName == "arith.divi" ||
      opName == "arith.addf") {
    customOperationParserHandled_ = true;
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

  // arith.cmpi "pred" %a, %b : i32
  if (opName == "arith.cmpi") {
    customOperationParserHandled_ = true;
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
    std::vector<NamedAttribute> attrs = {
        NamedAttribute("predicate", predAttr)};
    return Operation::create(context_, opName, operands, resultTypes,
                             attrs);
  }

  return nullptr;
}

Operation* Parser::parseFuncOperation(StringRef opName) {
  // func.func @name(%args: types) -> result_types { body }
  if (opName == "func.func") {
    customOperationParserHandled_ = true;
    if (curToken_.isNot(TokenKind::AtIdent)) {
      emitError("expected function name after func.func");
      return nullptr;
    }
    std::string funcName = curToken_.getIdentifier().str();
    consumeToken();

    std::vector<std::string> argNames;
    std::vector<SMLoc> argLocs;
    std::vector<Type> argTypes;
    if (curToken_.is(TokenKind::LParen)) {
      consumeToken();
      do {
        if (curToken_.isNot(TokenKind::PercentIdent)) break;
        argLocs.push_back(curToken_.getLocation());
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

    Type funcType = FunctionType::get(context_, argTypes, resultTypes);
    std::vector<NamedAttribute> attrs;
    attrs.emplace_back("sym_name", StringAttr::get(context_, funcName));
    attrs.emplace_back("function_type", TypeAttr::get(context_, funcType));

    Operation* op = Operation::create(context_, opName, {}, {}, attrs);

    if (curToken_.is(TokenKind::LBrace)) {
      auto region = parseBracedRegion(argNames, argTypes, argLocs);
      if (!region) {
        Operation::destroy(op);
        return nullptr;
      }
      op->addRegion(std::move(region));
    } else {
      auto region = std::make_unique<Region>();
      auto* entryBlock = new Block();
      for (size_t i = 0; i < argNames.size(); ++i)
        entryBlock->addArgument(argTypes[i]);
      region->push_back(entryBlock);
      op->addRegion(std::move(region));
    }

    return op;
  }

  // func.call @callee(%args) : (input_types) -> result_types
  if (opName == "func.call") {
    customOperationParserHandled_ = true;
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

  // return %0 : i32
  if (opName == "func.return" || opName == "return") {
    customOperationParserHandled_ = true;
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
      (void)parseType();
    }

    return Operation::create(context_, "func.return", operands, {}, {});
  }

  return nullptr;
}

Operation* Parser::parseSCFOperation(StringRef opName) {
  // scf.for %iv = %lb to %ub step %step iter_args(%arg = %init, ...) -> type { ... }
  if (opName == "scf.for") {
    customOperationParserHandled_ = true;
    if (curToken_.isNot(TokenKind::PercentIdent)) {
      emitError("expected induction variable after scf.for");
      return nullptr;
    }
    SMLoc ivLoc = curToken_.getLocation();
    std::string ivName = curToken_.getSpelling().str();
    consumeToken();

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
    std::vector<SMLoc> iterArgLocs;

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
        iterArgLocs.push_back(curToken_.getLocation());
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

    Operation* op = Operation::create(context_, opName, operands, resultTypes,
                                      attrs);

    Type ivType = lb.getType().isValid() ? lb.getType()
                                         : IntegerType::getI64(context_);
    std::vector<std::string> regionArgNames;
    std::vector<Type> regionArgTypes;
    std::vector<SMLoc> regionArgLocs;
    regionArgNames.push_back(ivName);
    regionArgTypes.push_back(ivType);
    regionArgLocs.push_back(ivLoc);
    for (size_t i = 0; i < iterArgNames.size(); ++i) {
      regionArgNames.push_back(iterArgNames[i]);
      regionArgTypes.push_back(operands[3 + i].getType());
      regionArgLocs.push_back(iterArgLocs[i]);
    }

    if (curToken_.is(TokenKind::LBrace)) {
      auto region = parseBracedRegion(regionArgNames, regionArgTypes,
                                      regionArgLocs);
      if (!region) {
        Operation::destroy(op);
        return nullptr;
      }
      op->addRegion(std::move(region));
    } else {
      auto region = std::make_unique<Region>();
      auto* entryBlock = new Block();
      for (Type type : regionArgTypes)
        entryBlock->addArgument(type);
      region->push_back(entryBlock);
      op->addRegion(std::move(region));
    }

    return op;
  }

  // scf.yield %val, %val, ... : type, type, ...
  if (opName == "scf.yield") {
    customOperationParserHandled_ = true;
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
      (void)parseTypeList();
    }

    return Operation::create(context_, "scf.yield", operands, {}, {});
  }

  return nullptr;
}

Operation* Parser::parseCFOperation(StringRef opName) {
  // cf.br ^dest(%val, ...)
  if (opName == "cf.br") {
    customOperationParserHandled_ = true;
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
    customOperationParserHandled_ = true;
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

  // cf.switch %flag, [ default: ^bb0(...), 1: ^bb1(...), ... ]
  if (opName == "cf.switch") {
    customOperationParserHandled_ = true;
    Value flag;
    if (curToken_.is(TokenKind::PercentIdent))
      flag = parseValueIdentifier();

    if (expectToken(TokenKind::Comma, "',' after flag").failed())
      return nullptr;

    if (expectToken(TokenKind::LBracket, "'['").failed())
      return nullptr;

    Block* defaultDest = nullptr;
    std::vector<Value> defaultOperands;
    std::vector<int64_t> caseValues;
    std::vector<Block*> caseDests;
    std::vector<std::vector<Value>> caseOperandsList;

    if (curToken_.is(TokenKind::BareIdentifier) &&
        curToken_.getIdentifier() == "default") {
      consumeToken();
      if (expectToken(TokenKind::Colon, "':' after default").failed())
        return nullptr;
      if (curToken_.is(TokenKind::CaretIdent))
        defaultDest = parseBlockLabel();
      if (curToken_.is(TokenKind::LParen)) {
        consumeToken();
        defaultOperands = parseOperandList();
        if (expectToken(TokenKind::RParen, "')'").failed())
          return nullptr;
      }
    }

    while (curToken_.isNot(TokenKind::RBracket) &&
           curToken_.isNot(TokenKind::Eof)) {
      if (curToken_.is(TokenKind::Comma)) {
        consumeToken();
        continue;
      }

      if (curToken_.isNot(TokenKind::IntegerLiteral)) {
        emitError("expected case value or ']'");
        return nullptr;
      }
      int64_t caseVal = curToken_.getIntValue();
      consumeToken();

      if (expectToken(TokenKind::Colon, "':' after case value").failed())
        return nullptr;

      Block* caseDest = nullptr;
      if (curToken_.is(TokenKind::CaretIdent))
        caseDest = parseBlockLabel();

      std::vector<Value> caseOps;
      if (curToken_.is(TokenKind::LParen)) {
        consumeToken();
        caseOps = parseOperandList();
        if (expectToken(TokenKind::RParen, "')'").failed())
          return nullptr;
      }

      caseValues.push_back(caseVal);
      caseDests.push_back(caseDest);
      caseOperandsList.push_back(std::move(caseOps));
    }

    if (expectToken(TokenKind::RBracket, "']'").failed())
      return nullptr;

    SmallVector<ArrayRef<Value>, 4> caseOperandRefs;
    for (auto& ops : caseOperandsList)
      caseOperandRefs.push_back(ops);

    return cf::SwitchOp::create(context_, flag, defaultDest, defaultOperands,
                                caseValues, caseDests, caseOperandRefs);
  }

  // cf.assert %cond, "msg"
  if (opName == "cf.assert") {
    customOperationParserHandled_ = true;
    Value cond;
    if (curToken_.is(TokenKind::PercentIdent))
      cond = parseValueIdentifier();

    std::string msg = "assertion failed";
    if (consumeIf(TokenKind::Comma)) {
      if (curToken_.is(TokenKind::StringLiteral))
        msg = parseStringLiteral();
    }

    std::vector<Value> operands;
    if (cond.isValid())
      operands.push_back(cond);
    std::vector<NamedAttribute> attrs = {
        NamedAttribute("msg", StringAttr::get(context_, msg))};
    return Operation::create(context_, opName, operands, {}, attrs);
  }

  return nullptr;
}

Operation* Parser::parseLLVMOperation(StringRef opName) {
  // llvm.func @name(%args: types) -> result_types { body }
  if (opName == "llvm.func") {
    customOperationParserHandled_ = true;
    if (curToken_.isNot(TokenKind::AtIdent)) {
      emitError("expected function name after llvm.func");
      return nullptr;
    }
    std::string funcName = curToken_.getIdentifier().str();
    consumeToken();

    std::vector<std::string> argNames;
    std::vector<SMLoc> argLocs;
    std::vector<Type> argTypes;
    if (curToken_.is(TokenKind::LParen)) {
      consumeToken();
      do {
        if (curToken_.isNot(TokenKind::PercentIdent)) break;
        argLocs.push_back(curToken_.getLocation());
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

    Type funcType = FunctionType::get(context_, argTypes, resultTypes);
    std::vector<NamedAttribute> attrs;
    attrs.emplace_back("sym_name", StringAttr::get(context_, funcName));
    attrs.emplace_back("function_type", TypeAttr::get(context_, funcType));

    Operation* op = Operation::create(context_, opName, {}, {}, attrs);

    if (curToken_.is(TokenKind::LBrace)) {
      auto region = parseBracedRegion(argNames, argTypes, argLocs);
      if (!region) {
        Operation::destroy(op);
        return nullptr;
      }
      op->addRegion(std::move(region));
    } else {
      auto region = std::make_unique<Region>();
      auto* entryBlock = new Block();
      for (size_t i = 0; i < argNames.size(); ++i)
        entryBlock->addArgument(argTypes[i]);
      region->push_back(entryBlock);
      op->addRegion(std::move(region));
    }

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
    SMLoc loc = curToken_.getLocation();
    consumeToken();

    if (expectToken(TokenKind::Colon, "':' after block argument name").failed())
      return;

    Type type = parseType();
    if (!type.isValid()) return;

    BlockArgument* arg = block->addArgument(type);
    if (registerResultValue(name, *arg, loc).failed())
      return;

  } while (consumeIf(TokenKind::Comma));
}

std::vector<std::string> Parser::parseResultList() {
  std::vector<std::string> names;
  pendingResultLocs_.clear();

  if (curToken_.is(TokenKind::PercentIdent)) {
    pendingResultLocs_.push_back(curToken_.getLocation());
    names.push_back(curToken_.getSpelling().str());
    consumeToken();

    while (consumeIf(TokenKind::Comma)) {
      if (curToken_.is(TokenKind::PercentIdent)) {
        pendingResultLocs_.push_back(curToken_.getLocation());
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
  SMLoc loc = curToken_.getLocation();
  consumeToken();

  auto it = valueTable_.find(name);
  if (it == valueTable_.end()) {
    emitError(loc, "use of undeclared SSA value '" + name + "'");
    return Value();
  }

  valueUseLocs_.push_back({name, loc});
  return it->second;
}

Type Parser::parseType() {
  if (curToken_.is(TokenKind::ExclamationIdent)) {
    std::string aliasName = curToken_.getIdentifier().str();
    auto it = typeAliases_.find(aliasName);
    if (it == typeAliases_.end()) {
      emitError("unknown type alias '!" + aliasName + "'");
      return Type();
    }
    consumeToken();
    return it->second;
  }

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

  std::vector<Type> inputs;
  if (curToken_.isNot(TokenKind::RParen))
    inputs = parseTypeList();

  if (expectToken(TokenKind::RParen, "')'").failed()) {
    return Type();
  }

  std::vector<Type> results;
  if (consumeIf(TokenKind::Arrow)) {
    if (consumeIf(TokenKind::LParen)) {
      if (curToken_.isNot(TokenKind::RParen))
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
  if (curToken_.is(TokenKind::HashIdent)) {
    std::string aliasName = curToken_.getIdentifier().str();
    auto it = attributeAliases_.find(aliasName);
    if (it == attributeAliases_.end()) {
      emitError("unknown attribute alias '#" + aliasName + "'");
      return Attribute();
    }
    consumeToken();
    return it->second;
  }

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

Block* Parser::parseBlockLabel(bool isDefinition) {
  if (curToken_.isNot(TokenKind::CaretIdent)) {
    emitError("expected block label like ^bb1");
    return nullptr;
  }

  std::string name = curToken_.getSpelling().str();
  // Strip the leading '^' from the label (e.g., "^bb0" → "bb0")
  StringRef label = name;
  if (label.starts_with("^"))
    label = label.drop_front(1);
  consumeToken();

  auto it = blockTable_.find(name);
  if (isDefinition) {
    if (definedBlocks_.count(name)) {
      emitError("redefinition of block label '" + name + "'");
      return nullptr;
    }

    definedBlocks_.insert(name);
    if (it != blockTable_.end()) {
      it->second->setLabel(label);
      return it->second;
    }
  } else if (it != blockTable_.end()) {
    return it->second;
  }

  // Create a new block for either a definition or a forward reference.
  auto* block = new Block(label);
  blockTable_[name] = block;
  return block;
}

Block* Parser::parseBlock() {
  Block* block = nullptr;

  // Check for optional block label
  if (curToken_.is(TokenKind::CaretIdent)) {
    block = parseBlockLabel(/*isDefinition=*/true);
    if (!block) return nullptr;
  } else {
    // Unnamed entry block
    block = new Block();
  }

  // Parse block arguments  (e.g. (%a: i32, %b: i32))
  if (curToken_.is(TokenKind::LParen)) {
    consumeToken();
    parseBlockArgumentList(block);
    if (hadError_)
      return nullptr;
    if (expectToken(TokenKind::RParen, "')'").failed())
      return nullptr;
  }

  // Expect ':' after label or after block arguments
  if (expectToken(TokenKind::Colon, "':' after block label").failed())
      return nullptr;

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
  RegionParserScope scope(*this, region.get());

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

  if (finalizeRegion().failed())
    return nullptr;

  return region.release();
}

std::unique_ptr<Region>
Parser::parseBracedRegion(const std::vector<std::string>& argNames,
                          const std::vector<Type>& argTypes,
                          const std::vector<SMLoc>& argLocs) {
  if (expectToken(TokenKind::LBrace, "'{'").failed())
    return nullptr;

  auto region = std::make_unique<Region>();
  RegionParserScope scope(*this, region.get());

  auto entryBlock = std::make_unique<Block>();
  for (size_t i = 0; i < argNames.size() && i < argTypes.size(); ++i) {
    BlockArgument* arg = entryBlock->addArgument(argTypes[i]);
    SMLoc loc = i < argLocs.size() ? argLocs[i] : SMLoc();
    if (registerResultValue(argNames[i], *arg, loc).failed()) {
      return nullptr;
    }
  }

  bool entryPushed = false;
  auto pushEntryBlock = [&] {
    region->push_back(entryBlock.release());
    entryPushed = true;
  };

  while (curToken_.isNot(TokenKind::RBrace) &&
         curToken_.isNot(TokenKind::Eof)) {
    if (curToken_.is(TokenKind::CaretIdent)) {
      if (!entryPushed)
        pushEntryBlock();

      Block* block = parseBlock();
      if (!block) {
        return nullptr;
      }
      region->push_back(block);
      continue;
    }

    Operation* op = parseOperation();
    if (!op) {
      return nullptr;
    }
    entryBlock->push_back(op);
  }

  if (!entryPushed)
    pushEntryBlock();

  if (expectToken(TokenKind::RBrace, "'}'").failed()) {
    return nullptr;
  }

  if (finalizeRegion().failed()) {
    return nullptr;
  }

  return region;
}

ParseResult Parser::finalizeRegion() {
  for (const auto& entry : blockTable_) {
    if (!definedBlocks_.count(entry.first)) {
      std::string blockName = entry.first;
      for (const auto& blockEntry : blockTable_) {
        if (!definedBlocks_.count(blockEntry.first))
          delete blockEntry.second;
      }
      return emitError("reference to undefined block label '" + blockName + "'");
    }
  }

  if (validateRegionSuccessorOperands().failed())
    return ParseResult::failure();

  return ParseResult::success();
}

ParseResult Parser::validateSuccessorOperands(Operation* op, Block* dest,
                                              unsigned operandStart,
                                              unsigned operandCount,
                                              StringRef edgeName) {
  if (!dest)
    return emitError("operation '" + op->getName().str() +
                     "' has missing " + edgeName.str() + " successor");

  if (operandStart + operandCount > op->getNumOperands())
    return emitError("operation '" + op->getName().str() +
                     "' has malformed successor operand range");

  if (operandCount != dest->getNumArguments()) {
    return emitError("operation '" + op->getName().str() + "' passes " +
                     std::to_string(operandCount) + " operand(s) to " +
                     edgeName.str() + " successor '^" +
                     dest->getLabel().str() + "', but destination expects " +
                     std::to_string(dest->getNumArguments()) +
                     " block argument(s)");
  }

  for (unsigned i = 0; i < operandCount; ++i) {
    Type operandType = op->getOperand(operandStart + i).getType();
    Type argType = dest->getArgument(i)->getType();
    if (operandType != argType) {
      std::ostringstream operandTypeStr;
      std::ostringstream argTypeStr;
      operandType.print(operandTypeStr);
      argType.print(argTypeStr);
      return emitError("operation '" + op->getName().str() + "' passes " +
                       operandTypeStr.str() + " to " + edgeName.str() +
                       " successor '^" + dest->getLabel().str() +
                       "' argument #" + std::to_string(i) +
                       ", but destination expects " + argTypeStr.str());
    }
  }

  return ParseResult::success();
}

ParseResult Parser::validateRegionSuccessorOperands() {
  if (!currentRegion_)
    return ParseResult::success();

  for (auto& blockPtr : currentRegion_->getBlocks()) {
    if (!blockPtr)
      continue;

    for (auto& opPtr : blockPtr->getOperations()) {
      Operation* op = opPtr.get();
      StringRef name = op->getName();

      if (name == "cf.br") {
        if (op->getNumSuccessors() != 1)
          return emitError("cf.br must have exactly one successor");
        if (validateSuccessorOperands(op, op->getSuccessor(0), 0,
                                      op->getNumOperands(), "branch")
                .failed())
          return ParseResult::failure();
        continue;
      }

      if (name == "cf.cond_br") {
        if (op->getNumSuccessors() != 2)
          return emitError("cf.cond_br must have exactly two successors");
        if (op->getNumOperands() < 1)
          return emitError("cf.cond_br must have a condition operand");

        unsigned numTrue = 0;
        Attribute attr = op->getAttribute("num_true_operands");
        if (auto intAttr = attr.dyn_cast<IntegerAttr>())
          numTrue = static_cast<unsigned>(intAttr.getValue());
        if (1 + numTrue > op->getNumOperands())
          return emitError("cf.cond_br has malformed true successor operands");

        unsigned numFalse = op->getNumOperands() - 1 - numTrue;
        if (validateSuccessorOperands(op, op->getSuccessor(0), 1, numTrue,
                                      "true")
                .failed())
          return ParseResult::failure();
        if (validateSuccessorOperands(op, op->getSuccessor(1), 1 + numTrue,
                                      numFalse, "false")
                .failed())
          return ParseResult::failure();
        continue;
      }

      if (name == "cf.switch") {
        if (op->getNumOperands() < 1)
          return emitError("cf.switch must have a flag operand");
        if (op->getNumSuccessors() < 1)
          return emitError("cf.switch must have a default successor");

        unsigned offset = 1;
        unsigned numDefault = 0;
        Attribute defaultAttr = op->getAttribute("default_num_operands");
        if (auto intAttr = defaultAttr.dyn_cast<IntegerAttr>())
          numDefault = static_cast<unsigned>(intAttr.getValue());

        if (validateSuccessorOperands(op, op->getSuccessor(0), offset,
                                      numDefault, "default")
                .failed())
          return ParseResult::failure();
        offset += numDefault;

        Attribute caseOpsAttr = op->getAttribute("case_num_operands");
        auto caseOps = caseOpsAttr.dyn_cast<ArrayAttr>();
        unsigned numCases = caseOps ? caseOps.size() : 0;
        if (op->getNumSuccessors() != 1 + numCases)
          return emitError("cf.switch successor count does not match cases");

        for (unsigned i = 0; i < numCases; ++i) {
          unsigned numCaseOperands = 0;
          if (auto intAttr = caseOps.getValue(i).dyn_cast<IntegerAttr>())
            numCaseOperands = static_cast<unsigned>(intAttr.getValue());

          if (validateSuccessorOperands(op, op->getSuccessor(1 + i), offset,
                                        numCaseOperands,
                                        "case " + std::to_string(i))
                  .failed())
            return ParseResult::failure();
          offset += numCaseOperands;
        }

        if (offset != op->getNumOperands())
          return emitError("cf.switch has unused successor operands");
      }
    }
  }

  return ParseResult::success();
}

//===----------------------------------------------------------------------===//
// Parse Utilities
//===----------------------------------------------------------------------===//

void Parser::parseTrailingLocation() {
  if (curToken_.isNot(TokenKind::BareIdentifier) ||
      curToken_.getIdentifier() != "loc")
    return;

  consumeToken();
  if (expectToken(TokenKind::LParen, "'(' after loc").failed())
    return;

  unsigned depth = 1;
  while (depth > 0 && curToken_.isNot(TokenKind::Eof)) {
    if (curToken_.is(TokenKind::LParen)) {
      ++depth;
    } else if (curToken_.is(TokenKind::RParen)) {
      --depth;
      if (depth == 0) {
        consumeToken();
        return;
      }
    }
    consumeToken();
  }

  emitError("expected ')' to close location");
}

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
