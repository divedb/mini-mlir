# MiniMLIR Rewrite Unit Tests

set(REWRITE_TEST_SOURCES
  RewriteTest.cpp
)

add_executable(RewriteTests ${REWRITE_TEST_SOURCES})

target_link_libraries(RewriteTests PRIVATE
  MiniMLIRRewrite
  MiniMLIRIR
  MiniMLIRSupport
  MiniMLIRArithDialect
  gtest
  gtest_main
)

target_include_directories(RewriteTests PRIVATE
  ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(RewriteTests PRIVATE cxx_std_20)

# Set output directory
set_target_properties(RewriteTests PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/unittests/Rewrite"
)

# Add to the test suite
add_test(NAME RewriteTests COMMAND RewriteTests)
