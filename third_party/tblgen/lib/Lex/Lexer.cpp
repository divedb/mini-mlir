#include "tblgen/Lex/Lexer.h"

#include <cctype>
#include <fstream>
#include <sstream>

#include "tblgen/Support/Error.h"

namespace tblgen {

namespace {

constexpr bool IsUnderOrAlpha(char ch) { return ch == '_' || std::isalpha(ch); }

TokenKind lookupKeyword(const std::string& Str) {
  if (Str == "assert") return TokenKind::kAssert;
  if (Str == "bit") return TokenKind::kBit;
  if (Str == "bits") return TokenKind::kBits;
  if (Str == "class") return TokenKind::kClass;
  if (Str == "code") return TokenKind::kCode;
  if (Str == "dag") return TokenKind::kDag;
  if (Str == "def") return TokenKind::kDef;
  if (Str == "defm") return TokenKind::kDefm;
  if (Str == "defset") return TokenKind::kDefset;
  if (Str == "deftype")    return TokenKind::kDeftype;
  if (Str == "defvar")     return TokenKind::kDefvar;
  if (Str == "dump") return TokenKind::kDump;
  if (Str == "else") return TokenKind::kElse;
  if (Str == "false") return TokenKind::kFalse;
  if (Str == "field") return TokenKind::kField;
  if (Str == "foreach") return TokenKind::kForeach;
  if (Str == "if") return TokenKind::kIf;
  if (Str == "in") return TokenKind::kIn;
  if (Str == "include") return TokenKind::kInclude;
  if (Str == "int") return TokenKind::kInt;
  if (Str == "let") return TokenKind::kLet;
  if (Str == "list") return TokenKind::kList;
  if (Str == "multiclass") return TokenKind::kMultiClass;
  if (Str == "string") return TokenKind::kString;
  if (Str == "then") return TokenKind::kThen;
  if (Str == "true") return TokenKind::kTrue;
  return TokenKind::kIdentifier;
}

}  // namespace

// =========================================================================
// Lexer
// =========================================================================

Lexer::Lexer(SourceMgr* SM, int BufID) : SrcMgr(SM), CurBufID(BufID) {
  if (BufID >= 0 && BufID < (int)SM->Buffers.size()) {
    CurPtr = SM->Buffers[BufID]->Content.data();
  } else {
    CurPtr = nullptr;
  }
  InitPreprocessor();
}

void Lexer::InitPreprocessor() {
  // Built-in macros
  DefinedMacros["__tablegen__"] = true;
  DefinedMacros["__TABLEGEN__"] = true;
}

bool Lexer::IsAtStartOfLine() {
  const char* P = CurPtr;

  while (P > SrcMgr->Buffers[CurBufID]->Content.data() && *(P - 1) != '\n') --P;

  // Skip whitespace
  while (P < CurPtr && (*P == ' ' || *P == '\t')) ++P;

  return P == CurPtr;
}

bool Lexer::consumeIf(char C) {
  if (*CurPtr == C) {
    ++CurPtr;
    return true;
  }
  return false;
}

void Lexer::SkipWhitespace() {
  while (std::isspace(*CurPtr)) ++CurPtr;
}

void Lexer::SkipBCPLComment() {
  ++CurPtr;  // skip second '/'

  while (*CurPtr && *CurPtr != '\n') ++CurPtr;
}

void Lexer::SkipCStyleComment() {
  ++CurPtr;  // skip '*'
  int Depth = 1;
  while (*CurPtr && Depth > 0) {
    if (*CurPtr == '/' && *(CurPtr + 1) == '*') {
      Depth++;
      CurPtr += 2;
    } else if (*CurPtr == '*' && *(CurPtr + 1) == '/') {
      Depth--;
      CurPtr += 2;
    } else {
      ++CurPtr;
    }
  }
}

TokenKind Lexer::Lex() {
  TokStart = CurPtr;
  LastVal.clear();
  LastIntVal = 0;

  while (true) {
    SkipWhitespace();

    if (*CurPtr == '\0') {
      TokEnd = CurPtr;

      return LastKind = TokenKind::kEOF;
    }

    if (*CurPtr == '/' && *(CurPtr + 1) == '/') {
      SkipBCPLComment();
      TokStart = CurPtr;
      continue;
    }

    if (*CurPtr == '/' && *(CurPtr + 1) == '*') {
      SkipCStyleComment();
      TokStart = CurPtr;
      continue;
    }

    // Check for preprocessor directives at start of line
    if (*CurPtr == '#' && IsAtStartOfLine()) {
      if (HandlePreprocessorDirective()) {
        TokStart = CurPtr;
        continue;
      }
    }

    break;
  }

  TokStart = CurPtr;
  LastKind = LexToken();
  TokEnd = CurPtr;

  return LastKind;
}

TokenKind Lexer::LexToken() {
  TokStart = CurPtr;

  switch (*CurPtr) {
    case '\0':
      TokEnd = CurPtr;
      return TokenKind::kEOF;

    case '"':
      return LexString();

    case '[':
      if (*(CurPtr + 1) == '{') {
        return LexCode();
      }
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kLSquare;

    case '!':
      return LexExclaim();

    case '$': {
      ++CurPtr;
      if (IsUnderOrAlpha(*CurPtr)) {
        const char* NameStart = CurPtr;
        while (isalnum(*CurPtr) || *CurPtr == '_') ++CurPtr;
        TokEnd = CurPtr;
        LastVal = std::string(NameStart, CurPtr - NameStart);
        return TokenKind::kVarName;
      }
      return returnError(TokStart, "Expected identifier after '$'");
    }

    case '+':
      if (isdigit(static_cast<unsigned char>(*(CurPtr + 1)))) {
        return LexNumber();
      }
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kPlus;
    case '-':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kMinus;

      // 123abc is ambiguous between Integer(123) + Identifier(abc) and a single
      // Identifier(123abc). Per the rule, numeric literal wins, so the current
      // dispatch — digits -> LexNumber() -> reads 123, stops at a — is correct.
      // The remaining abc gets picked up on the next call as an Identifier.
    case '0':
    case '1':
    case '2':
    case '3':
    case '4':
    case '5':
    case '6':
    case '7':
    case '8':
    case '9':
      return LexNumber();

    case '_':
    case 'a':
    case 'b':
    case 'c':
    case 'd':
    case 'e':
    case 'f':
    case 'g':
    case 'h':
    case 'i':
    case 'j':
    case 'k':
    case 'l':
    case 'm':
    case 'n':
    case 'o':
    case 'p':
    case 'q':
    case 'r':
    case 's':
    case 't':
    case 'u':
    case 'v':
    case 'w':
    case 'x':
    case 'y':
    case 'z':
    case 'A':
    case 'B':
    case 'C':
    case 'D':
    case 'E':
    case 'F':
    case 'G':
    case 'H':
    case 'I':
    case 'J':
    case 'K':
    case 'L':
    case 'M':
    case 'N':
    case 'O':
    case 'P':
    case 'Q':
    case 'R':
    case 'S':
    case 'T':
    case 'U':
    case 'V':
    case 'W':
    case 'X':
    case 'Y':
    case 'Z':
      return LexIdentifier();

    case '(':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kLParen;
    case ')':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kRParen;
    case '{':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kLBrace;
    case '}':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kRBrace;
    case ']':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kRSquare;
    case '<':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kLessThan;
    case '>':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kGreaterThan;
    case ',':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kComma;
    case ':':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kColon;
    case ';':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kSemiColon;
    case '=':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kEqual;
    case '?':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kQuestion;
    case '#':
      ++CurPtr;
      TokEnd = CurPtr;
      return TokenKind::kHash;
    case '.':
      ++CurPtr;
      if (*CurPtr == '.' && *(CurPtr + 1) == '.') {
        CurPtr += 2;
        TokEnd = CurPtr;
        return TokenKind::kElipsis;
      }
      TokEnd = CurPtr;
      return TokenKind::kPeriod;

    default:
      return returnError(TokStart, "Unexpected character");
  }
}

TokenKind Lexer::LexIdentifier() {
  TokStart = CurPtr;
  while (isalnum(*CurPtr) || *CurPtr == '_') ++CurPtr;
  TokEnd = CurPtr;
  LastVal = std::string(TokStart, TokEnd - TokStart);

  // Check for keywords
  auto KW = lookupKeyword(LastVal);
  if (KW != TokenKind::kIdentifier) return KW;

  return TokenKind::kIdentifier;
}

TokenKind Lexer::LexString() {
  TokStart = CurPtr;
  ++CurPtr;  // skip opening "
  std::string Val;

  while (*CurPtr && *CurPtr != '"') {
    if (*CurPtr == '\\') {
      ++CurPtr;
      switch (*CurPtr) {
        case '\\':
          Val += '\\';
          break;
        case '"':
          Val += '"';
          break;
        case 'n':
          Val += '\n';
          break;
        case 't':
          Val += '\t';
          break;
        case '\'':
          Val += '\'';
          break;
        default:
          Val += *CurPtr;
          break;
      }
      ++CurPtr;
    } else {
      // Allow newlines in strings (like LLVM)
      Val += *CurPtr;
      ++CurPtr;
    }
  }

  if (*CurPtr != '"') {
    return returnError(TokStart, "Unterminated string");
  }
  ++CurPtr;  // skip closing "
  TokEnd = CurPtr;
  LastVal = Val;
  return TokenKind::kString;
}

TokenKind Lexer::LexCode() {
  // Skip "[{"
  CurPtr += 2;
  TokStart = CurPtr;

  std::string Val;
  int Depth = 1;

  while (*CurPtr && Depth > 0) {
    if (*CurPtr == '[' && *(CurPtr + 1) == '{') {
      Depth++;
      CurPtr += 2;
    } else if (*CurPtr == '}' && *(CurPtr + 1) == ']') {
      Depth--;
      if (Depth == 0) {
        Val = std::string(TokStart, CurPtr - TokStart);
        CurPtr += 2;
        break;
      }
      CurPtr += 2;
    } else {
      Val += *CurPtr;
      ++CurPtr;
    }
  }

  if (Depth > 0) {
    return returnError(TokStart, "Unterminated code fragment");
  }
  TokEnd = CurPtr;
  LastVal = Val;
  return TokenKind::kCode;
}

TokenKind Lexer::LexExclaim() {
  TokStart = CurPtr;
  ++CurPtr;  // skip '!'

  if (isalpha(*CurPtr) || *CurPtr == '_') {
    // Read the bang operator name
    const char* NameStart = CurPtr;
    while (isalnum(*CurPtr) || *CurPtr == '_') ++CurPtr;
    LastVal = std::string(NameStart, CurPtr - NameStart);

    if (LastVal == "cond") {
      TokEnd = CurPtr;
      return TokenKind::kCond;
    }

    TokEnd = CurPtr;
    return TokenKind::kBang;
  }

  return returnError(TokStart, "Invalid bang operator");
}

TokenKind Lexer::LexNumber() {
  TokStart = CurPtr;
  const char* Start = CurPtr;
  bool IsNegative = false;

  if (*CurPtr == '+' || *CurPtr == '-') {
    if (*CurPtr == '-') IsNegative = true;

    ++CurPtr;
  }

  if (*CurPtr == '0' && (*(CurPtr + 1) == 'x' || *(CurPtr + 1) == 'X')) {
    // Hex
    CurPtr += 2;
    const char* DigitsStart = CurPtr;
    while (isxdigit(*CurPtr)) ++CurPtr;
    std::string NumStr(DigitsStart, CurPtr - DigitsStart);
    if (NumStr.empty()) NumStr = "0";
    LastIntVal = strtoll(NumStr.c_str(), nullptr, 16);
    if (IsNegative) LastIntVal = -LastIntVal;
    LastIntIsHex = true;
  } else if (*CurPtr == '0' && (*(CurPtr + 1) == 'b' || *(CurPtr + 1) == 'B')) {
    // Binary
    CurPtr += 2;
    const char* DigitsStart = CurPtr;
    while (*CurPtr == '0' || *CurPtr == '1') ++CurPtr;
    std::string NumStr(DigitsStart, CurPtr - DigitsStart);
    if (NumStr.empty()) NumStr = "0";
    LastIntVal = strtoll(NumStr.c_str(), nullptr, 2);
    if (IsNegative) LastIntVal = -LastIntVal;
  } else {
    // Decimal
    while (isdigit(*CurPtr)) ++CurPtr;
    std::string NumStr(Start, CurPtr - Start);
    LastIntVal = strtoll(NumStr.c_str(), nullptr, 10);
  }

  TokEnd = CurPtr;

  return TokenKind::kInteger;
}

TokenKind Lexer::returnError(const char* Loc, const std::string& Msg) {
  PrintError(SMLoc::getFromPointer(Loc), Msg);
  TokEnd = CurPtr;
  return TokenKind::kError;
}

bool Lexer::HandlePreprocessorDirective() {
  // CurPtr is at '#'
  const char* LineStart = CurPtr;
  ++CurPtr;  // skip '#'
  SkipWhitespace();

  const char* DirStart = CurPtr;
  while (isalnum(*CurPtr)) ++CurPtr;
  std::string Directive(DirStart, CurPtr - DirStart);

  SkipWhitespace();

  if (Directive == "define") {
    const char* MacroStart = CurPtr;
    while (isalnum(*CurPtr) || *CurPtr == '_') ++CurPtr;
    std::string Macro(MacroStart, CurPtr - MacroStart);
    DefinedMacros[Macro] = true;
    // Skip to end of line
    while (*CurPtr && *CurPtr != '\n') ++CurPtr;
    if (*CurPtr == '\n') ++CurPtr;
    return true;
  }

  if (Directive == "ifdef" || Directive == "ifndef") {
    const char* MacroStart = CurPtr;
    while (isalnum(*CurPtr) || *CurPtr == '_') ++CurPtr;
    std::string Macro(MacroStart, CurPtr - MacroStart);

    bool Defined = (DefinedMacros.find(Macro) != DefinedMacros.end());
    bool Condition = (Directive == "ifdef") ? Defined : !Defined;

    // Skip rest of the directive line
    while (*CurPtr && *CurPtr != '\n') ++CurPtr;
    if (*CurPtr == '\n') ++CurPtr;

    if (!Condition) {
      // Skip content until #endif or #else
      int Depth = 1;
      while (*CurPtr && Depth > 0) {
        const char* SavedPtr = CurPtr;
        // Check for nested ifdef
        if (*CurPtr == '#' && IsAtStartOfLine()) {
          const char* P = CurPtr + 1;
          while (*P == ' ' || *P == '\t') ++P;
          if (strncmp(P, "ifdef", 5) == 0 || strncmp(P, "ifndef", 6) == 0) {
            Depth++;
          } else if (strncmp(P, "endif", 5) == 0) {
            Depth--;
            if (Depth == 0) {
              CurPtr = P + 5;
              // Skip to end of line
              while (*CurPtr && *CurPtr != '\n') ++CurPtr;
              if (*CurPtr == '\n') ++CurPtr;
              break;
            }
          } else if (strncmp(P, "else", 4) == 0 && Depth == 1) {
            CurPtr = P + 4;
            while (*CurPtr && *CurPtr != '\n') ++CurPtr;
            if (*CurPtr == '\n') ++CurPtr;
            break;
          }
        }
        ++CurPtr;
      }
    } else {
      // Condition is true — keep content, already past the #ifdef line
    }
    return true;
  }

  if (Directive == "else") {
    // Skip to #endif
    while (*CurPtr && *CurPtr != '\n') ++CurPtr;
    if (*CurPtr == '\n') ++CurPtr;
    int Depth = 1;
    while (*CurPtr && Depth > 0) {
      if (*CurPtr == '#' && IsAtStartOfLine()) {
        const char* P = CurPtr + 1;
        while (*P == ' ' || *P == '\t') ++P;
        if (strncmp(P, "ifdef", 5) == 0 || strncmp(P, "ifndef", 6) == 0) {
          Depth++;
        } else if (strncmp(P, "endif", 5) == 0) {
          Depth--;
        }
      }
      ++CurPtr;
    }
    return true;
  }

  if (Directive == "endif") {
    // Skip to end of line
    while (*CurPtr && *CurPtr != '\n') ++CurPtr;
    if (*CurPtr == '\n') ++CurPtr;
    return true;
  }

  // Unknown directive, skip it
  while (*CurPtr && *CurPtr != '\n') ++CurPtr;
  if (*CurPtr == '\n') ++CurPtr;
  return true;
}

const char* GetTokenName(TokenKind king) {
  switch (king) {
    case TokenKind::kMinus:
      return "-";
    case TokenKind::kPlus:
      return "+";
    case TokenKind::kLSquare:
      return "[";
    case TokenKind::kRSquare:
      return "]";
    case TokenKind::kLBrace:
      return "{";
    case TokenKind::kRBrace:
      return "}";
    case TokenKind::kLParen:
      return "(";
    case TokenKind::kRParen:
      return ")";
    case TokenKind::kLessThan:
      return "<";
    case TokenKind::kGreaterThan:
      return ">";
    case TokenKind::kColon:
      return ":";
    case TokenKind::kSemiColon:
      return ";";
    case TokenKind::kComma:
      return ",";
    case TokenKind::kPeriod:
      return ".";
    case TokenKind::kElipsis:
      return "...";
    case TokenKind::kEqual:
      return "=";
    case TokenKind::kQuestion:
      return "?";
    case TokenKind::kHash:
      return "#";
    case TokenKind::kInteger:
      return "integer";
    case TokenKind::kString:
      return "string";
    case TokenKind::kCode:
      return "code";
    case TokenKind::kIdentifier:
      return "identifier";
    case TokenKind::kVarName:
      return "var name";
    case TokenKind::kAssert:
      return "assert";
    case TokenKind::kBit:
      return "bit";
    case TokenKind::kBits:
      return "bits";
    case TokenKind::kClass:
      return "class";
    case TokenKind::kDag:
      return "dag";
    case TokenKind::kDef:
      return "def";
    case TokenKind::kDump:
      return "dump";
    case TokenKind::kElse:
      return "else";
    case TokenKind::kFalse:
      return "false";
    case TokenKind::kField:
      return "field";
    case TokenKind::kForeach:
      return "foreach";
    case TokenKind::kDefm:
      return "defm";
    case TokenKind::kDefset:
      return "defset";
    case TokenKind::kDefvar:
      return "defvar";
    case TokenKind::kDeftype:
      return "deftype";
    case TokenKind::kIf:
      return "if";
    case TokenKind::kIn:
      return "in";
    case TokenKind::kInt:
      return "int";
    case TokenKind::kInclude:
      return "include";
    case TokenKind::kLet:
      return "let";
    case TokenKind::kList:
      return "list";
    case TokenKind::kMultiClass:
      return "multiclass";
    case TokenKind::kThen:
      return "then";
    case TokenKind::kTrue:
      return "true";
    case TokenKind::kBang:
      return "!";
    case TokenKind::kCond:
      return "!cond";
    case TokenKind::kError:
      return "error";
    case TokenKind::kEOF:
      return "eof";
  }
  return "unknown";
}

bool IsKeyword(TokenKind kind) {
  switch (kind) {
    case TokenKind::kAssert:
    case TokenKind::kBit:
    case TokenKind::kBits:
    case TokenKind::kClass:
    case TokenKind::kCode:
    case TokenKind::kDag:
    case TokenKind::kDef:
    case TokenKind::kDump:
    case TokenKind::kElse:
    case TokenKind::kFalse:
    case TokenKind::kField:
    case TokenKind::kForeach:
    case TokenKind::kDefm:
    case TokenKind::kDefset:
    case TokenKind::kDefvar:
    case TokenKind::kDeftype:
    case TokenKind::kIf:
    case TokenKind::kIn:
    case TokenKind::kInt:
    case TokenKind::kInclude:
    case TokenKind::kLet:
    case TokenKind::kList:
    case TokenKind::kMultiClass:
    case TokenKind::kString:
    case TokenKind::kThen:
    case TokenKind::kTrue:
      return true;
    default:
      return false;
  }
}

}  // end namespace tblgen
