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

Use the palette beside the map to pick an object and its owner. Click on the
map to place it or drag it there. Drag an object to move it, or hold Ctrl to
copy it. Cut, Copy and Paste (Ctrl+X, Ctrl+C and Ctrl+V) work between open
maps. Use Ctrl+F on a selection to find another object of the same type.
F3 and F2 move to the next and previous matches. The editor reads
`Data/current.aop` or `Data/default.aop` and the expansion palettes
`storm.aop` and `winds.aop` from the installation.

Select an object and press Enter or double-click it to open its properties.
Delete removes the selection. Change a town's name, owner, AI priority and
garrison. Under **Buildings**, choose a fort or customize the tree. Click a
box or use Space to cycle between available, built and disabled. A castle
adds its fort and citadel. Choosing a dwelling removes its alternative.
Havens and Academies can choose the four skills for their school. Random
towns must leave enough choices for both schools. In a magic town, choose
required and possible spells for each level of the guild and its libraries.

You can also change an army's owner, AI priority, troops and patrol. Add a
creature stack or a hero to a free slot. For a hero you can choose a class,
gender and portrait, edit the name and biography and set the level, skills,
equipment, backpack, spells, bonuses and AI priority. A secondary skill
brings its prerequisites with it. For a creature stack, set its quantity
and backpack. You can also edit signs, spell scrolls, garrisons and the
owner of other flagged objects.
Cancel discards changes to the object and its contents. Undo reverts a
committed edit in one step.

With Forest and Mountain, choose a brush and size, use **Mark** or **Clear**
to outline the area and press **Fill**. Press it again for a different
arrangement. Undo reverts one fill at a time. Changing tools clears the
marks. The editor reads `Data/current.pbg` or `Data/default.pbg`.
**Info** shows the selected brush's description.

Use File to export text (Ctrl+E), edit it in a text editor, then import
it into the same map or campaign (Ctrl+I). Keep the record order and the
identifiers that accompany the text.

Use **Campaign → Map Properties** to change the title, descriptions, difficulty,
multiplayer flag and win and loss conditions. **Player Specs** shows the players
with towns or other starting objects. Set the human players, hero level caps,
available alignments and AI priorities here. **Teams** groups players into
alliances. The **Heroes**, **Spells**, **Skills** and **Artifacts** tabs let
you customize what is available. Keep at least one hero of each gender for
each starting class. In a campaign you can choose which artifacts enter and
leave the scenario. Cancel discards changes on all pages. OK makes one undo
step.

The Campaign menu also sets the campaign name and description, adds a second
level, adds and removes scenarios, changes their order and imports and exports
individual scenarios. An undo step remembers the selected scenario and the whole
campaign. Save on an installed map asks where to write a copy. Writes finish
in a separate file before replacing the destination. The editor reads earlier
formats and saves in Complete's current format. Keep backups of valuable work.

Commands whose handlers still need porting are disabled, and an object whose
dialog is still missing says so. Additional object property pages and script
and event editing are still in progress. Events and scripts that a map has
stay as they are.

## Check a build

Set `HOMM4_DATA` before configuring to enable the tests that use installed
files. The Linux tests use the dummy display and audio drivers. The
`campaign_files` test saves and reads the installed maps in memory, then
compares the next save and checks the text round trip. The `editor_window` test drives the dialogs, round
trips a campaign, exercises undo and redo, and draws a map and its overview.
`editor_layouts` makes every dialog of the original with its installed texts,
and `editor_shared` tries what several dialogs have in common.

To look at the dialogs, name a folder and run the editor's tests one after
another:

```sh
HOMM4_EDITOR_PICTURES=/some/folder ctest --preset linux -R editor_
```

The program's own painter then draws every dialog, page and message that the
tests open, on the object, event or script that they open it on, and the main
window with its menus, tools and palettes. No window appears. `index.tsv` in
the folder says what each picture shows, and `findings.tsv` names captions
that are cut, texts without a translation and controls in each other's way.
A new dialog needs nothing but its test. `tests/editor_pictures.h` has the
details.

The WebAssembly test `browser_editor` uses Chromium, an isolated profile
and a local server. None of these tests writes to the installation.
