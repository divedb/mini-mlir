#include "tblgen/Parser/Parser.h"

#include <filesystem>
#include <fstream>
#include <sstream>

#include "tblgen/Support/Error.h"

namespace tblgen {

// =========================================================================
// Parser - construction and lexer helpers
// =========================================================================

Parser::Parser(SourceMgr &SM, int BufID) : SrcMgr(SM), TheLexer(&SM, BufID) {}

TokenKind Parser::getToken() {
  CurTok = TheLexer.Lex();
  CurVal = TheLexer.LastVal;
  CurIntVal = TheLexer.LastIntVal;

  return CurTok;
}

TokenKind Parser::peekToken() {
  // Save state
  auto SavedPtr = TheLexer.CurPtr;
  auto SavedKind = TheLexer.LastKind;
  TokenKind Tok = TheLexer.Lex();
  // Restore state
  TheLexer.CurPtr = SavedPtr;
  TheLexer.LastKind = SavedKind;
  return Tok;
}

void Parser::consumeIfPresent(TokenKind K) {
  if (CurTok == K) getToken();
}

void Parser::printError(const std::string &Msg) {
  PrintError(TheLexer.getLoc(), Msg);
  ++NumErrors;
}

void Parser::printError(SMLoc Loc, const std::string &Msg) {
  PrintError(Loc, Msg);
  ++NumErrors;
}

// =========================================================================
// Top-level parsing
// =========================================================================

bool Parser::ParseFile() {
  CurrentSrcMgr = &SrcMgr;
  getToken();

  return ParseTopLevelObjects();
}

bool Parser::ParseTopLevelObjects() {
  while (CurTok != TokenKind::kEOF && CurTok != TokenKind::kError) {
    if (!ParseObject()) {
      // Error recovery: skip to next semicolon or top-level keyword
      while (CurTok != TokenKind::kEOF && CurTok != TokenKind::kSemiColon &&
             CurTok != TokenKind::kClass && CurTok != TokenKind::kDef &&
             CurTok != TokenKind::kDefm && CurTok != TokenKind::kForeach &&
             CurTok != TokenKind::kIf && CurTok != TokenKind::kLet &&
             CurTok != TokenKind::kMultiClass && CurTok != TokenKind::kDefvar &&
             CurTok != TokenKind::kDefset && CurTok != TokenKind::kDefset &&
             CurTok != TokenKind::kAssert) {
        getToken();
      }
      if (CurTok == TokenKind::kSemiColon) getToken();
    }
  }
  return NumErrors == 0;
}

bool Parser::ParseObject() {
  SMLoc Loc = TheLexer.getLoc();

  switch (CurTok) {
    case TokenKind::kClass:
      return ParseClass();
    case TokenKind::kDef:
      return ParseDef();
    case TokenKind::kDefm:
      return ParseDefm();
    case TokenKind::kDefset:
      return ParseDefSet();
    case TokenKind::kDefvar:
      return ParseDefVar();
    case TokenKind::kDeftype:
      return ParseDefType();
    case TokenKind::kMultiClass:
      return ParseMultiClass();
    case TokenKind::kForeach:
      return ParseForeach();
    case TokenKind::kIf:
      return ParseIf();
    case TokenKind::kLet:
      return ParseLet();
    case TokenKind::kAssert:
      return ParseAssert();
    case TokenKind::kDump:
      return ParseDump();
    case TokenKind::kInclude:
      return ParseInclude();
    case TokenKind::kIdentifier: {
      // Could be a preprocessor directive
      return ParseDef();  // anonymous def or record reference
    }
    default:
      printError("Unexpected token: " + std::string(GetTokenName(CurTok)));
      return false;
  }
}

bool Parser::ParseInclude() {
  // Save lexer state BEFORE consuming any tokens from the main file.
  auto SavedPtr = TheLexer.CurPtr;
  auto SavedBufID = TheLexer.CurBufID;
  auto SavedLastKind = TheLexer.LastKind;
  auto SavedLastVal = TheLexer.LastVal;
  auto SavedLastIntVal = TheLexer.LastIntVal;
  auto SavedMacros = TheLexer.DefinedMacros;

  getToken();  // skip 'include' (kInclude)
  if (CurTok != TokenKind::kString) {
    printError("Expected string after 'include'");
    return false;
  }
  std::string Filename = CurVal;

  // Find the file
  std::string FullPath;
  // Try relative to current file
  auto &CurrentBuf = SrcMgr.Buffers[SavedBufID];
  std::filesystem::path BasePath = CurrentBuf->Filename;
  std::filesystem::path IncludePath = BasePath.parent_path() / Filename;
  if (std::filesystem::exists(IncludePath)) {
    FullPath = IncludePath.string();
  } else {
    // Try as absolute or cwd-relative
    if (std::filesystem::exists(Filename)) {
      FullPath = Filename;
    } else {
      // Try without path but with .td extension
      std::filesystem::path TryTD = BasePath.parent_path() / (Filename + ".td");
      if (std::filesystem::exists(TryTD)) {
        FullPath = TryTD.string();
      } else {
        printError("Cannot open include file '" + Filename + "'");
        return false;
      }
    }
  }

  // Read included file
  std::ifstream File(FullPath);
  if (!File) {
    printError("Cannot open include file '" + FullPath + "'");
    return false;
  }
  std::stringstream Buffer;
  Buffer << File.rdbuf();
  std::string Content = Buffer.str();

  int NewBufID = SrcMgr.AddNewSourceBuffer(FullPath, Content);

  // Switch to included file buffer
  TheLexer.CurBufID = NewBufID;
  TheLexer.CurPtr = SrcMgr.Buffers[NewBufID]->Content.data();
  TheLexer.LastKind = TokenKind::kEOF;
  TheLexer.LastVal.clear();
  TheLexer.LastIntVal = 0;
  TheLexer.DefinedMacros = SavedMacros;

  // Parse the included file
  getToken();
  bool Result = ParseTopLevelObjects();

  // Restore original lexer state (which points right at the 'include'
  // token so that we re-lex it and all subsequent tokens correctly).
  TheLexer.CurPtr = SavedPtr;
  TheLexer.CurBufID = SavedBufID;
  TheLexer.LastKind = SavedLastKind;
  TheLexer.LastVal = SavedLastVal;
  TheLexer.LastIntVal = SavedLastIntVal;

  // Advance past the include directive: we saved the lexer just past the
  // 'include' keyword; now consume the string path, and finally whatever
  // follows the include directive so the outer loop can continue parsing.
  getToken(); // skip include path string
  getToken(); // read next real token (e.g. 'def' / 'class' / etc.)

  return Result;
}

bool Parser::ParsePreprocessorDirective() {
  // Preprocessor directives are handled by the lexer
  return true;
}

// =========================================================================
// Class parsing
// =========================================================================

bool Parser::ParseClass() {
  SMLoc Loc = TheLexer.getLoc();
  getToken();  // skip 'class'

  if (CurTok != TokenKind::kIdentifier) {
    printError("Expected class name");
    return false;
  }
  std::string ClassName = CurVal;
  getToken();

  // Parse optional template argument list
  std::vector<InitPtr> TemplateArgs;
  std::vector<const RecTy *> ArgTypes;
  std::vector<SMLoc> ArgLocs;

  if (CurTok == TokenKind::kLessThan) {
    if (!ParseTemplateArgList(TemplateArgs, ArgTypes, ArgLocs)) return false;
  }

  // Create the class record
  auto Cls = std::make_unique<Record>(Records, ClassName, RecordKind::Class,
                                      Loc, Records.getNewID());
  Cls->TemplateArgs = TemplateArgs;

  // Add template arguments as fields
  for (size_t I = 0; I < TemplateArgs.size(); ++I) {
    if (auto *VI = dynamic_cast<const VarInit *>(TemplateArgs[I])) {
      Cls->addValue(
          RecordVal(VI->getName(), ArgTypes[I], Records.getUnsetInit(), true));
      // Set location
      auto &RV = Cls->Values.back();
      RV.Loc = ArgLocs[I];
    }
  }

  // Register the class
  Records.addClass(std::move(Cls));
  Record *CurRec = Records.getClass(ClassName);

  // Parse the record body (parent class list and body)
  return ParseRecordBody(CurRec);
}

// =========================================================================
// Def parsing
// =========================================================================

bool Parser::ParseDef() {
  SMLoc Loc = TheLexer.getLoc();
  getToken();  // skip 'def'

  std::string DefName;
  if (CurTok == TokenKind::kIdentifier || CurTok == TokenKind::kString) {
    // Named def
    DefName = CurVal;
    getToken();
  }
  // If no name, it's anonymous

  // Handle paste operator in name
  if (CurTok == TokenKind::kHash) {
    getToken();
    if (CurTok == TokenKind::kIdentifier || CurTok == TokenKind::kInteger) {
      DefName += (CurTok == TokenKind::kIdentifier ? CurVal
                                                   : std::to_string(CurIntVal));
      getToken();
    }
  }

  auto Rec = std::make_unique<Record>(
      Records, DefName,
      DefName.empty() ? RecordKind::AnonymousDef : RecordKind::Def, Loc,
      Records.getNewID());

  // Handle anonymous name
  if (DefName.empty()) {
    unsigned AnonID = Records.getNewAnonName();
    std::string AnonName = "anonymous_" + std::to_string(AnonID);
    // We'll set this when we commit
    Rec->Name = AnonName;
  }

  Record *CurRec = Rec.get();
  Records.addDef(std::move(Rec));
  CurRec = Records.getDef(CurRec->getName());

  return ParseRecordBody(CurRec);
}

// =========================================================================
// Defm parsing
// =========================================================================

bool Parser::ParseDefm() {
  SMLoc Loc = TheLexer.getLoc();
  getToken();  // skip 'defm'

  std::string DefmName;
  if (CurTok == TokenKind::kIdentifier || CurTok == TokenKind::kInteger) {
    DefmName = CurVal;
    getToken();
    // Handle paste
    if (CurTok == TokenKind::kHash) {
      getToken();
      if (CurTok == TokenKind::kIdentifier || CurTok == TokenKind::kInteger) {
        DefmName += "#" + (CurTok == TokenKind::kIdentifier
                               ? CurVal
                               : std::to_string(CurIntVal));
        getToken();
      }
    }
  }

  if (CurTok != TokenKind::kColon) {
    printError("Expected ':' after defm name");
    return false;
  }
  getToken();  // skip ':'

  // Parse parent class list - at least one multiclass followed by optional
  // classes
  std::vector<MultiClass *> MCs;
  std::vector<InitPtr> MCArgs;
  std::vector<Record *> Classes;

  // Parse first multiclass
  if (CurTok != TokenKind::kIdentifier) {
    printError("Expected multiclass name");
    return false;
  }
  std::string MCName = CurVal;
  getToken();

  // Parse optional template arguments
  std::vector<InitPtr> Args;
  if (CurTok == TokenKind::kLessThan) {
    getToken();
    while (CurTok != TokenKind::kGreaterThan && CurTok != TokenKind::kEOF) {
      auto Val = ParseValue();
      if (!Val) return false;
      Args.push_back(Val);
      if (CurTok == TokenKind::kComma) getToken();
    }
    if (CurTok != TokenKind::kGreaterThan) {
      printError("Expected '>'");
      return false;
    }
    getToken();
  }

  auto *MC = Records.getMultiClass(MCName);
  if (!MC) {
    printError("Unknown multiclass '" + MCName + "'");
    return false;
  }
  MCs.push_back(MC);
  MCArgs.push_back(Records.getListInit(Args));

  // Parse additional classes after comma
  while (CurTok == TokenKind::kComma) {
    getToken();
    if (CurTok != TokenKind::kIdentifier) {
      printError("Expected class or multiclass name");
      return false;
    }
    std::string ClsName = CurVal;
    getToken();

    std::vector<InitPtr> ClsArgs;
    if (CurTok == TokenKind::kLessThan) {
      getToken();
      while (CurTok != TokenKind::kGreaterThan && CurTok != TokenKind::kEOF) {
        auto Val = ParseValue();
        if (!Val) return false;
        ClsArgs.push_back(Val);
        if (CurTok == TokenKind::kComma) getToken();
      }
      if (CurTok != TokenKind::kGreaterThan) {
        printError("Expected '>'");
        return false;
      }
      getToken();
    }

    // Check if it's a multiclass or regular class
    auto *NextMC = Records.getMultiClass(ClsName);
    if (NextMC) {
      MCs.push_back(NextMC);
      MCArgs.push_back(Records.getListInit(ClsArgs));
    } else {
      auto *Cls = Records.getClass(ClsName);
      if (!Cls) {
        printError("Unknown class '" + ClsName + "'");
        return false;
      }
      Classes.push_back(Cls);
      // Save template args for when we instantiate
      (void)ClsArgs;
    }
  }

  if (CurTok != TokenKind::kSemiColon) {
    printError("Expected ';'");
    return false;
  }
  getToken();  // skip ';'

  // Instantiate the defm
  // Create one record for each def in each multiclass
  std::vector<Record *> NewDefs;
  for (size_t M = 0; M < MCs.size(); ++M) {
    auto *ThisMC = MCs[M];
    std::vector<InitPtr> ThisArgs;
    if (M < MCArgs.size() && MCArgs[M]->isListValue()) {
      auto *LI = static_cast<const ListInit *>(MCArgs[M]);
      for (unsigned I = 0; I < LI->size(); ++I)
        ThisArgs.push_back(LI->getElement(I));
    }

    for (auto *DefRec : ThisMC->DefRecords) {
      auto NewRec = std::make_unique<Record>(
          Records, DefmName.empty() ? DefRec->getName() : DefmName,
          RecordKind::Def, Loc, Records.getNewID());

      // Apply the multiclass template args
      for (size_t I = 0; I < ThisArgs.size() && I < ThisMC->TemplateArgs.size();
           ++I) {
        if (auto *VI = dynamic_cast<const VarInit *>(ThisMC->TemplateArgs[I])) {
          NewRec->setValue(VI->getName(), ThisArgs[I]);
        }
      }

      Record *CurRec = NewRec.get();
      std::string RecName = CurRec->getName();
      Records.addDef(std::move(NewRec));
      CurRec = Records.getDef(RecName);

      // Inherit from the def's parent classes
      for (auto *SC : DefRec->DirectSuperClasses) {
        AddSubClass(CurRec, SC, {});
      }

      // Copy fields from prototype
      for (auto &V : DefRec->Values) {
        if (!V.IsTemplateArg) {
          CurRec->addValue(RecordVal(V.Name, V.Type, V.Value));
        }
      }

      // Apply additional classes
      for (auto *Cls : Classes) {
        AddSubClass(CurRec, Cls, {});
      }

      CurRec->resolveReferences();
      NewDefs.push_back(CurRec);
    }
  }

  return true;
}

// =========================================================================
// Defvar, Defset, Deftype
// =========================================================================

bool Parser::ParseDefVar() {
  SMLoc Loc = TheLexer.getLoc();
  getToken();  // skip 'defvar'

  if (CurTok != TokenKind::kIdentifier) {
    printError("Expected variable name");
    return false;
  }
  std::string VarName = CurVal;
  getToken();

  if (CurTok != TokenKind::kEqual) {
    printError("Expected '='");
    return false;
  }
  getToken();  // skip '='

  InitPtr Value = ParseValue();
  if (!Value) return false;

  if (CurTok != TokenKind::kSemiColon) {
    printError("Expected ';'");
    return false;
  }
  getToken();

  Records.GlobalVars[VarName] = Value;
  return true;
}

bool Parser::ParseDefSet() {
  SMLoc Loc = TheLexer.getLoc();
  getToken();  // skip 'defset'

  if (CurTok != TokenKind::kIdentifier) {
    printError("Expected type");
    return false;
  }
  const RecTy *Type = ParseType();
  if (!Type) return false;

  if (CurTok != TokenKind::kIdentifier) {
    printError("Expected variable name");
    return false;
  }
  std::string VarName = CurVal;
  getToken();

  if (CurTok != TokenKind::kEqual) {
    printError("Expected '='");
    return false;
  }
  getToken();

  if (CurTok != TokenKind::kLBrace) {
    printError("Expected '{'");
    return false;
  }
  getToken();  // skip '{'

  // Parse defs inside
  std::vector<Record *> Defs;
  while (CurTok != TokenKind::kRBrace && CurTok != TokenKind::kEOF) {
    if (CurTok == TokenKind::kDef) {
      // Parse def inline
      SMLoc DefLoc = TheLexer.getLoc();
      getToken();
      std::string DefName;
      if (CurTok == TokenKind::kIdentifier) {
        DefName = CurVal;
        getToken();
      }
      Records.GlobalVars["NAME"] = Records.getStringInit(DefName);

      // Quick parse: create a def
      auto Rec = std::make_unique<Record>(Records, DefName, RecordKind::Def,
                                          DefLoc, Records.getNewID());
      Record *CurRec = Rec.get();
      Records.addDef(std::move(Rec));
      CurRec = Records.getDef(CurRec->getName());
      // We should parse the record body here
      if (!ParseRecordBody(CurRec)) return false;
      Defs.push_back(CurRec);
    } else {
      getToken();
    }
  }

  if (CurTok != TokenKind::kRBrace) {
    printError("Expected '}'");
    return false;
  }
  getToken();

  Records.GlobalVars[VarName] = Records.getListInit({}, Type);
  return true;
}

bool Parser::ParseDefType() {
  // Deftype is not commonly used; skip for now
  printError("deftype not yet supported");
  while (CurTok != TokenKind::kSemiColon && CurTok != TokenKind::kEOF)
    getToken();
  if (CurTok == TokenKind::kSemiColon) getToken();
  return false;
}

// =========================================================================
// Multiclass parsing
// =========================================================================

bool Parser::ParseMultiClass() {
  SMLoc Loc = TheLexer.getLoc();
  getToken();  // skip 'multiclass'

  if (CurTok != TokenKind::kIdentifier) {
    printError("Expected multiclass name");
    return false;
  }
  std::string MCName = CurVal;
  getToken();

  // Parse optional template args
  std::vector<InitPtr> TemplateArgs;
  std::vector<const RecTy *> ArgTypes;
  std::vector<SMLoc> ArgLocs;

  if (CurTok == TokenKind::kLessThan) {
    if (!ParseTemplateArgList(TemplateArgs, ArgTypes, ArgLocs)) return false;
  }

  // Parse parent class list
  // multiclass can inherit from other multiclasses
  std::vector<MultiClass *> SuperMCs;
  if (CurTok == TokenKind::kColon) {
    getToken();
    while (CurTok == TokenKind::kIdentifier) {
      std::string SuperName = CurVal;
      getToken();
      std::vector<InitPtr> Args;
      if (CurTok == TokenKind::kLessThan) {
        getToken();
        while (CurTok != TokenKind::kGreaterThan && CurTok != TokenKind::kEOF) {
          auto Val = ParseValue();
          if (Val) Args.push_back(Val);
          if (CurTok == TokenKind::kComma) getToken();
        }
        if (CurTok == TokenKind::kGreaterThan) getToken();
      }
      auto *SuperMC = Records.getMultiClass(SuperName);
      if (SuperMC) SuperMCs.push_back(SuperMC);
      if (CurTok == TokenKind::kComma) getToken();
    }
  }

  if (CurTok != TokenKind::kLBrace) {
    printError("Expected '{'");
    return false;
  }
  getToken();  // skip '{'

  auto MC = std::make_unique<MultiClass>(Records, MCName, Loc, TemplateArgs,
                                         Records.getNewID());

  // Parse body
  while (CurTok != TokenKind::kRBrace && CurTok != TokenKind::kEOF) {
    // Save global NAME
    if (CurTok == TokenKind::kDef) {
      SMLoc DefLoc = TheLexer.getLoc();
      getToken();
      std::string DefName;
      if (CurTok == TokenKind::kIdentifier) {
        DefName = CurVal;
        getToken();
        // Handle paste
        if (CurTok == TokenKind::kHash) {
          getToken();
          if (CurTok == TokenKind::kIdentifier) {
            DefName += "#" + CurVal;
            getToken();
          }
        }
      }

      // Default: prepend NAME
      if (DefName.empty() || DefName.find("NAME") == std::string::npos) {
        if (!DefName.empty()) DefName = "NAME#" + DefName;
      }

      auto Rec = std::make_unique<Record>(Records, DefName, RecordKind::Def,
                                          DefLoc, Records.getNewID());
      Record *CurRec = Rec.get();
      MC->DefRecords.push_back(CurRec);
      Records.addDef(std::move(Rec));
      CurRec = Records.getDef(CurRec->getName());

      if (!ParseRecordBody(CurRec)) return false;

      // Apply multiclass template args as fields
      for (size_t I = 0; I < TemplateArgs.size(); ++I) {
        if (auto *VI = dynamic_cast<const VarInit *>(TemplateArgs[I])) {
          if (!CurRec->hasValue(VI->getName())) {
            CurRec->addValue(RecordVal(
                VI->getName(), ArgTypes[I] ? ArgTypes[I] : Records.TheBitRecTy,
                Records.getUnsetInit()));
          }
        }
      }

    } else if (CurTok == TokenKind::kDefm) {
      SMLoc DefmLoc = TheLexer.getLoc();
      getToken();
      // Parse defm inside multiclass
      std::string SubDefmName;
      if (CurTok == TokenKind::kIdentifier) {
        SubDefmName = CurVal;
        getToken();
      }

      if (CurTok != TokenKind::kColon) {
        printError("Expected ':'");
        return false;
      }
      getToken();

      if (CurTok != TokenKind::kIdentifier) {
        printError("Expected multiclass name");
        return false;
      }
      std::string InnerMCName = CurVal;
      getToken();

      std::vector<InitPtr> Args;
      if (CurTok == TokenKind::kLessThan) {
        getToken();
        while (CurTok != TokenKind::kGreaterThan && CurTok != TokenKind::kEOF) {
          auto Val = ParseValue();
          if (Val) Args.push_back(Val);
          if (CurTok == TokenKind::kComma) getToken();
        }
        if (CurTok == TokenKind::kGreaterThan) getToken();
      }

      if (CurTok == TokenKind::kSemiColon) {
        getToken();  // skip ';'
      } else {
        printError("Expected ';'");
        return false;
      }

      auto *InnerMC = Records.getMultiClass(InnerMCName);
      // For now, just expand the defs
      if (InnerMC) {
        for (auto *InnerDef : InnerMC->DefRecords) {
          auto NewRec = std::make_unique<Record>(Records, InnerDef->getName(),
                                                 RecordKind::Def, DefmLoc,
                                                 Records.getNewID());
          MC->DefRecords.push_back(NewRec.get());
          Records.addDef(std::move(NewRec));
        }
      }

    } else if (CurTok == TokenKind::kDefvar) {
      ParseDefVar();
    } else if (CurTok == TokenKind::kLet) {
      // Parse let inside multiclass
      std::vector<LetRecord> LetRecs = ParseLetList();
      if (CurTok == TokenKind::kLBrace) {
        getToken();
        while (CurTok != TokenKind::kRBrace && CurTok != TokenKind::kEOF) {
          if (CurTok == TokenKind::kDef) {
            // Parse def with let applied
            getToken();
            std::string SubName;
            if (CurTok == TokenKind::kIdentifier) {
              SubName = CurVal;
              getToken();
            }
            auto Rec = std::make_unique<Record>(
                Records, SubName, RecordKind::Def, Loc, Records.getNewID());
            Record *CurRec = Rec.get();
            MC->DefRecords.push_back(CurRec);
            Records.addDef(std::move(Rec));
            CurRec = Records.getDef(CurRec->getName());
            if (!ParseRecordBody(CurRec)) return false;
            // Apply let bindings
            for (auto &LR : LetRecs) {
              CurRec->setValue(LR.Name, LR.Value, LR.Loc);
            }
          } else {
            getToken();
          }
        }
        if (CurTok == TokenKind::kRBrace) getToken();
      }
    } else if (CurTok == TokenKind::kForeach) {
      // Simple foreach inside multiclass
      ParseForeach();
    } else {
      getToken();
    }
  }

  if (CurTok != TokenKind::kRBrace) {
    printError("Expected '}'");
    return false;
  }
  getToken();  // skip '}'

  // Add super multiclasses
  for (auto *SMC : SuperMCs) {
    MC->SuperMultiClasses.push_back(SMC);
    // Copy def records from parent
    for (auto *SuperDef : SMC->DefRecords) {
      MC->DefRecords.push_back(SuperDef);
    }
  }

  Records.addMultiClass(std::move(MC));
  return true;
}

// =========================================================================
// Foreach parsing
// =========================================================================

bool Parser::ParseForeach() {
  SMLoc Loc = TheLexer.getLoc();
  getToken();  // skip 'foreach'

  if (CurTok != TokenKind::kLParen) {
    printError("Expected '('");
    return false;
  }
  getToken();

  if (CurTok != TokenKind::kIdentifier) {
    printError("Expected iteration variable");
    return false;
  }
  std::string IterVar = CurVal;
  getToken();

  if (CurTok != TokenKind::kEqual) {
    printError("Expected '='");
    return false;
  }
  getToken();

  InitPtr ListVal = ParseValue();
  if (!ListVal) return false;

  if (CurTok != TokenKind::kRParen) {
    printError("Expected ')'");
    return false;
  }
  getToken();  // skip ')'

  // Parse the body
  std::vector<Record *> NewDefs;
  if (CurTok == TokenKind::kLBrace) {
    getToken();
    while (CurTok != TokenKind::kRBrace && CurTok != TokenKind::kEOF) {
      if (CurTok == TokenKind::kDef) {
        SMLoc DefLoc = TheLexer.getLoc();
        getToken();
        std::string DefName;
        if (CurTok == TokenKind::kIdentifier) {
          DefName = CurVal;
          getToken();
          // Handle paste
          if (CurTok == TokenKind::kHash) {
            getToken();
            if (CurTok == TokenKind::kIdentifier) {
              if (CurVal == IterVar) {
                // This would need iteration expansion
              }
              DefName += CurVal;
              getToken();
            }
          }
        }
        auto Rec = std::make_unique<Record>(Records, DefName, RecordKind::Def,
                                            DefLoc, Records.getNewID());
        Record *CurRec = Rec.get();
        Records.addDef(std::move(Rec));
        CurRec = Records.getDef(CurRec->getName());

        // Save the iteration variable
        Records.GlobalVars[IterVar] = Records.getUnsetInit();
        ParseRecordBody(CurRec);
        NewDefs.push_back(CurRec);
      } else if (CurTok == TokenKind::kDefm) {
        ParseDefm();
      } else {
        getToken();
      }
    }
    if (CurTok == TokenKind::kRBrace) getToken();
  } else if (CurTok == TokenKind::kDef || CurTok == TokenKind::kDefm) {
    // Single statement foreach
    ParseObject();
  } else {
    printError("Expected '{' or def/defm");
    return false;
  }

  return true;
}

// =========================================================================
// If parsing
// =========================================================================

bool Parser::ParseIf() {
  SMLoc Loc = TheLexer.getLoc();
  getToken();  // skip 'if'

  InitPtr Cond = ParseValue();
  if (!Cond) return false;

  if (CurTok == TokenKind::kThen) getToken();

  // Parse then-branch
  if (CurTok == TokenKind::kLBrace) {
    getToken();
    while (CurTok != TokenKind::kRBrace && CurTok != TokenKind::kEOF) {
      ParseObject();
    }
    if (CurTok == TokenKind::kRBrace) getToken();
  } else {
    ParseObject();
  }

  // Parse optional else-branch
  if (CurTok == TokenKind::kElse) {
    getToken();
    if (CurTok == TokenKind::kLBrace) {
      getToken();
      while (CurTok != TokenKind::kRBrace && CurTok != TokenKind::kEOF) {
        ParseObject();
      }
      if (CurTok == TokenKind::kRBrace) getToken();
    } else {
      ParseObject();
    }
  }

  return true;
}

// =========================================================================
// Let parsing
// =========================================================================

bool Parser::ParseLet() {
  std::vector<LetRecord> LetRecs = ParseLetList();
  if (LetRecs.empty()) return false;

  if (CurTok != TokenKind::kIn) {
    printError("Expected 'in'");
    return false;
  }
  getToken();  // skip 'in'

  // Parse the body
  if (CurTok == TokenKind::kLBrace) {
    getToken();
    while (CurTok != TokenKind::kRBrace && CurTok != TokenKind::kEOF) {
      if (CurTok == TokenKind::kDef) {
        ParseDef();
        // Apply let bindings
        if (!Records.Records.empty()) {
          auto LastRec = Records.Records.rbegin()->second.get();
          for (auto &LR : LetRecs) {
            if (LastRec->hasValue(LR.Name))
              LastRec->setValue(LR.Name, LR.Value, LR.Loc);
          }
        }
      } else {
        ParseObject();
      }
    }
    if (CurTok == TokenKind::kRBrace) getToken();
  } else {
    // Single statement
    if (CurTok == TokenKind::kDef) {
      ParseDef();
      if (!Records.Records.empty()) {
        auto LastRec = Records.Records.rbegin()->second.get();
        for (auto &LR : LetRecs) {
          if (LastRec->hasValue(LR.Name))
            LastRec->setValue(LR.Name, LR.Value, LR.Loc);
        }
      }
    } else {
      ParseObject();
    }
  }

  return true;
}

LetRecord Parser::ParseLetRecord() {
  LetRecord LR;
  LR.Loc = TheLexer.getLoc();

  if (CurTok == TokenKind::kIdentifier) {
    LR.Name = CurVal;
    getToken();

    // Parse optional range list
    if (CurTok == TokenKind::kLBrace) {
      LR.Bits = ParseRangeList();
    }

    if (CurTok != TokenKind::kEqual) {
      printError("Expected '=' in let");
      return LR;
    }
    getToken();

    LR.Value = ParseValue();
  }

  return LR;
}

std::vector<LetRecord> Parser::ParseLetList() {
  std::vector<LetRecord> Result;
  getToken();  // skip 'let'

  Result.push_back(ParseLetRecord());

  while (CurTok == TokenKind::kComma) {
    getToken();
    Result.push_back(ParseLetRecord());
  }

  return Result;
}

// =========================================================================
// Assert and Dump
// =========================================================================

bool Parser::ParseAssert() {
  SMLoc Loc = TheLexer.getLoc();
  getToken();  // skip 'assert'

  InitPtr Cond = ParseValue();
  if (!Cond) return false;

  if (CurTok != TokenKind::kComma) {
    printError("Expected ',' in assert");
    return false;
  }
  getToken();

  InitPtr Msg = ParseValue();
  if (!Msg) return false;

  if (CurTok != TokenKind::kSemiColon) {
    printError("Expected ';'");
    return false;
  }
  getToken();

  // Evaluate if concrete
  if (Cond->isConcrete()) {
    if (!Cond->getAsBit()) {
      std::string MsgStr =
          Msg->isStringValue() ? Msg->getAsStringValue() : Msg->getAsString();
      PrintFatalError(Loc, "Assertion failed: " + MsgStr);
    }
  }

  return true;
}

bool Parser::ParseDump() {
  SMLoc Loc = TheLexer.getLoc();
  getToken();  // skip 'dump'

  InitPtr Val = ParseValue();
  if (!Val) return false;

  if (CurTok != TokenKind::kSemiColon) {
    printError("Expected ';'");
    return false;
  }
  getToken();

  // Print the value (debug output)
  // For now, just print to stderr
  fprintf(stderr, "dump: %s\n", Val->getAsString().c_str());

  return true;
}

// =========================================================================
// Template argument list parsing
// =========================================================================

bool Parser::ParseTemplateArgList(std::vector<InitPtr> &TemplateArgs,
                                  std::vector<const RecTy *> &ArgTypes,
                                  std::vector<SMLoc> &ArgLocs) {
  getToken();  // skip '<'

  while (CurTok != TokenKind::kGreaterThan && CurTok != TokenKind::kEOF) {
    SMLoc ArgLoc = TheLexer.getLoc();
    ArgLocs.push_back(ArgLoc);

    const RecTy *Type = ParseType();
    if (!Type) return false;

    ArgTypes.push_back(Type);

    if (CurTok != TokenKind::kIdentifier) {
      printError("Expected template argument name");
      return false;
    }
    std::string ArgName = CurVal;
    getToken();

    // Optional default value
    InitPtr Default = Records.getUnsetInit();
    if (CurTok == TokenKind::kEqual) {
      getToken();
      Default = ParseValue();
    }

    auto ArgInit = Records.getVarInit(ArgName, Type);
    TemplateArgs.push_back(ArgInit);

    if (CurTok == TokenKind::kComma) getToken();
  }

  if (CurTok != TokenKind::kGreaterThan) {
    printError("Expected '>'");
    return false;
  }
  getToken();
  return true;
}

// =========================================================================
// Record body parsing
// =========================================================================

bool Parser::ParseRecordBody(Record *CurRec) {
  // Parse optional parent class list
  if (CurTok == TokenKind::kColon) {
    getToken();  // skip ':'
    if (!ParseParentClassList(CurRec)) return false;
  }

  // Parse optional body
  if (CurTok == TokenKind::kLBrace) {
    getToken();
    while (CurTok != TokenKind::kRBrace && CurTok != TokenKind::kEOF) {
      if (!ParseBodyItem(CurRec)) return false;
    }
    if (CurTok != TokenKind::kRBrace) {
      printError("Expected '}'");
      return false;
    }
    getToken();
  } else if (CurTok == TokenKind::kSemiColon) {
    getToken();
    CurRec->resolveReferences();
    return true;
  } else {
    printError("Expected '{' or ';'");
    return false;
  }

  CurRec->resolveReferences();
  return true;
}

bool Parser::ParseParentClassList(Record *CurRec, bool IsDefm) {
  while (true) {
    if (CurTok != TokenKind::kIdentifier) {
      printError("Expected class name");
      return false;
    }
    std::string ClassName = CurVal;
    getToken();

    // Parse optional template arguments
    std::vector<InitPtr> TemplateArgs;
    if (CurTok == TokenKind::kLessThan) {
      getToken();
      while (CurTok != TokenKind::kGreaterThan && CurTok != TokenKind::kEOF) {
        // Check for named arguments
        if (CurTok == TokenKind::kIdentifier &&
            peekToken() == TokenKind::kEqual) {
          std::string ArgName = CurVal;
          getToken();  // skip identifier
          getToken();  // skip '='
          auto Val = ParseValue();
          if (Val)
            TemplateArgs.push_back(Records.getArgumentInit(Val, ArgName, true));
        } else {
          auto Val = ParseValue();
          if (Val) TemplateArgs.push_back(Val);
        }
        if (CurTok == TokenKind::kComma) getToken();
      }
      if (CurTok != TokenKind::kGreaterThan) {
        printError("Expected '>'");
        return false;
      }
      getToken();
    }

    // Find the class and add as superclass
    auto *Super = Records.getClass(ClassName);
    if (!Super) {
      // Check if it's a class that will be defined later (forward ref)
      // For now, create a placeholder or report error
      printError("Unknown class '" + ClassName + "'");
      return false;
    }

    if (!AddSubClass(CurRec, Super, TemplateArgs)) return false;

    if (CurTok == TokenKind::kComma) {
      getToken();
    } else {
      break;
    }
  }
  return true;
}

bool Parser::ParseBodyItem(Record *CurRec) {
  // let (append/prepend) field = value;
  if (CurTok == TokenKind::kLet) {
    getToken();
    bool Append = false, Prepend = false;

    // Check for append/prepend
    if (CurTok == TokenKind::kIdentifier) {
      if (CurVal == "append") {
        Append = true;
        getToken();
      } else if (CurVal == "prepend") {
        Prepend = true;
        getToken();
      }
    }

    if (CurTok != TokenKind::kIdentifier) {
      printError("Expected field name");
      return false;
    }
    std::string FieldName = CurVal;
    getToken();

    // Optional range list
    std::vector<unsigned> Bits;
    if (CurTok == TokenKind::kLBrace) {
      Bits = ParseRangeList();
    }

    if (CurTok != TokenKind::kEqual) {
      printError("Expected '='");
      return false;
    }
    getToken();

    InitPtr Val = ParseValue();
    if (!Val) return false;

    if (CurTok != TokenKind::kSemiColon) {
      printError("Expected ';'");
      return false;
    }
    getToken();

    if (Append || Prepend) {
      // Handle append/prepend
      auto *Existing = CurRec->getValue(FieldName);
      if (Existing && !Existing->Value->isUnset()) {
        InitPtr NewVal;
        if (Existing->Type->isString() || Existing->Type->isBit() ||
            Existing->Type->isInt()) {
          // String concat or int arithmetic (append only for strings)
          if (Existing->Type->isString()) {
            auto ExistingStr = Existing->Value->getAsStringValue();
            auto NewStr = Val->getAsStringValue();
            if (Append)
              NewVal = Records.getStringInit(ExistingStr + NewStr);
            else
              NewVal = Records.getStringInit(NewStr + ExistingStr);
          } else {
            NewVal = Val;
          }
        } else if (Existing->Type->isList()) {
          auto *ExistingList = dynamic_cast<const ListInit *>(Existing->Value);
          auto *NewList = dynamic_cast<const ListInit *>(Val);
          if (ExistingList && NewList) {
            std::vector<InitPtr> Combined;
            if (Append) {
              Combined = ExistingList->Values;
              Combined.insert(Combined.end(), NewList->Values.begin(),
                              NewList->Values.end());
            } else {
              Combined = NewList->Values;
              Combined.insert(Combined.end(), ExistingList->Values.begin(),
                              ExistingList->Values.end());
            }
            NewVal =
                Records.getListInit(Combined, ExistingList->getElementType());
          } else {
            NewVal = Val;
          }
        } else if (Existing->Type->isDag()) {
          // DAG concat
          auto *ExistingDag = dynamic_cast<const DagInit *>(Existing->Value);
          auto *NewDag = dynamic_cast<const DagInit *>(Val);
          if (ExistingDag && NewDag) {
            auto Args = ExistingDag->Args;
            auto ArgNames = ExistingDag->ArgNames;
            if (Append) {
              Args.insert(Args.end(), NewDag->Args.begin(), NewDag->Args.end());
              ArgNames.insert(ArgNames.end(), NewDag->ArgNames.begin(),
                              NewDag->ArgNames.end());
            } else {
              Args.insert(Args.begin(), NewDag->Args.begin(),
                          NewDag->Args.end());
              ArgNames.insert(ArgNames.begin(), NewDag->ArgNames.begin(),
                              NewDag->ArgNames.end());
            }
            NewVal = Records.getDagInit(ExistingDag->Operator, Args, ArgNames);
          } else {
            NewVal = Val;
          }
        } else {
          NewVal = Val;
        }
        CurRec->setValue(FieldName, NewVal);
      } else {
        CurRec->setValue(FieldName, Val);
      }
    } else {
      CurRec->setValue(FieldName, Val);
    }
    return true;
  }

  // defvar inside record body
  if (CurTok == TokenKind::kDefvar) {
    getToken();
    if (CurTok != TokenKind::kIdentifier) {
      printError("Expected variable name");
      return false;
    }
    std::string VarName = CurVal;
    getToken();

    if (CurTok != TokenKind::kEqual) {
      printError("Expected '='");
      return false;
    }
    getToken();

    InitPtr VarVal = ParseValue();
    if (!VarVal) return false;

    if (CurTok != TokenKind::kSemiColon) {
      printError("Expected ';'");
      return false;
    }
    getToken();

    // Store as field (defvar is not a real field)
    // We don't add it as a field - it's just scoped
    Records.GlobalVars[VarName] = VarVal;
    return true;
  }

  // Assert inside record body
  if (CurTok == TokenKind::kAssert) {
    return ParseAssert();
  }

  // Field declaration: type name [= value];
  const RecTy *FieldType = ParseType();
  if (!FieldType) {
    printError("Expected type, field name, or statement");
    return false;
  }

  if (CurTok != TokenKind::kIdentifier) {
    printError("Expected field name");
    return false;
  }
  std::string FieldName = CurVal;
  getToken();

  InitPtr FieldValue = Records.getUnsetInit();
  if (CurTok == TokenKind::kEqual) {
    getToken();
    FieldValue = ParseValue();
    if (!FieldValue) return false;
  }

  if (CurTok != TokenKind::kSemiColon) {
    printError("Expected ';'");
    return false;
  }
  getToken();

  CurRec->addValue(RecordVal(FieldName, FieldType, FieldValue));
  return true;
}

// =========================================================================
// Value parsing
// =========================================================================

InitPtr Parser::ParseValue() {
  InitPtr Result = ParseSimpleValue();
  if (!Result) return nullptr;

  // Handle paste operator
  while (CurTok == TokenKind::kHash) {
    getToken();  // skip '#'
    InitPtr RHS = ParseSimpleValue();
    if (!RHS) return nullptr;

    // Paste concatenation
    if (Result->isStringValue() || Result->isListValue()) {
      if (Result->isListValue() && RHS->isListValue()) {
        auto *L = static_cast<const ListInit *>(Result);
        auto *R = static_cast<const ListInit *>(RHS);
        std::vector<InitPtr> Vals = L->Values;
        Vals.insert(Vals.end(), R->Values.begin(), R->Values.end());
        Result = Records.getListInit(Vals, L->getElementType());
      } else if (Result->isStringValue()) {
        std::string S = Result->getAsStringValue();
        if (RHS->isStringValue()) {
          S += RHS->getAsStringValue();
          Result = Records.getStringInit(S);
        } else {
          S += RHS->getAsString();
          Result = Records.getStringInit(S);
        }
      } else {
        Result =
            Records.getStringInit(Result->getAsString() + RHS->getAsString());
      }
    } else {
      // In name context, treat as string concatenation
      Result =
          Records.getStringInit(Result->getAsString() + RHS->getAsString());
    }
  }

  // Handle suffixes: range, slice, field access
  while (true) {
    if (CurTok == TokenKind::kLBrace) {
      // Range list: {0,1,2} or {0...7}
      auto Range = ParseRangeList();
      if (Range.size() == 1) {
        Result = Result->getBit(Range[0]);
      } else {
        std::vector<InitPtr> Bits;
        for (auto R : Range) {
          InitPtr B = Result->getBit(R);
          if (!B) {
            B = Records.getUnsetInit();
          }
          Bits.push_back(B);
        }
        Result = Records.getBitsInit(Bits);
      }
    } else if (CurTok == TokenKind::kLSquare) {
      // Slice or index: [i] or [i,j,k]
      getToken();
      std::vector<InitPtr> SliceElems = ParseSliceElements();
      if (CurTok != TokenKind::kRSquare) {
        printError("Expected ']'");
        return nullptr;
      }
      getToken();

      if (SliceElems.size() == 1 && SliceElems[0]->isIntValue()) {
        // Single index
        if (Result->isListValue()) {
          auto *LI = static_cast<const ListInit *>(Result);
          Result = LI->getElement(SliceElems[0]->getAsInt());
        }
      } else {
        // Slice
        if (Result->isListValue()) {
          auto *LI = static_cast<const ListInit *>(Result);
          std::vector<InitPtr> NewVals;
          for (auto &E : SliceElems) {
            if (E->isIntValue()) {
              int64_t Idx = E->getAsInt();
              if (Idx >= 0 && (size_t)Idx < LI->size())
                NewVals.push_back(LI->getElement(Idx));
            }
          }
          Result = Records.getListInit(NewVals, LI->getElementType());
        }
      }
    } else if (CurTok == TokenKind::kPeriod) {
      // Field access: rec.field
      getToken();
      if (CurTok != TokenKind::kIdentifier) {
        printError("Expected field name after '.'");
        return nullptr;
      }
      std::string FName = CurVal;
      getToken();

      if (auto *DI = dynamic_cast<const DefInit *>(Result)) {
        auto *Val = DI->getDef()->getValue(FName);
        if (Val) {
          Result = Val->Value;
        } else {
          // Delay resolution
          auto *FieldNameStr = new std::string(FName);
          Result = Records.getFieldInit(Result, FieldNameStr);
        }
      } else {
        auto *FieldNameStr = new std::string(FName);
        Result = Records.getFieldInit(Result, FieldNameStr);
      }
    } else {
      break;
    }
  }

  return Result;
}

// =========================================================================
// Simple value parsing
// =========================================================================

InitPtr Parser::ParseSimpleValue() {
  switch (CurTok) {
    case TokenKind::kMinus: {
      getToken();
      if (CurTok == TokenKind::kInteger) {
        auto Result = Records.getIntInit(-CurIntVal);
        getToken();
        return Result;
      }
      printError("Expected integer after '-'");
      return nullptr;
    }
    case TokenKind::kInteger: {
      auto Result = Records.getIntInit(CurIntVal);
      getToken();
      return Result;
    }
    case TokenKind::kString: {
      auto Result = Records.getStringInit(CurVal);
      getToken();
      return Result;
    }
    case TokenKind::kCode: {
      auto Result = Records.getStringInit(CurVal, true);
      getToken();
      return Result;
    }
    case TokenKind::kTrue: {
      getToken();
      return Records.getBitInit(true);
    }
    case TokenKind::kFalse: {
      getToken();
      return Records.getBitInit(false);
    }
    case TokenKind::kQuestion: {
      getToken();
      return Records.getUnsetInit();
    }
    case TokenKind::kLBrace: {
      // Bits value: { a, b, c }
      getToken();
      std::vector<InitPtr> Bits;
      while (CurTok != TokenKind::kRBrace && CurTok != TokenKind::kEOF) {
        auto Val = ParseValue();
        if (!Val) return nullptr;
        Bits.push_back(Val);
        if (CurTok == TokenKind::kComma) getToken();
      }
      if (CurTok != TokenKind::kRBrace) {
        printError("Expected '}'");
        return nullptr;
      }
      getToken();
      return Records.getBitsInit(Bits);
    }
    case TokenKind::kLSquare: {
      // List value: [ a, b, c ]
      getToken();
      std::vector<InitPtr> Vals;
      while (CurTok != TokenKind::kRSquare && CurTok != TokenKind::kEOF) {
        auto Val = ParseValue();
        if (!Val) return nullptr;
        Vals.push_back(Val);
        if (CurTok == TokenKind::kComma) getToken();
      }
      if (CurTok != TokenKind::kRSquare) {
        printError("Expected ']'");
        return nullptr;
      }
      getToken();

      // Optional type specifier
      const RecTy *EltTy = nullptr;
      if (CurTok == TokenKind::kLessThan) {
        getToken();
        EltTy = ParseType();
        if (CurTok != TokenKind::kGreaterThan) {
          printError("Expected '>'");
          return nullptr;
        }
        getToken();
      }

      return Records.getListInit(Vals, EltTy);
    }
    case TokenKind::kLParen: {
      // DAG value: (op arg1, arg2, ...)
      getToken();
      InitPtr Op = ParseDagArg();
      if (!Op) return nullptr;

      std::vector<InitPtr> Args;
      std::vector<std::string> ArgNames;
      // More DAG args (allow comma-separated list)
      while (CurTok != TokenKind::kRParen && CurTok != TokenKind::kEOF) {
        // Skip optional comma
        if (CurTok == TokenKind::kComma) {
          getToken();
          continue;
        }
        // Check if this looks like a DAG arg
        if (CurTok != TokenKind::kIdentifier &&
            CurTok != TokenKind::kInteger  &&
            CurTok != TokenKind::kLParen   &&
            CurTok != TokenKind::kVarName  &&
            CurTok != TokenKind::kString) break;

        InitPtr Arg = ParseDagArg();
        if (!Arg) return nullptr;
        Args.push_back(Arg);

        // Check for $name
        if (CurTok == TokenKind::kColon) {
          getToken();
          if (CurTok == TokenKind::kVarName) {
            ArgNames.push_back(CurVal);
            getToken();
          } else {
            ArgNames.push_back("");
          }
        } else {
          ArgNames.push_back("");
        }
      }
      if (CurTok != TokenKind::kRParen) {
        printError("Expected ')'");
        return nullptr;
      }
      getToken();
      return Records.getDagInit(Op, Args, ArgNames);
    }
    case TokenKind::kIdentifier: {
      std::string Name = CurVal;

      // Check for global variables
      auto GV = Records.GlobalVars.find(Name);
      if (GV != Records.GlobalVars.end()) {
        getToken();
        // Check for class<args>
        if (CurTok == TokenKind::kLessThan) {
          getToken();
          std::vector<InitPtr> Args;
          while (CurTok != TokenKind::kGreaterThan &&
                 CurTok != TokenKind::kEOF) {
            auto Val = ParseValue();
            if (Val) Args.push_back(Val);
            if (CurTok == TokenKind::kComma) getToken();
          }
          if (CurTok != TokenKind::kGreaterThan) {
            printError("Expected '>'");
            return nullptr;
          }
          getToken();
          return GV->second;
        }
        return GV->second;
      }

      // Check for def reference
      auto *Def = Records.getDef(Name);
      if (Def) {
        getToken();
        // Check for Class<args> instantiation
        if (CurTok == TokenKind::kLessThan) {
          getToken();
          std::vector<InitPtr> Args;
          while (CurTok != TokenKind::kGreaterThan &&
                 CurTok != TokenKind::kEOF) {
            auto Val = ParseValue();
            if (Val) Args.push_back(Val);
            if (CurTok == TokenKind::kComma) getToken();
          }
          if (CurTok != TokenKind::kGreaterThan) {
            printError("Expected '>'");
            return nullptr;
          }
          getToken();
          return Records.getDefInit(Def);
        }
        return Records.getDefInit(Def);
      }

      // Check for class reference (used as type in Class<args>)
      auto *Class = Records.getClass(Name);
      if (Class) {
        getToken();
        if (CurTok == TokenKind::kLessThan) {
          getToken();
          std::vector<InitPtr> Args;
          while (CurTok != TokenKind::kGreaterThan &&
                 CurTok != TokenKind::kEOF) {
            auto Val = ParseValue();
            if (Val) Args.push_back(Val);
            if (CurTok == TokenKind::kComma) getToken();
          }
          if (CurTok != TokenKind::kGreaterThan) {
            printError("Expected '>'");
            return nullptr;
          }
          getToken();
          return Records.getVarDefInit(Class, Args);
        }
      }

      // Variable reference
      getToken();
      // Check for Class<args>
      if (CurTok == TokenKind::kLessThan) {
        // This is a class instantiation expression
        getToken();
        std::vector<InitPtr> Args;
        while (CurTok != TokenKind::kGreaterThan && CurTok != TokenKind::kEOF) {
          auto Val = ParseValue();
          if (Val) Args.push_back(Val);
          if (CurTok == TokenKind::kComma) getToken();
        }
        if (CurTok != TokenKind::kGreaterThan) {
          printError("Expected '>'");
          return nullptr;
        }
        getToken();
        return Records.getVarInit(Name, Records.TheBitRecTy);
      }

      return Records.getVarInit(Name, Records.TheBitRecTy);
    }
    case TokenKind::kBang:
      return ParseOperation();
    case TokenKind::kCond:
      return ParseCondOp();
    default:
      printError("Expected value, got " + std::string(GetTokenName(CurTok)));
      return nullptr;
  }
}

// =========================================================================
// DAG argument parsing
// =========================================================================

InitPtr Parser::ParseDagArg() {
  // Can be a value or $varname
  if (CurTok == TokenKind::kVarName) {
    auto Result = Records.getStringInit("$" + CurVal);
    getToken();
    return Result;
  }
  return ParseValue();
}

std::vector<InitPtr> Parser::ParseDagArgList() {
  std::vector<InitPtr> Args;
  while (CurTok != TokenKind::kRParen && CurTok != TokenKind::kEOF) {
    auto Arg = ParseDagArg();
    if (!Arg) return Args;
    Args.push_back(Arg);
    if (CurTok == TokenKind::kComma) getToken();
  }
  return Args;
}

// =========================================================================
// Range and slice parsing
// =========================================================================

std::vector<unsigned> Parser::ParseRangeList() {
  std::vector<unsigned> Result;
  getToken();  // skip '{'

  while (CurTok != TokenKind::kRBrace && CurTok != TokenKind::kEOF) {
    if (CurTok == TokenKind::kInteger) {
      int64_t Val = CurIntVal;
      getToken();

      if (CurTok == TokenKind::kElipsis) {
        getToken();
        if (CurTok != TokenKind::kInteger) {
          printError("Expected integer");
          return Result;
        }
        unsigned End = (unsigned)CurIntVal;
        getToken();
        for (unsigned I = Val; I <= End; ++I) Result.push_back(I);
      } else if (CurTok == TokenKind::kMinus) {
        getToken();
        if (CurTok != TokenKind::kInteger) {
          printError("Expected integer");
          return Result;
        }
        unsigned End = (unsigned)CurIntVal;
        getToken();
        for (int64_t I = Val; I >= (int64_t)End; --I)
          Result.push_back((unsigned)I);
      } else if (Val < 0 && !Result.empty()) {
        unsigned End = (unsigned)(-Val);
        int64_t Start = (int64_t)Result.back();
        Result.pop_back();
        for (int64_t I = Start; I >= (int64_t)End; --I)
          Result.push_back((unsigned)I);
      } else {
        Result.push_back((unsigned)Val);
      }

      if (CurTok == TokenKind::kComma) getToken();
    } else {
      break;
    }
  }

  if (CurTok != TokenKind::kRBrace) {
    printError("Expected '}'");
    return Result;
  }
  getToken();
  return Result;
}

std::vector<InitPtr> Parser::ParseSliceElements() {
  std::vector<InitPtr> Result;
  while (CurTok != TokenKind::kRSquare && CurTok != TokenKind::kEOF) {
    Result.push_back(ParseValue());
    if (CurTok == TokenKind::kComma) getToken();
  }
  return Result;
}

// =========================================================================
// Type parsing
// =========================================================================

const RecTy *Parser::ParseType() {
  switch (CurTok) {
    case TokenKind::kBit:
      getToken();
      return Records.TheBitRecTy;
    case TokenKind::kInt:
      getToken();
      return Records.TheIntRecTy;
    case TokenKind::kString:
    case TokenKind::kCode:
      getToken();
      return Records.TheStringRecTy;
    case TokenKind::kDag:
      getToken();
      return Records.TheDagRecTy;
    case TokenKind::kBits: {
      getToken();
      if (CurTok != TokenKind::kLessThan) {
        printError("Expected '<' after 'bits'");
        return nullptr;
      }
      getToken();
      if (CurTok != TokenKind::kInteger) {
        printError("Expected integer size");
        return nullptr;
      }
      unsigned Size = (unsigned)CurIntVal;
      getToken();
      if (CurTok != TokenKind::kGreaterThan) {
        printError("Expected '>'");
        return nullptr;
      }
      getToken();
      return Records.getBitsRecTy(Size);
    }
    case TokenKind::kList: {
      getToken();
      if (CurTok != TokenKind::kLessThan) {
        printError("Expected '<' after 'list'");
        return nullptr;
      }
      getToken();
      const RecTy *EltTy = ParseType();
      if (!EltTy) return nullptr;
      if (CurTok != TokenKind::kGreaterThan) {
        printError("Expected '>'");
        return nullptr;
      }
      getToken();
      return Records.getListRecTy(EltTy);
    }
    case TokenKind::kIdentifier: {
      // Class name as type
      auto *Class = Records.getClass(CurVal);
      if (!Class) {
        printError("Couldn't find class '" + CurVal + "'");
        getToken();
        return nullptr;
      }
      getToken();
      // Check for template arguments on the type
      if (CurTok == TokenKind::kLessThan) {
        getToken();
        while (CurTok != TokenKind::kGreaterThan && CurTok != TokenKind::kEOF) {
          // Skip template arguments in type context
          auto Val = ParseValue();
          (void)Val;
          if (CurTok == TokenKind::kComma) getToken();
        }
        if (CurTok == TokenKind::kGreaterThan) getToken();
      }
      return Records.getRecordRecTy(Class);
    }
    default:
      return nullptr;
  }
}

// =========================================================================
// Bang operator parsing
// =========================================================================

InitPtr Parser::ParseOperation() {
  std::string OpName = CurVal;
  getToken();

  if (OpName == "cond") {
    return ParseCondOp();
  }
  if (OpName == "foldl") {
    return ParseFoldlOp();
  }
  if (OpName == "isa") {
    return ParseIsAOp();
  }
  if (OpName == "exists") {
    return ParseExistsOp();
  }
  if (OpName == "instances") {
    return ParseInstancesOp();
  }
  if (OpName == "range") {
    return ParseRangeOp();
  }

  // Determine number of arguments based on operator name
  // Unary operators
  static const std::set<std::string> UnOps = {
      "cast",   "tolower", "toupper",     "not",        "head",
      "tail",   "size",    "empty",       "getdagop",   "getdagopname",
      "logtwo", "repr",    "listflatten", "initialized"};

  // Binary operators
  static const std::set<std::string> BinOps = {
      "add",        "sub",        "mul",        "div",         "and",
      "or",         "xor",        "shl",        "sra",         "srl",
      "listconcat", "listsplat",  "listremove", "listelem",    "listslice",
      "strconcat",  "interleave", "con",        "match",       "eq",
      "ne",         "lt",         "le",         "gt",          "ge",
      "getdagarg",  "getdagname", "setdagop",   "setdagopname"};

  // Ternary operators
  static const std::set<std::string> TernOps = {
      "if",     "dag",  "subst",     "foreach",    "filter",
      "substr", "find", "setdagarg", "setdagname", "sort"};

  if (UnOps.count(OpName)) {
    // Optional type for !cast
    const RecTy *CastType = nullptr;
    if (OpName == "cast") {
      if (CurTok == TokenKind::kLessThan) {
        getToken();
        CastType = ParseType();
        if (CurTok != TokenKind::kGreaterThan) {
          printError("Expected '>'");
          return nullptr;
        }
        getToken();
      }
    }

    if (CurTok != TokenKind::kLParen) {
      printError("Expected '('");
      return nullptr;
    }
    getToken();

    InitPtr Op = ParseValue();
    if (!Op) return nullptr;

    if (CurTok != TokenKind::kRParen) {
      printError("Expected ')'");
      return nullptr;
    }
    getToken();

    // Map operator name to enum
    static const std::map<std::string, UnOpKind> UnOpMap = {
        {"cast", UnOpKind::CAST},
        {"tolower", UnOpKind::TOLOWER},
        {"toupper", UnOpKind::TOUPPER},
        {"not", UnOpKind::NOT},
        {"head", UnOpKind::HEAD},
        {"tail", UnOpKind::TAIL},
        {"size", UnOpKind::SIZE},
        {"empty", UnOpKind::EMPTY},
        {"getdagop", UnOpKind::GETDAGOP},
        {"getdagopname", UnOpKind::GETDAGOPNAME},
        {"logtwo", UnOpKind::LOGTWO},
        {"repr", UnOpKind::REPR},
        {"listflatten", UnOpKind::LISTFLATTEN},
        {"initialized", UnOpKind::INITIALIZED},
    };

    auto It = UnOpMap.find(OpName);
    if (It != UnOpMap.end()) {
      return Records.getUnOpInit(It->second, Op, CastType);
    }

    printError("Unknown unary operator '!" + OpName + "'");
    return nullptr;
  }

  if (BinOps.count(OpName)) {
    if (CurTok != TokenKind::kLParen) {
      printError("Expected '('");
      return nullptr;
    }
    getToken();

    InitPtr LHS = ParseValue();
    if (!LHS) return nullptr;

    if (CurTok != TokenKind::kComma) {
      printError("Expected ','");
      return nullptr;
    }
    getToken();

    InitPtr RHS = ParseValue();
    if (!RHS) return nullptr;

    if (CurTok != TokenKind::kRParen) {
      printError("Expected ')'");
      return nullptr;
    }
    getToken();

    static const std::map<std::string, BinOpKind> BinOpMap = {
        {"add", BinOpKind::ADD},
        {"sub", BinOpKind::SUB},
        {"mul", BinOpKind::MUL},
        {"div", BinOpKind::DIV},
        {"and", BinOpKind::AND},
        {"or", BinOpKind::OR},
        {"xor", BinOpKind::XOR},
        {"shl", BinOpKind::SHL},
        {"sra", BinOpKind::SRA},
        {"srl", BinOpKind::SRL},
        {"listconcat", BinOpKind::LISTCONCAT},
        {"listsplat", BinOpKind::LISTSPLAT},
        {"listremove", BinOpKind::LISTREMOVE},
        {"listelem", BinOpKind::LISTELEM},
        {"listslice", BinOpKind::LISTSLICE},
        {"strconcat", BinOpKind::STRCONCAT},
        {"interleave", BinOpKind::INTERLEAVE},
        {"con", BinOpKind::CONCAT},
        {"match", BinOpKind::MATCH},
        {"eq", BinOpKind::EQ},
        {"ne", BinOpKind::NE},
        {"lt", BinOpKind::LT},
        {"le", BinOpKind::LE},
        {"gt", BinOpKind::GT},
        {"ge", BinOpKind::GE},
        {"getdagarg", BinOpKind::GETDAGARG},
        {"getdagname", BinOpKind::GETDAGNAME},
        {"setdagop", BinOpKind::SETDAGOP},
        {"setdagopname", BinOpKind::SETDAGOPNAME},
    };

    auto It = BinOpMap.find(OpName);
    if (It != BinOpMap.end()) {
      return Records.getBinOpInit(It->second, LHS, RHS);
    }

    printError("Unknown binary operator '!" + OpName + "'");
    return nullptr;
  }

  if (TernOps.count(OpName)) {
    if (CurTok != TokenKind::kLParen) {
      printError("Expected '('");
      return nullptr;
    }
    getToken();

    InitPtr LHS = ParseValue();
    if (!LHS) return nullptr;

    if (CurTok != TokenKind::kComma) {
      printError("Expected ','");
      return nullptr;
    }
    getToken();

    InitPtr MHS = ParseValue();
    if (!MHS) return nullptr;

    if (CurTok != TokenKind::kComma) {
      printError("Expected ','");
      return nullptr;
    }
    getToken();

    InitPtr RHS = ParseValue();
    if (!RHS) return nullptr;

    if (CurTok != TokenKind::kRParen) {
      printError("Expected ')'");
      return nullptr;
    }
    getToken();

    static const std::map<std::string, TernOpKind> TernOpMap = {
        {"if", TernOpKind::IF},
        {"dag", TernOpKind::DAG},
        {"subst", TernOpKind::SUBST},
        {"foreach", TernOpKind::FOREACH},
        {"filter", TernOpKind::FILTER},
        {"substr", TernOpKind::SUBSTR},
        {"find", TernOpKind::FIND},
        {"setdagarg", TernOpKind::SETDAGARG},
        {"setdagname", TernOpKind::SETDAGNAME},
        {"sort", TernOpKind::SORT},
    };

    auto It = TernOpMap.find(OpName);
    if (It != TernOpMap.end()) {
      return Records.getTernOpInit(It->second, LHS, MHS, RHS);
    }

    printError("Unknown ternary operator '!" + OpName + "'");
    return nullptr;
  }

  printError("Unknown bang operator '!" + OpName + "'");
  return nullptr;
}

InitPtr Parser::ParseCondOp() {
  getToken();  // skip !cond

  if (CurTok != TokenKind::kLParen) {
    printError("Expected '('");
    return nullptr;
  }
  getToken();

  std::vector<InitPtr> Conds, Vals;
  while (CurTok != TokenKind::kRParen && CurTok != TokenKind::kEOF) {
    InitPtr C = ParseValue();
    if (!C) return nullptr;

    if (CurTok != TokenKind::kColon) {
      printError("Expected ':' in !cond");
      return nullptr;
    }
    getToken();

    InitPtr V = ParseValue();
    if (!V) return nullptr;

    Conds.push_back(C);
    Vals.push_back(V);

    if (CurTok == TokenKind::kComma) getToken();
  }

  if (CurTok != TokenKind::kRParen) {
    printError("Expected ')'");
    return nullptr;
  }
  getToken();

  // Infer type from the last value
  const RecTy *ResultType =
      Vals.empty() ? Records.TheBitRecTy : Vals.back()->getType();

  return Records.getCondOpInit(Conds, Vals, ResultType);
}

InitPtr Parser::ParseFoldlOp() {
  getToken();  // skip '!foldl'

  if (CurTok != TokenKind::kLParen) {
    printError("Expected '('");
    return nullptr;
  }
  getToken();

  InitPtr Start = ParseValue();
  if (!Start) return nullptr;

  if (CurTok != TokenKind::kComma) {
    printError("Expected ','");
    return nullptr;
  }
  getToken();

  InitPtr List = ParseValue();
  if (!List) return nullptr;

  if (CurTok != TokenKind::kComma) {
    printError("Expected ','");
    return nullptr;
  }
  getToken();

  InitPtr A = ParseValue();
  if (!A) return nullptr;

  if (CurTok != TokenKind::kComma) {
    printError("Expected ','");
    return nullptr;
  }
  getToken();

  InitPtr B = ParseValue();
  if (!B) return nullptr;

  if (CurTok != TokenKind::kComma) {
    printError("Expected ','");
    return nullptr;
  }
  getToken();

  InitPtr Expr = ParseValue();
  if (!Expr) return nullptr;

  if (CurTok != TokenKind::kRParen) {
    printError("Expected ')'");
    return nullptr;
  }
  getToken();

  return Records.getFoldOpInit(Start, List, A, B, Expr, Start->getType());
}

InitPtr Parser::ParseIsAOp() {
  getToken();  // skip '!isa'

  if (CurTok != TokenKind::kLessThan) {
    printError("Expected '<'");
    return nullptr;
  }
  getToken();

  const RecTy *CheckType = ParseType();
  if (!CheckType) return nullptr;

  if (CurTok != TokenKind::kGreaterThan) {
    printError("Expected '>'");
    return nullptr;
  }
  getToken();

  if (CurTok != TokenKind::kLParen) {
    printError("Expected '('");
    return nullptr;
  }
  getToken();

  InitPtr Op = ParseValue();
  if (!Op) return nullptr;

  if (CurTok != TokenKind::kRParen) {
    printError("Expected ')'");
    return nullptr;
  }
  getToken();

  return Records.getIsAOpInit(Op, CheckType);
}

InitPtr Parser::ParseExistsOp() {
  getToken();  // skip '!exists'

  if (CurTok != TokenKind::kLessThan) {
    printError("Expected '<'");
    return nullptr;
  }
  getToken();

  const RecTy *CheckType = ParseType();
  if (!CheckType) return nullptr;

  if (CurTok != TokenKind::kGreaterThan) {
    printError("Expected '>'");
    return nullptr;
  }
  getToken();

  if (CurTok != TokenKind::kLParen) {
    printError("Expected '('");
    return nullptr;
  }
  getToken();

  InitPtr Op = ParseValue();
  if (!Op) return nullptr;

  if (CurTok != TokenKind::kRParen) {
    printError("Expected ')'");
    return nullptr;
  }
  getToken();

  return Records.getExistsOpInit(Op, CheckType);
}

InitPtr Parser::ParseInstancesOp() {
  getToken();  // skip '!instances'

  if (CurTok != TokenKind::kLessThan) {
    printError("Expected '<'");
    return nullptr;
  }
  getToken();

  const RecTy *CheckType = ParseType();
  if (!CheckType) return nullptr;

  if (CurTok != TokenKind::kGreaterThan) {
    printError("Expected '>'");
    return nullptr;
  }
  getToken();

  if (CurTok != TokenKind::kLParen) {
    printError("Expected '('");
    return nullptr;
  }
  getToken();

  InitPtr Op = ParseValue();
  if (!Op) return nullptr;

  if (CurTok != TokenKind::kRParen) {
    printError("Expected ')'");
    return nullptr;
  }
  getToken();

  return Records.getInstancesOpInit(Op, CheckType);
}

InitPtr Parser::ParseRangeOp() {
  // !range can take 2 or 3 arguments
  getToken();  // skip '!range'

  if (CurTok != TokenKind::kLParen) {
    printError("Expected '('");
    return nullptr;
  }
  getToken();

  InitPtr Start = ParseValue();
  if (!Start) return nullptr;

  if (CurTok != TokenKind::kComma) {
    printError("Expected ','");
    return nullptr;
  }
  getToken();

  InitPtr End = ParseValue();
  if (!End) return nullptr;

  InitPtr Step;
  if (CurTok == TokenKind::kComma) {
    getToken();
    Step = ParseValue();
    if (!Step) return nullptr;
  }

  if (CurTok != TokenKind::kRParen) {
    printError("Expected ')'");
    return nullptr;
  }
  getToken();

  if (Start->isIntValue() && End->isIntValue()) {
    int64_t S = Start->getAsInt();
    int64_t E = End->getAsInt();
    int64_t St = Step ? Step->getAsInt() : 1;
    std::vector<InitPtr> Vals;
    if (St > 0) {
      for (int64_t I = S; I < E; I += St) Vals.push_back(Records.getIntInit(I));
    } else {
      for (int64_t I = S; I > E; I += St) Vals.push_back(Records.getIntInit(I));
    }
    return Records.getListInit(Vals, Records.TheIntRecTy);
  }

  return Records.getListInit({}, Records.TheIntRecTy);
}

// =========================================================================
// AddSubClass - inherit fields from a superclass
// =========================================================================

bool Parser::AddSubClass(Record *CurRec, Record *SuperClass,
                         const std::vector<InitPtr> &TemplateArgs) {
  CurRec->addSuperClass(SuperClass);

  // Handle template argument substitution
  std::map<std::string, InitPtr> ArgMap;
  for (size_t I = 0; I < SuperClass->TemplateArgs.size(); ++I) {
    if (auto *VI = dynamic_cast<const VarInit *>(SuperClass->TemplateArgs[I])) {
      if (I < TemplateArgs.size()) {
        ArgMap[VI->getName()] = TemplateArgs[I];
      }
    }
  }

  // For named arguments
  for (auto &Arg : TemplateArgs) {
    if (auto *AI = dynamic_cast<const ArgumentInit *>(Arg)) {
      ArgMap[AI->getArgName()] = AI->getArg();
    }
  }

  // Add default values for template args not provided
  for (size_t I = 0; I < SuperClass->TemplateArgs.size(); ++I) {
    if (auto *VI = dynamic_cast<const VarInit *>(SuperClass->TemplateArgs[I])) {
      if (ArgMap.find(VI->getName()) == ArgMap.end()) {
        // Find the default value from the class
        auto *DefaultVal = SuperClass->getValue(VI->getName());
        if (DefaultVal && !DefaultVal->Value->isUnset()) {
          ArgMap[VI->getName()] = DefaultVal->Value;
        }
      }
    }
  }

  // Set template arg values as record fields (hidden from output)
  for (auto &[ArgName, ArgVal] : ArgMap) {
    if (!CurRec->hasValue(ArgName)) {
      auto *TmplVal = SuperClass->getValue(ArgName);
      const RecTy *Ty = TmplVal ? TmplVal->Type : Records.TheBitRecTy;
      CurRec->addValue(RecordVal(ArgName, Ty, ArgVal, /*IsTemplateArg=*/true));
    }
  }

  // Add the super class fields to the record
  for (auto &Val : SuperClass->Values) {
    if (Val.IsTemplateArg) continue;

    InitPtr Resolved = Val.Value;
    // Resolve template arguments in the field value
    for (auto &[ArgName, ArgVal] : ArgMap) {
      if (auto *VI = dynamic_cast<const VarInit *>(Resolved)) {
        if (VI->getName() == ArgName) {
          Resolved = ArgVal;
          break;
        }
      }
    }

    if (!CurRec->hasValue(Val.Name)) {
      CurRec->addValue(RecordVal(Val.Name, Val.Type, Resolved));
    }
  }

  return true;
}

void Parser::AddSubMultiClass(Record *CurRec, MultiClass *MC,
                              const std::vector<InitPtr> &TemplateArgs,
                              SMLoc Loc, std::vector<Record *> &NewDefs) {
  for (auto *DefRec : MC->DefRecords) {
    auto NewRec = std::make_unique<Record>(
        Records, DefRec->getName(), RecordKind::Def, Loc, Records.getNewID());
    Records.addDef(std::move(NewRec));
    auto *TheRec = Records.getDef(DefRec->getName());

    AddSubClass(TheRec, DefRec, TemplateArgs);
    TheRec->resolveReferences();
    NewDefs.push_back(TheRec);
  }
}

bool Parser::ResolveRecord(Record *CurRec, SMLoc Loc) {
  CurRec->resolveReferences();
  return true;
}

bool Parser::InstantiateRecord(Record *CurRec, Record *Prototype,
                               const std::vector<InitPtr> &TemplateArgs,
                               SMLoc Loc) {
  // Copy all fields from prototype
  for (auto &V : Prototype->Values) {
    CurRec->addValue(RecordVal(V.Name, V.Type, V.Value));
  }

  // Apply template arguments
  for (size_t I = 0;
       I < TemplateArgs.size() && I < Prototype->TemplateArgs.size(); ++I) {
    if (auto *VI = dynamic_cast<const VarInit *>(Prototype->TemplateArgs[I])) {
      CurRec->setValue(VI->getName(), TemplateArgs[I]);
    }
  }

  CurRec->resolveReferences();
  return true;
}

void Parser::PrintDefmDefRecords(SMLoc Loc, const std::string &Name,
                                 const std::vector<Record *> &DefRecords) {
  // For debugging
}

}  // end namespace tblgen
