# MiniMLIR Conversion Library

add_subdirectory(ToyToArith)
add_subdirectory(SCFToCF)
add_subdirectory(FuncToLLVM)

add_library(MiniMLIRConversion STATIC
  DialectConversion.cpp
)

target_include_directories(MiniMLIRConversion PUBLIC
  ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(MiniMLIRConversion PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
  MiniMLIRRewrite
)

target_compile_features(MiniMLIRConversion PUBLIC cxx_std_20)
