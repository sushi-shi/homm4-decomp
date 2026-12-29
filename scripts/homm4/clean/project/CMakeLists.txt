# Heroes of Might and Magic IV Complete 3.0: heroes4.exe and, if you have the
# original, its campaign_editor.exe, built with Visual C++ 6.0 SP5 like the
# originals. README.md, "Build", has the details.
#
# Linux (Wine; cmake/vc6-wine.cmake is selected on a non-Windows host):
#   cmake -G Ninja -S . -B build -DHOMM4_MSVC_DIR=... -DHOMM4_DIRECTX_DIR=...
#   cmake --build build
#   (the targets are Heroes4 and, with -DHOMM4_EDITOR_EXE=..., CampaignEditor)
# Windows (from a Visual C++ 6.0 command prompt with the DirectX 8.0 SDK):
#   cmake -G Ninja -S . -B build
#   cmake --build build

cmake_minimum_required(VERSION 3.20)

option(HOMM4_EXACT "Build the originals, byte for byte (docs/exact-build.md); needs Wine and your executables" OFF)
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
set(HOMM4_EDITOR_EXE "$ENV{HOMM4_EDITOR_EXE}" CACHE FILEPATH
    "Your campaign_editor.exe, for its pictures and for Objective Toolkit; empty for no campaign editor")
if(HOMM4_EXACT AND NOT HOMM4_GAME_EXE AND NOT HOMM4_EDITOR_EXE)
  message(FATAL_ERROR "HOMM4_EXACT needs HOMM4_GAME_EXE or HOMM4_EDITOR_EXE: the original's pictures, and the original to compare with.")
endif()
set(HOMM4_RETAIL_DIR "${CMAKE_BINARY_DIR}/retail")
option(HOMM4_LINK_MAP "Write a map of the linker beside each program" OFF)

include(cmake/heroes4.cmake)
if(HOMM4_EXACT AND NOT HOMM4_GAME_EXE)
  add_subdirectory(src EXCLUDE_FROM_ALL)   # the campaign editor alone
else()
  add_subdirectory(src)
endif()
if(HOMM4_EDITOR_EXE)
  add_subdirectory(src/campaign_editor)
else()
  message(STATUS "No campaign editor: set HOMM4_EDITOR_EXE to your campaign_editor.exe, which has two libraries that it needs")
endif()
