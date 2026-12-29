add_library(Dialogs STATIC
  Canvas.cpp
  Control.cpp
  Desktop.cpp
  Dialog.cpp
  FileDialog.cpp
  Layout.cpp
  Lists.cpp
  MainWindow.cpp
  MessageBox.cpp
  Resources.cpp
  Script.cpp
  Sheet.cpp
  Unicode.cpp)
target_include_directories(Dialogs PUBLIC "${PROJECT_SOURCE_DIR}/include")
heroes4_port(Dialogs)

add_library(EditorResources STATIC ../editor_resources/Artwork.cpp ../editor_resources/ProgramFile.cpp ../editor_resources/Dib.cpp)
heroes4_port(EditorResources)

# The flake and tools/mac/build.sh pin the same release.
if(NOT EXISTS "${HOMM4_IMGUI}/imgui.cpp")
  message(FATAL_ERROR "HOMM4_IMGUI names no source folder of Dear ImGui: \"${HOMM4_IMGUI}\"")
endif()
add_library(DearImGui STATIC
  "${HOMM4_IMGUI}/imgui.cpp"
  "${HOMM4_IMGUI}/imgui_draw.cpp"
  "${HOMM4_IMGUI}/imgui_tables.cpp"
  "${HOMM4_IMGUI}/imgui_widgets.cpp"
  "${HOMM4_IMGUI}/backends/imgui_impl_sdl3.cpp"
  "${HOMM4_IMGUI}/backends/imgui_impl_sdlrenderer3.cpp")
target_include_directories(DearImGui SYSTEM PUBLIC "${HOMM4_IMGUI}" "${HOMM4_IMGUI}/backends")
# Without what the dialogs have no use for: its own font, its date (whose
# localtime_r clashes with MinGW-w64's) and opening pages in a browser.
target_compile_definitions(DearImGui PUBLIC IMGUI_DISABLE_OBSOLETE_FUNCTIONS IMGUI_DISABLE_DEMO_WINDOWS
  IMGUI_DISABLE_DEFAULT_FONT IMGUI_DISABLE_TIME_FUNCTIONS IMGUI_DISABLE_DEFAULT_SHELL_FUNCTIONS)
target_compile_options(DearImGui PRIVATE ${HOMM4_PLATFORM_CXX})
target_link_libraries(DearImGui PUBLIC SDL3::SDL3)

# The font as an array: ../../vendor/source-sans-3/OFL.txt lets it be a part of a program.
set(font "${CMAKE_CURRENT_SOURCE_DIR}/../../vendor/source-sans-3/SourceSans3-Regular.ttf")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${font}")
file(READ "${font}" bytes HEX)
string(REGEX REPLACE "(................................)" "\\1\n" bytes "${bytes}")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," bytes "${bytes}")
file(CONFIGURE OUTPUT Font.cpp @ONLY CONTENT
"#include \"Font.h\"
const unsigned char kFont[] = {
@bytes@};
const int kFontSize = sizeof(kFont);
")

# What is around the window in a page of a browser (platform/hosted/dialogs/Browser.h).
set(browser ../platform/desktop/NoBrowser.cpp)
# The licences of both ask for their text with every copy of a program. The
# packages take the folder, a page links to it, and an application of the Mac
# has it inside.
set(licences "${PROJECT_BINARY_DIR}/licences")
if(HOMM4_PLATFORM STREQUAL "web")
  set(browser ../platform/web/WebBrowser.cpp)
endif()
set(HOMM4_LICENCES "${licences}" CACHE INTERNAL "The licence texts of the editors")
configure_file("${HOMM4_IMGUI}/LICENSE.txt" "${HOMM4_LICENCES}/Dear ImGui.txt" COPYONLY NO_SOURCE_PERMISSIONS)
configure_file(../../vendor/source-sans-3/OFL.txt "${HOMM4_LICENCES}/Source Sans 3.txt" COPYONLY NO_SOURCE_PERMISSIONS)
function(heroes4_licences target)
  set(texts "${HOMM4_LICENCES}/Dear ImGui.txt" "${HOMM4_LICENCES}/Source Sans 3.txt")
  target_sources(${target} PRIVATE ${texts})
  set_source_files_properties(${texts} PROPERTIES MACOSX_PACKAGE_LOCATION Resources/licences)
endfunction()

add_library(DialogPainter STATIC
  ../platform/hosted/dialogs/Canvas.cpp
  ../platform/hosted/dialogs/CanvasPainter.cpp
  ../platform/hosted/dialogs/ControlPainter.cpp
  ../platform/hosted/dialogs/Painter.cpp
  "${browser}"
  "${CMAKE_CURRENT_BINARY_DIR}/Font.cpp")
target_include_directories(DialogPainter PRIVATE ../platform/hosted/dialogs)
target_link_libraries(DialogPainter PUBLIC Dialogs PRIVATE DearImGui)
heroes4_port(DialogPainter)
