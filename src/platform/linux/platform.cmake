# Linux: the system's SDL3 and FFmpeg.
find_package(SDL3 REQUIRED CONFIG COMPONENTS SDL3-shared)
find_package(Threads REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET libavformat libavcodec libavutil)
set(HOMM4_PLATFORM_LIBRARIES SDL3::SDL3 PkgConfig::FFMPEG Threads::Threads)
include("${CMAKE_CURRENT_LIST_DIR}/../desktop/sources.cmake")
set(HOMM4_PLATFORM_SOURCES linux/exit.cpp linux/system.cpp ${HOMM4_DESKTOP_SOURCES})
set(HOMM4_PLATFORM_CXX "")

# The game's zlib 1.1.3 stays inside the program. Exported, its inflate and deflate would take the place of the
# system's zlib in the shared libraries that use it, such as FFmpeg.
function(heroes4_program target)
  # Every exit() of the program takes the window down first (linux/exit.cpp).
  target_link_options(${target} PRIVATE "LINKER:--exclude-libs,libzlib.a" "LINKER:--wrap=exit")
endfunction()
