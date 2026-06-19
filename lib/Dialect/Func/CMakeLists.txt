# MiniMLIR Func Dialect Library

add_library(MiniMLIRFuncDialect STATIC
  FuncDialect.cpp
)

target_include_directories(MiniMLIRFuncDialect PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(MiniMLIRFuncDialect PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
)

target_compile_features(MiniMLIRFuncDialect PUBLIC cxx_std_20)

set_target_properties(MiniMLIRFuncDialect PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
