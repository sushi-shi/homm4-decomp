# The browser, with Emscripten's toolchain. The flake's web shell and app name both libraries (CMakePresets.json).
# The toolchain searches only its own system root, so they are named here rather than found.
set(HOMM4_WEB_SDL3 "$ENV{HOMM4_WEB_SDL3}" CACHE PATH "SDL3 built with Emscripten")
set(HOMM4_WEB_FFMPEG "$ENV{HOMM4_WEB_FFMPEG}" CACHE PATH "FFmpeg built with Emscripten")
if(NOT EXISTS "${HOMM4_WEB_SDL3}/lib/cmake/SDL3" OR NOT EXISTS "${HOMM4_WEB_FFMPEG}/lib/libavcodec.a")
  message(FATAL_ERROR "The browser build needs Emscripten builds of SDL3 and FFmpeg: "
    "set HOMM4_WEB_SDL3 and HOMM4_WEB_FFMPEG, or use `nix develop .#web`.")
endif()
find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3-static
             PATHS "${HOMM4_WEB_SDL3}/lib/cmake/SDL3" NO_DEFAULT_PATH NO_CMAKE_FIND_ROOT_PATH)
add_library(ffmpeg INTERFACE)
target_include_directories(ffmpeg SYSTEM INTERFACE "${HOMM4_WEB_FFMPEG}/include")
foreach(library avformat avcodec swresample avutil)
  target_link_libraries(ffmpeg INTERFACE "${HOMM4_WEB_FFMPEG}/lib/lib${library}.a")
endforeach()
set(HOMM4_PLATFORM_LIBRARIES SDL3::SDL3 ffmpeg)
set(HOMM4_PLATFORM_SOURCES)

# C++ exceptions are caught through JavaScript, the kind of exception handling that Asyncify can unwind through
# (docs/porting.md).
set(HOMM4_PLATFORM_CXX -fexceptions)

# heroes4.html, .js and .wasm.
function(heroes4_program target)
  target_link_options(${target} PRIVATE -fexceptions)
  set_target_properties(${target} PROPERTIES SUFFIX ".html")
endfunction()
