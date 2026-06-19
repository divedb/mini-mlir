# MiniMLIR Pass Library

set(PASS_SOURCES
  Pass.cpp
  PassManager.cpp
  AnalysisManager.cpp
)

add_library(MiniMLIRPass STATIC ${PASS_SOURCES})

target_include_directories(MiniMLIRPass PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(MiniMLIRPass PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
)

target_compile_features(MiniMLIRPass PUBLIC cxx_std_20)

# Set output directory
set_target_properties(MiniMLIRPass PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
