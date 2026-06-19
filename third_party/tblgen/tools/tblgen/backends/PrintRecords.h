#pragma once

#include "tblgen/Record/Record.h"
#include <string>

namespace tblgen {

void EmitPrintRecords(const RecordKeeper &Records, std::string &OS);

} // end namespace tblgen
