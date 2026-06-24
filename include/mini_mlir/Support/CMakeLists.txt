# Support library headers
# This sets up an interface library for the Support headers

set(SUPPORT_HEADERS
  Platform.h
  Compiler.h
  TypeID.h
)

add_library(MiniMLIRSupportHeaders INTERFACE)
target_include_directories(MiniMLIRSupportHeaders INTERFACE
  $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

# Create a custom target for the headers
add_custom_target(MiniMLIRSupportHeaders_DEPS
  DEPENDS ${SUPPORT_HEADERS}
)

set_target_properties(MiniMLIRSupportHeaders PROPERTIES
  PUBLIC_HEADER "${SUPPORT_HEADERS}"
)
