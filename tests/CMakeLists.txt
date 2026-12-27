# The few tests that guard a contract (docs/porting.md).

# What the platform promises without an installed game: the runtime's names, the random sequence.
add_executable(homm4_platform_tests platform.cpp)
target_link_libraries(homm4_platform_tests PRIVATE platform)
heroes4_port(homm4_platform_tests)
add_test(NAME platform COMMAND homm4_platform_tests)

# Every sound, piece of music and film of the installed game opens and decodes. It looks into the platform library
# for a film's sound track.
add_executable(homm4_sound_files sound_files.cpp)
target_link_libraries(homm4_sound_files PRIVATE platform zlib)
target_include_directories(homm4_sound_files PRIVATE "${PROJECT_SOURCE_DIR}/src/platform/hosted")
heroes4_port(homm4_sound_files)
if(HOMM4_DATA)
  add_test(NAME sound_files COMMAND homm4_sound_files "${HOMM4_DATA}")
endif()
