#pragma once

#include "tblgen/Support/SMLoc.h"
#include <string>

namespace tblgen {

extern SourceMgr *CurrentSrcMgr;

void PrintError(SMLoc Loc, const std::string &Msg);
void PrintWarning(SMLoc Loc, const std::string &Msg);
void PrintNote(SMLoc Loc, const std::string &Msg);
void PrintFatalError(SMLoc Loc, const std::string &Msg);

void PrintError(const std::string &Msg);
void PrintWarning(const std::string &Msg);

[[noreturn]] void PrintFatalNote(SMLoc Loc, const std::string &Msg);
[[noreturn]] void PrintFatalNote(const std::string &Msg);

} // end namespace tblgen
