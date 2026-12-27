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
foreach(library avformat avcodec avutil)
  target_link_libraries(ffmpeg INTERFACE "${HOMM4_WEB_FFMPEG}/lib/lib${library}.a")
endforeach()
set(HOMM4_PLATFORM_LIBRARIES SDL3::SDL3 ffmpeg)
set(HOMM4_PLATFORM_SOURCES web/data.cpp web/flow.cpp web/page.cpp web/system.cpp web/writer.cpp)

# C++ exceptions are caught through JavaScript, the kind of exception handling that Asyncify can unwind through
# (docs/porting.md).
set(HOMM4_PLATFORM_CXX -fexceptions)

# How the browser runs the game (docs/porting.md):
# - Asyncify lets the game keep its own loops. The program returns to the browser at its waits (web/system.cpp) and
#   while a piece of an installed file is on its way (web/data.cpp), and the game's tasks are fibers on the same
#   mechanism (web/flow.cpp).
# - No threads, so the page needs no special headers of its server.
# - Memory grows as the game needs it, up to 2 GiB, so that no address reads as negative where the game keeps one
#   in a signed number.
# - The installed game is mounted from web/library.js, and the player's folder is IndexedDB.
add_library(web_link INTERFACE)
target_link_options(web_link INTERFACE
  -fexceptions
  "SHELL:-s ASYNCIFY=1"
  "SHELL:-s ASYNCIFY_STACK_SIZE=1048576"
  "SHELL:-s STACK_SIZE=1048576"
  "SHELL:-s INITIAL_MEMORY=268435456"
  "SHELL:-s ALLOW_MEMORY_GROWTH=1"
  "SHELL:-s MAXIMUM_MEMORY=2147483648"
  "SHELL:-s ENVIRONMENT=web"
  "SHELL:-s EXIT_RUNTIME=1"
  "SHELL:-s INVOKE_RUN=0"
  "SHELL:-s FORCE_FILESYSTEM=1"
  "SHELL:-s EXPORTED_RUNTIME_METHODS=callMain,ccall,FS,IDBFS,ENV,addRunDependency,removeRunDependency,getExceptionMessage,decrementExceptionRefcount"
  -lidbfs.js
  # The names of the functions, for the stacks in the browser's console.
  --profiling-funcs
  "SHELL:--js-library ${PROJECT_SOURCE_DIR}/web/library.js"
  "SHELL:-Wl,--wrap=__wasi_fd_read,--wrap=__wasi_fd_pread,--wrap=__wasi_proc_exit,--wrap=exit")
set_property(TARGET web_link APPEND PROPERTY INTERFACE_LINK_DEPENDS "${PROJECT_SOURCE_DIR}/web/library.js")

# <name>.html, .js and .wasm: the page of web/shell.html.
function(heroes4_program target)
  target_link_libraries(${target} PRIVATE web_link)
  set_target_properties(${target} PROPERTIES SUFFIX ".html")
  target_link_options(${target} PRIVATE "SHELL:--shell-file ${PROJECT_SOURCE_DIR}/web/shell.html")
  set_property(TARGET ${target} APPEND PROPERTY LINK_DEPENDS "${PROJECT_SOURCE_DIR}/web/shell.html")
endfunction()
