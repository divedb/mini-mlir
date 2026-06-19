# MiniMLIR Pass Unit Tests

set(PASS_TEST_SOURCES
  PassTest.cpp
)

add_executable(PassTests ${PASS_TEST_SOURCES})

target_link_libraries(PassTests PRIVATE
  MiniMLIRPass
  MiniMLIRIR
  MiniMLIRSupport
  gtest
  gtest_main
)

target_include_directories(PassTests PRIVATE
  ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(PassTests PRIVATE cxx_std_20)

# Set output directory
set_target_properties(PassTests PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/unittests/Pass"
)

# Add to the test suite
add_test(NAME PassTests COMMAND PassTests)
