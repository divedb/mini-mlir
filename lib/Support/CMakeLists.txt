# MiniMLIR Support Library

add_library(MiniMLIRSupport STATIC
  Support.cpp
  ADT.cpp
  Diagnostic.cpp
)

target_include_directories(MiniMLIRSupport PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_compile_features(MiniMLIRSupport PUBLIC cxx_std_20)

# Set output directory
set_target_properties(MiniMLIRSupport PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
