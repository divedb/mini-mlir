#pragma once

#include "tblgen/Record/RecTy.h"
#include <memory>
#include <string>
#include <vector>
#include <cstdint>

namespace tblgen {

class Record;
class RecordVal;
class RecordKeeper;

enum class InitKind {
  Unset, Bit, Int, String, AnonymousName,
  Bits, List, Dag, Def, VarDef,
  Var, VarBit, VarList, Field, Argument,
  UnOp, BinOp, TernOp, CondOp, FoldOp,
  IsAOp, ExistsOp, InstancesOp
};

class Init;
using InitPtr = const Init*;

class Init {
public:
  InitKind Kind;
  const RecTy *Type;
  RecordKeeper &RK;

  Init(InitKind K, const RecTy *T, RecordKeeper &RK);
  virtual ~Init() = default;

  InitKind getKind() const { return Kind; }
  const RecTy *getType() const { return Type; }
  RecordKeeper &getRK() const { return RK; }

  virtual bool isComplete() const { return true; }
  virtual bool isConcrete() const { return false; }
  virtual std::string getAsString() const = 0;

  virtual InitPtr getBit(unsigned Bit) const;
  virtual InitPtr resolveReferences(class Record *Rec) const;
  virtual InitPtr resolveReferences() const;

  bool isUnset() const { return Kind == InitKind::Unset; }
  bool isBitValue() const { return Kind == InitKind::Bit; }
  bool isIntValue() const { return Kind == InitKind::Int; }
  bool isStringValue() const { return Kind == InitKind::String; }
  bool isListValue() const { return Kind == InitKind::List; }
  bool isDagValue() const { return Kind == InitKind::Dag; }
  bool isDefValue() const { return Kind == InitKind::Def; }

  virtual int64_t getAsInt() const;
  virtual bool getAsBit() const;
  virtual std::string getAsStringValue() const;
};

// === Leaf Inits ===

class UnsetInit : public Init {
public:
  UnsetInit(RecordKeeper &RK);
  static InitPtr get(RecordKeeper &RK);
  std::string getAsString() const override { return "?"; }
  bool isComplete() const override { return false; }
};

class BitInit : public Init {
public:
  bool Value;
  BitInit(RecordKeeper &RK, bool V);
  static InitPtr get(RecordKeeper &RK, bool V);
  std::string getAsString() const override;
  bool getAsBit() const override { return Value; }
  bool isConcrete() const override { return true; }
  InitPtr getBit(unsigned Bit) const override;
};

class IntInit : public Init {
public:
  int64_t Value;
  IntInit(RecordKeeper &RK, int64_t V);
  static InitPtr get(RecordKeeper &RK, int64_t V);
  std::string getAsString() const override;
  int64_t getAsInt() const override { return Value; }
  bool isConcrete() const override { return true; }
  InitPtr getBit(unsigned Bit) const override;
};

class StringInit : public Init {
public:
  std::string Value;
  bool IsCode;
  StringInit(RecordKeeper &RK, std::string V, bool IsCode = false);
  static InitPtr get(RecordKeeper &RK, std::string V, bool IsCode = false);
  std::string getAsString() const override;
  std::string getAsStringValue() const override { return Value; }
  bool isConcrete() const override { return true; }
  bool isCode() const { return IsCode; }
};

class AnonymousNameInit : public Init {
public:
  unsigned Value;
  AnonymousNameInit(RecordKeeper &RK, unsigned V);
  static InitPtr get(RecordKeeper &RK, unsigned V);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
};

// === Composite Inits ===

class BitsInit : public Init {
public:
  std::vector<InitPtr> Bits;
  BitsInit(RecordKeeper &RK, std::vector<InitPtr> Bits);
  static InitPtr get(RecordKeeper &RK, std::vector<InitPtr> Bits);
  std::string getAsString() const override;
  InitPtr getBit(unsigned Bit) const override;
  InitPtr resolveReferences(Record *Rec) const override;
  bool isConcrete() const override;
  unsigned getNumBits() const { return Bits.size(); }
  InitPtr getBitValue(unsigned Bit) const { return Bits[Bit]; }
};

class ListInit : public Init {
public:
  std::vector<InitPtr> Values;
  ListInit(RecordKeeper &RK, std::vector<InitPtr> Values, const RecTy *EltTy);
  static InitPtr get(RecordKeeper &RK, std::vector<InitPtr> Values,
                     const RecTy *EltTy = nullptr);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
  bool isConcrete() const override;
  unsigned size() const { return Values.size(); }
  InitPtr getElement(unsigned I) const { return Values[I]; }
  const RecTy *getElementType() const {
    return static_cast<const ListRecTy*>(Type)->getElementType();
  }
};

class DagInit : public Init {
public:
  InitPtr Operator;
  std::vector<InitPtr> Args;
  std::vector<std::string> ArgNames;
  DagInit(RecordKeeper &RK, InitPtr Op,
          std::vector<InitPtr> Args, std::vector<std::string> ArgNames);
  static InitPtr get(RecordKeeper &RK, InitPtr Op,
                     std::vector<InitPtr> Args,
                     std::vector<std::string> ArgNames);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
  bool isConcrete() const override;
  InitPtr getOperator() const { return Operator; }
  unsigned getNumArgs() const { return Args.size(); }
  InitPtr getArg(unsigned I) const { return Args[I]; }
  const std::string &getArgName(unsigned I) const { return ArgNames[I]; }
};

class DefInit : public Init {
public:
  Record *Def;
  DefInit(RecordKeeper &RK, Record *D);
  static InitPtr get(RecordKeeper &RK, Record *D);
  std::string getAsString() const override;
  bool isConcrete() const override { return true; }
  Record *getDef() const { return Def; }
};

class VarDefInit : public Init {
public:
  Record *Class;
  std::vector<InitPtr> Args;
  VarDefInit(RecordKeeper &RK, Record *Class,
             std::vector<InitPtr> Args);
  static InitPtr get(RecordKeeper &RK, Record *Class,
                     std::vector<InitPtr> Args);
  std::string getAsString() const override;
  bool isComplete() const override { return false; }
  InitPtr resolveReferences(Record *Rec) const override;
};

// === Variable / Reference Inits ===

class VarInit : public Init {
public:
  std::string VarName;
  VarInit(RecordKeeper &RK, std::string VarName, const RecTy *Type);
  static InitPtr get(RecordKeeper &RK, std::string VarName, const RecTy *Type);
  std::string getAsString() const override;
  bool isComplete() const override { return false; }
  InitPtr getBit(unsigned Bit) const override;
  InitPtr resolveReferences(Record *Rec) const override;
  const std::string &getName() const { return VarName; }
};

class VarBitInit : public Init {
public:
  InitPtr Variable;
  unsigned Bit;
  VarBitInit(RecordKeeper &RK, InitPtr Var, unsigned Bit);
  static InitPtr get(RecordKeeper &RK, InitPtr Var, unsigned Bit);
  std::string getAsString() const override;
  bool isComplete() const override { return false; }
  InitPtr resolveReferences(Record *Rec) const override;
};

class VarListInit : public Init {
public:
  InitPtr Variable;
  InitPtr Index;
  VarListInit(RecordKeeper &RK, InitPtr Var, InitPtr Idx);
  static InitPtr get(RecordKeeper &RK, InitPtr Var, InitPtr Idx);
  std::string getAsString() const override;
  bool isComplete() const override { return false; }
  InitPtr resolveReferences(Record *Rec) const override;
};

class FieldInit : public Init {
public:
  InitPtr Rec;
  const std::string *FieldName;
  FieldInit(RecordKeeper &RK, InitPtr Rec, const std::string *FieldName);
  static InitPtr get(RecordKeeper &RK, InitPtr Rec,
                     const std::string *FieldName);
  std::string getAsString() const override;
  bool isComplete() const override { return false; }
  InitPtr resolveReferences(Record *Rec) const override;
};

class ArgumentInit : public Init {
public:
  InitPtr Arg;
  std::string Name;
  bool IsNamed;
  ArgumentInit(RecordKeeper &RK, InitPtr Arg, std::string Name,
               bool IsNamed);
  static InitPtr get(RecordKeeper &RK, InitPtr Arg, std::string Name,
                     bool IsNamed);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
  InitPtr getArg() const { return Arg; }
  const std::string &getArgName() const { return Name; }
};

// === Bang Operator Inits ===

enum class UnOpKind {
  CAST, TOLOWER, TOUPPER, NOT,
  HEAD, TAIL, SIZE, EMPTY,
  GETDAGOP, GETDAGOPNAME,
  LOGTWO, REPR, LISTFLATTEN, INITIALIZED
};

class UnOpInit : public Init {
public:
  UnOpKind Opc;
  InitPtr Operand;
  UnOpInit(RecordKeeper &RK, UnOpKind Opc, InitPtr Op,
           const RecTy *Type);
  static InitPtr get(RecordKeeper &RK, UnOpKind Opc, InitPtr Op,
                     const RecTy *Type = nullptr);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
  bool isConcrete() const override;
  UnOpKind getOpcode() const { return Opc; }
  InitPtr getOperand() const { return Operand; }
};

enum class BinOpKind {
  ADD, SUB, MUL, DIV,
  AND, OR, XOR, SHL, SRA, SRL,
  LISTCONCAT, LISTSPLAT, LISTREMOVE, LISTELEM, LISTSLICE,
  STRCONCAT, INTERLEAVE,
  CONCAT, MATCH,
  EQ, NE, LT, LE, GT, GE,
  GETDAGARG, GETDAGNAME,
  SETDAGOP, SETDAGOPNAME,
  RANGEC
};

class BinOpInit : public Init {
public:
  BinOpKind Opc;
  InitPtr LHS, RHS;
  BinOpInit(RecordKeeper &RK, BinOpKind Opc, InitPtr LHS,
            InitPtr RHS, const RecTy *Type);
  static InitPtr get(RecordKeeper &RK, BinOpKind Opc, InitPtr LHS,
                     InitPtr RHS, const RecTy *Type = nullptr);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
  bool isConcrete() const override;
  BinOpKind getOpcode() const { return Opc; }
  InitPtr getLHS() const { return LHS; }
  InitPtr getRHS() const { return RHS; }
};

enum class TernOpKind {
  IF, DAG, SUBST, FOREACH, FILTER,
  SUBSTR, FIND,
  SETDAGARG, SETDAGNAME,
  RANGE, SORT
};

class TernOpInit : public Init {
public:
  TernOpKind Opc;
  InitPtr LHS, MHS, RHS;
  TernOpInit(RecordKeeper &RK, TernOpKind Opc, InitPtr LHS,
             InitPtr MHS, InitPtr RHS, const RecTy *Type);
  static InitPtr get(RecordKeeper &RK, TernOpKind Opc, InitPtr LHS,
                     InitPtr MHS, InitPtr RHS,
                     const RecTy *Type = nullptr);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
  bool isConcrete() const override;
  TernOpKind getOpcode() const { return Opc; }
  InitPtr getLHS() const { return LHS; }
  InitPtr getMHS() const { return MHS; }
  InitPtr getRHS() const { return RHS; }
};

class CondOpInit : public Init {
public:
  std::vector<InitPtr> Conditions;
  std::vector<InitPtr> Values;
  CondOpInit(RecordKeeper &RK,
             std::vector<InitPtr> Conds, std::vector<InitPtr> Vals,
             const RecTy *Type);
  static InitPtr get(RecordKeeper &RK,
                     std::vector<InitPtr> Conds, std::vector<InitPtr> Vals,
                     const RecTy *Type);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
  bool isConcrete() const override;
};

class FoldOpInit : public Init {
public:
  InitPtr Start, List, A, B, Expr;
  FoldOpInit(RecordKeeper &RK, InitPtr Start, InitPtr List,
             InitPtr A, InitPtr B, InitPtr Expr, const RecTy *Type);
  static InitPtr get(RecordKeeper &RK, InitPtr Start, InitPtr List,
                     InitPtr A, InitPtr B, InitPtr Expr,
                     const RecTy *Type);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
  bool isConcrete() const override;
};

class IsAOpInit : public Init {
public:
  InitPtr Operand;
  IsAOpInit(RecordKeeper &RK, InitPtr Op, const RecTy *Type);
  static InitPtr get(RecordKeeper &RK, InitPtr Op, const RecTy *Type);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
  bool isConcrete() const override;
};

class ExistsOpInit : public Init {
public:
  InitPtr Operand;
  ExistsOpInit(RecordKeeper &RK, InitPtr Op, const RecTy *Type);
  static InitPtr get(RecordKeeper &RK, InitPtr Op, const RecTy *Type);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
  bool isConcrete() const override;
};

class InstancesOpInit : public Init {
public:
  InitPtr Operand;
  InstancesOpInit(RecordKeeper &RK, InitPtr Op, const RecTy *Type);
  static InitPtr get(RecordKeeper &RK, InitPtr Op, const RecTy *Type);
  std::string getAsString() const override;
  InitPtr resolveReferences(Record *Rec) const override;
  bool isConcrete() const override;
};

// Init folding helpers
namespace InitOps {
  InitPtr FoldUnOp(UnOpKind Opc, InitPtr Op, RecordKeeper &RK);
  InitPtr FoldBinOp(BinOpKind Opc, InitPtr LHS, InitPtr RHS,
                    RecordKeeper &RK);
  InitPtr FoldTernOp(TernOpKind Opc, InitPtr LHS, InitPtr MHS,
                     InitPtr RHS, RecordKeeper &RK);
  InitPtr FoldCondOp(const std::vector<InitPtr> &Conds,
                     const std::vector<InitPtr> &Vals,
                     RecordKeeper &RK);
  InitPtr FoldFoldOp(InitPtr Start, InitPtr List, InitPtr A,
                     InitPtr B, InitPtr Expr, RecordKeeper &RK);
  InitPtr FoldIsAOp(InitPtr Op, const RecTy *Type, RecordKeeper &RK);
  InitPtr FoldExistsOp(InitPtr Op, const RecTy *Type, RecordKeeper &RK);
  InitPtr FoldInstancesOp(InitPtr Op, const RecTy *Type,
                          RecordKeeper &RK);
}

} // end namespace tblgen
