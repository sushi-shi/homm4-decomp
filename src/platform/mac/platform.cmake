# The Mac: static SDL3 and FFmpeg inside the application, which stands alone.
set(HOMM4_LIBRARIES "" CACHE PATH "Folder with static SDL3 and FFmpeg (tools/mac/build.sh)")
find_package(Threads REQUIRED)
find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3-static
             PATHS "${HOMM4_LIBRARIES}" NO_DEFAULT_PATH)
add_library(Ffmpeg INTERFACE)
target_include_directories(Ffmpeg SYSTEM INTERFACE "${HOMM4_LIBRARIES}/include")
foreach(library avformat avcodec swresample avutil)
  target_link_libraries(Ffmpeg INTERFACE "${HOMM4_LIBRARIES}/lib/lib${library}.a")
endforeach()
set(HOMM4_PLATFORM_LIBRARIES SDL3::SDL3 Ffmpeg Threads::Threads)
include("${CMAKE_CURRENT_LIST_DIR}/../desktop/sources.cmake")
set(HOMM4_PLATFORM_SOURCES mac/system.cpp ${HOMM4_DESKTOP_SOURCES})

# A program for both kinds of processor takes no options for one, and 64-bit
# Intel processors compute with SSE2 anyway.
set(HOMM4_PLATFORM_CXX "")

# zlib 1.1.3 takes every Mac for Mac OS 9. Its users lack the name Byte, and
# zutil.h does without fdopen unless a macro has that name.
set(HOMM4_MAC_DIR "${CMAKE_CURRENT_LIST_DIR}")
function(heroes4_configure_zlib)
  target_compile_options(zlib
    PUBLIC "SHELL:-include \"${HOMM4_MAC_DIR}/zlib_byte.h\""
    PRIVATE "SHELL:-include stdio.h" -Dfdopen=fdopen)
endfunction()

# An application such as "Heroes IV.app". A Mac runs only signed programs;
# "-" signs without a developer's name, which is enough where the program was
# built. The system tells applications apart by the target's name.
set(HOMM4_MAC_PROPERTIES "${CMAKE_CURRENT_LIST_DIR}/Info.plist.in")
function(heroes4_program target)
  if(target STREQUAL "Heroes4")
    set(name "Heroes IV")
  elseif(target STREQUAL "CampaignEditor")
    set(name "Heroes IV Campaign Editor")
  else()
    return()
  endif()
  set(identifier io.github.sushi-shi.homm4)
  if(NOT target STREQUAL "Heroes4")
    string(APPEND identifier ".${target}")
  endif()
  set_target_properties(${target} PROPERTIES
    MACOSX_BUNDLE TRUE OUTPUT_NAME "${name}"
    MACOSX_BUNDLE_BUNDLE_NAME "${name}"
    MACOSX_BUNDLE_GUI_IDENTIFIER "${identifier}"
    MACOSX_BUNDLE_INFO_PLIST "${HOMM4_MAC_PROPERTIES}")
  add_custom_command(TARGET ${target} POST_BUILD
    COMMAND codesign --force --sign - "$<TARGET_BUNDLE_DIR:${target}>" VERBATIM)
endfunction()
