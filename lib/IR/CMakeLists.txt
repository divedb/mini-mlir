# MiniMLIR IR Library

set(IR_SOURCES
  Type.cpp
  Context.cpp
  Attribute.cpp
  Value.cpp
  Operation.cpp
  Block.cpp
  Region.cpp
  Module.cpp
  Dialect.cpp
  AsmPrinter.cpp
  Verifier.cpp
  OpBuilder.cpp
)

add_library(MiniMLIRIR STATIC ${IR_SOURCES})

target_include_directories(MiniMLIRIR PUBLIC
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

target_link_libraries(MiniMLIRIR PUBLIC
  MiniMLIRSupport
  MiniMLIRIRHeaders
)

target_compile_features(MiniMLIRIR PUBLIC cxx_std_20)

# Set output directory
set_target_properties(MiniMLIRIR PROPERTIES
  ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
  LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib"
)
