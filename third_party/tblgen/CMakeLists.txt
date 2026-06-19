cmake_minimum_required(VERSION 3.20)
project(tblgen VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wno-unused-parameter)

# Library
add_library(tblgen_core
  lib/Support/Error.cpp
  lib/Support/SourceMgr.cpp
  lib/Record/RecTy.cpp
  lib/Record/Init.cpp
  lib/Record/Record.cpp
  lib/Record/TableGenBackend.cpp
  lib/Lex/Lexer.cpp
  lib/Parser/Parser.cpp
)

target_include_directories(tblgen_core PUBLIC include)

# Tool
add_executable(tblgen
  tools/tblgen/Main.cpp
  tools/tblgen/backends/PrintRecords.cpp
  tools/tblgen/backends/MLIRDialectGen.cpp
)

target_link_libraries(tblgen PRIVATE tblgen_core)
target_include_directories(tblgen PRIVATE include tools/tblgen)

# Token dump utility
add_executable(tbldump
  tools/tbldump/Dump.cpp
)

target_link_libraries(tbldump PRIVATE tblgen_core)
target_include_directories(tbldump PRIVATE include)
