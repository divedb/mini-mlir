#pragma once

#include "tblgen/Record/Record.h"
#include <string>

namespace tblgen {

/// Generate MLIR op class declarations (the .h content).
void EmitMLIRDialectDecls(const RecordKeeper &Records, std::string &OS);

/// Generate MLIR op class definitions (the .cpp content).
void EmitMLIRDialectDefs(const RecordKeeper &Records, std::string &OS);

/// Generate MLIR dialect declarations (the .h content for dialect + ops).
void EmitMLIRDialectAndOpDecls(const RecordKeeper &Records, std::string &OS);

/// Generate MLIR dialect definitions (the .cpp content for dialect + ops).
void EmitMLIRDialectAndOpDefs(const RecordKeeper &Records, std::string &OS);

} // end namespace tblgen
