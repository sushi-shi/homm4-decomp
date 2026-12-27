# The few tests that guard a contract (docs/porting.md).

# The one door: nothing but the platform's own folders names a system or its headers.
add_test(NAME one_door
  COMMAND "${CMAKE_COMMAND}" "-DSOURCE=${PROJECT_SOURCE_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/one_door.cmake")

# What the platform promises without an installed game: the runtime's names, the random sequence.
add_executable(homm4_platform_tests platform.cpp)
target_link_libraries(homm4_platform_tests PRIVATE platform)
heroes4_port(homm4_platform_tests)
heroes4_program(homm4_platform_tests)

# The window, the screen, the input of a replay, the clock, the tasks, the files and the settings, through the same
# door as the game: a small program in the game's place, without a window on the host's screen.
add_executable(homm4_window window.cpp $<TARGET_OBJECTS:platform_main>)
target_link_libraries(homm4_window PRIVATE platform)
heroes4_port(homm4_window)
heroes4_program(homm4_window)

# What the game's options promise about numbers with a point: checked when this file compiles, with those options.
add_library(homm4_float_types OBJECT float_types.cpp)
heroes4_game(homm4_float_types)

# A page's programs run in a browser, which the browser's own test starts.
if(HOMM4_PLATFORM STREQUAL "web")
  return()
endif()

add_test(NAME platform COMMAND homm4_platform_tests)
add_test(NAME window
  COMMAND "${CMAKE_COMMAND}" "-DPROGRAM=$<TARGET_FILE:homm4_window>"
          "-DREPLAY=${CMAKE_CURRENT_SOURCE_DIR}/replay/window.replay" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/window"
          "-DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/replay/window.txt" "-DARGUMENTS=one;two=2"
          -P "${CMAKE_CURRENT_SOURCE_DIR}/replay.cmake")

# Every sound, piece of music and film of the installed game opens and decodes. It looks into the platform library
# for a film's sound track.
add_executable(homm4_sound_files sound_files.cpp)
target_link_libraries(homm4_sound_files PRIVATE platform zlib)
target_include_directories(homm4_sound_files PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/hosted")
heroes4_port(homm4_sound_files)
heroes4_program(homm4_sound_files)
if(HOMM4_DATA)
  add_test(NAME sound_files COMMAND homm4_sound_files "${HOMM4_DATA}")
endif()
