add_library(MiniMLIRVectorDialect STATIC
  VectorDialect.cpp
)

target_include_directories(MiniMLIRVectorDialect PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(MiniMLIRVectorDialect PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
)

target_compile_features(MiniMLIRVectorDialect PUBLIC cxx_std_20)

set_target_properties(MiniMLIRVectorDialect PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
