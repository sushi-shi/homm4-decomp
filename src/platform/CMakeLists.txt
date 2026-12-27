# The library behind include/platform: `hosted` on every system, and the folder of the system the build is for
# (docs/porting.md). That folder's platform.cmake, which the top CMakeLists.txt reads, gives
#   HOMM4_PLATFORM_SOURCES     its own sources
#   HOMM4_PLATFORM_LIBRARIES   the libraries of the system
#   HOMM4_PLATFORM_CXX         options for all C++ of the build
#   heroes4_program(<target>)  makes a target a program of that system

add_library(platform STATIC
  hosted/files.cpp
  hosted/host.cpp
  hosted/input_replay.cpp
  hosted/memory.cpp
  hosted/movie.cpp
  hosted/notice.cpp
  hosted/random.cpp
  hosted/runtime.cpp
  hosted/session.cpp
  hosted/settings.cpp
  hosted/sound.cpp
  hosted/task.cpp
  hosted/sdl3/audio.cpp
  hosted/sdl3/window.cpp
  hosted/ffmpeg/bink.cpp
  hosted/ffmpeg/library.cpp
  hosted/ffmpeg/mp3.cpp
  ${HOMM4_PLATFORM_SOURCES})
target_include_directories(platform PUBLIC "${PROJECT_SOURCE_DIR}/include")
# The game sees none of these: it has the one door, include/platform.
target_link_libraries(platform PRIVATE ${HOMM4_PLATFORM_LIBRARIES} zlib)
heroes4_port(platform)

# The program's entry: main starts the platform, then the game.
add_library(platform_main OBJECT hosted/main.cpp)
heroes4_port(platform_main)
