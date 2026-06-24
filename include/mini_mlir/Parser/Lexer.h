//===- Lexer.h - MLIR Lexer -----------------------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
// This file defines the Lexer class for tokenizing MLIR source code.
//
//===----------------------------------------------------------------------===//

#ifndef MINI_MLIR_PARSER_LEXER_H
#define MINI_MLIR_PARSER_LEXER_H

#include "mini_mlir/Support/Platform.h"
#include "mini_mlir/Support/ADT/StringRef.h"
#include "mini_mlir/Support/SourceLocation.h"
#include "mini_mlir/Support/SourceMgr.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <string>

namespace mini_mlir {

class MLIRContext;

//===----------------------------------------------------------------------===//
// Token - Represents a token in the MLIR source
//===----------------------------------------------------------------------===//

/// TokenKind - The kind of token.
enum class TokenKind : uint8_t {
  // Markers
  Eof,     // End of file
  Error,   // Error token

  // Literals
  IntegerLiteral,   // e.g., 42, 0xFF
  FloatLiteral,     // e.g., 3.14, 1.0e10
  StringLiteral,    // e.g., "hello"

  // Identifiers and keywords
  Identifier,       // e.g., foo, @foo, %foo
  BareIdentifier,   // e.g., foo (without prefix)

  // Punctuation
  LParen,           // (
  RParen,           // )
  LBrace,           // {
  RBrace,           // }
  LBracket,         // [
  RBracket,         // ]
  Less,             // <
  Greater,          // >
  Equal,            // =
  Colon,            // :
  Comma,            // ,
  Arrow,            // ->
  ColonColon,       // ::
  Dot,              // .
  Question,         // ?
  X,                // x (dimension separator)

  // MLIR specific
  PercentIdent,     // %foo
  AtIdent,          // @foo
  DollarIdent,      // $foo
  HashIdent,        // #foo
  CaretIdent,       // ^foo
  ExclamationIdent, // !foo

  // Type keywords
  KwNone,
  KwIndex,
  KwI1, KwI8, KwI16, KwI32, KwI64,
  KwF16, KwF32, KwF64, KwBF16,
  KwTensor, KwVector, KwMemRef, KwTuple,

  // Operation keywords
  KwModule,
  KwFunc,
  KwReturn,

  // Attribute keywords
  KwTrue,
  KwFalse,
};

/// Token - Represents a token with its kind, location, and value.
class Token {
public:
  Token(TokenKind kind, StringRef spelling, SMLoc location)
      : kind_(kind), spelling_(spelling), location_(location) {}

  /// Get the token kind.
  [[nodiscard]] TokenKind getKind() const { return kind_; }

  /// Get the spelling (text) of the token.
  [[nodiscard]] StringRef getSpelling() const { return spelling_; }

  /// Get the source location.
  [[nodiscard]] SMLoc getLocation() const { return location_; }

  /// Check if this token is of a specific kind.
  [[nodiscard]] bool is(TokenKind kind) const { return kind_ == kind; }
  [[nodiscard]] bool isNot(TokenKind kind) const { return kind_ != kind; }

  /// Check if this is an identifier token.
  [[nodiscard]] bool isAnyIdentifier() const {
    return kind_ == TokenKind::Identifier ||
           kind_ == TokenKind::BareIdentifier ||
           kind_ == TokenKind::PercentIdent ||
           kind_ == TokenKind::AtIdent ||
           kind_ == TokenKind::DollarIdent ||
           kind_ == TokenKind::HashIdent ||
           kind_ == TokenKind::CaretIdent ||
           kind_ == TokenKind::ExclamationIdent;
  }

  /// Check if this is a keyword token (types, ops, etc.).
  [[nodiscard]] bool isKeyword() const {
    return kind_ >= TokenKind::KwNone;
  }

  /// Get the identifier string (without prefix).
  [[nodiscard]] StringRef getIdentifier() const {
    if (kind_ == TokenKind::BareIdentifier ||
        kind_ == TokenKind::Identifier) {
      return spelling_;
    }
    if (spelling_.size() > 1) {
      return spelling_.drop_front(1);
    }
    return "";
  }

  /// Get integer value.
  [[nodiscard]] int64_t getIntValue() const;

  /// Get float value.
  [[nodiscard]] double getFloatValue() const;

  /// Get string value (without quotes).
  [[nodiscard]] std::string getStringValue() const;

private:
  TokenKind kind_;
  StringRef spelling_;
  SMLoc location_;
};

//===----------------------------------------------------------------------===//
// Lexer - Tokenizes MLIR source code
//===----------------------------------------------------------------------===//

/// Lexer - Tokenizes MLIR source code into a stream of tokens.
class Lexer {
public:
  explicit Lexer(StringRef source, MLIRContext* context);

  /// Get the next token.
  Token lexToken();

  /// Get the current location.
  [[nodiscard]] SMLoc getCurrentLoc() const {
    return SMLoc::getFromPointer(curPtr_);
  }

  /// Get the source manager.
  [[nodiscard]] SourceMgr& getSourceMgr() { return srcMgr_; }

  /// Form a token with the given kind and location.
  Token formToken(TokenKind kind, const char* tokStart) {
    return Token(kind, StringRef(tokStart, curPtr_ - tokStart),
                 SMLoc::getFromPointer(tokStart));
  }

  /// Emit an error at the given location.
  void emitError(SMLoc loc, const std::string& message);

  [[nodiscard]] bool hasError() const { return hadError_; }

private:
  /// Skip whitespace and comments.
  void skipWhitespace();

  /// Skip a line comment.
  void skipComment();

  /// Skip an MLIR file metadata block: {-# ... #-}.
  void skipFileMetadata(const char* metadataStart);

  /// Lex a number (integer or float).
  Token lexNumber(const char* tokStart);

  /// Lex a string literal.
  Token lexString(const char* tokStart);

  /// Lex an identifier.
  Token lexIdentifier(const char* tokStart);

  /// Lex a punctuation token.
  Token lexPunctuation(const char* tokStart);

  /// Check if a character is valid in an identifier.
  [[nodiscard]] static bool isIdentifierChar(char c) {
    return isalnum(c) || c == '_' || c == '$' || c == '-';
  }

  /// Check if a character is a valid start of an identifier.
  [[nodiscard]] static bool isIdentifierStart(char c) {
    return isalpha(c) || c == '_';
  }

  StringRef source_;
  const char* curPtr_;
  MLIRContext* context_;
  SourceMgr srcMgr_;
  unsigned bufferId_ = 0;
  bool hadError_ = false;
};

} // namespace mini_mlir

#endif // MINI_MLIR_PARSER_LEXER_H
