# MiniMLIR LLVM Dialect Library

add_library(MiniMLIRLLVMDialect STATIC
  LLVMDialect.cpp
)

target_include_directories(MiniMLIRLLVMDialect PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(MiniMLIRLLVMDialect PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
)

target_compile_features(MiniMLIRLLVMDialect PUBLIC cxx_std_20)

set_target_properties(MiniMLIRLLVMDialect PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
