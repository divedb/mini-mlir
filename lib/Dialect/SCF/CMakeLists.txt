add_library(MiniMLIRSCFDialect STATIC
  SCFDialect.cpp
)

target_include_directories(MiniMLIRSCFDialect PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(MiniMLIRSCFDialect PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
)

target_compile_features(MiniMLIRSCFDialect PUBLIC cxx_std_20)

set_target_properties(MiniMLIRSCFDialect PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
