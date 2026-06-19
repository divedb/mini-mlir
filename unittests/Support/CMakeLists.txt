# Support Library Unit Tests

add_executable(SupportTests
  CompilerTest.cpp
  ResultTest.cpp
  ADTTest.cpp
  AllocatorTest.cpp
  DiagnosticTest.cpp
)

target_link_libraries(SupportTests PRIVATE
  MiniMLIRSupport
  GTest::gtest
  GTest::gtest_main
)

# Register with CTest
gtest_discover_tests(SupportTests)

# Register with our custom check target
mini_mlir_add_test(SupportTests)
