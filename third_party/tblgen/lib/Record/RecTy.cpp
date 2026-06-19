#include "tblgen/Record/Record.h"
#include <sstream>

namespace tblgen {

// === RecTy base ===

bool RecTy::typeIsConvertibleTo(const RecTy *RHS) const {
  if (this == RHS) return true;
  // RecordRecTy: check subclass relationship
  if (RHS->isRecord() && isRecord()) {
    auto *ThisR = static_cast<const RecordRecTy *>(this);
    auto *RHSS = static_cast<const RecordRecTy *>(RHS);
    for (auto *RC : ThisR->getClasses()) {
      for (auto *RSC : RHSS->getClasses()) {
        if (RC == RSC || RC->isSubClassOf(RSC))
          return true;
      }
    }
    return false;
  }
  return false;
}

// === BitRecTy ===

BitRecTy *BitRecTy::get(RecordKeeper &RK) {
  return RK.getBitRecTy();
}

bool BitRecTy::typeIsConvertibleTo(const RecTy *RHS) const {
  if (this == RHS) return true;
  // bit can convert to int, bits<n>, string
  if (RHS->isInt() || RHS->isBits() || RHS->isString() ||
      RHS->isBit())
    return true;
  return RecTy::typeIsConvertibleTo(RHS);
}

// === BitsRecTy ===

BitsRecTy *BitsRecTy::get(RecordKeeper &RK, unsigned Sz) {
  return RK.getBitsRecTy(Sz);
}

std::string BitsRecTy::getAsString() const {
  return "bits<" + std::to_string(Size) + ">";
}

bool BitsRecTy::typeIsConvertibleTo(const RecTy *RHS) const {
  if (this == RHS) return true;
  if (RHS->isInt()) return true;
  if (RHS->isBits()) {
    auto *BRHS = static_cast<const BitsRecTy *>(RHS);
    return Size == BRHS->Size;
  }
  return RecTy::typeIsConvertibleTo(RHS);
}

// === IntRecTy ===

IntRecTy *IntRecTy::get(RecordKeeper &RK) {
  return RK.getIntRecTy();
}

bool IntRecTy::typeIsConvertibleTo(const RecTy *RHS) const {
  if (this == RHS) return true;
  if (RHS->isBit()) return true;
  if (RHS->isBits()) return true;
  if (RHS->isString()) return true;
  return RecTy::typeIsConvertibleTo(RHS);
}

// === StringRecTy ===

StringRecTy *StringRecTy::get(RecordKeeper &RK) {
  return RK.getStringRecTy();
}

bool StringRecTy::typeIsConvertibleTo(const RecTy *RHS) const {
  if (this == RHS) return true;
  if (RHS->isString()) return true;
  return RecTy::typeIsConvertibleTo(RHS);
}

// === ListRecTy ===

const ListRecTy *ListRecTy::get(RecordKeeper &RK, const RecTy *EltTy) {
  return RK.getListRecTy(EltTy);
}

std::string ListRecTy::getAsString() const {
  return "list<" + ElementTy->getAsString() + ">";
}

bool ListRecTy::typeIsConvertibleTo(const RecTy *RHS) const {
  if (this == RHS) return true;
  if (RHS->isList()) {
    auto *LRHS = static_cast<const ListRecTy *>(RHS);
    return ElementTy->typeIsConvertibleTo(LRHS->ElementTy);
  }
  return RecTy::typeIsConvertibleTo(RHS);
}

// === DagRecTy ===

DagRecTy *DagRecTy::get(RecordKeeper &RK) {
  return RK.getDagRecTy();
}

bool DagRecTy::typeIsConvertibleTo(const RecTy *RHS) const {
  if (this == RHS) return true;
  return RecTy::typeIsConvertibleTo(RHS);
}

// === RecordRecTy ===

RecordRecTy::RecordRecTy(Record *Class)
  : RecTy(RecTyKind::Record) {
  Classes.push_back(Class);
}

RecordRecTy::RecordRecTy(std::vector<Record *> Cls)
  : RecTy(RecTyKind::Record), Classes(std::move(Cls)) {}

RecordRecTy *RecordRecTy::get(RecordKeeper &RK, Record *Class) {
  return RK.getRecordRecTy(Class);
}

RecordRecTy *RecordRecTy::get(RecordKeeper &RK,
                              std::vector<Record *> Classes) {
  return RK.getRecordRecTy(Classes);
}

std::string RecordRecTy::getAsString() const {
  if (Classes.empty()) return "<unset>";
  std::string Result = Classes[0]->getName();
  for (size_t I = 1; I < Classes.size(); ++I) {
    Result += "," + Classes[I]->getName();
  }
  return Result;
}

bool RecordRecTy::typeIsConvertibleTo(const RecTy *RHS) const {
  if (this == RHS) return true;
  if (!RHS->isRecord()) return false;
  auto *RHSS = static_cast<const RecordRecTy *>(RHS);
  for (auto *C : Classes) {
    bool Found = false;
    for (auto *RC : RHSS->Classes) {
      if (C == RC || C->isSubClassOf(RC)) {
        Found = true;
        break;
      }
    }
    if (!Found) return false;
  }
  return true;
}

void RecordRecTy::addClass(Record *C) {
  Classes.push_back(C);
}

} // end namespace tblgen
