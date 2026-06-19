#include "tblgen/Record/Record.h"
#include "tblgen/Support/Error.h"
#include <iostream>
#include <cassert>

namespace tblgen {

// =========================================================================
// RecordKeeper
// =========================================================================

RecordKeeper::RecordKeeper() {
  // Eagerly initialize singleton types
  TheBitRecTy = new BitRecTy();
  TheIntRecTy = new IntRecTy();
  TheStringRecTy = new StringRecTy();
  TheDagRecTy = new DagRecTy();
}

// =========================================================================
// Record
// =========================================================================

Record::Record(RecordKeeper &RK, std::string Name, RecordKind Kind,
               SMLoc Loc, unsigned ID)
  : RK(RK), Name(std::move(Name)), Kind(Kind), Loc(Loc), ID(ID) {
  if (this->Name.empty() && Kind == RecordKind::Def) {
    // Anonymous record
    this->Kind = RecordKind::AnonymousDef;
  }
}

void Record::addValue(RecordVal RV) {
  // Check if already exists and override
  for (auto &V : Values) {
    if (V.Name == RV.Name) {
      V.Value = RV.Value;
      V.Type = RV.Type;
      return;
    }
  }
  Values.push_back(std::move(RV));
}

bool Record::hasValue(const std::string &Name) const {
  for (auto &V : Values) {
    if (V.Name == Name) return true;
  }
  return false;
}

RecordVal *Record::getValue(const std::string &Name) {
  for (auto &V : Values) {
    if (V.Name == Name) return &V;
  }
  return nullptr;
}

const RecordVal *Record::getValue(const std::string &Name) const {
  for (auto &V : Values) {
    if (V.Name == Name) return &V;
  }
  return nullptr;
}

InitPtr Record::getValueInit(const std::string &Name) const {
  auto *Val = getValue(Name);
  if (!Val) return nullptr;
  return Val->Value;
}

void Record::setValue(const std::string &Name, InitPtr Value) {
  for (auto &V : Values) {
    if (V.Name == Name) {
      V.Value = Value;
      return;
    }
  }
  // Add new value with unknown type
  Values.push_back(
    RecordVal(Name, Value->getType(), Value));
}

void Record::setValue(const std::string &Name, InitPtr Value,
                      SMLoc Loc) {
  for (auto &V : Values) {
    if (V.Name == Name) {
      V.Value = Value;
      V.Loc = Loc;
      return;
    }
  }
  Values.push_back(
    RecordVal(Name, Value->getType(), Value));
  Values.back().Loc = Loc;
}

void Record::addSuperClass(Record *Super) {
  for (auto *SC : AllSuperClasses) {
    if (SC == Super) return; // Already present
  }
  DirectSuperClasses.push_back(Super);
  AllSuperClasses.push_back(Super);
  // Add indirect superclasses
  for (auto *SC : Super->AllSuperClasses) {
    bool Found = false;
    for (auto *ASC : AllSuperClasses) {
      if (ASC == SC) { Found = true; break; }
    }
    if (!Found) AllSuperClasses.push_back(SC);
  }
}

bool Record::isSubClassOf(const Record *Super) const {
  for (auto *SC : AllSuperClasses) {
    if (SC == Super) return true;
  }
  return false;
}

std::string Record::getQualifiedName() const {
  return Name;
}

std::string Record::getValueAsString(const std::string &Field) const {
  auto *Val = getValue(Field);
  if (!Val) return "";
  if (Val->Value->isStringValue())
    return Val->Value->getAsStringValue();
  return Val->Value->getAsString();
}

int Record::getValueAsInt(const std::string &Field) const {
  auto *Val = getValue(Field);
  if (!Val) return 0;
  return (int)Val->Value->getAsInt();
}

bool Record::getValueAsBit(const std::string &Field) const {
  auto *Val = getValue(Field);
  if (!Val) return false;
  return Val->Value->getAsBit();
}

Record *Record::getValueAsDef(const std::string &Field) const {
  auto *Val = getValue(Field);
  if (!Val) return nullptr;
  if (auto *DI = dynamic_cast<const DefInit *>(Val->Value))
    return DI->getDef();
  return nullptr;
}

std::vector<Record *>
Record::getValueAsListOfDefs(const std::string &Field) const {
  auto *Val = getValue(Field);
  std::vector<Record *> Result;
  if (!Val) return Result;
  if (auto *LI = dynamic_cast<const ListInit *>(Val->Value)) {
    for (unsigned I = 0; I < LI->size(); ++I) {
      auto *EI = LI->getElement(I);
      if (auto *DI = dynamic_cast<const DefInit *>(EI))
        Result.push_back(DI->getDef());
    }
  }
  return Result;
}

std::vector<int64_t>
Record::getValueAsListOfInts(const std::string &Field) const {
  auto *Val = getValue(Field);
  std::vector<int64_t> Result;
  if (!Val) return Result;
  if (auto *LI = dynamic_cast<const ListInit *>(Val->Value)) {
    for (unsigned I = 0; I < LI->size(); ++I) {
      Result.push_back(LI->getElement(I)->getAsInt());
    }
  }
  return Result;
}

std::vector<std::string>
Record::getValueAsListOfStrings(const std::string &Field) const {
  auto *Val = getValue(Field);
  std::vector<std::string> Result;
  if (!Val) return Result;
  if (auto *LI = dynamic_cast<const ListInit *>(Val->Value)) {
    for (unsigned I = 0; I < LI->size(); ++I) {
      Result.push_back(LI->getElement(I)->getAsStringValue());
    }
  }
  return Result;
}

void Record::resolveReferences() {
  for (auto &V : Values) {
    resolveInitializerIfPossible(V);
  }
}

void Record::resolveInitializerIfPossible(RecordVal &RV) {
  if (RV.Value->isConcrete()) return;
  auto NewVal = RV.Value->resolveReferences(this);
  if (NewVal != RV.Value) {
    RV.Value = NewVal;
  }
}

InitPtr Record::getDefInit() {
  return RK.getDefInit(this);
}

void Record::dump() const {
  std::cout << (isClass() ? "class " : "def ") << Name;
  if (!DirectSuperClasses.empty()) {
    std::cout << " : ";
    for (size_t I = 0; I < DirectSuperClasses.size(); ++I) {
      if (I > 0) std::cout << ", ";
      std::cout << DirectSuperClasses[I]->getName();
    }
  }
  std::cout << " {" << std::endl;
  for (auto &V : Values) {
    std::cout << "  " << V.Type->getAsString()
              << " " << V.Name << " = "
              << V.Value->getAsString() << ";" << std::endl;
  }
  std::cout << "}" << std::endl;
}

// =========================================================================
// MultiClass
// =========================================================================

MultiClass::MultiClass(RecordKeeper &RK, std::string Name, SMLoc Loc,
                       std::vector<InitPtr> TemplateArgs, unsigned ID)
  : RK(RK), Name(std::move(Name)), Loc(Loc),
    TemplateArgs(std::move(TemplateArgs)), ID(ID) {}

// =========================================================================
// RecordKeeper
// =========================================================================

RecordKeeper::~RecordKeeper() {
  delete TheBitRecTy;
  delete TheIntRecTy;
  delete TheStringRecTy;
  delete TheDagRecTy;
  for (auto &[_, Ptr] : BitsRecTys) delete Ptr;
  for (auto &[_, Ptr] : ListRecTys) delete Ptr;
  for (auto &[_, Ptr] : RecordRecTys) delete Ptr;
}

Record *RecordKeeper::getDef(const std::string &Name) const {
  auto It = Records.find(Name);
  if (It != Records.end()) return It->second.get();
  return nullptr;
}

Record *RecordKeeper::getClass(const std::string &Name) const {
  auto It = Classes.find(Name);
  if (It != Classes.end()) return It->second.get();
  return nullptr;
}

MultiClass *RecordKeeper::getMultiClass(const std::string &Name) const {
  auto It = MultiClasses.find(Name);
  if (It != MultiClasses.end()) return It->second.get();
  return nullptr;
}

bool RecordKeeper::addDef(std::unique_ptr<Record> Rec) {
  std::string Name = Rec->getName();
  if (Records.find(Name) != Records.end()) {
    PrintError("Record '" + Name + "' multiply defined");
    return false;
  }
  Records[Name] = std::move(Rec);
  return true;
}

bool RecordKeeper::addClass(std::unique_ptr<Record> Rec) {
  std::string Name = Rec->getName();
  if (Classes.find(Name) != Classes.end()) {
    // In LLVM, a class can be forward-declared then redefined
    // For now, allow redefinition by replacing
    Classes[Name] = std::move(Rec);
    return true;
  }
  Classes[Name] = std::move(Rec);
  return true;
}

bool RecordKeeper::addMultiClass(std::unique_ptr<MultiClass> MC) {
  std::string Name = MC->Name;
  if (MultiClasses.find(Name) != MultiClasses.end()) {
    PrintError("MultiClass '" + Name + "' multiply defined");
    return false;
  }
  MultiClasses[Name] = std::move(MC);
  return true;
}

std::vector<Record *>
RecordKeeper::getAllDerivedDefinitions(
    const std::string &ClassName) const {
  auto *ClassRec = getClass(ClassName);
  if (!ClassRec) return {};
  return getAllDerivedDefinitions(ClassRec);
}

std::vector<Record *>
RecordKeeper::getAllDerivedDefinitions(
    Record *ClassRec) const {
  std::vector<Record *> Result;
  for (auto &[Name, Rec] : Records) {
    if (Rec->isSubClassOf(ClassRec) || Rec.get() == ClassRec)
      Result.push_back(Rec.get());
  }
  return Result;
}

unsigned RecordKeeper::getNewAnonName() {
  return ++AnonCounter;
}

// Type factory methods

BitRecTy *RecordKeeper::getBitRecTy() {
  return TheBitRecTy;
}

IntRecTy *RecordKeeper::getIntRecTy() {
  return TheIntRecTy;
}

StringRecTy *RecordKeeper::getStringRecTy() {
  return TheStringRecTy;
}

DagRecTy *RecordKeeper::getDagRecTy() {
  return TheDagRecTy;
    TheDagRecTy = new DagRecTy();
  return TheDagRecTy;
}

BitsRecTy *RecordKeeper::getBitsRecTy(unsigned Sz) {
  auto It = BitsRecTys.find(Sz);
  if (It != BitsRecTys.end()) return It->second;
  auto *T = new BitsRecTy(Sz);
  BitsRecTys[Sz] = T;
  return T;
}

const ListRecTy *RecordKeeper::getListRecTy(const RecTy *EltTy) {
  auto It = ListRecTys.find(EltTy);
  if (It != ListRecTys.end()) return It->second;
  auto *T = new ListRecTy(EltTy);
  ListRecTys[EltTy] = T;
  return T;
}

RecordRecTy *RecordKeeper::getRecordRecTy(Record *Class) {
  std::string Key = Class ? Class->getName() : "";
  auto It = RecordRecTys.find(Key);
  if (It != RecordRecTys.end()) return It->second;
  auto *T = new RecordRecTy(Class);
  RecordRecTys[Key] = T;
  return T;
}

RecordRecTy *RecordKeeper::getRecordRecTy(
    const std::vector<Record *> &Classes) {
  // Build a key from all class names
  std::string Key;
  for (auto *C : Classes) {
    if (!Key.empty()) Key += ",";
    Key += C->getName();
  }
  auto It = RecordRecTys.find(Key);
  if (It != RecordRecTys.end()) return It->second;
  auto *T = new RecordRecTy(Classes);
  RecordRecTys[Key] = T;
  return T;
}

// Init factory methods

InitPtr RecordKeeper::getUnsetInit() {
  if (!TheUnsetInit) {
    auto *I = new UnsetInit(*this);
    TheUnsetInit = I;
    InitPool.push_back(std::unique_ptr<Init>(I));
  }
  return TheUnsetInit;
}

InitPtr RecordKeeper::getBitInit(bool V) {
  if (V) {
    if (!TrueBitInit) {
      auto *I = new BitInit(*this, true);
      TrueBitInit = I;
      InitPool.push_back(std::unique_ptr<Init>(I));
    }
    return TrueBitInit;
  } else {
    if (!FalseBitInit) {
      auto *I = new BitInit(*this, false);
      FalseBitInit = I;
      InitPool.push_back(std::unique_ptr<Init>(I));
    }
    return FalseBitInit;
  }
}

InitPtr RecordKeeper::getIntInit(int64_t V) {
  auto *I = new IntInit(*this, V);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getStringInit(std::string V, bool IsCode) {
  auto *I = new StringInit(*this, std::move(V), IsCode);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getAnonymousNameInit(unsigned V) {
  auto *I = new AnonymousNameInit(*this, V);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getBitsInit(std::vector<InitPtr> BitsVals) {
  auto *I = new BitsInit(*this, std::move(BitsVals));
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getListInit(std::vector<InitPtr> Values,
                                  const RecTy *EltTy) {
  auto *I = new ListInit(*this, std::move(Values), EltTy);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getDagInit(InitPtr Op, std::vector<InitPtr> Args,
                                 std::vector<std::string> ArgNames) {
  auto *I = new DagInit(*this, Op, std::move(Args), std::move(ArgNames));
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getDefInit(Record *D) {
  auto *I = new DefInit(*this, D);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getVarDefInit(Record *Class,
                                    std::vector<InitPtr> Args) {
  auto *I = new VarDefInit(*this, Class, std::move(Args));
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getVarInit(std::string VarName,
                                 const RecTy *Type) {
  auto *I = new VarInit(*this, std::move(VarName), Type);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getVarBitInit(InitPtr Var, unsigned Bit) {
  auto *I = new VarBitInit(*this, Var, Bit);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getVarListInit(InitPtr Var, InitPtr Idx) {
  auto *I = new VarListInit(*this, Var, Idx);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getFieldInit(InitPtr Rec,
                                   const std::string *FieldName) {
  auto *I = new FieldInit(*this, Rec, FieldName);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getArgumentInit(InitPtr Arg, std::string Name,
                                      bool IsNamed) {
  auto *I = new ArgumentInit(*this, Arg, std::move(Name), IsNamed);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getUnOpInit(UnOpKind Opc, InitPtr Op,
                                  const RecTy *Type) {
  auto *I = new UnOpInit(*this, Opc, Op, Type);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getBinOpInit(BinOpKind Opc, InitPtr LHS,
                                   InitPtr RHS, const RecTy *Type) {
  auto *I = new BinOpInit(*this, Opc, LHS, RHS, Type);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getTernOpInit(TernOpKind Opc, InitPtr LHS,
                                    InitPtr MHS, InitPtr RHS,
                                    const RecTy *Type) {
  auto *I = new TernOpInit(*this, Opc, LHS, MHS, RHS, Type);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getCondOpInit(std::vector<InitPtr> Conds,
                                    std::vector<InitPtr> Vals,
                                    const RecTy *Type) {
  auto *I = new CondOpInit(*this, std::move(Conds), std::move(Vals), Type);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getFoldOpInit(InitPtr Start, InitPtr List,
                                    InitPtr A, InitPtr B, InitPtr Expr,
                                    const RecTy *Type) {
  auto *I = new FoldOpInit(*this, Start, List, A, B, Expr, Type);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getIsAOpInit(InitPtr Op, const RecTy *Type) {
  auto *I = new IsAOpInit(*this, Op, Type);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getExistsOpInit(InitPtr Op, const RecTy *Type) {
  auto *I = new ExistsOpInit(*this, Op, Type);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

InitPtr RecordKeeper::getInstancesOpInit(InitPtr Op, const RecTy *Type) {
  auto *I = new InstancesOpInit(*this, Op, Type);
  InitPool.push_back(std::unique_ptr<Init>(I));
  return I;
}

} // end namespace tblgen
