# Heroes of Might and Magic IV Complete 3.0: heroes4.exe, built with Visual
# C++ 6.0 SP5 like the original, or as C++17 with Clang and the library of
# Visual C++ 6.0, and, if you have the original, its campaign_editor.exe,
# built with Visual C++ 6.0 alone. README.md, "Build", has the details.
#
# Linux (Wine; cmake/vc6-wine.cmake is selected on a non-Windows host):
#   cmake -G Ninja -S . -B build -DHOMM4_MSVC_DIR=... -DHOMM4_DIRECTX_DIR=...
#   cmake --build build
#   (the targets are Heroes4 and, with -DHOMM4_EDITOR_EXE=..., CampaignEditor)
# Windows (from a Visual C++ 6.0 command prompt with the DirectX 8.0 SDK):
#   cmake -G Ninja -S . -B build
#   cmake --build build
# C++17 (clang-cl, lld-link and the other tools of LLVM on PATH):
#   cmake -G Ninja -S . -B build/cxx17 -DHOMM4_CXX17=ON -DHOMM4_MSVC_DIR=... -DHOMM4_DIRECTX_DIR=...
#   cmake --build build/cxx17

cmake_minimum_required(VERSION 3.20)

option(HOMM4_CXX17 "Build with clang-cl in C++17 mode and the library of Visual C++ 6.0" OFF)

if(HOMM4_CXX17)
  set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/cmake/clang-cl.cmake")
elseif(NOT CMAKE_TOOLCHAIN_FILE AND NOT CMAKE_HOST_WIN32)
  set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_LIST_DIR}/cmake/vc6-wine.cmake")
endif()
set(CMAKE_USER_MAKE_RULES_OVERRIDE "${CMAKE_CURRENT_LIST_DIR}/cmake/windows-rules.cmake")

project(Heroes4 LANGUAGES C CXX)

find_package(Python3 3.11 REQUIRED COMPONENTS Interpreter)
if(HOMM4_CXX17)
  if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    message(FATAL_ERROR "Use a separate build directory for clang-cl.")
  endif()
  include(cmake/clang-sdk.cmake)
else()
  enable_language(RC)
  if(NOT MSVC_VERSION EQUAL 1200)
    message(FATAL_ERROR "Use Visual C++ 6.0, or -DHOMM4_CXX17=ON in a fresh directory.")
  endif()
endif()

set(HOMM4_GAME_EXE "$ENV{HOMM4_GAME_EXE}" CACHE FILEPATH
    "Your heroes4.exe, for its pictures; empty for grey ones")
set(HOMM4_EDITOR_EXE "$ENV{HOMM4_EDITOR_EXE}" CACHE FILEPATH
    "Your campaign_editor.exe, for its pictures and for Objective Toolkit; empty for no campaign editor")
set(HOMM4_RETAIL_DIR "${CMAKE_BINARY_DIR}/retail")
option(HOMM4_LINK_MAP "Write a map of the linker beside each program" OFF)
option(HOMM4_FIX_BUGS "Fix the bugs of the original that docs/optional-fixes.md lists" OFF)
add_compile_definitions("HOMM4_FIX_BUGS=$<BOOL:${HOMM4_FIX_BUGS}>")

include(cmake/heroes4.cmake)
add_subdirectory(src)
if(HOMM4_CXX17)
  # docs/campaign-editor.md, "With Clang", says what is missing.
  message(STATUS "No campaign editor: it is built with Visual C++ 6.0 only")
elseif(HOMM4_EDITOR_EXE)
  add_subdirectory(src/campaign_editor)
else()
  message(STATUS "No campaign editor: set HOMM4_EDITOR_EXE to your campaign_editor.exe, which has two libraries that it needs")
endif()
