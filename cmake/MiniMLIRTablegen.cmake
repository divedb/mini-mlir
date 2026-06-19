# ==============================================================================
# MiniMLIRTablegen.cmake - CMake helpers for running TableGen
#
# Provides:
#   mini_mlir_tablegen(output_file input_file BACKEND backend_name
#                      [TARGET target_name] [DEPENDS additional_deps...])
#
# This function invokes the tblgen tool to process a .td file and generate
# the corresponding C++ source/header.
# ==============================================================================

# Find or build the tblgen executable.
function(mini_mlir_find_tblgen)
  if(NOT TARGET tblgen)
    # If tblgen is built as part of this project, use that target.
    if(EXISTS "${CMAKE_SOURCE_DIR}/third_party/tblgen/CMakeLists.txt")
      add_subdirectory(${CMAKE_SOURCE_DIR}/third_party/tblgen
                       ${CMAKE_BINARY_DIR}/third_party/tblgen)
    endif()
  endif()

  if(TARGET tblgen)
    set(MINI_MLIR_TBLGEN_EXE "$<TARGET_FILE:tblgen>"
        CACHE INTERNAL "Path to the tblgen executable")
  else()
    message(FATAL_ERROR
      "mini_mlir_tablegen: tblgen target not found. "
      "Ensure third_party/tblgen is available.")
  endif()
endfunction()

# Run TableGen and generate output_file from input_file using the given backend.
function(mini_mlir_tablegen output_file input_file)
  cmake_parse_arguments(PARSE_ARGV 2 ARG
    "" "BACKEND;TARGET" "DEPENDS"
  )

  if(NOT ARG_BACKEND)
    message(FATAL_ERROR "mini_mlir_tablegen: BACKEND is required")
  endif()

  # Ensure tblgen is available.
  mini_mlir_find_tblgen()

  # Resolve paths.
  set(infile "${CMAKE_CURRENT_SOURCE_DIR}/${input_file}")
  set(outfile "${CMAKE_CURRENT_BINARY_DIR}/${output_file}")

  # Make sure the output directory exists.
  get_filename_component(outdir "${outfile}" DIRECTORY)
  file(MAKE_DIRECTORY "${outdir}")

  # Find all .td files that could be dependencies.
  file(GLOB_RECURSE td_files "${CMAKE_SOURCE_DIR}/third_party/tblgen/include/*.td")

  # The .td include path must point to the tblgen include directory.
  # We pre-define the path via command-line to work around include resolution.
  set(tblgen_include_dir "${CMAKE_SOURCE_DIR}/third_party/tblgen/include")

  add_custom_command(
    OUTPUT "${outfile}"
    COMMAND "$<TARGET_FILE:tblgen>"
            "--${ARG_BACKEND}"
            "${infile}"
    DEPENDS
      tblgen
      "${infile}"
      ${td_files}
      ${ARG_DEPENDS}
    COMMENT "Generating ${output_file} from ${input_file}"
  )

  if(ARG_TARGET)
    add_custom_target("${ARG_TARGET}" ALL DEPENDS "${outfile}")
  endif()
endfunction()
