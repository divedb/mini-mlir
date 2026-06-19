# MiniMLIR Parser Library

add_library(MiniMLIRParser STATIC
  Lexer.cpp
  Parser.cpp
)

target_include_directories(MiniMLIRParser PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(MiniMLIRParser PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
)

target_compile_features(MiniMLIRParser PUBLIC cxx_std_20)

# Set output directory
set_target_properties(MiniMLIRParser PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
