# The functions that src/CMakeLists.txt and src/game/CMakeLists.txt call. `homm4 clean` writes those two files from the tables
# that the decompilation is built with: every source with its own flags, in the order in which the original was linked.
#
# The variables HEROES4_... that the functions read are the game's here. cmake/campaign_editor.cmake sets those of the campaign editor.

set(HEROES4_PROGRAM heroes4)
set(HEROES4_ORIGINAL "${HOMM4_GAME_EXE}")

# What the build takes out of heroes4.exe: the pictures of the resource script.
set(HEROES4_PICTURES "${HOMM4_RETAIL_DIR}/heroes4.ico" "${HOMM4_RETAIL_DIR}/hand.cur")
set(_heroes4_arguments --out "${HOMM4_RETAIL_DIR}")
if(HOMM4_GAME_EXE)
  if(NOT EXISTS "${HOMM4_GAME_EXE}")
    message(FATAL_ERROR "HOMM4_GAME_EXE: there is no ${HOMM4_GAME_EXE}")
  endif()
  list(PREPEND _heroes4_arguments "${HOMM4_GAME_EXE}")
else()
  message(STATUS "Grey pictures: set HOMM4_GAME_EXE to your heroes4.exe for the original ones")
endif()
if(HOMM4_EXACT)
  list(APPEND _heroes4_arguments --exact)
endif()
file(GLOB _heroes4_inputs CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/tools/heroes4/*.py" "${PROJECT_SOURCE_DIR}/cmake/pictures.tsv")
add_custom_command(
  OUTPUT ${HEROES4_PICTURES}
  COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tools/retail_inputs.py" ${_heroes4_arguments}
  DEPENDS "${PROJECT_SOURCE_DIR}/tools/retail_inputs.py" ${_heroes4_inputs} ${HOMM4_GAME_EXE}
  COMMENT "Writing the pictures" VERBATIM)

# The import libraries of Bink and Miles. Their makers got them from the linker, beside the DLL. So does the build: the linker makes a
# DLL with the same exports and empty functions, which nobody uses, and the library.
#
#   vendor/bink-1.0j/binkw32.c --cl--> binkw32.obj --link /dll--+--> binkw32.lib
#                                                               +--> binkw32.dll
set(HEROES4_MADE_LIBRARIES "")
foreach(_heroes4_source vendor/bink-1.0j/binkw32 vendor/miles-6.1c/mss32)
  get_filename_component(_heroes4_library "${_heroes4_source}" NAME)
  set(_heroes4_source "${PROJECT_SOURCE_DIR}/${_heroes4_source}")
  set(_heroes4_out "${CMAKE_BINARY_DIR}/libraries")
  file(MAKE_DIRECTORY "${_heroes4_out}")
  set(_heroes4_names "")
  set(_heroes4_def "")
  if(EXISTS "${_heroes4_source}.def")
    set(_heroes4_def "${_heroes4_source}.def")
    set(_heroes4_names "/def:${_heroes4_def}")
  endif()
  add_custom_command(
    OUTPUT "${_heroes4_out}/${_heroes4_library}.lib"
    COMMAND "${CMAKE_C_COMPILER}" /nologo /c /Zl "/Fo${_heroes4_out}/${_heroes4_library}.obj" "${_heroes4_source}.c"
    COMMAND "${CMAKE_LINKER}" /nologo /dll /noentry /link50compat ${_heroes4_names} "/out:${_heroes4_out}/${_heroes4_library}.dll"
            "/implib:${_heroes4_out}/${_heroes4_library}.lib" "${_heroes4_out}/${_heroes4_library}.obj"
    DEPENDS "${_heroes4_source}.c" ${_heroes4_def}
    COMMENT "Writing the import library ${_heroes4_library}.lib" VERBATIM)
  list(APPEND HEROES4_MADE_LIBRARIES "${_heroes4_library}.lib")
  set(HEROES4_FILE_${_heroes4_library}.lib "${_heroes4_out}/${_heroes4_library}.lib")
endforeach()

# The maker's mss32.lib has one object more, behind the imports: that of the target mss32.
set(_heroes4_file "${CMAKE_BINARY_DIR}/libraries/with-objects/mss32.lib")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/libraries/with-objects")
add_custom_command(
  OUTPUT "${_heroes4_file}"
  COMMAND "${CMAKE_AR}" /nologo "/out:${_heroes4_file}" "${HEROES4_FILE_mss32.lib}" "$<TARGET_OBJECTS:mss32>"
  DEPENDS "${HEROES4_FILE_mss32.lib}" "$<TARGET_OBJECTS:mss32>"
  COMMENT "Putting together mss32.lib" COMMAND_EXPAND_LISTS VERBATIM)
set(HEROES4_FILE_mss32.lib "${_heroes4_file}")
set(_heroes4_libraries "")
foreach(_heroes4_library IN LISTS HEROES4_MADE_LIBRARIES)
  list(APPEND _heroes4_libraries "${HEROES4_FILE_${_heroes4_library}}")
endforeach()
add_custom_target(heroes4_libraries DEPENDS ${HEROES4_PICTURES} ${_heroes4_libraries})
set(HEROES4_INPUTS heroes4_libraries)
set(HEROES4_INPUT_FILES ${_heroes4_libraries})
set(HEROES4_RESOURCES ${HEROES4_PICTURES})
set(HEROES4_RESOURCE_FOLDERS "${HOMM4_RETAIL_DIR}")

# What an object of the exact build depends on besides its source.
if(HOMM4_EXACT)
  set(HEROES4_EXACT_INPUTS vc6-wine.py exact-lines.tsv names-in-front.tsv va.h build-times.tsv)
  list(TRANSFORM HEROES4_EXACT_INPUTS PREPEND "${PROJECT_SOURCE_DIR}/cmake/")
  list(APPEND HEROES4_EXACT_INPUTS "${PROJECT_SOURCE_DIR}/tools/heroes4/names_in_front.py")
  # The sources of heroes4_exact_only() stand for vendors' files, and get functions without code (cmake/vc6-wine.py).
  set(HEROES4_DROPPED cmake/gamespy.tsv tools/heroes4/placeholders.py)
  list(TRANSFORM HEROES4_DROPPED PREPEND "${PROJECT_SOURCE_DIR}/")
  # What its link reads besides the objects: the tables of the decisions, and what writes them into copies of the objects.
  file(GLOB HEROES4_EXACT_LINK CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/cmake/exact-link/*.tsv")
  list(APPEND HEROES4_EXACT_LINK "${PROJECT_SOURCE_DIR}/cmake/vc6-wine.py" "${PROJECT_SOURCE_DIR}/cmake/build-times.tsv"
       "${PROJECT_SOURCE_DIR}/tools/heroes4/exact_link.py")
endif()

# heroes4_exact_only(<file>...)
#
# The sources that heroes4_compile() leaves out of the usual build.
function(heroes4_exact_only)
  set_property(GLOBAL PROPERTY HEROES4_EXACT_ONLY ${ARGN})
endfunction()

# heroes4_compile(<target> FLAGS <flag>... SOURCES <file>...)
#
# Adds the sources and gives each exactly these flags. A later call for a source of the target only changes its flags.
function(heroes4_compile target)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "FLAGS;SOURCES")
  set(header "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target}.dir/precompiled.pch")
  get_target_property(known ${target} SOURCES)
  get_property(exact_only GLOBAL PROPERTY HEROES4_EXACT_ONLY)
  foreach(source IN LISTS arg_SOURCES)
    set(reads ${HEROES4_EXACT_INPUTS})
    if(source IN_LIST exact_only)
      if(NOT HOMM4_EXACT)
        continue()
      endif()
      list(APPEND reads ${HEROES4_DROPPED})
    endif()
    if(NOT source IN_LIST known)
      target_sources(${target} PRIVATE "${source}")
    endif()
    set(flags ${arg_FLAGS})
    set(writes "")
    if(flags MATCHES "(^|;)/Yu")
      list(APPEND flags "/Fp${header}")
      list(APPEND reads "${header}")
    elseif(flags MATCHES "(^|;)/Yc")
      list(APPEND flags "/Fp${header}")
      set(writes "${header}")
    endif()
    set_source_files_properties("${source}" PROPERTIES COMPILE_OPTIONS "${flags}" OBJECT_DEPENDS "${reads}" OBJECT_OUTPUTS "${writes}")
  endforeach()
  target_include_directories(${target} PRIVATE ${HEROES4_INCLUDES})
  if(HEROES4_ENVIRONMENT)
    heroes4_launcher(${target})
  endif()
endfunction()

# heroes4_again(<name> <file>)
#
# The program has the object of this file once more, under another name. The source <name> in the build directory stands for it.
function(heroes4_again name file)
  get_filename_component(leaf "${file}" NAME)
  get_filename_component(ending "${file}" EXT)
  file(CONFIGURE OUTPUT "again/${name}${ending}" CONTENT "#include \"${leaf}\"\n")
  set_source_files_properties("${CMAKE_CURRENT_BINARY_DIR}/again/${name}${ending}" PROPERTIES GENERATED TRUE)
endfunction()

# heroes4_launcher(<target> [<variable>=<value>...])
#
# What cmake/vc6-wine.py finds in the environment when it compiles for the target.
function(heroes4_launcher target)
  set(launcher "${CMAKE_COMMAND}" -E env ${HEROES4_ENVIRONMENT} ${ARGN})
  set_target_properties(${target} PROPERTIES C_COMPILER_LAUNCHER "${launcher}" CXX_COMPILER_LAUNCHER "${launcher}")
endfunction()

# heroes4_compiler(<target> <variable> <folder>)
#
# The target was compiled with another compiler, which the variable names. Where it is empty the target takes the usual one: only the
# exact build needs all of them. There the compiler stands in this folder of drive C:.
function(heroes4_compiler target variable folder)
  if(NOT ${variable})
    if(HOMM4_EXACT)
      message(FATAL_ERROR "HOMM4_EXACT needs ${variable} for ${target}.")
    endif()
    return()
  endif()
  if(HOMM4_VC6WINE_SHIMS)
    heroes4_launcher(${target} "VC6WINE_MSVC_DIR=${${variable}}" "VC6WINE_HOME=${folder}")
  endif()
endfunction()

# heroes4_sign(<target> <product> <build>)
#
# Another compiler made the original's objects and signed them. Ours writes the same code, so the exact build only writes the other
# signature into its objects: the linker counts them in the header of the program.
function(heroes4_sign target product build)
  if(HOMM4_EXACT)
    heroes4_launcher(${target} "VC6WINE_SIGNATURE=${product}/${build}")
  endif()
endfunction()

# heroes4_resources(<target> <script>)
function(heroes4_resources target script)
  target_sources(${target} PRIVATE "${script}")
  set(options "")
  foreach(folder IN LISTS HEROES4_RESOURCE_FOLDERS)
    list(APPEND options /i "${folder}")
  endforeach()
  set_source_files_properties("${script}" PROPERTIES COMPILE_OPTIONS "${options}" OBJECT_DEPENDS "${HEROES4_RESOURCES}")
endfunction()

# heroes4_link(<target> OPTIONS <option>... LIBRARIES <file or target>...)
function(heroes4_link target)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "OPTIONS;LIBRARIES")
  set_target_properties(${target} PROPERTIES OUTPUT_NAME ${HEROES4_PROGRAM} LINKER_LANGUAGE CXX)
  add_dependencies(${target} ${HEROES4_INPUTS})
  foreach(library IN LISTS arg_LIBRARIES)
    if(library IN_LIST HEROES4_MADE_LIBRARIES)
      set(library "${HEROES4_FILE_${library}}")
    endif()
    target_link_libraries(${target} PRIVATE "${library}")
  endforeach()
  target_link_options(${target} PRIVATE ${arg_OPTIONS})
  set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS ${HEROES4_INPUT_FILES})
  if(HEROES4_CUT)
    target_link_options(${target} PRIVATE "/libpath:${HEROES4_CUT}")
  endif()
  if(HOMM4_LINK_MAP OR HOMM4_EXACT)
    target_link_options(${target} PRIVATE "/map:$<TARGET_FILE_DIR:${target}>/${HEROES4_PROGRAM}.map")
  endif()
  if(HOMM4_EXACT)
    set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS ${HEROES4_EXACT_LINK})
    # The exact build ends with the comparison. It fails unless the program is your executable as the linker wrote it.
    if(NOT HEROES4_PROGRAM STREQUAL heroes4)
      add_custom_target(${HEROES4_PROGRAM}_compared ALL
        COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tools/compare.py" "$<TARGET_FILE:${target}>" "${HEROES4_ORIGINAL}"
        DEPENDS ${target} COMMENT "Comparing ${HEROES4_PROGRAM}.exe with the original" VERBATIM)
      return()
    endif()
    # Of the game it then writes heroes4-gog.exe, which is your executable itself.
    set(gog "${CMAKE_CURRENT_BINARY_DIR}/heroes4-gog.exe")
    add_custom_command(
      OUTPUT "${gog}"
      COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tools/compare.py" "$<TARGET_FILE:${target}>" "${HEROES4_ORIGINAL}"
              --gog "${gog}"
      DEPENDS ${target} "${PROJECT_SOURCE_DIR}/tools/compare.py" "${PROJECT_SOURCE_DIR}/cmake/post-link-edits.tsv" "${HEROES4_ORIGINAL}"
      COMMENT "Comparing heroes4.exe with the original" VERBATIM)
    add_custom_target(heroes4_compared ALL DEPENDS "${gog}")
  endif()
endfunction()
