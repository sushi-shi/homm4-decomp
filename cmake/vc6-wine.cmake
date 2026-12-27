# CMake toolchain file: Visual C++ 6.0 SP5 under Wine, for building on Linux (the top-level CMakeLists.txt selects it on a
# non-Windows host).
#
#   HOMM4_MSVC_DIR       Visual C++ 6.0 SP5: the folder with bin/, include/ and lib/
#   HOMM4_DIRECTX_DIR    the DirectX 8.0 SDK: the folder with include/ and lib/, searched ahead of Visual C++
#
# Each of them can also be set in the environment. The compiler, linker, librarian and resource compiler are small scripts in the
# build directory that run cmake/vc6-wine.py. It needs wine and python3 on PATH. WINEPREFIX selects the prefix.

set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86)

# try_compile projects read this file again: hand them the scripts.
list(APPEND CMAKE_TRY_COMPILE_PLATFORM_VARIABLES HOMM4_VC6WINE_SHIMS)

if(NOT HOMM4_VC6WINE_SHIMS)
  set(HOMM4_MSVC_DIR "$ENV{HOMM4_MSVC_DIR}" CACHE PATH "Visual C++ 6.0 SP5 (bin, include, lib)")
  set(HOMM4_DIRECTX_DIR "$ENV{HOMM4_DIRECTX_DIR}" CACHE PATH "The DirectX 8.0 SDK (include, lib)")
  foreach(_homm4_folder "${HOMM4_MSVC_DIR}/bin" "${HOMM4_DIRECTX_DIR}/include")
    if(NOT IS_DIRECTORY "${_homm4_folder}")
      message(FATAL_ERROR "There is no ${_homm4_folder}: pass -DHOMM4_MSVC_DIR=... and -DHOMM4_DIRECTX_DIR=...")
    endif()
  endforeach()
  find_program(HOMM4_WINE wine REQUIRED)
  find_program(HOMM4_PYTHON NAMES python3 python REQUIRED)

  set(HOMM4_VC6WINE_SHIMS "${CMAKE_BINARY_DIR}/vc6-wine")
  file(MAKE_DIRECTORY "${HOMM4_VC6WINE_SHIMS}")
  # These values are written literally into the shell scripts below.
  function(_homm4_shell_value output value)
    string(REPLACE "'" "'\\''" value "${value}")
    set("${output}" "'${value}'" PARENT_SCOPE)
  endfunction()
  _homm4_shell_value(_msvc "${HOMM4_MSVC_DIR}")
  _homm4_shell_value(_directx "${HOMM4_DIRECTX_DIR}")
  _homm4_shell_value(_python "${HOMM4_PYTHON}")
  _homm4_shell_value(_driver "${CMAKE_CURRENT_LIST_DIR}/vc6-wine.py")
  foreach(_homm4_tool cl link lib rc)
    file(WRITE "${HOMM4_VC6WINE_SHIMS}/${_homm4_tool}"
"#!/bin/sh
# Written by cmake/vc6-wine.cmake for Visual C++ 6.0 under Wine.
VC6WINE_MSVC_DIR=${_msvc}
VC6WINE_DIRECTX_DIR=${_directx}
export VC6WINE_MSVC_DIR VC6WINE_DIRECTX_DIR
exec ${_python} -B ${_driver} ${_homm4_tool} \"\$@\"
")
    file(CHMOD "${HOMM4_VC6WINE_SHIMS}/${_homm4_tool}"
         PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
  endforeach()
endif()

set(CMAKE_C_COMPILER "${HOMM4_VC6WINE_SHIMS}/cl")
set(CMAKE_CXX_COMPILER "${HOMM4_VC6WINE_SHIMS}/cl")
set(CMAKE_RC_COMPILER "${HOMM4_VC6WINE_SHIMS}/rc")
set(CMAKE_LINKER "${HOMM4_VC6WINE_SHIMS}/link" CACHE FILEPATH "" FORCE)
set(CMAKE_AR "${HOMM4_VC6WINE_SHIMS}/lib" CACHE FILEPATH "" FORCE)
set(CMAKE_MT "" CACHE FILEPATH "" FORCE)

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
