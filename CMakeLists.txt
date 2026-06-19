# MiniMLIR - A Minimal MLIR Implementation
# CMakeLists.txt - Top-level CMake configuration
#
# Requirements:
#   - CMake 3.20+
#   - C++20 compiler (GCC 11+, Clang 14+, MSVC 19.30+)

cmake_minimum_required(VERSION 3.20)

project(MiniMLIR
  VERSION 0.1.0
  DESCRIPTION "A Minimal MLIR Implementation for Educational Purposes"
  LANGUAGES CXX
)

# ==============================================================================
# Project Options
# ==============================================================================

option(MINI_MLIR_ENABLE_TESTS "Enable unit tests" ON)
option(MINI_MLIR_ENABLE_EXAMPLES "Build examples" ON)
option(MINI_MLIR_ENABLE_DOCS "Build documentation" OFF)
option(MINI_MLIR_ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(MINI_MLIR_ENABLE_TSAN "Enable ThreadSanitizer" OFF)
option(MINI_MLIR_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(MINI_MLIR_ENABLE_COVERAGE "Enable code coverage" OFF)
option(MINI_MLIR_WERROR "Treat warnings as errors" OFF)

# ==============================================================================
# C++ Standard and Compiler Settings
# ==============================================================================

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for IDE support
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default build type
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()

# ==============================================================================
# Compiler Flags
# ==============================================================================

include(cmake/MiniMLIRCompilerOptions.cmake)

# ==============================================================================
# Dependencies
# ==============================================================================

# We minimize external dependencies for educational purposes
# Only GoogleTest is required for testing

if(MINI_MLIR_ENABLE_TESTS)
  enable_testing()
  find_package(GTest QUIET)

  if(NOT GTest_FOUND)
    message(STATUS "GTest not found, will fetch from GitHub")
    include(FetchContent)
    FetchContent_Declare(
      googletest
      GIT_REPOSITORY https://github.com/google/googletest.git
      GIT_TAG v1.14.0
    )
    # For Windows: Prevent overriding the parent project's compiler/linker settings
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)
  endif()
endif()

# ==============================================================================
# MiniMLIR Library
# ==============================================================================

add_subdirectory(include/mini_mlir)
add_subdirectory(lib)

# ==============================================================================
# Tools
# ==============================================================================

add_subdirectory(tools)

# ==============================================================================
# Tests
# ==============================================================================

if(MINI_MLIR_ENABLE_TESTS)
  add_subdirectory(unittests)

  # Setup lit tests if lit is available
  find_program(LIT_COMMAND lit)
  if(LIT_COMMAND)
    add_custom_target(check-lit
      COMMAND ${LIT_COMMAND} -v ${CMAKE_SOURCE_DIR}/test
      DEPENDS mini-mlir-opt
      WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
      COMMENT "Running lit tests"
    )
  endif()
endif()

# ==============================================================================
# Examples
# ==============================================================================

if(MINI_MLIR_ENABLE_EXAMPLES)
  add_subdirectory(examples)
endif()

# ==============================================================================
# Documentation
# ==============================================================================

if(MINI_MLIR_ENABLE_DOCS)
  add_subdirectory(docs)
endif()

# ==============================================================================
# Install Configuration
# ==============================================================================

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# Install targets
install(TARGETS MiniMLIRSupport
  EXPORT MiniMLIRTARGETS
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# Install header files
install(DIRECTORY include/mini_mlir
  DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  FILES_MATCHING PATTERN "*.h"
)

# Generate and install CMake config files
configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/cmake/MiniMLIRConfig.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/MiniMLIRConfig.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MiniMLIR
)

write_basic_package_version_file(
  ${CMAKE_CURRENT_BINARY_DIR}/MiniMLIRConfigVersion.cmake
  VERSION ${PROJECT_VERSION}
  COMPATIBILITY SameMajorVersion
)

install(FILES
  ${CMAKE_CURRENT_BINARY_DIR}/MiniMLIRConfig.cmake
  ${CMAKE_CURRENT_BINARY_DIR}/MiniMLIRConfigVersion.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MiniMLIR
)

install(EXPORT MiniMLIRTARGETS
  FILE MiniMLIRTARGETS.cmake
  NAMESPACE MiniMLIR::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/MiniMLIR
)

# ==============================================================================
# Summary
# ==============================================================================

message(STATUS "")
message(STATUS "MiniMLIR Configuration Summary")
message(STATUS "================================")
message(STATUS "  Version:          ${PROJECT_VERSION}")
message(STATUS "  Build type:       ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ Compiler:     ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
message(STATUS "  C++ Standard:     ${CMAKE_CXX_STANDARD}")
message(STATUS "  Install prefix:   ${CMAKE_INSTALL_PREFIX}")
message(STATUS "")
message(STATUS "Options:")
message(STATUS "  Tests:            ${MINI_MLIR_ENABLE_TESTS}")
message(STATUS "  Examples:         ${MINI_MLIR_ENABLE_EXAMPLES}")
message(STATUS "  Docs:             ${MINI_MLIR_ENABLE_DOCS}")
message(STATUS "  ASAN:             ${MINI_MLIR_ENABLE_ASAN}")
message(STATUS "  TSAN:             ${MINI_MLIR_ENABLE_TSAN}")
message(STATUS "  UBSAN:            ${MINI_MLIR_ENABLE_UBSAN}")
message(STATUS "  Coverage:         ${MINI_MLIR_ENABLE_COVERAGE}")
message(STATUS "  Werror:           ${MINI_MLIR_WERROR}")
message(STATUS "")
