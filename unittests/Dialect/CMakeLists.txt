# MiniMLIR Dialect Unit Tests

set(DIALECT_TEST_SOURCES
  DialectTest.cpp
  CFFuncTest.cpp
)

add_executable(DialectTests ${DIALECT_TEST_SOURCES})

target_link_libraries(DialectTests PRIVATE
  MiniMLIRIR
  MiniMLIRSupport
  MiniMLIRBuiltinDialect
  MiniMLIRArithDialect
  MiniMLIRCFDialect
  MiniMLIRFuncDialect
  gtest
  gtest_main
)

target_include_directories(DialectTests PRIVATE
  ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(DialectTests PRIVATE cxx_std_20)

# Set output directory
set_target_properties(DialectTests PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/unittests/Dialect"
)

# Add to the test suite
add_test(NAME DialectTests COMMAND DialectTests)
