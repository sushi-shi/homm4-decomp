# The game has one door to the system: include/platform (docs/porting.md, "The rules of the interface"). This
# script fails when a file goes around it:
#
#   the game, include/platform            only headers of the C and C++ standard and their own; so the tests that
#                                         stand in the game's place or check its records
#   src/platform/hosted                   also SDL3, FFmpeg, zlib and the files of POSIX, which Linux and the
#                                         browser have alike; so the tests that look into that library
#   all of them                           no #if that asks for a system or a compiler
#
# Only the platform implementation folders for each system may name it.
#
#   cmake -DSOURCE=<root of the tree> -P one_door.cmake
set(standard
  # C
  assert.h ctype.h errno.h float.h limits.h math.h memory.h stdarg.h stddef.h stdint.h stdio.h stdlib.h string.h time.h
  # C++
  algorithm array bitset cassert cctype cerrno cfloat charconv chrono climits cmath cstdarg cstddef cstdint cstdio cstdlib cstring ctime deque
  exception filesystem fstream functional ios iosfwd iostream iterator limits list map memory mutex new numeric optional
  ostream queue set span sstream stdexcept streambuf string string_view strstream system_error tuple type_traits typeinfo utility
  variant vector)
set(hosted_too imgui_internal.h imgui_impl_sdl3.h imgui_impl_sdlrenderer3.h imgui.h dirent.h fcntl.h strings.h sys/stat.h unistd.h zlib.h)
set(hosted_folders SDL3 libavcodec libavformat libavutil)
set(system_names "_WIN32|WIN32|_MSC_VER|__linux__|__unix__|__APPLE__|__ANDROID__|__EMSCRIPTEN__|__GNUC__|__clang__")

set(problems "")
function(check_files kind)
  foreach(file IN LISTS ARGN)
    file(STRINGS "${file}" lines REGEX "^[ \t]*#[ \t]*(include[ \t]*<|if|elif)")
    file(RELATIVE_PATH name "${SOURCE}" "${file}")
    foreach(line IN LISTS lines)
      if(line MATCHES "#[ \t]*include[ \t]*<([^>]+)>")
        set(header "${CMAKE_MATCH_1}")
        string(REGEX REPLACE "/.*" "" folder "${header}")
        if(header IN_LIST standard)
        elseif(kind STREQUAL "hosted" AND (header IN_LIST hosted_too OR folder IN_LIST hosted_folders))
        else()
          string(APPEND problems "  ${name}: <${header}> is the system's own\n")
        endif()
      elseif(name STREQUAL "include/game/fixed_ints.h")
        # The engine branch shares this one header, and Visual C++ 6.0 has no <stdint.h>.
      elseif(line MATCHES "(^|[^A-Za-z0-9_])(${system_names})([^A-Za-z0-9_]|$)")
        string(APPEND problems "  ${name}: ${line}\n")
      endif()
    endforeach()
  endforeach()
  set(problems "${problems}" PARENT_SCOPE)
endfunction()

file(GLOB tests_of_the_door "${SOURCE}/tests/editor/*.cpp")
list(APPEND tests_of_the_door "${SOURCE}/tests/editor_test.cpp" "${SOURCE}/tests/editor_test.h"
     "${SOURCE}/tests/campaign_files.cpp" "${SOURCE}/tests/engine_types.cpp" "${SOURCE}/tests/platform.cpp"
     "${SOURCE}/tests/window.cpp")
file(GLOB_RECURSE game "${SOURCE}/src/game/*.cpp" "${SOURCE}/src/game/*.h" "${SOURCE}/include/game/*.h"
     "${SOURCE}/include/platform/*.h")
foreach(folder campaign_editor editor dialogs editor_resources)
  file(GLOB_RECURSE editor_files "${SOURCE}/include/${folder}/*.h" "${SOURCE}/src/${folder}/*.cpp"
       "${SOURCE}/src/${folder}/*.h")
  list(APPEND game ${editor_files})
endforeach()
list(APPEND game ${tests_of_the_door})
file(GLOB_RECURSE hosted "${SOURCE}/src/platform/hosted/*.cpp" "${SOURCE}/src/platform/hosted/*.h"
     "${SOURCE}/tests/*.cpp")
list(REMOVE_ITEM hosted ${tests_of_the_door})
check_files(game ${game})
check_files(hosted ${hosted})
if(problems)
  message(FATAL_ERROR "These go around include/platform (docs/porting.md, The rules of the interface):\n${problems}")
endif()
list(LENGTH game game_count)
list(LENGTH hosted hosted_count)
message(STATUS "${game_count} files of the game and ${hosted_count} of the hosted library keep to the one door")
