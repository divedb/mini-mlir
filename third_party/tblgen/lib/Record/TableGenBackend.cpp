#include "tblgen/TableGen/TableGenBackend.h"
#include <iostream>
#include <map>

namespace tblgen {

namespace TableGen {

static std::map<std::string, std::unique_ptr<Emitter>> &getEmitters() {
  static std::map<std::string, std::unique_ptr<Emitter>> Emitters;
  return Emitters;
}

void Emitter::Register(std::unique_ptr<Emitter> E) {
  std::string Name = E->Name;
  getEmitters()[Name] = std::move(E);
}

Emitter *Emitter::getEmitter(const std::string &Name) {
  auto It = getEmitters().find(Name);
  if (It != getEmitters().end())
    return It->second.get();
  return nullptr;
}

void Emitter::PrintAvailableBackends() {
  std::cerr << "Available backends:" << std::endl;
  for (auto &[Name, Emitter] : getEmitters()) {
    std::cerr << "  --" << Name << "  "
              << Emitter->Description << std::endl;
  }
}

void emitSourceFileHeader(const std::string &Desc, std::string &OS) {
  OS += "//===- TableGen'erated file ----------------------------------------//\n";
  OS += "// " + Desc + "\n";
  OS += "//===----------------------------------------------------------------------//\n";
}

} // end namespace TableGen

} // end namespace tblgen
