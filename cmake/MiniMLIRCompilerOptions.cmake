# MiniMLIRCompilerOptions.cmake
# Compiler flag configuration for MiniMLIR

# ==============================================================================
# Helper function to append flags to a variable
# ==============================================================================

function(mini_mlir_append_flags VAR)
  foreach(flag ${ARGN})
    string(FIND "${${VAR}}" "${flag}" flag_pos)
    if(flag_pos EQUAL -1)
      set(${VAR} "${${VAR}} ${flag}" PARENT_SCOPE)
    endif()
  endforeach()
endfunction()

# ==============================================================================
# Common warning flags for all compilers
# ==============================================================================

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  # Enable most warnings
  mini_mlir_append_flags(CMAKE_CXX_FLAGS
    -Wall
    -Wextra
    -Wpedantic
    -Wno-unused-parameter
    -Wno-missing-field-initializers
    -Wno-reorder
  )

  # C++20 specific warnings
  mini_mlir_append_flags(CMAKE_CXX_FLAGS
    -Wzero-as-null-pointer-constant
    -Wnon-virtual-dtor
    -Woverloaded-virtual
    -Wformat=2
    -Wno-cast-align
    -Wno-double-promotion
    -Wno-float-equal
    -Wno-old-style-cast
    -Wno-padded
    -Wno-sign-conversion
    -Wno-switch-enum
  )

  # Treat warnings as errors if requested
  if(MINI_MLIR_WERROR)
    mini_mlir_append_flags(CMAKE_CXX_FLAGS -Werror)
  endif()

  # Debug flags
  mini_mlir_append_flags(CMAKE_CXX_FLAGS_DEBUG
    -g
    -O0
    -fno-omit-frame-pointer
  )

  # Release flags
  mini_mlir_append_flags(CMAKE_CXX_FLAGS_RELEASE
    -O3
    -DNDEBUG
  )

  # Sanitizer flags
  if(MINI_MLIR_ENABLE_ASAN)
    mini_mlir_append_flags(CMAKE_CXX_FLAGS
      -fsanitize=address
      -fno-omit-frame-pointer
    )
    mini_mlir_append_flags(CMAKE_EXE_LINKER_FLAGS -fsanitize=address)
  endif()

  if(MINI_MLIR_ENABLE_TSAN)
    mini_mlir_append_flags(CMAKE_CXX_FLAGS
      -fsanitize=thread
    )
    mini_mlir_append_flags(CMAKE_EXE_LINKER_FLAGS -fsanitize=thread)
  endif()

  if(MINI_MLIR_ENABLE_UBSAN)
    mini_mlir_append_flags(CMAKE_CXX_FLAGS
      -fsanitize=undefined
    )
    mini_mlir_append_flags(CMAKE_EXE_LINKER_FLAGS -fsanitize=undefined)
  endif()

  # Coverage flags
  if(MINI_MLIR_ENABLE_COVERAGE)
    mini_mlir_append_flags(CMAKE_CXX_FLAGS
      --coverage
      -fprofile-arcs
      -ftest-coverage
    )
    mini_mlir_append_flags(CMAKE_EXE_LINKER_FLAGS --coverage)
  endif()

elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
  # MSVC warnings
  mini_mlir_append_flags(CMAKE_CXX_FLAGS
    /W4
    /w14242  # 'identifier': conversion from 'type1' to 'type2', possible loss of data
    /w14254  # 'operator': conversion from 'type1:field_bits' to 'type2:field_bits'
    /w14263  # 'function': member function does not override any base class virtual member function
    /w14265  # 'classname': class has virtual functions, but destructor is not virtual
    /w14287  # 'operator': unsigned/negative constant mismatch
    /we4289  # nonstandard extension used: 'variable': loop control variable declared in the for-loop is used outside the for-loop scope
    /w14296  # 'operator': expression is always 'boolean_value'
    /w14311  # 'variable': pointer truncation from 'type1' to 'type2'
    /w14545  # expression before comma evaluates to a function which is missing an argument list
    /w14546  # function call before comma missing argument list
    /w14547  # 'operator': operator before comma has no effect; expected operator with side-effect
    /w14549  # 'operator': operator before comma has no effect; did you intend 'operator'?
    /w14555  # expression has no effect; expected expression with side-effect
    /w14619  # pragma warning: there is no warning number 'number'
    /w14640  # Enable warning on thread un-safe static member initialization
    /w14826  # Conversion from 'type1' to 'type2' is sign-extended
    /w14905  # wide string literal cast to 'LPSTR'
    /w14906  # string literal cast to 'LPWSTR'
    /w14928  # illegal copy-initialization; more than one user-defined conversion has been implicitly applied
  )

  if(MINI_MLIR_WERROR)
    mini_mlir_append_flags(CMAKE_CXX_FLAGS /WX)
  endif()

  # Debug flags
  mini_mlir_append_flags(CMAKE_CXX_FLAGS_DEBUG
    /Od
    /Zi
    /RTC1
  )

  # Release flags
  mini_mlir_append_flags(CMAKE_CXX_FLAGS_RELEASE
    /O2
    /DNDEBUG
  )
endif()

# Print the final flags for debugging
message(STATUS "CXX FLAGS: ${CMAKE_CXX_FLAGS}")
message(STATUS "CXX FLAGS DEBUG: ${CMAKE_CXX_FLAGS_DEBUG}")
message(STATUS "CXX FLAGS RELEASE: ${CMAKE_CXX_FLAGS_RELEASE}")
