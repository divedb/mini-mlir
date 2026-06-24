//===- Lexer.cpp - MLIR Lexer Implementation ------------------*- C++ -*-===//
//
// MiniMLIR - A Minimal MLIR Implementation for Educational Purposes
//
//===----------------------------------------------------------------------===//

#include "mini_mlir/Parser/Lexer.h"
#include "mini_mlir/IR/Context.h"

#include <cctype>
#include <cstdlib>
#include <iostream>
#include <string>

namespace mini_mlir {

//===----------------------------------------------------------------------===//
// Token Implementation
//===----------------------------------------------------------------------===//

int64_t Token::getIntValue() const {
  assert(kind_ == TokenKind::IntegerLiteral && "not an integer literal");
  // Parse hex literal
  if (spelling_.size() > 2 && spelling_[0] == '0' &&
      (spelling_[1] == 'x' || spelling_[1] == 'X')) {
    return std::stoll(spelling_.str(), nullptr, 16);
  }
  return std::stoll(spelling_.str(), nullptr, 10);
}

double Token::getFloatValue() const {
  assert(kind_ == TokenKind::FloatLiteral && "not a float literal");
  return std::stod(spelling_.str());
}

std::string Token::getStringValue() const {
  assert(kind_ == TokenKind::StringLiteral && "not a string literal");
  // Remove quotes
  std::string result;
  for (size_t i = 1; i < spelling_.size() - 1; ++i) {
    if (spelling_[i] == '\\' && i + 1 < spelling_.size() - 1) {
      // Handle escape sequences
      ++i;
      switch (spelling_[i]) {
        case 'n': result += '\n'; break;
        case 't': result += '\t'; break;
        case 'r': result += '\r'; break;
        case '\\': result += '\\'; break;
        case '"': result += '"'; break;
        default: result += spelling_[i]; break;
      }
    } else {
      result += spelling_[i];
    }
  }
  return result;
}

//===----------------------------------------------------------------------===//
// Lexer Implementation
//===----------------------------------------------------------------------===//

Lexer::Lexer(StringRef source, MLIRContext* context)
    : source_(source), curPtr_(source.data()), context_(context) {
  // Add source buffer to source manager
  auto buffer = SourceBuffer::getNewBuffer(source.str());
  buffer->setBufferIdentifier("input.mlir");
  bufferId_ = srcMgr_.addNewSourceBuffer(std::move(buffer));
}

void Lexer::emitError(SMLoc loc, const std::string& message) {
  hadError_ = true;
  auto [line, col] = srcMgr_.getLineAndColumn(loc);
  std::cerr << "error: input.mlir:" << line << ":" << col << ": " << message << "\n";
}

void Lexer::skipWhitespace() {
  while (*curPtr_) {
    switch (*curPtr_) {
      case ' ':
      case '\t':
      case '\n':
      case '\r':
        ++curPtr_;
        break;
      case '/':
        if (*(curPtr_ + 1) == '/') {
          skipComment();
        } else {
          return;
        }
        break;
      case '{':
        if (*(curPtr_ + 1) == '-' && *(curPtr_ + 2) == '#') {
          skipFileMetadata(curPtr_);
        } else {
          return;
        }
        break;
      default:
        return;
    }
  }
}

void Lexer::skipComment() {
  // Skip the '//'
  curPtr_ += 2;
  // Skip until end of line or end of file
  while (*curPtr_ && *curPtr_ != '\n') {
    ++curPtr_;
  }
}

void Lexer::skipFileMetadata(const char* metadataStart) {
  curPtr_ += 3; // Skip "{-#".
  while (*curPtr_) {
    if (*curPtr_ == '#' && *(curPtr_ + 1) == '-' && *(curPtr_ + 2) == '}') {
      curPtr_ += 3;
      return;
    }
    ++curPtr_;
  }

  emitError(SMLoc::getFromPointer(metadataStart),
            "unterminated file metadata block");
}

Token Lexer::lexToken() {
  skipWhitespace();

  const char* tokStart = curPtr_;

  // Check for end of file
  if (*curPtr_ == '\0') {
    return formToken(TokenKind::Eof, tokStart);
  }

  // Dispatch based on the first character
  char c = *curPtr_;

  // Identifier: [a-zA-Z_][a-zA-Z0-9_$.]*
  if (isalpha(c) || c == '_') {
    return lexIdentifier(tokStart);
  }

  // Number: [0-9] ([0-9]*.[0-9]+)? ([eE][+-]?[0-9]+)?
  if (isdigit(c)) {
    return lexNumber(tokStart);
  }

  // String literal: "..."
  if (c == '"') {
    return lexString(tokStart);
  }

  // SSA values, symbols, etc.
  switch (c) {
    case '%':
      ++curPtr_;
      if (isIdentifierChar(*curPtr_)) {
        while (isIdentifierChar(*curPtr_)) ++curPtr_;
        return formToken(TokenKind::PercentIdent, tokStart);
      }
      return formToken(TokenKind::Error, tokStart);
    case '@':
      ++curPtr_;
      if (isIdentifierChar(*curPtr_)) {
        while (isIdentifierChar(*curPtr_)) ++curPtr_;
        return formToken(TokenKind::AtIdent, tokStart);
      }
      return formToken(TokenKind::Error, tokStart);
    case '$':
      ++curPtr_;
      if (isIdentifierChar(*curPtr_)) {
        while (isIdentifierChar(*curPtr_)) ++curPtr_;
        return formToken(TokenKind::DollarIdent, tokStart);
      }
      return formToken(TokenKind::Error, tokStart);
    case '#':
      ++curPtr_;
      if (isIdentifierChar(*curPtr_)) {
        while (isIdentifierChar(*curPtr_)) ++curPtr_;
        return formToken(TokenKind::HashIdent, tokStart);
      }
      return formToken(TokenKind::Error, tokStart);
    case '^':
      ++curPtr_;
      if (isIdentifierChar(*curPtr_)) {
        while (isIdentifierChar(*curPtr_)) ++curPtr_;
        return formToken(TokenKind::CaretIdent, tokStart);
      }
      return formToken(TokenKind::Error, tokStart);
    case '!':
      ++curPtr_;
      if (isIdentifierChar(*curPtr_)) {
        while (isIdentifierChar(*curPtr_)) ++curPtr_;
        return formToken(TokenKind::ExclamationIdent, tokStart);
      }
      return formToken(TokenKind::Error, tokStart);
    default:
      break;
  }

  // Punctuation
  return lexPunctuation(tokStart);
}

Token Lexer::lexNumber(const char* tokStart) {
  // Skip digits before decimal point
  while (isdigit(*curPtr_)) ++curPtr_;

  // Check for hex
  if (curPtr_ == tokStart + 1 && *tokStart == '0' &&
      (*curPtr_ == 'x' || *curPtr_ == 'X')) {
    ++curPtr_;
    while (isxdigit(*curPtr_)) ++curPtr_;
    return formToken(TokenKind::IntegerLiteral, tokStart);
  }

  // Check for decimal point
  if (*curPtr_ == '.' && isdigit(*(curPtr_ + 1))) {
    ++curPtr_;
    while (isdigit(*curPtr_)) ++curPtr_;

    // Check for exponent
    if (*curPtr_ == 'e' || *curPtr_ == 'E') {
      ++curPtr_;
      if (*curPtr_ == '+' || *curPtr_ == '-') ++curPtr_;
      while (isdigit(*curPtr_)) ++curPtr_;
    }

    return formToken(TokenKind::FloatLiteral, tokStart);
  }

  return formToken(TokenKind::IntegerLiteral, tokStart);
}

Token Lexer::lexString(const char* tokStart) {
  ++curPtr_; // Skip opening quote

  while (*curPtr_ && *curPtr_ != '"') {
    if (*curPtr_ == '\\') {
      ++curPtr_; // Skip escape character
      if (*curPtr_) ++curPtr_; // Skip escaped character
    } else {
      ++curPtr_;
    }
  }

  if (*curPtr_ == '"') {
    ++curPtr_; // Skip closing quote
    return formToken(TokenKind::StringLiteral, tokStart);
  }

  // Unterminated string
  return formToken(TokenKind::Error, tokStart);
}

Token Lexer::lexIdentifier(const char* tokStart) {
  // Special case: if we see just 'x' followed by a digit, '?', or another 'x',
  // treat it as the dimension separator.
  // If followed by a letter (like 'i' or 'f'), also treat as separator
  // because the letter starts a type name (i32, f32, etc.)
  if (*tokStart == 'x' && (isdigit(*curPtr_) || *curPtr_ == 'x' ||
                           *curPtr_ == '?' || isalpha(*curPtr_))) {
    ++curPtr_;  // Advance past 'x'
    return formToken(TokenKind::X, tokStart);
  }

  while (isIdentifierChar(*curPtr_)) ++curPtr_;

  StringRef spelling(tokStart, curPtr_ - tokStart);

  // Check for 'x' as a dimension separator
  if (spelling == "x") {
    return formToken(TokenKind::X, tokStart);
  }

  // Check for keywords using simple string comparisons
  TokenKind kind = TokenKind::BareIdentifier;

  if (spelling == "none") kind = TokenKind::KwNone;
  else if (spelling == "index") kind = TokenKind::KwIndex;
  else if (spelling == "i1") kind = TokenKind::KwI1;
  else if (spelling == "i8") kind = TokenKind::KwI8;
  else if (spelling == "i16") kind = TokenKind::KwI16;
  else if (spelling == "i32") kind = TokenKind::KwI32;
  else if (spelling == "i64") kind = TokenKind::KwI64;
  else if (spelling == "f16") kind = TokenKind::KwF16;
  else if (spelling == "f32") kind = TokenKind::KwF32;
  else if (spelling == "f64") kind = TokenKind::KwF64;
  else if (spelling == "bf16") kind = TokenKind::KwBF16;
  else if (spelling == "tensor") kind = TokenKind::KwTensor;
  else if (spelling == "vector") kind = TokenKind::KwVector;
  else if (spelling == "memref") kind = TokenKind::KwMemRef;
  else if (spelling == "tuple") kind = TokenKind::KwTuple;
  else if (spelling == "module") kind = TokenKind::KwModule;
  else if (spelling == "func") kind = TokenKind::KwFunc;
  else if (spelling == "return") kind = TokenKind::KwReturn;
  else if (spelling == "true") kind = TokenKind::KwTrue;
  else if (spelling == "false") kind = TokenKind::KwFalse;

  return formToken(kind, tokStart);
}

Token Lexer::lexPunctuation(const char* tokStart) {
  switch (*curPtr_) {
    case '(':
      ++curPtr_;
      return formToken(TokenKind::LParen, tokStart);
    case ')':
      ++curPtr_;
      return formToken(TokenKind::RParen, tokStart);
    case '{':
      ++curPtr_;
      return formToken(TokenKind::LBrace, tokStart);
    case '}':
      ++curPtr_;
      return formToken(TokenKind::RBrace, tokStart);
    case '[':
      ++curPtr_;
      return formToken(TokenKind::LBracket, tokStart);
    case ']':
      ++curPtr_;
      return formToken(TokenKind::RBracket, tokStart);
    case '<':
      ++curPtr_;
      return formToken(TokenKind::Less, tokStart);
    case '>':
      ++curPtr_;
      return formToken(TokenKind::Greater, tokStart);
    case '=':
      ++curPtr_;
      return formToken(TokenKind::Equal, tokStart);
    case ':':
      ++curPtr_;
      if (*curPtr_ == ':') {
        ++curPtr_;
        return formToken(TokenKind::ColonColon, tokStart);
      }
      return formToken(TokenKind::Colon, tokStart);
    case ',':
      ++curPtr_;
      return formToken(TokenKind::Comma, tokStart);
    case '-':
      ++curPtr_;
      if (*curPtr_ == '>') {
        ++curPtr_;
        return formToken(TokenKind::Arrow, tokStart);
      }
      return formToken(TokenKind::Error, tokStart);
    case '.':
      ++curPtr_;
      return formToken(TokenKind::Dot, tokStart);
    case '?':
      ++curPtr_;
      return formToken(TokenKind::Question, tokStart);
    default:
      ++curPtr_;
      return formToken(TokenKind::Error, tokStart);
  }
}

} // namespace mini_mlir
