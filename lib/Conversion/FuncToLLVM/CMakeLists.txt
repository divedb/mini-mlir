# MiniMLIR Func to LLVM Conversion Library

add_library(MiniMLIRConversionFuncToLLVM STATIC
  FuncToLLVM.cpp
)

target_include_directories(MiniMLIRConversionFuncToLLVM PUBLIC
  ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(MiniMLIRConversionFuncToLLVM PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
  MiniMLIRLLVMDialect
  MiniMLIRFuncDialect
  MiniMLIRArithDialect
  MiniMLIRCFDialect
  MiniMLIRConversion
)

target_compile_features(MiniMLIRConversionFuncToLLVM PUBLIC cxx_std_20)

set_target_properties(MiniMLIRConversionFuncToLLVM PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/Conversion/FuncToLLVM"
)
