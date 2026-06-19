# MiniMLIR Builtin Dialect Library

add_library(MiniMLIRBuiltinDialect STATIC
  BuiltinDialect.cpp
)

target_include_directories(MiniMLIRBuiltinDialect PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(MiniMLIRBuiltinDialect PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
)

target_compile_features(MiniMLIRBuiltinDialect PUBLIC cxx_std_20)

set_target_properties(MiniMLIRBuiltinDialect PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
