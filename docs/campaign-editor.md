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

## The window

The map is on the left. Beside it are, from above, the buttons **New** and
**Open**, a box with the open files, a box with the scenarios of a campaign,
the overview, the options of the tool and the object palettes. The View menu
hides the overview, the options, the palettes and the two bars.

To move over the map, drag the overview or drag the map with the right mouse
button. The wheel scrolls up and down, and sideways with Shift. The scroll
bars, the arrow keys and Page Up and Page Down work too, and with Shift held
the map follows the pointer. The View menu also switches the animation, the
grid, the marks for ground that cannot be entered, and the underground. The
status bar names the object under the pointer and shows the row, the column and
the level there.

Start without a file, and the editor asks for a new scenario or campaign. In
the browser use **New** or **Open**.

## The ground

Under Tools choose Terrain, Road or Rock. Pick the material and the size of
the brush beside the map and drag to paint. The first entry of Road and of
Rock clears that material. Eraser removes objects. Elevation raises or lowers
the ground as you drag up or down. Its two sliders set the size of the brush
and how far the ground around it follows. A whole stroke is one step for
Undo.

The Forest / Mountain tool fills an area with objects. Choose an obstacle
brush and a size, outline the area with **Mark** and **Clear**, and press
**Fill**. Press it again for another arrangement. **Info** shows the
description of the brush. Another tool takes the marks away. If
`campaign_editor.exe` is in the installation, the four buttons have its
pictures instead of these words.

## Objects

The two boxes above the palette choose the group and the palette. Click an
object and then the place on the map, or drag it there. The box in the toolbar
that says **No Player** at first chooses whose the new objects are.

With the Selection tool, click an object to select it. Then

- drag it to move it, or hold Ctrl to leave a copy where it was;
- press Enter, or double-click it, to open its properties;
- press Delete to remove it. The right button has a menu for both.

Cut, Copy and Paste work between all open maps. Ctrl+V pastes at the pointer.
**Paste** in the menu, or Ctrl+V with the pointer outside the map, puts the
object beside the selected one, or into the middle of the view if none is
selected.

To find objects, choose a type in the other box of the toolbar, or with
**Edit → Find**. F3 and F2 go to the next and the previous object of that type.
Ctrl+F looks for others like the object that you clicked last.

### Properties

What a dialog changes is one step for Undo, and Cancel gives all of it up.

- **Towns**: name, owner and garrison, the buildings, the skills of the
  school, the spells of the mage guild and of its libraries, the events and
  the AI priority. Under Buildings, click a box or press Space to go through
  available, built and disabled. A castle brings its fort and citadel along,
  and a dwelling removes its alternative. A random town can take its type from
  a player.
- **Armies**: owner, ship, patrol, seven places for creatures and heroes, events
  and AI priority. A creature stack has a number and a backpack.
- **Heroes**: class, gender, portrait, name and biography, level and skills,
  equipment and backpack, spells, bonuses, events and AI priority. A skill
  brings the skills along that it needs.
- **Random monsters** have a strength, counted in peasants, and list the
  creatures that this can mean. **Random dwellings, shrines, altars, temples and
  conservatories** can follow the type of a town or of a player.
- **Seer's huts, quest guards and quest gates**: the name of the quest, the
  text of each of its stages, the condition that completes it, and the scripts
  at its beginning and its end.
- **Shrines, altars, schools and conservatories**: the spells or skills they
  offer. **Prisons**: the hero in them. **Mines, dwellings, shipyards and
  other places with an owner**: the owner, the garrison if they have one, and
  the events.
- **Signs** have a text, **gateways** a name of their own or a random one,
  **deletion markers** the name that scripts use, **event triggers** the
  placed event that they run, and a **carry-over hero** says who comes from an
  earlier scenario.
- The rewards of the **oracles** belong to the map, under Map Properties.

The editor says so when an object has nothing to edit.

## Events and scripts

An event has a page General, which says when and for whom it runs, and a page
Script, which says what it does. Some also have a page Effects with a message
and materials to give or take.

| Category | Runs | Where |
| --- | --- | --- |
| Standard Events | when the object is attacked, wins, is captured or defeated, or is entered | towns, armies, heroes, places with a garrison |
| Timed Events | on a day, and again after a number of days if you want | the map and the objects above |
| Triggerable Events | when a script triggers them by name | the map and every object with an Events page |
| Continuous Events | again and again during the turns, for an object only in its owner's if you want | the map and the objects above |
| Placed Events | at the event triggers on the map that name them | the map |

The map's own events are under **Campaign → Map Properties → Events**. The
timed events of one day can be dragged into another order.

A script is one action. SEQUENCE holds several, CONDITIONAL ACTION and ASK
QUESTION choose between two, and each of them opens a dialog for the actions
inside. Conditions and numbers are built the same way out of smaller ones.
Actions can set variables, which conditions and numbers can read. The list of
actions depends on the object: only a town, for example, can construct a
building. [Scripts](formats/scripts.md) describes what each action does in the
game.

## The map and the campaign

**Campaign → Map Properties** (Alt+Enter) has these pages:

| Page | What it sets |
| --- | --- |
| General | name, difficulty, multiplayer, descriptions |
| Win / Loss | the standard victory, and the texts for victory and defeat |
| Player Specs | for each player with a town or another start: human or not, the highest level of heroes, the alignments, the importance for the AI. One player has to be human |
| Teams | who plays together |
| Events | the map's events |
| Oracles | for each color, the artifacts and materials that its oracles reveal, and how many have to be visited |
| Heroes, Spells, Skills, Artifacts | what can appear. One hero of each class and gender has to stay |
| Prologue, Epilogue | a picture, a voice and a text before and after the scenario |
| AI Properties | the artifacts, scrolls and parchments that matter most to the AI |
| Carryover Artifacts | in a campaign, the artifacts that come in and go out |

**Campaign → Campaign Properties** has the name and description, the campaigns
from which heroes come, and the positions among which a player can choose,
each with a portrait and its help texts.

The Campaign menu also adds, removes, imports and exports scenarios, changes
their order, and creates or destroys the second level of a map. Removing a
scenario asks nothing; Undo brings it back. Undo and Redo go back over the
last 100 steps of a file. They stay with the scenario that is shown, even if
the step changed another one.

**File → Export Text** (Ctrl+E) writes all texts of the campaign into a file
for a translator, and **Import Text** (Ctrl+I) reads it into the same campaign
again. Keep the order of the records and the identifiers in front of them.

The editor reads the formats of all earlier versions and saves in that of
Complete. A file is written completely before it takes the place of the old
one. Keep backups of valuable work all the same.

## Palettes and obstacle brushes

**Tools → Customize** has two pages.

**Object Palettes** adds, removes and orders the groups and their palettes.
Double-click a palette to fill it: the dialog lists all models of the game,
and a double click or dragging puts one into the palette. Objects can also be
dragged between the map and a palette. From a palette to the map they are
copied, or moved with Shift; from the map to a palette they are moved, or
copied with Ctrl. A click into the palette lets Enter, Delete, Cut, Copy and
Paste work on its objects, so a palette can keep a town or an army with all
its settings. These changes take effect at once, and Cancel does not take them
back. **Reset** brings back the palettes that came with the game.

**Obstacle Brushes** changes the brushes of the Forest / Mountain tool. A brush
has layers from the edge inwards, each with a depth, a fill factor and the
objects to fill it with. The right button on an object there sets its weight,
that is how often it is used. Brushes can be copied, exported and imported
one by one (`.h4b`), and the texts of all brushes can be written into a file
and read again. OK applies the changes on this page, Cancel gives them up.

## What the editor writes

The installed game is never changed. Save on one of its maps asks for another
place, and the editor refuses to write into the installation. All else goes
into the player's folder: `~/.local/share/homm4` on Linux,
`~/Library/Application Support/homm4` on a Mac, the browser's storage for the
address of the page, or the folder that `HOMM4_USER_DATA` names.

| File | Holds | Written |
| --- | --- | --- |
| `Maps/` | your maps, unless you choose another folder | when you save |
| `campaign_editor.settings` | the last four files, the bars and panels that are shown, the palette in front, and the window's size, its place and whether it was maximized | when the editor ends |
| `Data/current.aop` | the object palettes | when the editor ends |
| `Data/current.pbg` | the obstacle brushes | with OK in Customize, if they have changed |

A browser page can be closed at any time. So there the settings and the
palettes are also written after opening and saving a file and after Customize.
The window has the size of the page then. Where the system does not let a
program choose the place of its window, as under Wayland, only the size and the
maximized state come back.

Without `current.aop` and `current.pbg` in the player's folder the editor
takes those of the installation, and then `default.aop` and `default.pbg`. To
palettes that are older than an add-on it adds `storm.aop` and `winds.aop`.

## Differences from the original editor

The dialogs, their checks and their messages are those of the original. These
things are different:

- The original's Window menu, which opens several views of a campaign, is
  left out on purpose: the two selectors beside the map switch between the
  open files and between the scenarios of a campaign, and each scenario keeps
  its place, level and grid.
- The overview, the tool's options and the palettes have fixed places at the
  right. They cannot be docked elsewhere or float.
- Customize has no pages "Toolbars" and "Commands", so the buttons of the
  toolbar stay as they are.
- Help names the file `campaign_editor_help.chm` instead of showing it.
- The groups of palettes and the palettes are chosen in two boxes, not by
  tabs and bars.
- A new group or palette gets its name in a small dialog, not in the list.
- Dragging does not reach other programs, such as a second editor.
- When you type the name of a variable, a character that it cannot have is
  left out without a beep, and so are such characters in a text that you
  paste.
- A script can hold a value that the list for it does not offer. OK keeps the
  value, where the original stores -1.
- In some places the original reads or writes beside its tables, for example
  if you press **Edit** or **Remove** on a hero's skills with none selected.
  Here nothing happens then.
- The original saves over an installed map without a question.
- The settings are in a file, not in the registry.

New here are:

- a click on an object of a palette, and then one on the map to place it;
- moving the map with the right button, the wheel and the arrow keys;
- the names of objects and maps in the status bar;
- the list of types under **Edit → Find**.

## Check a build

Set `HOMM4_DATA` before configuring to enable the tests that use installed
files. The Linux tests use the dummy display and audio drivers.

| Test | What it does |
| --- | --- |
| `campaign_files` | reads and saves the installed maps in memory, compares the next save and checks the text round trip |
| `editor_layouts` | makes every dialog of the original with its installed texts |
| `editor_window` | builds a campaign with the commands and dialogs, reads it back, and draws a map and its overview |
| the others that begin with `editor_` | each drives one part of the editor: scripts, events, objects, palettes, brushes, pages of the map, commands, the window's place |
| `browser_editor` | in the build for the browser: uses the page in Chromium with a profile of its own and a local server |

None of these tests writes into the installation.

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
