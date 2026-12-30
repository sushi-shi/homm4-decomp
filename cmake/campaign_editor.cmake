# What src/campaign_editor/CMakeLists.txt needs besides cmake/heroes4.cmake. Its variables hold for that folder alone, where the
# functions of heroes4.cmake read them.
#
#   campaign_editor.exe, yours --tools/retail_inputs.py--> retail/campaign_editor/res/       icons, bitmaps, cursors, the type library
#                                                          retail/campaign_editor/*.lib      Objective Toolkit, which it was linked with
#   public repositories ------tools/editor_headers.py----> retail/campaign_editor/headers/   the headers of Objective Toolkit

if(NOT EXISTS "${HOMM4_EDITOR_EXE}")
  message(FATAL_ERROR "HOMM4_EDITOR_EXE: there is no ${HOMM4_EDITOR_EXE}")
endif()
if(HOMM4_VC6WINE_SHIMS AND NOT IS_DIRECTORY "${HOMM4_MSVC_DIR}/mfc/INCLUDE")
  message(FATAL_ERROR "The campaign editor needs MFC: there is no ${HOMM4_MSVC_DIR}/mfc/INCLUDE.")
endif()

set(HEROES4_PROGRAM campaign_editor)
set(HEROES4_CUT "${HOMM4_RETAIL_DIR}/campaign_editor")

# The headers, before anything is compiled. A folder that has them already is only checked.
set(HOMM4_EDITOR_HEADERS "$ENV{HOMM4_EDITOR_HEADERS}" CACHE PATH "A folder with the headers of Objective Toolkit; empty to fetch them with git")
set(_editor_headers "${HEROES4_CUT}/headers")
set(_editor_given "")
if(HOMM4_EDITOR_HEADERS)
  set(_editor_given --from "${HOMM4_EDITOR_HEADERS}")
endif()
execute_process(COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tools/editor_headers.py" --out "${_editor_headers}" ${_editor_given}
                RESULT_VARIABLE _editor_result)
if(NOT _editor_result EQUAL 0)
  message(FATAL_ERROR "The campaign editor needs the headers of Objective Toolkit: git could not fetch them, or HOMM4_EDITOR_HEADERS has others.")
endif()

# The libraries, which src/campaign_editor/CMakeLists.txt names, and the list of all files, which retail_inputs.py writes last.
set(_editor_taken "${HEROES4_CUT}/taken.txt")
set(_editor_libraries ${CAMPAIGN_EDITOR_CUT})
list(TRANSFORM _editor_libraries PREPEND "${HEROES4_CUT}/")
file(GLOB _editor_inputs CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/tools/heroes4/*.py" "${PROJECT_SOURCE_DIR}/cmake/campaign_editor/toolkit-*.tsv"
     "${PROJECT_SOURCE_DIR}/vendor/objective-toolkit/resources/*.rc")
add_custom_command(
  OUTPUT "${_editor_taken}" ${_editor_libraries}
  COMMAND "${Python3_EXECUTABLE}" -B "${PROJECT_SOURCE_DIR}/tools/retail_inputs.py" --editor "${HOMM4_EDITOR_EXE}" --out "${HOMM4_RETAIL_DIR}"
  DEPENDS "${PROJECT_SOURCE_DIR}/tools/retail_inputs.py" ${_editor_inputs} "${CMAKE_CURRENT_SOURCE_DIR}/campaign_editor.rc" "${HOMM4_EDITOR_EXE}"
  COMMENT "Taking Objective Toolkit and the pictures out of campaign_editor.exe" VERBATIM)
add_custom_target(campaign_editor_inputs DEPENDS "${_editor_taken}")
set(HEROES4_INPUTS campaign_editor_inputs)
set(HEROES4_INPUT_FILES "${_editor_taken}" ${_editor_libraries})
set(HEROES4_RESOURCES "${_editor_taken}")
set(HEROES4_RESOURCE_FOLDERS "${CMAKE_CURRENT_SOURCE_DIR}" "${HEROES4_CUT}" "${PROJECT_SOURCE_DIR}/vendor/objective-toolkit/resources")
if(HOMM4_VC6WINE_SHIMS)
  # The scripts in the build directory look for libraries with MFC's when they link this program.
  list(PREPEND HEROES4_RESOURCE_FOLDERS "${HOMM4_MSVC_DIR}/mfc/INCLUDE")
endif()

# heroes4_mfc(<target>)
#
# The target can read the headers of MFC and of Objective Toolkit. On Windows the command prompt of Visual C++ names the folder of the
# first.
function(heroes4_mfc target)
  if(HOMM4_VC6WINE_SHIMS)
    target_include_directories(${target} PRIVATE "${HOMM4_MSVC_DIR}/mfc/INCLUDE")
  endif()
  target_include_directories(${target} PRIVATE "${HEROES4_CUT}/headers/atl" "${HEROES4_CUT}/headers/stingray")
endfunction()

# heroes4_library(<target> <name>)
#
# A library that the game has, too, with other options. It keeps its name, in a folder of its own.
function(heroes4_library target name)
  set_target_properties(${target} PROPERTIES OUTPUT_NAME ${name} ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/libraries")
endfunction()
