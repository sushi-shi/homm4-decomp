# Heroes of Might and Magic IV Complete 3.0: heroes4.exe, built with Visual
# C++ 6.0 SP5 like the original. README.md, "Build", has the details.
#
# Linux (Wine; cmake/vc6-wine.cmake is selected on a non-Windows host):
#   cmake -G Ninja -S . -B build -DHOMM4_MSVC_DIR=... -DHOMM4_DIRECTX_DIR=...
#   cmake --build build
# Windows (from a Visual C++ 6.0 command prompt with the DirectX 8.0 SDK):
#   cmake -G Ninja -S . -B build
#   cmake --build build

cmake_minimum_required(VERSION 3.20)

option(HOMM4_EXACT "Build the original, byte for byte (docs/exact-build.md); needs Wine and your heroes4.exe" OFF)
if(HOMM4_EXACT AND CMAKE_HOST_WIN32)
  message(FATAL_ERROR "HOMM4_EXACT needs the Wine toolchain on Linux.")
endif()

if(NOT CMAKE_TOOLCHAIN_FILE AND NOT CMAKE_HOST_WIN32)
  set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/cmake/vc6-wine.cmake")
endif()
set(CMAKE_USER_MAKE_RULES_OVERRIDE "${CMAKE_CURRENT_LIST_DIR}/cmake/vc6-rules.cmake")

project(Heroes4 LANGUAGES C CXX RC)

if(NOT MSVC_VERSION EQUAL 1200)
  message(WARNING "This is Visual C++ 6.0 code; the compiler is ${CMAKE_CXX_COMPILER_ID} "
                  "${CMAKE_CXX_COMPILER_VERSION}.")
endif()

find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)

set(HOMM4_GAME_EXE "$ENV{HOMM4_GAME_EXE}" CACHE FILEPATH
    "Your heroes4.exe, for its pictures; empty for grey ones")
set(HOMM4_RETAIL_DIR "${CMAKE_BINARY_DIR}/retail")
option(HOMM4_LINK_MAP "Write heroes4.map beside the program" OFF)
option(HOMM4_FIX_BUGS "Fix the bugs of the original that docs/optional-fixes.md lists" OFF)
add_compile_definitions("HOMM4_FIX_BUGS=$<BOOL:${HOMM4_FIX_BUGS}>")

include(cmake/heroes4.cmake)
add_subdirectory(src)
