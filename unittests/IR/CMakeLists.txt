# MiniMLIR IR Unit Tests

set(IR_TEST_SOURCES
  TypeTest.cpp
  AttributeTest.cpp
  IRTest.cpp
  VerifierTest.cpp
  OpBuilderTest.cpp
)

add_executable(IRTests ${IR_TEST_SOURCES})

target_link_libraries(IRTests PRIVATE
  MiniMLIRIR
  MiniMLIRSupport
  MiniMLIRArithDialect
  gtest
  gtest_main
)

target_include_directories(IRTests PRIVATE
  ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(IRTests PRIVATE cxx_std_20)

# Set output directory
set_target_properties(IRTests PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/unittests/IR"
)

# Add to the test suite
add_test(NAME IRTests COMMAND IRTests)
