# Heroes IV Campaign Editor

Use a copy of Heroes IV Complete with its `Data` and `Maps` folders.
The editor shares the game's map renderer and reads the game's archives.
The portable UI uses SDL3, Dear ImGui and the dialogs from the Heroes III
port. It has no MFC, Objective Toolkit or Objective Foundation dependency.
If `campaign_editor.exe` is present in the installation, a resource reader
can supply the toolbar and icon. The editor uses text buttons without it.
No part of that executable runs.

## Start the editor

- On Linux, run `nix run .#campaign-editor -- /path/to/heroes4`. With an
  existing build, `HOMM4_DATA=/path/to/heroes4 build/linux/campaign_editor`
  starts it. An optional file name opens a campaign or scenario.
- On a Mac, run `tools/mac/build.sh` and open
  `build/mac/Heroes IV Campaign Editor.app`. The game and editor share the
  remembered installation. This target still needs a run on macOS.
- For the browser, run `nix run .#web`, then `node web/serve.mjs build/web`.
  Open `campaign_editor.html` at the printed address. Choose the installed
  game folder. The browser reads from it locally. Use **From this computer**
  to open a separate map and **Save and download** to get a file back.
  Maps saved within the page live in the browser's storage for that address.

Outside Nix the editor build needs the source folder of Dear ImGui 1.93.1.
It contains `imgui.cpp` and `backends/`. To add the editor to a game build,
configure and build it with

```sh
cmake --preset linux -DHOMM4_BUILD_EDITOR=ON -DHOMM4_IMGUI=/path/to/imgui
cmake --build --preset linux --target CampaignEditor
```

If distributing a build, keep the generated `licences` directory alongside
the executables or web page. It contains the Dear ImGui licence and the
SIL Open Font License for Source Sans 3.

## Edit a map

Open a `.h4c` file or create a scenario or campaign. The upper selector beside
the map switches between open files. The lower selector chooses the current
scenario of a campaign. Drag the overview or drag the map with the right mouse
button. The wheel scrolls vertically, Shift and the wheel horizontally.
The View menu switches the grid, passability, animation and underground.

Choose Terrain, Road, Rock or Eraser under Tools. Pick the material and
size next to the map and drag to paint. The first entry in Road and Rock
clears that material. Eraser removes objects. Select an object and use
Delete to remove it individually. Elevation raises or lowers the ground
as you drag up or down. Its two sliders set the brush size and the range
over which the ground can follow. Undo and Redo cover a whole stroke.

Use Campaign for map properties, the campaign name and description, a second
level, adding and removing scenarios, their order, and importing and exporting
a scenario. An undo step remembers the selected scenario and the whole
campaign. Save on an installed map asks where to write a copy. Writes finish
in a separate file before replacing the destination. The editor reads earlier
formats and saves in Complete's current format. Keep backups of valuable work.

Commands whose handlers still need porting are disabled. The original
editor's object property sheets, script and event editing and the obstacle tools
are still in progress.

## Check a build

Set `HOMM4_DATA` before configuring to enable the tests that use installed
files. The Linux tests use the dummy display and audio drivers. The
`campaign_files` test saves and reads the installed maps in memory, then
compares the next save. The `editor_window` test drives the dialogs, round
trips a campaign, exercises undo and redo, and draws a map and its overview.
The WebAssembly test `browser_editor` uses Chromium, an isolated profile
and a local server. None of these tests writes to the installation.
