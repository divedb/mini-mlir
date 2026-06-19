#include "tblgen/Support/SMLoc.h"
#include <fstream>
#include <sstream>
#include <iostream>

namespace tblgen {

int SourceMgr::AddNewSourceBuffer(std::string Filename,
                                  std::string Content) {
  auto Buf = std::make_unique<Buffer>();
  Buf->Filename = std::move(Filename);
  Buf->Content = std::move(Content);
  int Id = Buffers.size();
  Buffers.push_back(std::move(Buf));
  return Id;
}

unsigned SourceMgr::FindLineNumber(SMLoc Loc) const {
  if (!Loc.isValid()) return 0;
  const char *Ptr = Loc.getPointer();
  unsigned LineNo = 1;

  for (const auto &Buf : Buffers) {
    const char *BufStart = Buf->Content.data();
    const char *BufEnd = BufStart + Buf->Content.size();
    if (Ptr >= BufStart && Ptr <= BufEnd) {
      for (const char *P = BufStart; P < Ptr; ++P) {
        if (*P == '\n') ++LineNo;
      }
      return LineNo;
    }
    // Count lines in this buffer
    for (const char *P = BufStart; P < BufEnd; ++P) {
      if (*P == '\n') ++LineNo;
    }
  }
  return 0;
}

std::string SourceMgr::GetLine(SMLoc Loc) const {
  if (!Loc.isValid()) return "";
  const char *Ptr = Loc.getPointer();

  for (const auto &Buf : Buffers) {
    const char *BufStart = Buf->Content.data();
    const char *BufEnd = BufStart + Buf->Content.size();
    if (Ptr >= BufStart && Ptr <= BufEnd) {
      // Find start of line
      const char *LineStart = Ptr;
      while (LineStart > BufStart && *(LineStart - 1) != '\n')
        --LineStart;
      // Find end of line
      const char *LineEnd = Ptr;
      while (LineEnd < BufEnd && *LineEnd != '\n')
        ++LineEnd;
      return std::string(LineStart, LineEnd - LineStart);
    }
  }
  return "";
}

std::string SourceMgr::GetFilename(SMLoc Loc) const {
  if (!Loc.isValid()) return "<unknown>";
  const char *Ptr = Loc.getPointer();

  for (const auto &Buf : Buffers) {
    const char *BufStart = Buf->Content.data();
    const char *BufEnd = BufStart + Buf->Content.size();
    if (Ptr >= BufStart && Ptr <= BufEnd) {
      return Buf->Filename;
    }
  }
  return "<unknown>";
}

void SourceMgr::PrintMessage(SMLoc Loc, const std::string &Msg,
                             const std::string &Type) const {
  std::string Filename = GetFilename(Loc);
  unsigned LineNo = FindLineNumber(Loc);
  std::string Line = GetLine(Loc);

  if (LineNo > 0) {
    std::cerr << Filename << ":" << LineNo << ": "
              << Type << ": " << Msg << std::endl;
    std::cerr << Line << std::endl;
    // Print caret
    if (Loc.isValid()) {
      const char *Ptr = Loc.getPointer();
      for (const auto &Buf : Buffers) {
        const char *BufStart = Buf->Content.data();
        if (Ptr >= BufStart && Ptr <= BufStart + Buf->Content.size()) {
          unsigned Col = 1;
          const char *LineStart = Ptr;
          while (LineStart > BufStart && *(LineStart - 1) != '\n')
            --LineStart, ++Col;
          // Actually compute column
          Col = 1;
          for (const char *P = LineStart; P < Ptr; ++P)
            ++Col;
          for (unsigned I = 1; I < Col; ++I)
            std::cerr << " ";
          std::cerr << "^" << std::endl;
          break;
        }
      }
    }
  } else {
    std::cerr << Type << ": " << Msg << std::endl;
  }
}

} // end namespace tblgen
