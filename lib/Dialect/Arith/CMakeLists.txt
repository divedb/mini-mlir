# MiniMLIR Arith Dialect Library

add_library(MiniMLIRArithDialect STATIC
  ArithDialect.cpp
)

target_include_directories(MiniMLIRArithDialect PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(MiniMLIRArithDialect PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
)

target_compile_features(MiniMLIRArithDialect PUBLIC cxx_std_20)

set_target_properties(MiniMLIRArithDialect PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
