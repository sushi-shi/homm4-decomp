# The library behind include/platform: `hosted` on every system, and the folder of the system the build is for
# (docs/porting.md). That folder's platform.cmake gives
#   HOMM4_PLATFORM_SOURCES     its own sources
#   HOMM4_PLATFORM_LIBRARIES   the libraries of the system
#   HOMM4_PLATFORM_CXX         options for all C++ of the build
#   heroes4_program(<target>)  makes the game a program of that system
include("${HOMM4_PLATFORM}/platform.cmake")

add_library(platform STATIC
  hosted/random.cpp
  hosted/runtime.cpp
  ${HOMM4_PLATFORM_SOURCES})
target_include_directories(platform PUBLIC "${PROJECT_SOURCE_DIR}/include")
target_link_libraries(platform PUBLIC ${HOMM4_PLATFORM_LIBRARIES})
heroes4_port(platform)
