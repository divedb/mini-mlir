#include "tblgen/Record/Record.h"
#include <sstream>
#include <regex>
#include <algorithm>
#include <cassert>

namespace tblgen {

// =========================================================================
// Init base
// =========================================================================

Init::Init(InitKind K, const RecTy *T, RecordKeeper &RK)
  : Kind(K), Type(T), RK(RK) {}

InitPtr Init::getBit(unsigned Bit) const {
  return nullptr;
}

InitPtr Init::resolveReferences(Record *Rec) const {
  return this;
}

InitPtr Init::resolveReferences() const {
  return this;
}

int64_t Init::getAsInt() const {
  fprintf(stderr, "fatal: not an integer\n");
  abort();
}

bool Init::getAsBit() const {
  fprintf(stderr, "fatal: not a bit\n");
  abort();
}

std::string Init::getAsStringValue() const {
  return getAsString();
}

// =========================================================================
// UnsetInit
// =========================================================================

UnsetInit::UnsetInit(RecordKeeper &RK)
  : Init(InitKind::Unset, RK.TheBitRecTy, RK) {}

InitPtr UnsetInit::get(RecordKeeper &RK) {
  return RK.getUnsetInit();
}

// =========================================================================
// BitInit
// =========================================================================

BitInit::BitInit(RecordKeeper &RK, bool V)
  : Init(InitKind::Bit, RK.TheBitRecTy, RK), Value(V) {}

InitPtr BitInit::get(RecordKeeper &RK, bool V) {
  return RK.getBitInit(V);
}

std::string BitInit::getAsString() const {
  return Value ? "1" : "0";
}

InitPtr BitInit::getBit(unsigned Bit) const {
  if (Bit == 0) return const_cast<BitInit *>(this);
  return RK.getBitInit(false);
}

// =========================================================================
// IntInit
// =========================================================================

IntInit::IntInit(RecordKeeper &RK, int64_t V)
  : Init(InitKind::Int, RK.TheIntRecTy, RK), Value(V) {}

InitPtr IntInit::get(RecordKeeper &RK, int64_t V) {
  return RK.getIntInit(V);
}

std::string IntInit::getAsString() const {
  return std::to_string(Value);
}

InitPtr IntInit::getBit(unsigned Bit) const {
  return RK.getBitInit((Value >> Bit) & 1);
}

// =========================================================================
// StringInit
// =========================================================================

StringInit::StringInit(RecordKeeper &RK, std::string V, bool IsCode)
  : Init(InitKind::String, RK.TheStringRecTy, RK),
    Value(std::move(V)), IsCode(IsCode) {}

InitPtr StringInit::get(RecordKeeper &RK, std::string V, bool IsCode) {
  return RK.getStringInit(std::move(V), IsCode);
}

std::string StringInit::getAsString() const {
  if (IsCode) return "[{" + Value + "}]";
  std::string Escaped;
  for (char C : Value) {
    switch (C) {
    case '\\': Escaped += "\\\\"; break;
    case '"': Escaped += "\\\""; break;
    case '\n': Escaped += "\\n"; break;
    case '\t': Escaped += "\\t"; break;
    default: Escaped += C;
    }
  }
  return "\"" + Escaped + "\"";
}

// =========================================================================
// AnonymousNameInit
// =========================================================================

AnonymousNameInit::AnonymousNameInit(RecordKeeper &RK, unsigned V)
  : Init(InitKind::AnonymousName, RK.TheStringRecTy, RK), Value(V) {}

InitPtr AnonymousNameInit::get(RecordKeeper &RK, unsigned V) {
  return RK.getAnonymousNameInit(V);
}

std::string AnonymousNameInit::getAsString() const {
  return "anonymous_" + std::to_string(Value);
}

InitPtr AnonymousNameInit::resolveReferences(Record *Rec) const {
  return Rec->getDefInit();
}

// =========================================================================
// BitsInit
// =========================================================================

BitsInit::BitsInit(RecordKeeper &RK, std::vector<InitPtr> B)
  : Init(InitKind::Bits, RK.getBitsRecTy(B.size()), RK),
    Bits(std::move(B)) {}

InitPtr BitsInit::get(RecordKeeper &RK, std::vector<InitPtr> B) {
  return RK.getBitsInit(std::move(B));
}

std::string BitsInit::getAsString() const {
  std::string Result = "{ ";
  for (size_t I = 0; I < Bits.size(); ++I) {
    if (I > 0) Result += ", ";
    Result += Bits[I]->getAsString();
  }
  Result += " }";
  return Result;
}

InitPtr BitsInit::getBit(unsigned Bit) const {
  assert(Bit < Bits.size() && "Bit index out of range");
  return Bits[Bit];
}

InitPtr BitsInit::resolveReferences(Record *Rec) const {
  bool Changed = false;
  std::vector<InitPtr> NewBits;
  for (auto &B : Bits) {
    auto Resolved = B->resolveReferences(Rec);
    NewBits.push_back(Resolved);
    if (Resolved != B) Changed = true;
  }
  if (!Changed) return this;
  return RK.getBitsInit(NewBits);
}

bool BitsInit::isConcrete() const {
  for (auto &B : Bits)
    if (!B->isConcrete()) return false;
  return true;
}

// =========================================================================
// ListInit
// =========================================================================

ListInit::ListInit(RecordKeeper &RK, std::vector<InitPtr> Vals,
                   const RecTy *EltTy)
  : Init(InitKind::List, nullptr, RK), Values(std::move(Vals)) {
  if (!EltTy) {
    if (this->Values.empty()) {
      const_cast<const RecTy*&>(Type) = RK.TheBitRecTy;
    } else {
      const_cast<const RecTy*&>(Type) =
        RK.getListRecTy(this->Values[0]->getType());
    }
  } else {
    const_cast<const RecTy*&>(Type) = RK.getListRecTy(EltTy);
  }
}

InitPtr ListInit::get(RecordKeeper &RK, std::vector<InitPtr> Vals,
                      const RecTy *EltTy) {
  return RK.getListInit(std::move(Vals), EltTy);
}

std::string ListInit::getAsString() const {
  std::string Result = "[";
  for (size_t I = 0; I < Values.size(); ++I) {
    if (I > 0) Result += ", ";
    Result += Values[I]->getAsString();
  }
  Result += "]";
  return Result;
}

InitPtr ListInit::resolveReferences(Record *Rec) const {
  bool Changed = false;
  std::vector<InitPtr> NewVals;
  for (auto &V : Values) {
    auto Resolved = V->resolveReferences(Rec);
    NewVals.push_back(Resolved);
    if (Resolved != V) Changed = true;
  }
  if (!Changed) return this;
  return RK.getListInit(NewVals, getElementType());
}

bool ListInit::isConcrete() const {
  for (auto &V : Values)
    if (!V->isConcrete()) return false;
  return true;
}

// =========================================================================
// DagInit
// =========================================================================

DagInit::DagInit(RecordKeeper &RK, InitPtr Op,
                 std::vector<InitPtr> Args,
                 std::vector<std::string> ArgNames)
  : Init(InitKind::Dag, RK.TheDagRecTy, RK),
    Operator(Op), Args(std::move(Args)), ArgNames(std::move(ArgNames)) {}

InitPtr DagInit::get(RecordKeeper &RK, InitPtr Op,
                     std::vector<InitPtr> Args,
                     std::vector<std::string> ArgNames) {
  return RK.getDagInit(Op, std::move(Args), std::move(ArgNames));
}

std::string DagInit::getAsString() const {
  std::string Result = "(" + Operator->getAsString();
  for (size_t I = 0; I < Args.size(); ++I) {
    Result += " " + Args[I]->getAsString();
    if (!ArgNames[I].empty())
      Result += ":$" + ArgNames[I];
  }
  Result += ")";
  return Result;
}

InitPtr DagInit::resolveReferences(Record *Rec) const {
  bool Changed = false;
  auto NewOp = Operator->resolveReferences(Rec);
  if (NewOp != Operator) Changed = true;
  std::vector<InitPtr> NewArgs;
  for (auto &A : Args) {
    auto Resolved = A->resolveReferences(Rec);
    NewArgs.push_back(Resolved);
    if (Resolved != A) Changed = true;
  }
  if (!Changed) return this;
  return RK.getDagInit(NewOp, NewArgs, ArgNames);
}

bool DagInit::isConcrete() const {
  if (!Operator->isConcrete()) return false;
  for (auto &A : Args)
    if (!A->isConcrete()) return false;
  return true;
}

// =========================================================================
// DefInit
// =========================================================================

DefInit::DefInit(RecordKeeper &RK, Record *D)
  : Init(InitKind::Def, RK.getRecordRecTy(D), RK), Def(D) {}

InitPtr DefInit::get(RecordKeeper &RK, Record *D) {
  return RK.getDefInit(D);
}

std::string DefInit::getAsString() const {
  return Def->getName();
}

// =========================================================================
// VarDefInit
// =========================================================================

VarDefInit::VarDefInit(RecordKeeper &RK, Record *Class,
                       std::vector<InitPtr> Args)
  : Init(InitKind::VarDef, RK.getRecordRecTy(Class), RK),
    Class(Class), Args(std::move(Args)) {}

InitPtr VarDefInit::get(RecordKeeper &RK, Record *Class,
                        std::vector<InitPtr> Args) {
  return RK.getVarDefInit(Class, std::move(Args));
}

std::string VarDefInit::getAsString() const {
  std::string Result = Class->getName() + "<";
  for (size_t I = 0; I < Args.size(); ++I) {
    if (I > 0) Result += ", ";
    Result += Args[I]->getAsString();
  }
  Result += ">";
  return Result;
}

InitPtr VarDefInit::resolveReferences(Record *Rec) const {
  return this;
}

// =========================================================================
// VarInit
// =========================================================================

VarInit::VarInit(RecordKeeper &RK, std::string VarName,
                 const RecTy *Type)
  : Init(InitKind::Var, Type, RK), VarName(std::move(VarName)) {}

InitPtr VarInit::get(RecordKeeper &RK, std::string VarName,
                     const RecTy *Type) {
  return RK.getVarInit(std::move(VarName), Type);
}

std::string VarInit::getAsString() const {
  return VarName;
}

InitPtr VarInit::getBit(unsigned Bit) const {
  return RK.getVarBitInit(const_cast<VarInit *>(this), Bit);
}

InitPtr VarInit::resolveReferences(Record *Rec) const {
  if (!Rec) return this;
  auto *Val = Rec->getValue(VarName);
  if (!Val) return this;
  if (Val->Value->isUnset()) return this;
  // Don't follow non-concrete VarInit references (preserve field names)
  if (dynamic_cast<const VarInit *>(Val->Value)) return this;
  return Val->Value;
}

// =========================================================================
// VarBitInit
// =========================================================================

VarBitInit::VarBitInit(RecordKeeper &RK, InitPtr Var, unsigned Bit)
  : Init(InitKind::VarBit, RK.TheBitRecTy, RK),
    Variable(Var), Bit(Bit) {}

InitPtr VarBitInit::get(RecordKeeper &RK, InitPtr Var, unsigned Bit) {
  return RK.getVarBitInit(Var, Bit);
}

std::string VarBitInit::getAsString() const {
  return Variable->getAsString() + "{" + std::to_string(Bit) + "}";
}

InitPtr VarBitInit::resolveReferences(Record *Rec) const {
  auto NewVar = Variable->resolveReferences(Rec);
  if (NewVar != Variable)
    return NewVar->getBit(Bit);
  return this;
}

// =========================================================================
// VarListInit
// =========================================================================

VarListInit::VarListInit(RecordKeeper &RK, InitPtr Var, InitPtr Idx)
  : Init(InitKind::VarList, RK.TheBitRecTy, RK),
    Variable(Var), Index(Idx) {}

InitPtr VarListInit::get(RecordKeeper &RK, InitPtr Var, InitPtr Idx) {
  return RK.getVarListInit(Var, Idx);
}

std::string VarListInit::getAsString() const {
  return Variable->getAsString() + "[" + Index->getAsString() + "]";
}

InitPtr VarListInit::resolveReferences(Record *Rec) const {
  auto NewVar = Variable->resolveReferences(Rec);
  auto NewIdx = Index->resolveReferences(Rec);
  if (NewVar != Variable || NewIdx != Index) {
    if (NewVar->isListValue() && NewIdx->isIntValue()) {
      auto *LI = static_cast<const ListInit*>(NewVar);
      int64_t Idx = NewIdx->getAsInt();
      if (Idx >= 0 && (size_t)Idx < LI->size())
        return LI->getElement(Idx);
    }
    return this;
  }
  return this;
}

// =========================================================================
// FieldInit
// =========================================================================

FieldInit::FieldInit(RecordKeeper &RK, InitPtr RecInit,
                     const std::string *FieldName)
  : Init(InitKind::Field, RK.TheBitRecTy, RK),
    Rec(RecInit), FieldName(FieldName) {}

InitPtr FieldInit::get(RecordKeeper &RK, InitPtr RecInit,
                       const std::string *FieldName) {
  return RK.getFieldInit(RecInit, FieldName);
}

std::string FieldInit::getAsString() const {
  return Rec->getAsString() + "." + *FieldName;
}

InitPtr FieldInit::resolveReferences(Record *RecPtr) const {
  auto NewRec = Rec->resolveReferences(RecPtr);
  if (NewRec != Rec) {
    if (auto *DI = dynamic_cast<const DefInit*>(NewRec)) {
      auto *Val = DI->getDef()->getValue(*FieldName);
      if (Val) return Val->Value;
    }
    return this;
  }
  return this;
}

// =========================================================================
// ArgumentInit
// =========================================================================

ArgumentInit::ArgumentInit(RecordKeeper &RK, InitPtr Arg,
                           std::string Name, bool IsNamed)
  : Init(InitKind::Argument, Arg ? Arg->getType() : RK.TheBitRecTy, RK),
    Arg(Arg), Name(std::move(Name)), IsNamed(IsNamed) {}

InitPtr ArgumentInit::get(RecordKeeper &RK, InitPtr Arg,
                          std::string Name, bool IsNamed) {
  return RK.getArgumentInit(Arg, std::move(Name), IsNamed);
}

std::string ArgumentInit::getAsString() const {
  if (IsNamed) return Name + "=" + Arg->getAsString();
  return Arg->getAsString();
}

InitPtr ArgumentInit::resolveReferences(Record *Rec) const {
  if (!Arg) return this;
  return Arg->resolveReferences(Rec);
}

// =========================================================================
// UnOpInit
// =========================================================================

UnOpInit::UnOpInit(RecordKeeper &RK, UnOpKind Opc, InitPtr Op,
                   const RecTy *Type)
  : Init(InitKind::UnOp, Type ? Type : Op->getType(), RK),
    Opc(Opc), Operand(Op) {}

InitPtr UnOpInit::get(RecordKeeper &RK, UnOpKind Opc, InitPtr Op,
                      const RecTy *Type) {
  return RK.getUnOpInit(Opc, Op, Type);
}

std::string UnOpInit::getAsString() const {
  static const char *Names[] = {
    "!cast", "!tolower", "!toupper", "!not",
    "!head", "!tail", "!size", "!empty",
    "!getdagop", "!getdagopname",
    "!logtwo", "!repr", "!listflatten", "!initialized"
  };
  return std::string(Names[(int)Opc]) + "(" + Operand->getAsString() + ")";
}

InitPtr UnOpInit::resolveReferences(Record *Rec) const {
  auto NewOp = Operand->resolveReferences(Rec);
  bool Changed = (NewOp != Operand);
  if (NewOp->isConcrete()) {
    auto Folded = InitOps::FoldUnOp(Opc, NewOp, RK);
    if (Folded) return Folded;
  }
  if (Changed)
    return RK.getUnOpInit(Opc, NewOp, Type);
  return this;
}

bool UnOpInit::isConcrete() const {
  return Operand->isConcrete();
}

// =========================================================================
// BinOpInit
// =========================================================================

BinOpInit::BinOpInit(RecordKeeper &RK, BinOpKind Opc, InitPtr LHS,
                     InitPtr RHS, const RecTy *Type)
  : Init(InitKind::BinOp, Type ? Type : RK.TheIntRecTy, RK),
    Opc(Opc), LHS(LHS), RHS(RHS) {}

InitPtr BinOpInit::get(RecordKeeper &RK, BinOpKind Opc, InitPtr LHS,
                       InitPtr RHS, const RecTy *Type) {
  return RK.getBinOpInit(Opc, LHS, RHS, Type);
}

std::string BinOpInit::getAsString() const {
  static const char *Names[] = {
    "!add", "!sub", "!mul", "!div",
    "!and", "!or", "!xor", "!shl", "!sra", "!srl",
    "!listconcat", "!listsplat", "!listremove",
    "!listelem", "!listslice",
    "!strconcat", "!interleave",
    "!con", "!match",
    "!eq", "!ne", "!lt", "!le", "!gt", "!ge",
    "!getdagarg", "!getdagname",
    "!setdagop", "!setdagopname",
    "!range"
  };
  return std::string(Names[(int)Opc]) + "(" +
         LHS->getAsString() + ", " + RHS->getAsString() + ")";
}

InitPtr BinOpInit::resolveReferences(Record *Rec) const {
  auto NewLHS = LHS->resolveReferences(Rec);
  auto NewRHS = RHS->resolveReferences(Rec);
  bool Changed = (NewLHS != LHS) || (NewRHS != RHS);
  if (NewLHS->isConcrete() && NewRHS->isConcrete()) {
    auto Folded = InitOps::FoldBinOp(Opc, NewLHS, NewRHS, RK);
    if (Folded) return Folded;
  }
  if (Changed)
    return RK.getBinOpInit(Opc, NewLHS, NewRHS, Type);
  return this;
}

bool BinOpInit::isConcrete() const {
  return LHS->isConcrete() && RHS->isConcrete();
}

// =========================================================================
// TernOpInit
// =========================================================================

TernOpInit::TernOpInit(RecordKeeper &RK, TernOpKind Opc, InitPtr LHS,
                       InitPtr MHS, InitPtr RHS, const RecTy *Type)
  : Init(InitKind::TernOp, Type ? Type : RK.TheBitRecTy, RK),
    Opc(Opc), LHS(LHS), MHS(MHS), RHS(RHS) {}

InitPtr TernOpInit::get(RecordKeeper &RK, TernOpKind Opc, InitPtr LHS,
                        InitPtr MHS, InitPtr RHS, const RecTy *Type) {
  return RK.getTernOpInit(Opc, LHS, MHS, RHS, Type);
}

std::string TernOpInit::getAsString() const {
  static const char *Names[] = {
    "!if", "!dag", "!subst", "!foreach", "!filter",
    "!substr", "!find",
    "!setdagarg", "!setdagname",
    "!range", "!sort"
  };
  return std::string(Names[(int)Opc]) + "(" +
         LHS->getAsString() + ", " +
         MHS->getAsString() + ", " +
         RHS->getAsString() + ")";
}

InitPtr TernOpInit::resolveReferences(Record *Rec) const {
  auto NewLHS = LHS->resolveReferences(Rec);
  auto NewMHS = MHS->resolveReferences(Rec);
  auto NewRHS = RHS->resolveReferences(Rec);
  bool Changed = (NewLHS != LHS) || (NewMHS != MHS) || (NewRHS != RHS);
  if (NewLHS->isConcrete() && NewMHS->isConcrete() && NewRHS->isConcrete()) {
    auto Folded = InitOps::FoldTernOp(Opc, NewLHS, NewMHS, NewRHS, RK);
    if (Folded) return Folded;
  }
  if (Changed)
    return RK.getTernOpInit(Opc, NewLHS, NewMHS, NewRHS, Type);
  return this;
}

bool TernOpInit::isConcrete() const {
  return LHS->isConcrete() && MHS->isConcrete() && RHS->isConcrete();
}

// =========================================================================
// CondOpInit
// =========================================================================

CondOpInit::CondOpInit(RecordKeeper &RK,
                       std::vector<InitPtr> Conds,
                       std::vector<InitPtr> Vals,
                       const RecTy *Type)
  : Init(InitKind::CondOp, Type ? Type : RK.TheBitRecTy, RK),
    Conditions(std::move(Conds)), Values(std::move(Vals)) {}

InitPtr CondOpInit::get(RecordKeeper &RK,
                        std::vector<InitPtr> Conds,
                        std::vector<InitPtr> Vals,
                        const RecTy *Type) {
  return RK.getCondOpInit(std::move(Conds), std::move(Vals), Type);
}

std::string CondOpInit::getAsString() const {
  std::string Result = "!cond(";
  for (size_t I = 0; I < Conditions.size(); ++I) {
    if (I > 0) Result += ", ";
    Result += Conditions[I]->getAsString() + ": " +
              Values[I]->getAsString();
  }
  Result += ")";
  return Result;
}

InitPtr CondOpInit::resolveReferences(Record *Rec) const {
  bool Changed = false;
  std::vector<InitPtr> NewConds, NewVals;
  for (auto &C : Conditions) {
    auto NewC = C->resolveReferences(Rec);
    NewConds.push_back(NewC);
    if (NewC != C) Changed = true;
  }
  for (auto &V : Values) {
    auto NewV = V->resolveReferences(Rec);
    NewVals.push_back(NewV);
    if (NewV != V) Changed = true;
  }
  if (!Changed) {
    auto Folded = InitOps::FoldCondOp(NewConds, NewVals, RK);
    if (Folded) return Folded;
  }
  if (Changed)
    return RK.getCondOpInit(NewConds, NewVals, Type);
  return this;
}

bool CondOpInit::isConcrete() const {
  for (auto &C : Conditions)
    if (!C->isConcrete()) return false;
  for (auto &V : Values)
    if (!V->isConcrete()) return false;
  return true;
}

// =========================================================================
// FoldOpInit
// =========================================================================

FoldOpInit::FoldOpInit(RecordKeeper &RK, InitPtr Start, InitPtr List,
                       InitPtr A, InitPtr B, InitPtr Expr,
                       const RecTy *Type)
  : Init(InitKind::FoldOp, Type ? Type : Start->getType(), RK),
    Start(Start), List(List), A(A), B(B), Expr(Expr) {}

InitPtr FoldOpInit::get(RecordKeeper &RK, InitPtr Start, InitPtr List,
                        InitPtr A, InitPtr B, InitPtr Expr,
                        const RecTy *Type) {
  return RK.getFoldOpInit(Start, List, A, B, Expr, Type);
}

std::string FoldOpInit::getAsString() const {
  return "!foldl(" + Start->getAsString() + ", " +
         List->getAsString() + ", " +
         A->getAsString() + ", " + B->getAsString() + ", " +
         Expr->getAsString() + ")";
}

InitPtr FoldOpInit::resolveReferences(Record *Rec) const {
  auto NewStart = Start->resolveReferences(Rec);
  auto NewList = List->resolveReferences(Rec);
  bool Changed = (NewStart != Start) || (NewList != List);
  if (NewStart->isConcrete() && NewList->isConcrete()) {
    auto Folded = InitOps::FoldFoldOp(NewStart, NewList, A, B, Expr, RK);
    if (Folded) return Folded;
  }
  if (Changed)
    return RK.getFoldOpInit(NewStart, NewList, A, B, Expr, Type);
  return this;
}

bool FoldOpInit::isConcrete() const {
  return Start->isConcrete() && List->isConcrete() &&
         A->isConcrete() && B->isConcrete() && Expr->isConcrete();
}

// =========================================================================
// IsAOpInit
// =========================================================================

IsAOpInit::IsAOpInit(RecordKeeper &RK, InitPtr Op, const RecTy *Type)
  : Init(InitKind::IsAOp, RK.TheBitRecTy, RK), Operand(Op) {}

InitPtr IsAOpInit::get(RecordKeeper &RK, InitPtr Op, const RecTy *Type) {
  return RK.getIsAOpInit(Op, Type);
}

std::string IsAOpInit::getAsString() const {
  return "!isa<" + Type->getAsString() + ">(" + Operand->getAsString() + ")";
}

InitPtr IsAOpInit::resolveReferences(Record *Rec) const {
  auto NewOp = Operand->resolveReferences(Rec);
  if (NewOp->isConcrete())
    return InitOps::FoldIsAOp(NewOp, Type, RK);
  if (NewOp != Operand)
    return RK.getIsAOpInit(NewOp, Type);
  return this;
}

bool IsAOpInit::isConcrete() const { return Operand->isConcrete(); }

// =========================================================================
// ExistsOpInit
// =========================================================================

ExistsOpInit::ExistsOpInit(RecordKeeper &RK, InitPtr Op,
                           const RecTy *Type)
  : Init(InitKind::ExistsOp, RK.TheBitRecTy, RK), Operand(Op) {}

InitPtr ExistsOpInit::get(RecordKeeper &RK, InitPtr Op,
                          const RecTy *Type) {
  return RK.getExistsOpInit(Op, Type);
}

std::string ExistsOpInit::getAsString() const {
  return "!exists<" + Type->getAsString() + ">(" +
         Operand->getAsString() + ")";
}

InitPtr ExistsOpInit::resolveReferences(Record *Rec) const {
  auto NewOp = Operand->resolveReferences(Rec);
  if (NewOp->isConcrete())
    return InitOps::FoldExistsOp(NewOp, Type, RK);
  if (NewOp != Operand)
    return RK.getExistsOpInit(NewOp, Type);
  return this;
}

bool ExistsOpInit::isConcrete() const { return Operand->isConcrete(); }

// =========================================================================
// InstancesOpInit
// =========================================================================

InstancesOpInit::InstancesOpInit(RecordKeeper &RK, InitPtr Op,
                                 const RecTy *Type)
  : Init(InitKind::InstancesOp, Type ? Type : RK.TheBitRecTy, RK),
    Operand(Op) {}

InitPtr InstancesOpInit::get(RecordKeeper &RK, InitPtr Op,
                             const RecTy *Type) {
  return RK.getInstancesOpInit(Op, Type);
}

std::string InstancesOpInit::getAsString() const {
  return "!instances<" + Type->getAsString() + ">(" +
         Operand->getAsString() + ")";
}

InitPtr InstancesOpInit::resolveReferences(Record *Rec) const {
  auto NewOp = Operand->resolveReferences(Rec);
  if (NewOp->isConcrete())
    return InitOps::FoldInstancesOp(NewOp, Type, RK);
  if (NewOp != Operand)
    return RK.getInstancesOpInit(NewOp, Type);
  return this;
}

bool InstancesOpInit::isConcrete() const { return Operand->isConcrete(); }

// =========================================================================
// InitOps - Folding
// =========================================================================

namespace InitOps {

InitPtr FoldUnOp(UnOpKind Opc, InitPtr Op, RecordKeeper &RK) {
  switch (Opc) {
  case UnOpKind::CAST: return Op;
  case UnOpKind::NOT:
    if (Op->isBitValue()) return BitInit::get(RK, !Op->getAsBit());
    if (Op->isIntValue()) return IntInit::get(RK, ~Op->getAsInt());
    return nullptr;
  case UnOpKind::HEAD:
    if (Op->isListValue()) {
      auto *LI = static_cast<const ListInit*>(Op);
      if (LI->size() > 0) return LI->getElement(0);
    }
    return nullptr;
  case UnOpKind::TAIL:
    if (Op->isListValue()) {
      auto *LI = static_cast<const ListInit*>(Op);
      if (LI->size() > 0) {
        std::vector<InitPtr> Vals;
        for (unsigned I = 1; I < LI->size(); ++I)
          Vals.push_back(LI->getElement(I));
        return ListInit::get(RK, Vals, LI->getElementType());
      }
    }
    return nullptr;
  case UnOpKind::SIZE:
    if (Op->isListValue())
      return IntInit::get(RK, static_cast<const ListInit*>(Op)->size());
    if (Op->isStringValue())
      return IntInit::get(RK, Op->getAsStringValue().size());
    return nullptr;
  case UnOpKind::EMPTY:
    if (Op->isListValue())
      return BitInit::get(RK, static_cast<const ListInit*>(Op)->size() == 0);
    if (Op->isStringValue())
      return BitInit::get(RK, Op->getAsStringValue().empty());
    return nullptr;
  case UnOpKind::TOLOWER:
    if (Op->isStringValue()) {
      std::string S = Op->getAsStringValue();
      std::transform(S.begin(), S.end(), S.begin(), ::tolower);
      return StringInit::get(RK, S);
    }
    return nullptr;
  case UnOpKind::TOUPPER:
    if (Op->isStringValue()) {
      std::string S = Op->getAsStringValue();
      std::transform(S.begin(), S.end(), S.begin(), ::toupper);
      return StringInit::get(RK, S);
    }
    return nullptr;
  case UnOpKind::LOGTWO:
    if (Op->isIntValue()) {
      int64_t V = Op->getAsInt();
      if (V > 0) {
        int64_t R = 0;
        while (V > 1) { V >>= 1; ++R; }
        return IntInit::get(RK, R);
      }
    }
    return nullptr;
  case UnOpKind::REPR:
    return StringInit::get(RK, Op->getAsString());
  default:
    return nullptr;
  }
}

InitPtr FoldBinOp(BinOpKind Opc, InitPtr LHS, InitPtr RHS,
                  RecordKeeper &RK) {
  if (!LHS->isIntValue() || !RHS->isIntValue()) {
    switch (Opc) {
    case BinOpKind::STRCONCAT:
      if (LHS->isStringValue() && RHS->isStringValue())
        return StringInit::get(RK, LHS->getAsStringValue() +
                                    RHS->getAsStringValue());
      return nullptr;
    case BinOpKind::LISTCONCAT:
      if (LHS->isListValue() && RHS->isListValue()) {
        auto *LLI = static_cast<const ListInit*>(LHS);
        auto *RLI = static_cast<const ListInit*>(RHS);
        std::vector<InitPtr> Vals = LLI->Values;
        Vals.insert(Vals.end(), RLI->Values.begin(), RLI->Values.end());
        return ListInit::get(RK, Vals, LLI->getElementType());
      }
      return nullptr;
    case BinOpKind::CONCAT:
      if (LHS->isDagValue() && RHS->isDagValue()) {
        auto *LD = static_cast<const DagInit*>(LHS);
        auto *RD = static_cast<const DagInit*>(RHS);
        auto Args = LD->Args;
        auto Names = LD->ArgNames;
        Args.insert(Args.end(), RD->Args.begin(), RD->Args.end());
        Names.insert(Names.end(), RD->ArgNames.begin(), RD->ArgNames.end());
        return DagInit::get(RK, LD->Operator, Args, Names);
      }
      return nullptr;
    case BinOpKind::MATCH:
      if (LHS->isStringValue() && RHS->isStringValue()) {
        try {
          std::regex Re(RHS->getAsStringValue());
          return BitInit::get(RK, std::regex_search(LHS->getAsStringValue(), Re));
        } catch (...) { return nullptr; }
      }
      return nullptr;
    case BinOpKind::EQ:
      if (LHS->isStringValue() && RHS->isStringValue())
        return BitInit::get(RK, LHS->getAsStringValue() == RHS->getAsStringValue());
      return nullptr;
    case BinOpKind::NE:
      if (LHS->isStringValue() && RHS->isStringValue())
        return BitInit::get(RK, LHS->getAsStringValue() != RHS->getAsStringValue());
      return nullptr;
    default:
      return nullptr;
    }
  }
  switch (Opc) {
  case BinOpKind::ADD: return IntInit::get(RK, LHS->getAsInt() + RHS->getAsInt());
  case BinOpKind::SUB: return IntInit::get(RK, LHS->getAsInt() - RHS->getAsInt());
  case BinOpKind::MUL: return IntInit::get(RK, LHS->getAsInt() * RHS->getAsInt());
  case BinOpKind::DIV: {
    if (RHS->getAsInt() == 0) return nullptr;
    return IntInit::get(RK, LHS->getAsInt() / RHS->getAsInt());
  }
  case BinOpKind::AND: return IntInit::get(RK, LHS->getAsInt() & RHS->getAsInt());
  case BinOpKind::OR:  return IntInit::get(RK, LHS->getAsInt() | RHS->getAsInt());
  case BinOpKind::XOR: return IntInit::get(RK, LHS->getAsInt() ^ RHS->getAsInt());
  case BinOpKind::SHL: return IntInit::get(RK, LHS->getAsInt() << RHS->getAsInt());
  case BinOpKind::SRA: return IntInit::get(RK, LHS->getAsInt() >> RHS->getAsInt());
  case BinOpKind::SRL:
    return IntInit::get(RK, (uint64_t)LHS->getAsInt() >> (uint64_t)RHS->getAsInt());
  case BinOpKind::EQ:  return BitInit::get(RK, LHS->getAsInt() == RHS->getAsInt());
  case BinOpKind::NE:  return BitInit::get(RK, LHS->getAsInt() != RHS->getAsInt());
  case BinOpKind::LT:  return BitInit::get(RK, LHS->getAsInt() < RHS->getAsInt());
  case BinOpKind::LE:  return BitInit::get(RK, LHS->getAsInt() <= RHS->getAsInt());
  case BinOpKind::GT:  return BitInit::get(RK, LHS->getAsInt() > RHS->getAsInt());
  case BinOpKind::GE:  return BitInit::get(RK, LHS->getAsInt() >= RHS->getAsInt());
  default: return nullptr;
  }
}

InitPtr FoldTernOp(TernOpKind Opc, InitPtr LHS, InitPtr MHS,
                   InitPtr RHS, RecordKeeper &RK) {
  switch (Opc) {
  case TernOpKind::IF:
    return LHS->getAsBit() ? MHS : RHS;
  case TernOpKind::DAG:
    if (LHS->isDefValue() && MHS->isListValue() && RHS->isListValue()) {
      auto *ArgsLI = static_cast<const ListInit*>(MHS);
      auto *NamesLI = static_cast<const ListInit*>(RHS);
      std::vector<InitPtr> Args;
      std::vector<std::string> Names;
      for (unsigned I = 0; I < ArgsLI->size(); ++I)
        Args.push_back(ArgsLI->getElement(I));
      for (unsigned I = 0; I < NamesLI->size(); ++I)
        Names.push_back(NamesLI->getElement(I)->isStringValue()
                        ? NamesLI->getElement(I)->getAsStringValue() : "");
      return DagInit::get(RK, LHS, Args, Names);
    }
    return nullptr;
  case TernOpKind::SUBSTR:
    if (LHS->isStringValue() && MHS->isIntValue() && RHS->isIntValue()) {
      std::string S = LHS->getAsStringValue();
      int64_t Start = MHS->getAsInt();
      int64_t Len = RHS->getAsInt();
      if (Start >= 0 && (size_t)Start < S.size())
        return StringInit::get(RK, S.substr(Start, std::min<size_t>(Len, S.size() - Start)));
    }
    return nullptr;
  case TernOpKind::FIND:
    if (LHS->isStringValue() && MHS->isStringValue()) {
      auto pos = LHS->getAsStringValue().find(MHS->getAsStringValue());
      return IntInit::get(RK, pos == std::string::npos ? -1 : (int64_t)pos);
    }
    return nullptr;
  case TernOpKind::FOREACH:
    if (MHS->isListValue()) {
      auto *LI = static_cast<const ListInit*>(MHS);
      std::vector<InitPtr> Results(LI->size(), RHS);
      return ListInit::get(RK, Results, RHS->getType());
    }
    return nullptr;
  default:
    return nullptr;
  }
}

InitPtr FoldCondOp(const std::vector<InitPtr> &Conds,
                   const std::vector<InitPtr> &Vals,
                   RecordKeeper &RK) {
  for (size_t I = 0; I < Conds.size(); ++I) {
    if (Conds[I]->isConcrete()) {
      if (Conds[I]->getAsBit()) return Vals[I];
    } else return nullptr;
  }
  return nullptr;
}

InitPtr FoldFoldOp(InitPtr Start, InitPtr List, InitPtr A,
                   InitPtr B, InitPtr Expr, RecordKeeper &RK) {
  if (!List->isListValue()) return nullptr;
  return Start;
}

InitPtr FoldIsAOp(InitPtr Op, const RecTy *Type, RecordKeeper &RK) {
  return BitInit::get(RK, Op->getType()->typeIsConvertibleTo(const_cast<RecTy*>(Type)));
}

InitPtr FoldExistsOp(InitPtr Op, const RecTy *Type, RecordKeeper &RK) {
  if (Op->isStringValue()) {
    auto *Rec = RK.getDef(Op->getAsStringValue());
    return BitInit::get(RK, Rec != nullptr);
  }
  return BitInit::get(RK, false);
}

InitPtr FoldInstancesOp(InitPtr Op, const RecTy *Type,
                        RecordKeeper &RK) {
  if (Type && Type->isRecord()) {
    auto *RRT = static_cast<const RecordRecTy*>(Type);
    if (!RRT->getClasses().empty()) {
      auto Defs = RK.getAllDerivedDefinitions(RRT->getClasses()[0]);
      std::vector<InitPtr> DefInits;
      for (auto *D : Defs)
        DefInits.push_back(DefInit::get(RK, D));
      return ListInit::get(RK, DefInits, RK.getRecordRecTy(RRT->getClasses()[0]));
    }
  }
  return ListInit::get(RK, {});
}

} // namespace InitOps

} // end namespace tblgen
