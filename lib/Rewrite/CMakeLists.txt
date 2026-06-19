# MiniMLIR Rewrite Library

set(REWRITE_SOURCES
  Pattern.cpp
  PatternRewriter.cpp
  GreedyPatternRewriteDriver.cpp
)

add_library(MiniMLIRRewrite STATIC ${REWRITE_SOURCES})

target_include_directories(MiniMLIRRewrite PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(MiniMLIRRewrite PUBLIC
  MiniMLIRIR
  MiniMLIRSupport
)

target_compile_features(MiniMLIRRewrite PUBLIC cxx_std_20)

# Set output directory
set_target_properties(MiniMLIRRewrite PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
