# The functions that src/CMakeLists.txt and src/game/CMakeLists.txt call. Those two files list every source with its own flags, in
# the order in which the original was linked.
#
# The variables HEROES4_... that the functions read are the game's here. cmake/campaign_editor.cmake sets those of the campaign editor.

set(HEROES4_PROGRAM heroes4)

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
set(_heroes4_compile /nologo /c /Zl)
set(_heroes4_link /nologo /dll /noentry /link50compat)
if(HOMM4_CXX17)
  set(_heroes4_compile --target=${CMAKE_C_COMPILER_TARGET} /nologo /c /Zl)
  set(_heroes4_link /nologo /dll /noentry /machine:x86 /safeseh:no)
endif()
foreach(_heroes4_source vendor/bink-1.0j/binkw32 vendor/miles-6.1c/mss32)
  get_filename_component(_heroes4_library "${_heroes4_source}" NAME)
  set(_heroes4_source "${PROJECT_SOURCE_DIR}/${_heroes4_source}")
  set(_heroes4_out "${CMAKE_BINARY_DIR}/libraries")
  file(MAKE_DIRECTORY "${_heroes4_out}")
  set(_heroes4_names "")
  set(_heroes4_def "")
  set(_heroes4_plain "")
  if(EXISTS "${_heroes4_source}.def")
    set(_heroes4_def "${_heroes4_source}.def")
    set(_heroes4_names "/def:${_heroes4_def}")
    if(HOMM4_CXX17)
      # lld-link would write two imports for a function of the .def file: tools/clang_imports.py
      set(_heroes4_names "")
      set(_heroes4_plain COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tools/clang_imports.py" --def "${_heroes4_def}"
                         --library "${_heroes4_out}/${_heroes4_library}.lib")
    endif()
  endif()
  add_custom_command(
    OUTPUT "${_heroes4_out}/${_heroes4_library}.lib"
    COMMAND "${CMAKE_C_COMPILER}" ${_heroes4_compile} "/Fo${_heroes4_out}/${_heroes4_library}.obj" "${_heroes4_source}.c"
    COMMAND "${CMAKE_LINKER}" ${_heroes4_link} ${_heroes4_names} "/out:${_heroes4_out}/${_heroes4_library}.dll"
            "/implib:${_heroes4_out}/${_heroes4_library}.lib" "${_heroes4_out}/${_heroes4_library}.obj"
    ${_heroes4_plain}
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

# heroes4_compile(<target> FLAGS <flag>... SOURCES <file>...)
#
# Adds the sources and gives each exactly these flags. A later call for a source of the target only changes its flags.
# Clang gets them without the precompiled header and with its own way to say /GX, which cmake/clang-sdk.cmake gives to all.
function(heroes4_compile target)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "FLAGS;SOURCES")
  set(header "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/${target}.dir/precompiled.pch")
  get_target_property(known ${target} SOURCES)
  foreach(source IN LISTS arg_SOURCES)
    set(reads "")
    if(NOT source IN_LIST known)
      target_sources(${target} PRIVATE "${source}")
    endif()
    set(flags ${arg_FLAGS})
    set(writes "")
    if(HOMM4_CXX17)
      list(FILTER flags EXCLUDE REGEX "^/(Yu|Yc|GX$)")
    elseif(flags MATCHES "(^|;)/Yu")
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

# heroes4_resources(<target> <script>)
function(heroes4_resources target script)
  if(HOMM4_CXX17)
    set(res "${CMAKE_CURRENT_BINARY_DIR}/${target}.res")
    set(helper "${PROJECT_SOURCE_DIR}/tools/clang_rc.py")
    set(rc "${CMAKE_CURRENT_SOURCE_DIR}/${script}")
    add_custom_command(OUTPUT "${res}"
      COMMAND "${Python3_EXECUTABLE}" "${helper}" --rc "${HOMM4_LLVM_RC}" --sdk "${HOMM4_SDK}" --pictures "${HOMM4_RETAIL_DIR}"
              --input "${rc}" --output "${res}"
      DEPENDS "${rc}" "${helper}" ${HEROES4_RESOURCES} VERBATIM)
    set_source_files_properties("${res}" PROPERTIES EXTERNAL_OBJECT TRUE)
    target_sources(${target} PRIVATE "${res}")
  else()
    target_sources(${target} PRIVATE "${script}")
    set(options "")
    foreach(folder IN LISTS HEROES4_RESOURCE_FOLDERS)
      list(APPEND options /i "${folder}")
    endforeach()
    set_source_files_properties("${script}" PROPERTIES COMPILE_OPTIONS "${options}" OBJECT_DEPENDS "${HEROES4_RESOURCES}")
  endif()
endfunction()

# heroes4_link(<target> OPTIONS <option>... LIBRARIES <file or target>...)
function(heroes4_link target)
  cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "OPTIONS;LIBRARIES")
  set_target_properties(${target} PROPERTIES OUTPUT_NAME ${HEROES4_PROGRAM} LINKER_LANGUAGE CXX)
  add_dependencies(${target} ${HEROES4_INPUTS})
  if(HOMM4_CXX17)
    target_sources(${target} PRIVATE $<TARGET_OBJECTS:Win32Runtime> "${HOMM4_SDK}/lib/wincrt0.obj")
    target_link_libraries(${target} PRIVATE "${HOMM4_SDK}/lib/vcruntime140.lib")
  endif()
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
  if(HOMM4_LINK_MAP)
    target_link_options(${target} PRIVATE "/map:$<TARGET_FILE_DIR:${target}>/${HEROES4_PROGRAM}.map")
  endif()
endfunction()
