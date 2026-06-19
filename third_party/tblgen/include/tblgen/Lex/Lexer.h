#pragma once

#include <cassert>
#include <map>
#include <string>

#include "tblgen/Support/SMLoc.h"

namespace tblgen {

enum class TokenKind {
  //=== Punctuation ===//
  kMinus,        // -
  kPlus,         // +
  kLSquare,      // [
  kRSquare,      // ]
  kLBrace,       // {
  kRBrace,       // }
  kLParen,       // (
  kRParen,       // )
  kLessThan,     // <
  kGreaterThan,  // >
  kColon,        // :
  kSemiColon,    // ;
  kComma,        // ,
  kPeriod,       // .
  kElipsis,      // ...
  kEqual,        // =
  kQuestion,     // ?
  kHash,         // #

  //=== Literals ===//
  kInteger,
  kString,
  kCode,

  //=== Identifiers ===//
  kIdentifier,
  kVarName,

  // Keywords
  kAssert,
  kBit,
  kBits,
  kClass,
  kDag,
  kDef,
  kDump,
  kElse,
  kFalse,
  kField,
  kForeach,
  kDefm,
  kDefset,
  kDefvar,
  kDeftype,
  kIf,
  kIn,
  kInt,
  kInclude,
  kLet,
  kList,
  kMultiClass,
  kThen,
  kTrue,

  //=== Operators ===//
  kBang,
  kCond,

  kError,
  kEOF,
};

const char* GetTokenName(TokenKind king);

bool IsKeyword(TokenKind kind);

class Lexer {
 public:
  SourceMgr* SrcMgr;
  int CurBufID;
  const char* CurPtr;
  const char* TokStart = nullptr;
  const char* TokEnd = nullptr;

  TokenKind LastKind = TokenKind::kEOF;
  std::string LastVal;
  int64_t LastIntVal = 0;
  bool LastIntIsHex = false;

  std::map<std::string, bool> DefinedMacros;

  Lexer(SourceMgr* SM, int BufID);

  TokenKind Lex();
  TokenKind LexToken();

  SMLoc getLoc() const { return SMLoc::getFromPointer(TokStart); }
  SMRange getLocRange() const {
    return SMRange(SMLoc::getFromPointer(TokStart),
                   SMLoc::getFromPointer(TokEnd));
  }
  std::string getCurStr() const {
    return std::string(TokStart, TokEnd - TokStart);
  }
  int64_t getCurIntVal() const { return LastIntVal; }

  void setMacro(const std::string& Name, bool Value) {
    DefinedMacros[Name] = Value;
  }

 private:
  TokenKind LexInclude();
  TokenKind LexIdentifier();
  TokenKind LexString();
  TokenKind LexCode();
  TokenKind LexExclaim();
  TokenKind LexNumber();
  TokenKind LexComment();

  bool IsAtStartOfLine();
  bool consumeIf(char C);
  void SkipWhitespace();
  void SkipBCPLComment();
  void SkipCStyleComment();
  TokenKind returnError(const char* Loc, const std::string& Msg);
  TokenKind processInclude(const std::string& Filename);

  void InitPreprocessor();
  bool HandlePreprocessorDirective();
};

}  // end namespace tblgen
