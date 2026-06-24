# mini-mlir-opt tool

add_executable(mini-mlir-opt
  main.cpp
)

target_link_libraries(mini-mlir-opt PRIVATE
  MiniMLIRParser
  MiniMLIRIR
  MiniMLIRSupport
  MiniMLIRArithDialect
  MiniMLIRFuncDialect
  MiniMLIRBuiltinDialect
  MiniMLIRSCFDialect
  MiniMLIRVectorDialect
  MiniMLIRCFDialect
  MiniMLIRLLVMDialect
  MiniMLIRConversionSCFToCF
  MiniMLIRConversionToyToArith
  MiniMLIRConversionFuncToLLVM
)

# Set output directory
set_target_properties(mini-mlir-opt PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
