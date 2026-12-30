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

# A page's programs run in a browser. The game's page is played in a headless Chromium with the sound muted: a new
# game with two turns and a save, then the page loaded again and that save loaded, then the page as a player
# starts it, with a real click and key. Without an installed game or a Chromium the test says so and passes.
if(HOMM4_PLATFORM STREQUAL "web")
  set(HOMM4_CHROMIUM "$ENV{HOMM4_CHROMIUM}" CACHE FILEPATH "A Chromium for the browser's test; empty skips it")
  find_program(HOMM4_NODE node REQUIRED)
  add_test(NAME browser
    COMMAND "${HOMM4_NODE}" "${PROJECT_SOURCE_DIR}/web/test/browser-test.mjs" --page "$<TARGET_FILE_DIR:Heroes4>"
            --data "${HOMM4_DATA}" --chromium "${HOMM4_CHROMIUM}" --work "${CMAKE_CURRENT_BINARY_DIR}/browser"
            --run "new-game=${CMAKE_CURRENT_SOURCE_DIR}/replay/browser/new-game.replay"
            --saved "new-game=games/browser.h4s" --differ "new-game=00-menu,01-map"
            --run "load-game=${CMAKE_CURRENT_SOURCE_DIR}/replay/browser/load-game.replay"
            --differ "load-game=01-menu,02-loaded" --input)
  if(HOMM4_BUILD_EDITOR)
    add_test(NAME browser_editor
      COMMAND "${HOMM4_NODE}" "${PROJECT_SOURCE_DIR}/web/test/browser-test.mjs" --page "$<TARGET_FILE_DIR:CampaignEditor>"
              --data "${HOMM4_DATA}" --chromium "${HOMM4_CHROMIUM}" --work "${CMAKE_CURRENT_BINARY_DIR}/browser-editor"
              --editor)
    set_tests_properties(browser_editor PROPERTIES TIMEOUT 360 SKIP_REGULAR_EXPRESSION "skipped:")
  endif()
  set_tests_properties(browser PROPERTIES TIMEOUT 1800 SKIP_REGULAR_EXPRESSION "skipped:")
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

if(HOMM4_BUILD_EDITOR AND HOMM4_DATA)
  add_executable(homm4_campaign_files campaign_files.cpp $<TARGET_OBJECTS:platform_main>)
  heroes4_game(homm4_campaign_files)
  target_link_libraries(homm4_campaign_files PRIVATE CampaignModel)
  heroes4_program(homm4_campaign_files)
  add_test(NAME campaign_files COMMAND homm4_campaign_files)
  # Each file of tests/editor is a test (editor_test.h).
  file(GLOB editor_tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/editor/*.cpp")
  add_executable(homm4_editor_tests editor_test.cpp editor_pictures.cpp ${editor_tests} $<TARGET_OBJECTS:platform_main>)
  heroes4_game(homm4_editor_tests)
  target_include_directories(homm4_editor_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
  # SDL for the keys and the pointer of editor_pictures.cpp.
  target_link_libraries(homm4_editor_tests PRIVATE CampaignWindow CampaignModel SDL3::SDL3)
  heroes4_program(homm4_editor_tests)
  foreach(file IN LISTS editor_tests)
    cmake_path(GET file STEM name)
    add_test(NAME editor_${name} COMMAND homm4_editor_tests ${name})
    set_tests_properties(editor_${name} PROPERTIES TIMEOUT 120
      ENVIRONMENT "HOMM4_DATA=${HOMM4_DATA};HOMM4_USER_DATA=${CMAKE_CURRENT_BINARY_DIR}/editor-player/${name};HOMM4_INPUT_RECORD=off;SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
  endforeach()
  set_tests_properties(campaign_files PROPERTIES TIMEOUT 600
    ENVIRONMENT "HOMM4_DATA=${HOMM4_DATA};HOMM4_USER_DATA=${CMAKE_CURRENT_BINARY_DIR}/campaign-player;HOMM4_INPUT_RECORD=off;SDL_VIDEODRIVER=dummy;SDL_AUDIODRIVER=dummy")
endif()
