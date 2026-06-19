#pragma once

#include "tblgen/Record/Init.h"
#include "tblgen/Support/SMLoc.h"
#include <map>
#include <memory>
#include <vector>
#include <set>

namespace tblgen {

class RecordVal {
public:
  std::string Name;
  const RecTy *Type;
  InitPtr Value;
  SMLoc Loc;
  bool IsTemplateArg;

  RecordVal(std::string Name, const RecTy *Type, InitPtr Value,
            bool IsTemplateArg = false)
    : Name(std::move(Name)), Type(Type), Value(Value),
      IsTemplateArg(IsTemplateArg) {}
};

class MultiClass;

enum class RecordKind {
  Def,
  AnonymousDef,
  Class,
  MultiClass
};

class Record {
public:
  RecordKeeper &RK;
  std::string Name;
  RecordKind Kind;
  SMLoc Loc;
  std::vector<RecordVal> Values;
  std::vector<Record *> DirectSuperClasses;
  std::vector<Record *> AllSuperClasses;
  std::vector<InitPtr> TemplateArgs;
  MultiClass *MC = nullptr;
  unsigned ID;

  Record(RecordKeeper &RK, std::string Name, RecordKind Kind,
         SMLoc Loc, unsigned ID);

  void addValue(RecordVal RV);
  bool hasValue(const std::string &Name) const;
  RecordVal *getValue(const std::string &Name);
  const RecordVal *getValue(const std::string &Name) const;
  InitPtr getValueInit(const std::string &Name) const;

  void setValue(const std::string &Name, InitPtr Value);
  void setValue(const std::string &Name, InitPtr Value, SMLoc Loc);

  void addSuperClass(Record *Super);
  bool isSubClassOf(const Record *Super) const;
  const std::vector<Record *> &getSuperClasses() const {
    return AllSuperClasses;
  }

  std::string getQualifiedName() const;
  std::string getValueAsString(const std::string &Field) const;
  int getValueAsInt(const std::string &Field) const;
  bool getValueAsBit(const std::string &Field) const;
  Record *getValueAsDef(const std::string &Field) const;
  std::vector<Record *> getValueAsListOfDefs(const std::string &Field) const;
  std::vector<int64_t> getValueAsListOfInts(const std::string &Field) const;
  std::vector<std::string> getValueAsListOfStrings(const std::string &Field) const;

  void resolveReferences();
  void resolveInitializerIfPossible(RecordVal &RV);
  void dump() const;

  bool isClass() const { return Kind == RecordKind::Class; }
  bool isDef() const { return Kind == RecordKind::Def || Kind == RecordKind::AnonymousDef; }
  bool isAnonymous() const { return Kind == RecordKind::AnonymousDef; }

  const std::string &getName() const { return Name; }
  unsigned getID() const { return ID; }
  InitPtr getDefInit();
};

class MultiClass {
public:
  RecordKeeper &RK;
  std::string Name;
  SMLoc Loc;
  std::vector<InitPtr> TemplateArgs;
  std::vector<Record *> DefRecords;
  std::vector<MultiClass *> SuperMultiClasses;
  unsigned ID;

  MultiClass(RecordKeeper &RK, std::string Name, SMLoc Loc,
             std::vector<InitPtr> TemplateArgs, unsigned ID);
};

class RecordKeeper {
public:
  std::map<std::string, std::unique_ptr<Record>> Records;
  std::map<std::string, std::unique_ptr<Record>> Classes;
  std::map<std::string, std::unique_ptr<MultiClass>> MultiClasses;

  // Variables defined at top level via defvar/defset
  std::map<std::string, InitPtr> GlobalVars;

  // Type uniquing
  BitRecTy *TheBitRecTy = nullptr;
  IntRecTy *TheIntRecTy = nullptr;
  StringRecTy *TheStringRecTy = nullptr;
  DagRecTy *TheDagRecTy = nullptr;
  std::map<unsigned, BitsRecTy*> BitsRecTys;
  std::map<const RecTy*, ListRecTy*> ListRecTys;
  std::map<std::string, RecordRecTy*> RecordRecTys;

  // Init singletons and pool
  UnsetInit *TheUnsetInit = nullptr;
  BitInit *TrueBitInit = nullptr;
  BitInit *FalseBitInit = nullptr;
  std::vector<std::unique_ptr<Init>> InitPool;

  // Anonymous name counter
  unsigned AnonCounter = 0;
  unsigned LastRecordID = 0;

  RecordKeeper();
  ~RecordKeeper();

  Record *getDef(const std::string &Name) const;
  Record *getClass(const std::string &Name) const;
  MultiClass *getMultiClass(const std::string &Name) const;

  bool addDef(std::unique_ptr<Record> Rec);
  bool addClass(std::unique_ptr<Record> Rec);
  bool addMultiClass(std::unique_ptr<MultiClass> MC);

  std::vector<Record *> getAllDerivedDefinitions(
      const std::string &ClassName) const;
  std::vector<Record *> getAllDerivedDefinitions(
      Record *ClassRec) const;

  unsigned getNewAnonName();
  unsigned getNewID() { return ++LastRecordID; }

  // Type factory methods
  BitRecTy *getBitRecTy();
  IntRecTy *getIntRecTy();
  StringRecTy *getStringRecTy();
  DagRecTy *getDagRecTy();
  BitsRecTy *getBitsRecTy(unsigned Sz);
  const ListRecTy *getListRecTy(const RecTy *EltTy);
  RecordRecTy *getRecordRecTy(Record *Class);
  RecordRecTy *getRecordRecTy(const std::vector<Record *> &Classes);

  // Init factory methods
  InitPtr getUnsetInit();
  InitPtr getBitInit(bool V);
  InitPtr getIntInit(int64_t V);
  InitPtr getStringInit(std::string V, bool IsCode = false);
  InitPtr getAnonymousNameInit(unsigned V);
  InitPtr getBitsInit(std::vector<InitPtr> Bits);
  InitPtr getListInit(std::vector<InitPtr> Values, const RecTy *EltTy = nullptr);
  InitPtr getDagInit(InitPtr Op, std::vector<InitPtr> Args,
                     std::vector<std::string> ArgNames);
  InitPtr getDefInit(Record *D);
  InitPtr getVarDefInit(Record *Class, std::vector<InitPtr> Args);
  InitPtr getVarInit(std::string VarName, const RecTy *Type);
  InitPtr getVarBitInit(InitPtr Var, unsigned Bit);
  InitPtr getVarListInit(InitPtr Var, InitPtr Idx);
  InitPtr getFieldInit(InitPtr Rec, const std::string *FieldName);
  InitPtr getArgumentInit(InitPtr Arg, std::string Name, bool IsNamed);
  InitPtr getUnOpInit(UnOpKind Opc, InitPtr Op, const RecTy *Type = nullptr);
  InitPtr getBinOpInit(BinOpKind Opc, InitPtr LHS, InitPtr RHS,
                       const RecTy *Type = nullptr);
  InitPtr getTernOpInit(TernOpKind Opc, InitPtr LHS, InitPtr MHS,
                        InitPtr RHS, const RecTy *Type = nullptr);
  InitPtr getCondOpInit(std::vector<InitPtr> Conds,
                        std::vector<InitPtr> Vals, const RecTy *Type);
  InitPtr getFoldOpInit(InitPtr Start, InitPtr List, InitPtr A,
                        InitPtr B, InitPtr Expr, const RecTy *Type);
  InitPtr getIsAOpInit(InitPtr Op, const RecTy *Type);
  InitPtr getExistsOpInit(InitPtr Op, const RecTy *Type);
  InitPtr getInstancesOpInit(InitPtr Op, const RecTy *Type);
};

} // end namespace tblgen
