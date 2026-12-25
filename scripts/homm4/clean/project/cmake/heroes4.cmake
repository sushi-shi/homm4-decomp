# The functions that src/CMakeLists.txt and src/game/CMakeLists.txt call. `homm4 clean` writes those two files from the tables
# that the decompilation is built with: every source with its own flags, in the order in which the original was linked.

# What the build takes out of heroes4.exe or makes itself: the pictures of the resource script, the import libraries of Bink and
# Miles, and for the exact build the parts of the original that have neither a source nor a free library.
set(HEROES4_PICTURES "${HOMM4_RETAIL_DIR}/heroes4.ico" "${HOMM4_RETAIL_DIR}/hand.cur")
set(HEROES4_MADE_LIBRARIES binkw32.lib mss32.lib)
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
  if(NOT HOMM4_GAME_EXE)
    message(FATAL_ERROR "HOMM4_EXACT needs HOMM4_GAME_EXE: a part of the original's code is taken out of it.")
  endif()
  list(APPEND HEROES4_MADE_LIBRARIES haw32m.lib called.obj)
  list(APPEND _heroes4_arguments --exact)
endif()
list(TRANSFORM HEROES4_MADE_LIBRARIES PREPEND "${HOMM4_RETAIL_DIR}/" OUTPUT_VARIABLE _heroes4_libraries)
file(GLOB _heroes4_inputs CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/tools/heroes4/*.py" "${PROJECT_SOURCE_DIR}/cmake/*.tsv"
     "${PROJECT_SOURCE_DIR}/cmake/stand-ins/*.tsv")
add_custom_command(
  OUTPUT ${HEROES4_PICTURES} ${_heroes4_libraries}
  COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tools/retail_inputs.py" ${_heroes4_arguments}
  DEPENDS "${PROJECT_SOURCE_DIR}/tools/retail_inputs.py" ${_heroes4_inputs} ${HOMM4_GAME_EXE}
  COMMENT "Writing the pictures and the import libraries" VERBATIM)
add_custom_target(retail_inputs DEPENDS ${HEROES4_PICTURES} ${_heroes4_libraries})

# What an object of the exact build depends on besides its source.
if(HOMM4_EXACT)
  set(HEROES4_EXACT_INPUTS vc6-wine.py exact-lines.tsv va.h build-times.tsv)
  list(TRANSFORM HEROES4_EXACT_INPUTS PREPEND "${PROJECT_SOURCE_DIR}/cmake/")
endif()

# heroes4_compile(<target> FLAGS <flag>... SOURCES <file>...)
#
# Adds the sources and gives each exactly these flags. A later call for a source of the target only changes its flags.
function(heroes4_compile target)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "FLAGS;SOURCES")
  set(header "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target}.dir/precompiled.pch")
  get_target_property(known ${target} SOURCES)
  foreach(source IN LISTS arg_SOURCES)
    if(NOT source IN_LIST known)
      target_sources(${target} PRIVATE "${source}")
    endif()
    set(flags ${arg_FLAGS})
    set(reads ${HEROES4_EXACT_INPUTS})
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
endfunction()

# heroes4_compiler(<target> <variable>)
#
# The target was compiled with another compiler. Where the variable is empty it takes the usual one: only the exact build needs both.
function(heroes4_compiler target variable)
  if(NOT ${variable})
    if(HOMM4_EXACT)
      message(FATAL_ERROR "HOMM4_EXACT needs ${variable} for ${target}.")
    endif()
    return()
  endif()
  if(HOMM4_VC6WINE_SHIMS)
    set(launcher "${CMAKE_COMMAND}" -E env "VC6WINE_MSVC_DIR=${${variable}}" "VC6WINE_OLDER=1")
    set_target_properties(${target} PROPERTIES C_COMPILER_LAUNCHER "${launcher}" CXX_COMPILER_LAUNCHER "${launcher}")
  endif()
endfunction()

# heroes4_resources(<target> <script>)
function(heroes4_resources target script)
  target_sources(${target} PRIVATE "${script}")
  set_source_files_properties("${script}" PROPERTIES COMPILE_OPTIONS "/i;${HOMM4_RETAIL_DIR}" OBJECT_DEPENDS "${HEROES4_PICTURES}")
endfunction()

# heroes4_link(<target> OPTIONS <option>... LIBRARIES <file or target>...)
function(heroes4_link target)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "OPTIONS;LIBRARIES")
  set_target_properties(${target} PROPERTIES OUTPUT_NAME heroes4 LINKER_LANGUAGE CXX)
  add_dependencies(${target} retail_inputs)
  if(HOMM4_EXACT)
    target_link_libraries(${target} PRIVATE "${HOMM4_RETAIL_DIR}/called.obj")
  else()
    list(REMOVE_ITEM arg_LIBRARIES haw32m.lib)      # SmartHeap: src/libraries stands in for it
  endif()
  foreach(library IN LISTS arg_LIBRARIES)
    if(library IN_LIST HEROES4_MADE_LIBRARIES)
      set(library "${HOMM4_RETAIL_DIR}/${library}")
    endif()
    target_link_libraries(${target} PRIVATE "${library}")
  endforeach()
  target_link_options(${target} PRIVATE ${arg_OPTIONS})
  set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS ${_heroes4_libraries})
  if(HOMM4_LINK_MAP OR HOMM4_EXACT)
    target_link_options(${target} PRIVATE "/map:$<TARGET_FILE_DIR:${target}>/heroes4.map")
  endif()
endfunction()
