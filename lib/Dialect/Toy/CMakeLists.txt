# MiniMLIR Toy Dialect Library

add_library(MiniMLIRToyDialect STATIC
  ToyDialect.cpp
)

target_include_directories(MiniMLIRToyDialect PUBLIC
  ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(MiniMLIRToyDialect PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
)

target_compile_features(MiniMLIRToyDialect PUBLIC cxx_std_20)
