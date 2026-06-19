#include "PrintRecords.h"

namespace tblgen {

static bool isBitsType(const RecTy *Ty) {
  return Ty && Ty->isBits();
}

static bool isIntType(const RecTy *Ty) {
  return Ty && Ty->isInt();
}

static bool isTemplateArg(Record *Rec, const std::string &Name) {
  for (auto &TA : Rec->TemplateArgs) {
    if (auto *TVI = dynamic_cast<const VarInit *>(TA)) {
      if (TVI->getName() == Name) return true;
    }
  }
  return false;
}

static std::string fmtVarName(Record *ClassForTmplArg, const std::string &Name) {
  if (ClassForTmplArg && isTemplateArg(ClassForTmplArg, Name))
    return ClassForTmplArg->getName() + ":" + Name;
  return Name;
}

static std::string formatValue(InitPtr Value, const RecTy *Ty,
                               Record *Rec, Record *ClassForTmplArg) {
  if (Value->isUnset()) {
    if (isBitsType(Ty)) {
      auto *BitsTy = static_cast<const BitsRecTy *>(Ty);
      std::string Result = "{ ";
      for (unsigned I = 0; I < BitsTy->getSize(); ++I) {
        if (I > 0) Result += ", ";
        Result += "?";
      }
      Result += " }";
      return Result;
    }
    return "?";
  }

  if (auto *VI = dynamic_cast<const VarInit *>(Value)) {
    if (isBitsType(Ty)) {
      auto *BitsTy = static_cast<const BitsRecTy *>(Ty);
      std::string Result = "{ ";
      for (unsigned I = 0; I < BitsTy->getSize(); ++I) {
        if (I > 0) Result += ", ";
        unsigned BitIdx = BitsTy->getSize() - 1 - I;
        Result += fmtVarName(ClassForTmplArg, VI->getName()) + "{" + std::to_string(BitIdx) + "}";
      }
      Result += " }";
      return Result;
    }
    return fmtVarName(ClassForTmplArg, VI->getName());
  }

  if (auto *II = dynamic_cast<const IntInit *>(Value)) {
    if (isBitsType(Ty)) {
      auto *BitsTy = static_cast<const BitsRecTy *>(Ty);
      std::string Result = "{ ";
      for (unsigned I = 0; I < BitsTy->getSize(); ++I) {
        if (I > 0) Result += ", ";
        unsigned BitIdx = BitsTy->getSize() - 1 - I;
        bool BitVal = (II->Value >> BitIdx) & 1;
        Result += BitVal ? "1" : "0";
      }
      Result += " }";
      return Result;
    }
    if (isIntType(Ty)) {
      return std::to_string(II->Value);
    }
    return Value->getAsString();
  }

  if (dynamic_cast<const BitsInit *>(Value)) {
    return Value->getAsString();
  }

  return Value->getAsString();
}

void EmitPrintRecords(const RecordKeeper &Records, std::string &OS) {
  OS += "------------- Classes -----------------\n";
  for (auto &[Name, Rec] : Records.Classes) {
    OS += "class " + Rec->getQualifiedName();

    bool HasTemplateArgs = false;
    for (auto &TA : Rec->TemplateArgs) {
      if (auto *VI = dynamic_cast<const VarInit *>(TA)) {
        if (Rec->hasValue(VI->getName())) {
          HasTemplateArgs = true;
          break;
        }
      }
    }

    if (HasTemplateArgs) {
      OS += "<";
      bool First = true;
      for (auto &TA : Rec->TemplateArgs) {
        if (auto *VI = dynamic_cast<const VarInit *>(TA)) {
          auto *Val = Rec->getValue(VI->getName());
          if (!Val) continue;
          if (!First) OS += ", ";
          First = false;
          OS += Val->Type->getAsString() + " ";
          OS += Rec->getName() + ":" + Val->Name + " = ";
          OS += formatValue(Val->Value, Val->Type, Rec.get(), Rec.get());
        }
      }
      OS += ">";
    }

    OS += " {\n";

    for (auto &V : Rec->Values) {
      if (V.IsTemplateArg) continue;
      OS += "  " + V.Type->getAsString()
            + " " + V.Name + " = "
            + formatValue(V.Value, V.Type, Rec.get(), Rec.get())
            + ";\n";
    }

    OS += "}\n";
  }

  OS += "\n------------- Defs -----------------\n";
  for (auto &[Name, Rec] : Records.Records) {
    if (Rec->isAnonymous()) continue;

    OS += "def " + Rec->getName() + " {";
    if (!Rec->DirectSuperClasses.empty()) {
      OS += "\t// " + Rec->DirectSuperClasses[0]->getName();
    }
    OS += "\n";

    for (auto &V : Rec->Values) {
      if (V.IsTemplateArg) continue;
      OS += "  " + V.Type->getAsString()
            + " " + V.Name + " = "
            + formatValue(V.Value, V.Type, Rec.get(), Rec.get())
            + ";\n";
    }

    OS += "}\n";
  }
}

} // end namespace tblgen
