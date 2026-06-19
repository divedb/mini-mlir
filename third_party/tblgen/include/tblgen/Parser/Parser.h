#pragma once

#include "tblgen/Lex/Lexer.h"
#include "tblgen/Record/Record.h"
#include <memory>

namespace tblgen {

struct ForeachLoop {
  SMLoc Loc;
  std::string VarName;
  InitPtr ListValue;
  std::vector<TokenKind> Tokens;
  std::vector<std::string> TokenValues;
};

struct LetRecord {
  SMLoc Loc;
  std::string Name;
  std::vector<unsigned> Bits;
  InitPtr Value;
};

class Parser {
public:
  SourceMgr& SrcMgr;
  Lexer TheLexer;
  RecordKeeper Records;

  TokenKind CurTok = TokenKind::kEOF;
  std::string CurVal;
  int64_t CurIntVal = 0;

  // Template for error recovery
  unsigned NumErrors = 0;

  Parser(SourceMgr& SM, int BufID);

  // Main entry point
  bool ParseFile();

private:
  // Lexer helpers
  TokenKind getToken();
  TokenKind peekToken();
  void consumeIfPresent(TokenKind K);

  void printError(const std::string& Msg);
  void printError(SMLoc Loc, const std::string& Msg);

  // Top-level parsing
  bool ParseTopLevelObjects();
  bool ParseObject();
  bool ParseInclude();
  bool ParsePreprocessorDirective();

  // Statements
  bool ParseClass();
  bool ParseDef();
  bool ParseDefm();
  bool ParseDefSet();
  bool ParseDefVar();
  bool ParseDefType();
  bool ParseMultiClass();
  bool ParseForeach();
  bool ParseIf();
  bool ParseLet();
  bool ParseAssert();
  bool ParseDump();

  // Record body parsing
  bool ParseTemplateArgList(std::vector<InitPtr>& TemplateArgs, std::vector<const RecTy*>& ArgTypes,
                            std::vector<SMLoc>& ArgLocs);
  bool ParseRecordBody(Record* CurRec);
  bool ParseParentClassList(Record* CurRec, bool IsDefm = false);
  bool ParseBodyItem(Record* CurRec);

  // Value parsing
  InitPtr ParseValue();
  InitPtr ParseSimpleValue();
  InitPtr ParseOperation();
  InitPtr ParseUnOp();
  InitPtr ParseBinOp();
  InitPtr ParseTernOp();
  InitPtr ParseCondOp();
  InitPtr ParseFoldlOp();
  InitPtr ParseIsAOp();
  InitPtr ParseExistsOp();
  InitPtr ParseInstancesOp();
  InitPtr ParseRangeOp();

  InitPtr ParsePaste(InitPtr LHS);

  std::vector<InitPtr> ParseDagArgList();
  InitPtr ParseDagArg();

  std::vector<unsigned> ParseRangeList();
  std::vector<InitPtr> ParseSliceElements();

  // Type parsing
  const RecTy* ParseType();

  // Let parsing
  LetRecord ParseLetRecord();
  std::vector<LetRecord> ParseLetList();

  // Foreach/If helpers
  ForeachLoop ParseForeachLoop();
  void ProcessForeachDefs(const ForeachLoop& Loop, std::vector<Record*>& NewDefs);
  void ProcessIfDefs(const std::vector<Record*>& Defs);
  void PrintDefmDefRecords(SMLoc Loc, const std::string& Name,
                           const std::vector<Record*>& DefRecords);

  // Multiclass processing
  bool ResolveMulticlassDefs(MultiClass* MC, Record* CurRec,
                             const std::vector<InitPtr>& TemplateArgs, SMLoc Loc,
                             std::vector<Record*>& Defs);

  // Record construction / subclass addition
  bool AddSubClass(Record* CurRec, Record* SuperClass, const std::vector<InitPtr>& TemplateArgs);
  void AddSubMultiClass(Record* CurRec, MultiClass* MC, const std::vector<InitPtr>& TemplateArgs,
                        SMLoc Loc, std::vector<Record*>& NewDefs);
  bool ResolveRecord(Record* CurRec, SMLoc Loc);
  bool InstantiateRecord(Record* CurRec, Record* Prototype,
                         const std::vector<InitPtr>& TemplateArgs, SMLoc Loc);
};

} // end namespace tblgen
