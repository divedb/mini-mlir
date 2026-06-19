#pragma once

#include "tblgen/Record/Record.h"
#include <functional>
#include <string>
#include <vector>

namespace tblgen {

namespace TableGen {

using BackendFn = std::function<void(const RecordKeeper &, std::string &)>;

struct Emitter {
  std::string Name;
  std::string Description;
  BackendFn Fn;

  Emitter(std::string Name, std::string Description, BackendFn Fn)
    : Name(std::move(Name)), Description(std::move(Description)),
      Fn(std::move(Fn)) {}

  static void Register(std::unique_ptr<Emitter> E);
  static Emitter *getEmitter(const std::string &Name);
  static void PrintAvailableBackends();
};

void emitSourceFileHeader(const std::string &Desc, std::string &OS);

} // end namespace TableGen

} // end namespace tblgen
