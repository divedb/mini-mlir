# MiniMLIR Unit Tests

# Collect all test targets
set(MINI_MLIR_TEST_TARGETS "" CACHE INTERNAL "List of test targets")

# Function to register test targets
function(mini_mlir_add_test target)
  set(MINI_MLIR_TEST_TARGETS ${MINI_MLIR_TEST_TARGETS} ${target} CACHE INTERNAL "")
endfunction()

# Add test subdirectories
add_subdirectory(IR)
add_subdirectory(Support)
add_subdirectory(Dialect)
add_subdirectory(Parser)
add_subdirectory(Pass)
add_subdirectory(Rewrite)

# Create a custom target to run all unit tests
add_custom_target(check
  COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
  DEPENDS ${MINI_MLIR_TEST_TARGETS}
  COMMENT "Running unit tests"
)
