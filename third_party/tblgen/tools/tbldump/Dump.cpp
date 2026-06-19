#include "tblgen/Lex/Lexer.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

using namespace tblgen;

static void printLoc(std::ostream &OS, const SourceMgr &SM, SMLoc Loc) {
  unsigned Line = SM.FindLineNumber(Loc);
  const char *Ptr = Loc.getPointer();
  unsigned Col = 1;
  for (const auto &Buf : SM.Buffers) {
    const char *Start = Buf->Content.data();
    if (Ptr >= Start && Ptr <= Start + (int)Buf->Content.size()) {
      const char *LineStart = Ptr;
      while (LineStart > Start && *(LineStart - 1) != '\n') --LineStart;
      Col = 1;
      for (const char *P = LineStart; P < Ptr; ++P) ++Col;
      break;
    }
  }
  OS << Line << ":" << Col;
}

int main(int argc, char **argv) {
  if (argc < 2) {
    std::cerr << "Usage: tbldump <input-file>\n";
    return 1;
  }

  std::string InputFile = argv[1];

  std::ifstream File(InputFile);
  if (!File) {
    std::cerr << "error: cannot open '" << InputFile << "'\n";
    return 1;
  }
  std::stringstream Buf;
  Buf << File.rdbuf();
  std::string Content = Buf.str();

  SourceMgr SM;
  int BufID = SM.AddNewSourceBuffer(InputFile, Content);

  Lexer L(&SM, BufID);

  while (true) {
    TokenKind Kind = L.Lex();
    SMLoc Loc = L.getLoc();

    printLoc(std::cout, SM, Loc);
    std::cout << ": " << GetTokenName(Kind);

    std::string Spelling = L.getCurStr();
    if (!Spelling.empty()) {
      // Print spelling, escaping newlines for display
      std::string Display;
      for (char C : Spelling) {
        if (C == '\n')
          Display += "\\n";
        else if (C == '\t')
          Display += "\\t";
        else if (C == '\r')
          Display += "\\r";
        else
          Display += C;
      }
      std::cout << " '" << Display << "'";
    }

    if (Kind == TokenKind::kInteger)
      std::cout << " [" << L.LastIntVal << "]";
    else if (Kind == TokenKind::kString || Kind == TokenKind::kCode)
      std::cout << " [" << L.LastVal << "]";
    else if (Kind == TokenKind::kIdentifier || Kind == TokenKind::kVarName)
      std::cout << " [" << L.LastVal << "]";
    else if (Kind == TokenKind::kBang || Kind == TokenKind::kCond)
      std::cout << " [" << L.LastVal << "]";

    std::cout << "\n";

    if (Kind == TokenKind::kEOF || Kind == TokenKind::kError)
      break;
  }

  return 0;
}
