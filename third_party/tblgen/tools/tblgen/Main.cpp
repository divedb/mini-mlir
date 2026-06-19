#include "tblgen/Support/SMLoc.h"
#include "tblgen/Support/Error.h"
#include "tblgen/Parser/Parser.h"
#include "tblgen/TableGen/TableGenBackend.h"
#include "backends/PrintRecords.h"
#include "backends/MLIRDialectGen.h"

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstring>

using namespace tblgen;

static void printUsage(const char *ProgName) {
  std::cerr << "Usage: " << ProgName
            << " [options] <input-file>" << std::endl;
  std::cerr << "Options:" << std::endl;
  std::cerr << "  --print-records          Print all records (default)" << std::endl;
  std::cerr << "  --detailed-records       Print detailed records" << std::endl;
  std::cerr << "  --dump-json              Emit JSON" << std::endl;
  std::cerr << "  --gen-mlir-op-decls      Generate MLIR op declarations" << std::endl;
  std::cerr << "  --gen-mlir-op-defs       Generate MLIR op definitions" << std::endl;
  std::cerr << "  --gen-mlir-dialect       Generate MLIR dialect + op declarations" << std::endl;
  std::cerr << "  --gen-mlir-dialect-defs  Generate MLIR dialect + op definitions" << std::endl;
  std::cerr << "  --help                   Print this help" << std::endl;
  TableGen::Emitter::PrintAvailableBackends();
}

static void registerBackends() {
  static bool Registered = false;
  if (Registered) return;
  Registered = true;

  // Register print-records backend
  TableGen::Emitter::Register(
    std::make_unique<TableGen::Emitter>(
      "print-records",
      "Print all records to stdout",
      EmitPrintRecords
    )
  );

  // Register detailed-records backend
  TableGen::Emitter::Register(
    std::make_unique<TableGen::Emitter>(
      "detailed-records",
      "Print detailed records",
      [](const RecordKeeper &RK, std::string &OS) {
        EmitPrintRecords(RK, OS);
      }
    )
  );

  // --- MLIR backends ---

  // Generate MLIR op declarations (header)
  TableGen::Emitter::Register(
    std::make_unique<TableGen::Emitter>(
      "gen-mlir-op-decls",
      "Generate MLIR op class declarations",
      EmitMLIRDialectDecls
    )
  );

  // Generate MLIR op definitions (source)
  TableGen::Emitter::Register(
    std::make_unique<TableGen::Emitter>(
      "gen-mlir-op-defs",
      "Generate MLIR op class definitions",
      EmitMLIRDialectDefs
    )
  );

  // Generate MLIR dialect + op declarations (combined header)
  TableGen::Emitter::Register(
    std::make_unique<TableGen::Emitter>(
      "gen-mlir-dialect",
      "Generate MLIR dialect and op declarations",
      EmitMLIRDialectAndOpDecls
    )
  );

  // Generate MLIR dialect + op definitions (combined source)
  TableGen::Emitter::Register(
    std::make_unique<TableGen::Emitter>(
      "gen-mlir-dialect-defs",
      "Generate MLIR dialect and op definitions",
      EmitMLIRDialectAndOpDefs
    )
  );
}

int main(int argc, char **argv) {
  registerBackends();

  if (argc < 2) {
    printUsage(argv[0]);
    return 1;
  }

  std::string InputFile;
  std::string BackendName = "print-records";
  bool Help = false;

  for (int I = 1; I < argc; ++I) {
    std::string Arg = argv[I];
    if (Arg == "--help" || Arg == "-h") {
      Help = true;
    } else if (Arg == "--print-records") {
      BackendName = "print-records";
    } else if (Arg == "--detailed-records") {
      BackendName = "detailed-records";
    } else if (Arg == "--dump-json") {
      BackendName = "dump-json";
    } else if (Arg.substr(0, 2) == "--") {
      // Custom backend
      BackendName = Arg.substr(2);
    } else if (Arg[0] != '-') {
      InputFile = Arg;
    }
  }

  if (Help || InputFile.empty()) {
    printUsage(argv[0]);
    return Help ? 0 : 1;
  }

  // Read input file
  std::ifstream File(InputFile);
  if (!File) {
    std::cerr << "error: cannot open '" << InputFile << "'" << std::endl;
    return 1;
  }
  std::stringstream Buf;
  Buf << File.rdbuf();
  std::string Content = Buf.str();

  // Set up source manager
  SourceMgr SM;
  int BufID = SM.AddNewSourceBuffer(InputFile, Content);
  CurrentSrcMgr = &SM;

  // Parse
  Parser P(SM, BufID);
  if (!P.ParseFile()) {
    std::cerr << "error: parse failed with "
              << P.NumErrors << " errors" << std::endl;
    return 1;
  }

  // Find and run backend
  auto *Backend = TableGen::Emitter::getEmitter(BackendName);
  if (!Backend) {
    std::cerr << "error: unknown backend '" << BackendName << "'" << std::endl;
    TableGen::Emitter::PrintAvailableBackends();
    return 1;
  }

  std::string Output;
  Backend->Fn(P.Records, Output);
  std::cout << Output;

  return 0;
}
