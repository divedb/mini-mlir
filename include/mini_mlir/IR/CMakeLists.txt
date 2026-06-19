# MiniMLIR IR Headers
# This sets up an interface library for the IR headers

set(IR_HEADERS
  Type.h
  Types.h
  Context.h
  Dialect.h
  Attribute.h
  Attributes.h
  Value.h
  Operation.h
  Block.h
  Region.h
  Module.h
  TypeKinds.def
  AttributeKinds.def
)

add_library(MiniMLIRIRHeaders INTERFACE)
target_include_directories(MiniMLIRIRHeaders INTERFACE
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)
target_link_libraries(MiniMLIRIRHeaders INTERFACE MiniMLIRSupportHeaders)

# Create a custom target for the headers
add_custom_target(MiniMLIRIRHeaders_DEPS
  DEPENDS ${IR_HEADERS}
)

set_target_properties(MiniMLIRIRHeaders PROPERTIES
  PUBLIC_HEADER "${IR_HEADERS}"
)
