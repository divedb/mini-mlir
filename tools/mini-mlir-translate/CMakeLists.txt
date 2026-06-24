# mini-mlir-translate tool

add_executable(mini-mlir-translate
  main.cpp
)

target_link_libraries(mini-mlir-translate PRIVATE
  MiniMLIRParser
  MiniMLIRIR
  MiniMLIRSupport
  MiniMLIRLLVMDialect
  MiniMLIRBuiltinDialect
  MiniMLIRFuncDialect
  MiniMLIRCFDialect
)

target_compile_features(mini-mlir-translate PUBLIC cxx_std_20)

set_target_properties(mini-mlir-translate PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
