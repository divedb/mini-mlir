#include "tblgen/Support/Error.h"
#include <iostream>
#include <cstdlib>

namespace tblgen {

SourceMgr *CurrentSrcMgr = nullptr;

static void PrintMessage(SMLoc Loc, const std::string &Msg,
                         const std::string &Prefix) {
  if (!CurrentSrcMgr) {
    std::cerr << Prefix << ": " << Msg << std::endl;
    return;
  }
  CurrentSrcMgr->PrintMessage(Loc, Msg, Prefix);
}

void PrintError(SMLoc Loc, const std::string &Msg) {
  PrintMessage(Loc, Msg, "error");
}

void PrintWarning(SMLoc Loc, const std::string &Msg) {
  PrintMessage(Loc, Msg, "warning");
}

void PrintNote(SMLoc Loc, const std::string &Msg) {
  PrintMessage(Loc, Msg, "note");
}

void PrintFatalError(SMLoc Loc, const std::string &Msg) {
  PrintMessage(Loc, Msg, "error");
  std::exit(1);
}

void PrintError(const std::string &Msg) {
  std::cerr << "error: " << Msg << std::endl;
}

void PrintWarning(const std::string &Msg) {
  std::cerr << "warning: " << Msg << std::endl;
}

void PrintFatalNote(SMLoc Loc, const std::string &Msg) {
  PrintMessage(Loc, Msg, "fatal");
  std::exit(1);
}

void PrintFatalNote(const std::string &Msg) {
  std::cerr << "fatal: " << Msg << std::endl;
  std::exit(1);
}

} // end namespace tblgen
