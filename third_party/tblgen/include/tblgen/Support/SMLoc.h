#pragma once

#include <string>
#include <memory>
#include <vector>

namespace tblgen {

struct SMLoc {
  const char *Ptr = nullptr;

  SMLoc() = default;
  SMLoc(const char *Ptr) : Ptr(Ptr) {}

  static SMLoc getFromPointer(const char *Ptr) { return SMLoc(Ptr); }

  const char *getPointer() const { return Ptr; }
  bool isValid() const { return Ptr != nullptr; }
  bool operator==(const SMLoc &RHS) const { return Ptr == RHS.Ptr; }
  bool operator!=(const SMLoc &RHS) const { return Ptr != RHS.Ptr; }
  bool operator<(const SMLoc &RHS) const { return Ptr < RHS.Ptr; }
};

struct SMRange {
  SMLoc Start, End;
  SMRange() = default;
  SMRange(SMLoc S, SMLoc E) : Start(S), End(E) {}
};

struct SourceMgr {
  struct Buffer {
    std::string Filename;
    std::string Content;
  };

  std::vector<std::unique_ptr<Buffer>> Buffers;

  int AddNewSourceBuffer(std::string Filename, std::string Content);
  unsigned FindLineNumber(SMLoc Loc) const;
  std::string GetLine(SMLoc Loc) const;
  SMLoc FindLocForLineCol(unsigned Line, unsigned Col) const;
  void PrintMessage(SMLoc Loc, const std::string &Msg,
                    const std::string &Type) const;
  std::string GetFilename(SMLoc Loc) const;
};

} // end namespace tblgen
