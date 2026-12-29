# Heroes of Might and Magic IV Complete 3.0 for Linux, the Mac and the browser: one build with Clang, C++20 and the host's
# standard library. docs/porting.md describes it.
#
#   cmake --preset linux && cmake --build --preset linux && ctest --preset linux
#   emcmake cmake --preset web && cmake --build --preset web
cmake_minimum_required(VERSION 3.25)
project(Heroes4 LANGUAGES C CXX)

# The original's bugs are fixed on this branch, as far as docs/optional-fixes.md lists them. OFF builds the game with them.
option(HOMM4_FIX_BUGS "Fix the bugs of the original that docs/optional-fixes.md lists" ON)
option(HOMM4_WARNINGS_AS_ERRORS "Stop at a warning in the platform library and the tests" OFF)
set(HOMM4_DATA "$ENV{HOMM4_DATA}" CACHE PATH "An installed Heroes IV Complete, for the tests that play; empty skips them")

# The system the game is built for: a folder of src/platform (docs/porting.md).
if(EMSCRIPTEN)
  set(HOMM4_PLATFORM web)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  set(HOMM4_PLATFORM mac)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(HOMM4_PLATFORM linux)
else()
  message(FATAL_ERROR "No folder in src/platform for ${CMAKE_SYSTEM_NAME} yet (docs/porting.md, Layers).")
endif()
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "^(Apple)?Clang$")
  message(FATAL_ERROR "This build needs Clang, not ${CMAKE_CXX_COMPILER_ID}: the game relies on its floating-point options.")
endif()

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build configuration" FORCE)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
add_compile_definitions("HOMM4_FIX_BUGS=$<BOOL:${HOMM4_FIX_BUGS}>")

# The game alone needs no Dear ImGui. The Nix environments and Mac build supply it.
set(HOMM4_IMGUI "$ENV{HOMM4_IMGUI}" CACHE PATH "Source folder of Dear ImGui")
set(editor_default OFF)
if(HOMM4_IMGUI)
  set(editor_default ON)
endif()
option(HOMM4_BUILD_EDITOR "Build the campaign editor alongside the game" ${editor_default})

include(CTest)
include(cmake/heroes4.cmake)
# What the build does differently for this system: its libraries, its own sources of the platform library, options
# for all C++, and heroes4_program(<target>), which makes a target a program of that system.
include("src/platform/${HOMM4_PLATFORM}/platform.cmake")
add_subdirectory(src)
add_subdirectory(tests)
