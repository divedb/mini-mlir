# MiniMLIR Toy to Arith Conversion Library

add_library(MiniMLIRConversionToyToArith STATIC
  ToyToArith.cpp
)

target_include_directories(MiniMLIRConversionToyToArith PUBLIC
  ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(MiniMLIRConversionToyToArith PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
  MiniMLIRArithDialect
  MiniMLIRFuncDialect
  MiniMLIRToyDialect
  MiniMLIRConversion
)

target_compile_features(MiniMLIRConversionToyToArith PUBLIC cxx_std_20)

# Set output directory
set_target_properties(MiniMLIRConversionToyToArith PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/Conversion/ToyToArith"
)
