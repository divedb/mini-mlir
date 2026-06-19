# MiniMLIR SCF to CF Conversion Library

add_library(MiniMLIRConversionSCFToCF STATIC
  SCFToCF.cpp
)

target_include_directories(MiniMLIRConversionSCFToCF PUBLIC
  ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(MiniMLIRConversionSCFToCF PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
  MiniMLIRSCFDialect
  MiniMLIRArithDialect
  MiniMLIRCFDialect
)

target_compile_features(MiniMLIRConversionSCFToCF PUBLIC cxx_std_20)

set_target_properties(MiniMLIRConversionSCFToCF PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib/Conversion/SCFToCF"
)
