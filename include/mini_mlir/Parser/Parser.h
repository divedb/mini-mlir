//===- Parser.h - MLIR Parser ---------------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Parser class for parsing MLIR source code.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_PARSER_PARSER_H
#define MINI_MLIR_PARSER_PARSER_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/Parser/Lexer.h"
#include "mini_mlir/IR/Module.h"

#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace mini_mlir {

class MLIRContext;
class Operation;
class Block;
class Region;
class Value;
class Type;
class Attribute;

//===----------------------------------------------------------------------===//
// ParseResult - Result of parsing operations
//===----------------------------------------------------------------------===//

/// ParseResult - Represents the result of a parsing operation.
class ParseResult {
public:
  explicit ParseResult(bool success) : success_(success) {}

  [[nodiscard]] bool succeeded() const { return success_; }
  [[nodiscard]] bool failed() const { return !success_; }

  static ParseResult success() { return ParseResult(true); }
  static ParseResult failure() { return ParseResult(false); }

private:
  bool success_;
};

//===----------------------------------------------------------------------===//
// Parser - Parses MLIR source code
//===----------------------------------------------------------------------===//

/// Parser - Parses MLIR source code into an MLIR Module.
class Parser {
public:
  explicit Parser(StringRef source, MLIRContext* context);

  /// Parse a module.
  [[nodiscard]] std::unique_ptr<Module> parseModule();

  /// Parse an operation.
  [[nodiscard]] Operation* parseOperation();

  /// Parse a type.
  [[nodiscard]] Type parseType();

  /// Parse an attribute.
  [[nodiscard]] Attribute parseAttribute();

  /// Parse a value reference (e.g., %0, %arg0).
  [[nodiscard]] Value parseValue();

  /// Parse a block.
  [[nodiscard]] Block* parseBlock();

  /// Parse a region.
  [[nodiscard]] Region* parseRegion();

private:
  class RegionParserScope;

  /// Get the current token.
  [[nodiscard]] const Token& getCurrentToken() const { return curToken_; }

  /// Advance to the next token.
  void consumeToken() {
    curToken_ = lexer_.lexToken();
    hadError_ |= lexer_.hasError();
  }

  /// Advance to the next token if the current token matches.
  bool consumeIf(TokenKind kind) {
    if (curToken_.is(kind)) {
      consumeToken();
      return true;
    }
    return false;
  }

  /// Expect a token of the given kind.
  ParseResult expectToken(TokenKind kind, const std::string& message);

  /// Emit an error at the current location.
  ParseResult emitError(const std::string& message);

  /// Emit an error at a specific location.
  ParseResult emitError(SMLoc loc, const std::string& message);

  //===--------------------------------------------------------------------===//
  // Parsing Helpers
  //===--------------------------------------------------------------------===//

  /// Parse a type in MLIR format (e.g., i32, f64, tensor<2xi32>).
  [[nodiscard]] Type parseBuiltinType();

  /// Parse a function type (e.g., (i32, i32) -> i32).
  [[nodiscard]] Type parseFunctionType();

  /// Parse a tensor type (e.g., tensor<2x3xi32>).
  [[nodiscard]] Type parseTensorType();

  /// Parse a memref type (e.g., memref<2x3xf32>).
  [[nodiscard]] Type parseMemRefType();

  /// Parse a vector type (e.g., vector<4xf32>).
  [[nodiscard]] Type parseVectorType();

  /// Parse a tuple type (e.g., tuple<i32, f32>).
  [[nodiscard]] Type parseTupleType();

  /// Parse a dimension list (e.g., 2x3x4).
  [[nodiscard]] std::vector<int64_t> parseDimensionList();

  /// Parse an integer literal.
  [[nodiscard]] int64_t parseIntegerLiteral();

  /// Parse a float literal.
  [[nodiscard]] double parseFloatLiteral();

  /// Parse a string literal.
  [[nodiscard]] std::string parseStringLiteral();

  /// Parse an identifier.
  [[nodiscard]] StringRef parseIdentifier();

  /// Parse a value identifier (e.g., %0, %result).
  [[nodiscard]] Value parseValueIdentifier();

  /// Parse a value identifier and return its SSA name.
  [[nodiscard]] std::string parseSSAName();

  /// Parse a block label reference or definition (e.g., ^bb0).
  [[nodiscard]] Block* parseBlockLabel(bool isDefinition = false);

  /// Parse a block argument list.
  void parseBlockArgumentList(Block* block);

  /// Parse an operation result list (e.g., %0, %1 =).
  [[nodiscard]] std::vector<std::string> parseResultList();

  /// Parse an operand list (e.g., %0, %1).
  [[nodiscard]] std::vector<Value> parseOperandList();

  /// Parse a type list (e.g., i32, f64).
  [[nodiscard]] std::vector<Type> parseTypeList();

  /// Parse an attribute dictionary (e.g., {attr = "value"}).
  [[nodiscard]] DictionaryAttr parseAttributeDict();

  /// Parse a named attribute (e.g., attr = "value").
  [[nodiscard]] NamedAttribute parseNamedAttribute();

  /// Parse a trailing type (e.g., : i32).
  [[nodiscard]] Type parseTrailingType();

  /// Parse a trailing location (e.g., loc("file.mlir":1:2)).
  void parseTrailingLocation();

  /// Parse a braced region body with optional entry block arguments.
  [[nodiscard]] std::unique_ptr<Region>
  parseBracedRegion(const std::vector<std::string>& argNames,
                    const std::vector<Type>& argTypes,
                    const std::vector<SMLoc>& argLocs = {});

  /// Finalize region parser state after parsing a braced region.
  [[nodiscard]] ParseResult finalizeRegion();

  /// Validate operands passed to a successor block.
  [[nodiscard]] ParseResult validateSuccessorOperands(Operation* op,
                                                      Block* dest,
                                                      unsigned operandStart,
                                                      unsigned operandCount,
                                                      StringRef edgeName);

  /// Validate control-flow successor operands in the current region.
  [[nodiscard]] ParseResult validateRegionSuccessorOperands();

  //===--------------------------------------------------------------------===//
  // Top-Level Parsing
  //===--------------------------------------------------------------------===//

  /// Parse top-level operations and declarations into the given block.
  [[nodiscard]] ParseResult parseTopLevel(Block* topLevelBlock,
                                          bool stopAtRBrace = false);

  /// Parse a top-level attribute alias definition (e.g., #foo = 42 : i32).
  [[nodiscard]] ParseResult parseAttributeAliasDef();

  /// Parse a top-level type alias definition (e.g., !foo = tensor<4xi32>).
  [[nodiscard]] ParseResult parseTypeAliasDef();

  /// Finalize top-level parser state after reaching the end of the file.
  [[nodiscard]] ParseResult finalizeTopLevel();

  //===--------------------------------------------------------------------===//
  // Operation Parsing
  //===--------------------------------------------------------------------===//

  /// Parse a generic operation.
  [[nodiscard]] Operation* parseGenericOperation();

  /// Try to parse a custom operation (e.g., arith.addi, func.func).
  /// Returns nullptr if the op name does not have a custom parser;
  /// the caller should fall back to the generic format.
  [[nodiscard]] Operation* parseCustomOperation(StringRef opName);
  [[nodiscard]] Operation* parseBuiltinOperation(StringRef opName);
  [[nodiscard]] Operation* parseFuncOperation(StringRef opName);
  [[nodiscard]] Operation* parseArithOperation(StringRef opName);
  [[nodiscard]] Operation* parseSCFOperation(StringRef opName);
  [[nodiscard]] Operation* parseCFOperation(StringRef opName);
  [[nodiscard]] Operation* parseVectorOperation(StringRef opName);
  [[nodiscard]] Operation* parseLLVMOperation(StringRef opName);

  /// Parse an operation name.
  [[nodiscard]] StringRef parseOperationName();

  /// Register a parsed SSA result value.
  [[nodiscard]] ParseResult registerResultValue(const std::string& name,
                                                Value value, SMLoc loc);

  //===--------------------------------------------------------------------===//
  // State
  //===--------------------------------------------------------------------===//

  Lexer lexer_;
  Token curToken_;
  MLIRContext* context_;
  bool hadError_ = false;

  // Value table: SSA name -> Value
  std::unordered_map<std::string, Value> valueTable_;

  // SSA source locations.
  std::unordered_map<std::string, SMLoc> valueDefinitionLocs_;
  std::vector<std::pair<std::string, SMLoc>> valueUseLocs_;
  std::vector<SMLoc> pendingResultLocs_;

  // Block table: block label -> Block
  std::unordered_map<std::string, Block*> blockTable_;

  // Block labels that were actually defined in a region.
  std::unordered_set<std::string> definedBlocks_;

  // Top-level alias tables.
  std::unordered_map<std::string, Attribute> attributeAliases_;
  std::unordered_map<std::string, Type> typeAliases_;
  std::unordered_map<std::string, SMLoc> attributeAliasLocs_;
  std::unordered_map<std::string, SMLoc> typeAliasLocs_;

  // Set by parseCustomOperation when an operation name is claimed by a custom
  // parser. A claimed parser returning nullptr means parse failure, not
  // "fall back to generic".
  bool customOperationParserHandled_ = false;
  bool parsedQuotedOperationName_ = false;

  // Current region being parsed
  Region* currentRegion_ = nullptr;

  // Current block being parsed
  Block* currentBlock_ = nullptr;
};

//===----------------------------------------------------------------------===//
// Parse Utilities
//===----------------------------------------------------------------------===//

/// Parse a module from a string.
[[nodiscard]] std::unique_ptr<Module> parseModule(StringRef source,
                                                  MLIRContext* context);

/// Parse an operation from a string.
[[nodiscard]] Operation* parseOperation(StringRef source,
                                        MLIRContext* context);

/// Parse a type from a string.
[[nodiscard]] Type parseType(StringRef source, MLIRContext* context);

/// Parse an attribute from a string.
[[nodiscard]] Attribute parseAttribute(StringRef source, MLIRContext* context);

} // namespace mini_mlir

#endif // MINI_MLIR_PARSER_PARSER_H
