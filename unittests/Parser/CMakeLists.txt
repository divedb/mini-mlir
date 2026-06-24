# MiniMLIR Parser Unit Tests

set(PARSER_TEST_SOURCES
  ParserTest.cpp
)

add_executable(ParserTests ${PARSER_TEST_SOURCES})

target_link_libraries(ParserTests PRIVATE
  MiniMLIRParser
  MiniMLIRIR
  MiniMLIRSupport
  MiniMLIRFuncDialect
  MiniMLIRCFDialect
  MiniMLIRLLVMDialect
  MiniMLIRArithDialect
  MiniMLIRVectorDialect
  MiniMLIRSCFDialect
  MiniMLIRBuiltinDialect
  gtest
  gtest_main
)

target_include_directories(ParserTests PRIVATE
  ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(ParserTests PRIVATE cxx_std_20)

# Set output directory
set_target_properties(ParserTests PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/unittests/Parser"
)

# Add to the test suite
add_test(NAME ParserTests COMMAND ParserTests)
