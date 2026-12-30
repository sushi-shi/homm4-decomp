# Porting

New World moves the game from Win32 to Linux (x86_64), macOS (Intel and Apple silicon) and the browser
(wasm32). Both play Complete 3.0 as a player knows it: its feel, the rules
a player sees, and its maps, campaigns and saved games, which open here.
The last digit of a number, the order of equal things and the results of
the random generator need not be the original's. This page is the plan.
What is done says so under [Stages](#stages).

There is one build: CMake, Ninja and Clang, C++20, the host's own standard
library. Visual C++ 6.0, Wine, clang-cl and the 1998 library are not part of
this branch.

## Layers

```text
src/game, include/game       the game. It calls platform:: and never asks which system it runs on
src/campaign_editor          the original editor's campaigns, maps, objects and scripts, from the engine branch
src/editor                   the editor's own window, commands and undo steps, written for this branch
src/dialogs                  its controls and dialogs
include/platform/            what the game asks of the system, written like the game (snake_case, t_, k_)

src/platform/hosted/         that interface on every system: clock, tasks, files, settings, sound mixer,
                             replay and recording, the session folder
  sdl3/                      the window, input, the screen and the sound output through SDL3
  ffmpeg/                    Bink films and MP3 through FFmpeg
  system.h                   what each system does in its own way
src/platform/desktop/        threads that take turns, the folder picker, the crash report
src/platform/linux/          XDG folders, the allocator and the list of executable mappings
src/platform/mac/            application bundles, Application Support and dyld addresses
src/platform/web/            that for the browser: turns of the page, fibers, reads of the installed game

web/                         the page, its JavaScript library, a server and the browser test
tests/                       the few tests that guard a contract
cmake/                       the functions of the build; each system's platform.cmake is in its folder
```

```text
              game
        include/platform
             hosted
            system.h
        +------+------+
      linux          web          (windows, mac: one more folder each, nothing built)
```

A `#if` for a system stands in no file outside `src/platform/<system>`. A
new system is a new folder that defines everything `system.h` declares and
has a `platform.cmake`.

## The interface

### The rules of the interface

1. One door. The game includes only `platform/*.h`. The library `platform`
   links SDL3, FFmpeg and the system's libraries privately, and the test
   `one_door` ([tests/one_door.cmake](../tests/one_door.cmake)) fails when a
   file of the game includes a header of a system, or when any file outside
   `src/platform/linux` and `src/platform/web` asks which system or
   compiler it is built for.
2. One library for each system, chosen by one CMake variable
   (`HOMM4_PLATFORM`). `src/platform/<system>` holds all that is its own,
   with its `platform.cmake`. [system.h](../src/platform/hosted/system.h)
   is the complete list of what differs, and each folder defines all of
   it. What all three systems do alike is in `hosted`.
3. A header speaks of what the game wants, not of how a system does it. It
   says which part of the game uses it and what holds under a replay. A
   function that nobody calls goes out. No signature has a name of Windows;
   a comment may say what the original called. The keys keep the numbers
   and names of Windows' virtual keys, because the game's own tables hold
   them.
4. What is made is given back by one owner. The game's own classes are
   those owners, as in the original: `t_thread`, `t_signal`, `t_data_lock`,
   `t_sound_player`, `t_mp3_stream`, `t_bink_wrapper`, and the file dialogs
   for a search of a folder. A new thing that no class of the game wraps
   gets a type that gives itself back.

### The headers

The files in the third column are the game's that call the header; before
the port they called Windows or a library themselves. The last column is
the file of `src/platform/hosted` that answers.

| Header | The game asks | Called by | Answered in |
| --- | --- | --- | --- |
| `clock.h` | the millisecond clock, a sleep, the time of day | `game_time.cpp`, `random.cpp`, `dialog_file.cpp`, `sound.cpp` | `host.cpp` |
| `random.h` | the Microsoft runtime's `rand` and `srand`, one state for each task | the files that pick a picture with `rand()` | `random.cpp` |
| `runtime.h` | the Microsoft runtime's names that the host's C library lacks: `stricmp`, `strnicmp`, `memicmp`, `itoa`, `_vsnprintf` | throughout | `runtime.cpp` |
| `file.h` | a game path as a `FILE*` or as the host's name for a stream, the current folder, a folder's entries, the end of a file | `os_file.cpp`, `standard_c_file.cpp`, `resource_dir.cpp`, `dialog_file.cpp`, `new_map_dialog.cpp`, `directory_changer.h`, `windows_game.cpp`, every file that opens a stream | `files.cpp` |
| `settings.h` | named numbers and texts under a key, for the user or for the computer | `configuration.cpp`, `heroes4.cpp` | `settings.cpp` |
| `notice.h` | a message outside the game's screen, a line for the developer, another program to start, and the report of what the port cannot do | `windows_game.cpp`, `debug_message.cpp`, `profile.cpp`, the network's files | `notice.cpp`, `host.cpp` |
| `task.h` | a thread, a signal to wait for, a lock that its holder may take again | `thread.cpp`, `signal.cpp`, `data_lock.cpp` | `task.cpp` |
| `window.h` | the window with its title, the next event of the mouse, the keys and the window itself, a wait for one, the place of the mouse, which keys are down; and the game's own entry, `game_main` | `windows_game.cpp`, `override_input_handler.cpp` | `sdl3/window.cpp`, `main.cpp` |
| `keys.h` | the numbers of the keys | `windows_game.cpp`, `override_input_handler.cpp`, `text_edit_window.cpp` | (numbers only) |
| `screen.h` | a screen of a size, in a window or full, and a copy of pixels to it | `windows_game.cpp` | `sdl3/window.cpp` |
| `sound.h` | a buffer of samples that plays once or round and round, its place, volume and balance; a decoder that turns MP3 data into samples | `sound.cpp`, `mp3_stream.cpp` | `sound.cpp`, `sdl3/audio.cpp`, `ffmpeg/mp3.cpp` |
| `movie.h` | a Bink film at a place in an open file: its size, whether the next picture is due, the picture as 16-bit pixels, what it changed, a sound track, the volume, a pause | `bink_wrapper.cpp` | `movie.cpp`, `ffmpeg/bink.cpp` |
| `memory.h` | how much memory the computer has and how much the game holds | `memory_manager.cpp` | `memory.cpp` |

The game keeps its own classes above these (`t_thread`, `t_signal`,
`t_data_lock`, `t_os_file`, `t_paint_surface`, `t_sound_player`,
`t_bink_wrapper`, `t_network_peer`, and `windows_game.cpp` with the game's
handling of each event): the original was cut from Windows there, and what
the game does with an event or a sound is not Windows' own.

### Another system

Windows or the Mac is one more folder, `src/platform/<system>`, and a line
in the top `CMakeLists.txt` that names it. Nothing else changes. In the
order in which it can be tried:

1. `platform.cmake`: where SDL3 and FFmpeg are, the sources of the folder,
   and `heroes4_program`, which makes a target a program of that system.
   `tests/platform.cpp` then builds and runs.
2. `system.cpp`: `sleep_until`, `rest_until`, `give_turn`, the player's
   folder, where an installed game may be, the kind of window, SDL's hints
   and the memory in use.
3. The flows (`t_flow`): threads that take turns as in `linux/flow.cpp`,
   which any system with threads can take over nearly as it is, or the
   system's fibers. `tests/window.cpp` then runs under its replay and must
   print [tests/replay/window.txt](../tests/replay/window.txt).
4. `t_writer`, the crash report, and the folders. `hosted` reads folders
   with the calls of POSIX (`dirent.h`, `sys/stat.h`, `unistd.h`); on
   Windows those few functions of `files.cpp` move behind `system.h`.
5. The game itself, with the replays of the tests.

## What goes out of the tree

[tools/removed-paths.txt](../tools/removed-paths.txt) is the list: the
files of Visual C++ 6.0 and of clang-cl (`cmake/vc6-wine.*`,
`cmake/clang-*.cmake`, `tools/clang_*.py`, the project files, the resource
script), the import files and headers of Bink and Miles, SmartHeap, and
the game's own files that were only Windows': the device contexts, the
descriptions of Direct Draw's surfaces and pixels, the window paint surface
of GDI, `t_operating_system_interface` and `t_network_lobby`. The memory
comes from the host's `operator new`. zlib 1.1.3 stays in `vendor`: saved
games and maps are written with it.

The game's menu bar goes with the resource script. Its File menu repeats
buttons of the game. The cheat menu, which the original shows with a
command line argument, is not there yet, and the port reports it when it is
asked for. The cheats that a player types work as they did.

### The campaign editor

The original editor is a program of MFC that compiles over 100 files of the game
again. The engine branch has all of it. This branch takes the part without
windows: the campaign and its maps, their objects, events and scripts, the
palettes and brushes, and what reads and writes them. They stand in
`src/campaign_editor` and `include/campaign_editor`, and every change of them
comes from the engine.

The rule: a file of these two folders goes if it, or a header of the editor
that it reads, names MFC, Objective Toolkit, or a handle or a message of
Windows. [tools/removed-paths.txt](../tools/removed-paths.txt) lists what goes
by it, with the editor's resources, HTML Help and the tables that
cut Objective Toolkit out of the original. A new file of the engine that needs
neither belongs in the build, another one in the list. Most of these files
read no common header. The few that read `stdafx.h`, which names MFC on the
engine branch, get the game's `precompiled.h` through it here.

The window of this branch is another program in `src/editor`
([Campaign editor](campaign-editor.md)), and
[its build](../src/editor/CMakeLists.txt) compiles the files above with those
of the game that the original editor has. It stops when a file has come from
the engine that is neither built nor in the list. Three small headers stand
between the two: `include/editor/map_window.h` has the two answers that a brush
for obstacles wants from the original's map window, `class_name.h` the names of
Visual C++ for the classes in an exported text, and `describe.h` the call by
which the script classes find their descriptions.

The dialogs, the menu, the toolbar and the shortcuts are those of the original.
[tools/editor_layouts.py](../tools/editor_layouts.py) writes them, with their
numbers, from the resources of the engine branch:

```sh
git worktree add ../engine engine-complete-3.0
python3 tools/editor_layouts.py ../engine/src/campaign_editor/campaign_editor.rc \
  ../engine/src/campaign_editor/resource.h
```

Nobody edits `editor_tables.cpp` and `editor_ids.h` by hand: where the port
differs on purpose, the script has the difference and its reason. Run it again
when a merge of the engine branch says that one of the two files has changed;
`--check` only compares. The texts come
from the table `campaign_editor.dialogs` of the installed game, by the keys in
the captions (`translate_dialog`).

A dialog of the port is a class over `dialogs::Dialog`, `Page` or `Sheet` in a
file of its own in `src/editor`, which the build finds by itself. These headers
join them:

| Header in `include/editor` | What it has |
| --- | --- |
| `edit_object.h` | the dialog for each class of map objects, one function each |
| `inventory.h` | troops, artifacts, spells, owners, patrols and AI priorities, for several dialogs |
| `events.h` | the Events pages of objects and of the map |
| `scripts.h` | the panels for an action and for a condition |
| `edit_context.h` | the names on the map that events and scripts can choose from |
| `prompt.h` | a question for a line of text or a number |
| `control_items.h` | items with their data, and the number in a control |

Most files, classes and handlers have the names that they have in
`src/campaign_editor` of the engine branch, and the same order, so that a fix
there finds its place here. These files are named otherwise:

| Here, in `src/editor` | There |
| --- | --- |
| `editor_window`, `work_area`, `settings` | `main_frame`, `campaign_view` |
| `document`, `campaign_io` | `campaign_doc` |
| `map_view`, `paint`, `elevation`, `objects`, `drag_drop` | `map_window`, `mini_map_window`, the options of the tools |
| `edit_object`, `object_properties` | `edit_adv_object` and the dialogs of signs, prisons, garrisons and owners |
| `edit_adventure_map`, `map_choices`, `artifact_priorities` | `edit_adventure_map` |
| `events`, `edit_event` | the lists and the sheets of the events |
| `script_actions` and its two parts, `script_expressions` | `create_script_action`, `create_script_expression` |
| `inventory` | the lists of troops and artifacts, the choice of a spell, the owner, the patrol, the portrait |

The original's docking windows and the toolkit's pages for the toolbar have
no counterpart
([Differences](campaign-editor.md#differences-from-the-original-editor)).

Each file of `tests/editor` is a test of its own
([editor_test.h](../tests/editor_test.h)). Nearly all of them use the dialogs
through a painter that draws nothing and takes the player's steps from the
test ([Script.h](../include/dialogs/Script.h)).

### Merging the engine branch

`engine-complete-3.0` is still compiled by Visual C++ 6.0, and its fixes
are merged into this branch again and again:

```sh
python3 tools/standard_cxx.py merge engine-complete-3.0
git commit
```

It converts the base and the incoming files as this branch's are
converted (`long` to `i32`, the enums, the runtime's names) before the
merge, so that only real changes conflict, and at the end removes again what
the list above names. A fix of the engine inside code that this branch no
longer has (DirectPlay's calls in `network_peer.cpp`, Windows' in
`os_file.cpp` and `windows_game.cpp`) has no place here and is left out.

## How each part answers

### Time and idle

`platform::milliseconds` is the game's clock. The game does not poll: its
pump (`process_message`) handles one event, paints, asks its idle
functions how long it may rest, and waits that long for the next event.
That wait is `platform::wait_for_event`, where Windows had
`MsgWaitForMultipleObjects`. On the host it sleeps, so an idle game uses no
processor.

Under a replay the clock is virtual. It starts at a fixed value and moves
only when the game waits: by the length of the wait, or up to the next
recorded event. A run does the same work at the same game time every time,
as fast as the host allows. The time of day starts at a fixed date (a
recording's own date when one is replayed), and every file is as old as
that. While a person plays, the same virtual clock is kept to the host's
and the steps are recorded, so that a session plays again.

### Threads

The game has two threads besides the main one: `t_sound_thread`, which
refills the sound buffers four times a second, and `t_sequence_loader`,
which loads the animations of a fight ahead. On the port they are tasks
that take turns with the main thread: one runs at a time, and the others
get their turn when the running one waits, sleeps or looks for an event,
in the order they were started. So the order is fixed, a replay repeats,
and the browser can run them as fibers. A lock only remembers its owner
and how often the owner took it; a signal is waited for by letting the
others run. On Linux a task is a thread that waits for its turn.

The loader reads much in one turn. If that holds the first pictures of a
fight for too long, a read of a file by a task other than the main one
becomes a point where the turn passes. This is measured before it is
decided.

### Files

The game names files the Windows way, relative to its current folder
(`data/heroes4.h4r`, `*.h4s` after a `chdir`). A game path has two roots:

```text
game path        games\autosave.h4s
player's folder  $HOMM4_USER_DATA/games/autosave.h4s      everything the game writes
installed game   $HOMM4_DATA/Data/heroes4.h4r             read when the first has no such file
```

Each part of a path matches its folder entry without regard to ASCII case;
the exact spelling wins. The installed game is never written. The game's
current folder is the platform's own (`change_folder`, `current_folder`);
the process stays where it was. A folder's entries are those of both roots,
the player's hiding the installed ones of the same name, in the order of
their upper-case names. The player's folder is `~/.local/share/homm4`
unless `HOMM4_USER_DATA` names one; in the browser it is kept in IndexedDB.

### Settings

The original keeps its settings in the registry, under
`HKEY_CURRENT_USER` and, for the installation, `HKEY_LOCAL_MACHINE`. The
port keeps the same keys and values in `registry.reg` in the player's
folder, in REGEDIT4 text, so that a file exported on Windows can be used.

### The screen

The game draws its windows into its own memory in pixels of 16 bits and
copies what changed to the screen. On Windows that was a DirectDraw
surface in whatever format the desktop had. On the port the format is
always 5:6:5, the game's back buffer is the game's own memory, and the
platform has the one screen that the player sees:

```text
windows --paint--> paint buffer --> back buffer --copy_to_screen--> platform's screen --> SDL
        400x300 pieces, 16 bits     (the game's memory)             (what the player sees, and what
                                                                     a screenshot holds)
```

The platform presents the screen when the game waits for an event, and
when a copy has stood for 4 ms and the game reads the clock, copies again
or reads a file: the game also paints and then computes without waiting.
SDL scales the screen into the window, keeping the shape and taking the
nearest pixel. The game's three sizes (800x600, 1024x768, 1280x1024) are
all there. The desktop that the game asks about has a fixed size, so the
game never decides by the host's monitor and a replay is the same on every
host. Full screen is the player's setting; in the browser only the
player's own gesture can do it.

### Input

SDL's events become the game's: mouse moves and buttons with Windows'
double-click rule, keys by Windows' virtual-key numbers, the window's
focus and its close button. The character a key types comes as text from
SDL and is put into the game's code page (Windows-1252 for the English
game) for `t_window::key_press`. `get_mouse_position` and the state of the
keys answer from the same events, never from the host directly, so a
replay needs nothing else.

`HOMM4_INPUT_REPLAY` names a script of timed input with screenshots, in
the format of Heroes III's port. A person's input is recorded into the
session folder.

### Sound

The game mixes nothing itself. It gives each sound a DirectSound buffer,
fills it with samples (from a WAV, or from MP3 data through Miles'
decoder), plays it once or in a loop and asks for its position to refill
the half that was played. The platform has the same kind of buffer
(`sound.cpp`), and a mixer that plays all buffers at 44.1 kHz in integer
arithmetic. Volumes and the balance are hundredths of a decibel as in
DirectSound.

A buffer that plays is in two places. The game is told where it is by the
game's clock, whether or not anyone listens, so a replay is the same every
time. The device (`sdl3/audio.cpp`) asks for the mix block by block and
hears a buffer from the next block on, at its own pace; nothing is queued
ahead. What the game writes over before the device has played it is kept
for the device. The device never plays on into what was not written
again: there it is silent, and goes on where the game is when the game
writes. A music buffer holds 4 s and is refilled by halves by the game's
thread four times a second, so a stretch of about 1.7 s in which that
thread gets no turn is not heard. `HOMM4_AUDIO_RENDER` names a WAV file
that takes the mix instead of a device, written up to the game's clock at
every call of the game's sound.

FFmpeg's MP3 decoder stands where Miles' was: the one that computes in
integers, which gives the same samples on every system. It gives the
samples as the data hold them, as the original does: the game asks Miles'
decoder for the header's format by names that decoder does not have. One
sound, `sound.Dialogue.View_World`, holds one channel under a header of
two and plays twice as fast in both. The headers of 83 of the 144 MP3
sounds are one to three frames (26 to 78 ms) shorter than their data; the
game plays the length of the header. Whether Miles' decoder leaves those
frames out at the start or the end is not known, so the port may be up to
78 ms ahead of the original there.

### Films

`t_bink_wrapper` opens a film at its place in a resource file. FFmpeg's
Bink reader and decoders read it from there, in the game's own task as the
game asks for each picture (`ffmpeg/bink.cpp`), so the same code serves
the browser. A picture is due on Bink's schedule on the game's clock
(`movie.cpp`): the clock starts with the first picture, a film with sound
that is late shows its pictures one after another until it has caught up,
a silent one starts its clock again when it is more than two pictures
late. The pictures become 5:6:5 pixels with the arithmetic that Heroes
III's port took from its `binkw32.dll`; it is not yet compared with the
library of this game. The whole picture counts as changed.

The film's sound is a buffer of the mixer. The file has the sound of each
picture in front of it and 0.78 s more from the start on, so decoding a
picture brings the sound that plays with and after it; what is decoded
after its time is left out. A round of a looping film is cut to the
length of its pictures, which its sound exceeds by 7 to 40 ms. Bink's
sound is decoded in floating point and may differ in the last bit between
systems. A film with several sound tracks plays the one the game selects.

`tests/sound_files.cpp` decodes every sound, MP3 and film of an installed
game through these and counts each kind of failure: 917 sounds, 144 of
MP3 data and 22 films with 7,381 pictures in the nine archives of
Complete 3.0, none failing.

Still to do here: a test that plays through the game's own classes under
a replay and compares two runs of the mix; the browser build of this
folder; the comparison of the colours with this game's `binkw32.dll`.

### Network

DirectPlay 8 has no successor on the hosts, and nothing else carries the
game's messages yet. `t_network_peer` is where the game meets DirectPlay.
On the port no peer can be made, the network screens say that no
connection is available, and the log says so too. A transport later goes
below `t_network_peer`.

### Nothing is dropped silently

What the port cannot do it reports: `NOT SUPPORTED` with the kind and the
details in the log, once for each kind. A run without a person that made
such a report ends with status 70, so a test fails.

### The session folder

Each start of the Linux game makes a folder in the player's folder with
the log, the recorded input, a copy of the files it found, and after a
crash a backtrace and the last screen. The five newest stay.

### The beginning and the end of the program

The game has global objects that ask the system before its entry runs (the
random numbers start from the time of day) and after its last line (the
music's list goes when the C library ends the program, and waits for the
sound thread while it goes). On Windows the system is there before and
after. So the platform's own objects are linked in front of the game's:
they are made first and given back last. What the platform makes inside a
function and keeps is never given back.

The game ends with `exit()`, from deep inside its loops. The window is
taken down at that call, before the C library runs what was registered
for the end: the libraries that draw for SDL end themselves there, and
nothing may be shown after them. On Linux the link sends every `exit()`
through `src/platform/linux/exit.cpp`; in the browser
`src/platform/web/page.cpp` has the same place.

## The Mac

The command `tools/mac/build.sh` follows Heroes III's Mac build. It verifies
the source archives, builds the static libraries once for each requested
architecture, and signs the app bundle locally. The preset `mac` uses
Apple Clang and requires macOS 11 or later. Each renderer registers
window teardown when it starts so that the host can release it before
the graphics driver exits.

The two desktop systems use SDL's folder picker when neither the environment,
the last recorded path nor the program folder supplies an installed game.
Unattended replays and requests with `HOMM4_DATA` set never open a picker.
The Mac also checks the folder containing the application. Linux keeps the
selection in its usual XDG configuration directory, the Mac in
`~/Library/Application Support/homm4/installed-game`.

## The browser

The game never returns to its caller: `run_modal` nests a loop for each
dialog, a fight runs inside a hero's move, and a film inside a dialog. A
page's program must return for anything to be shown. Three ways were
weighed:

| Way | Verdict |
| --- | --- |
| A main loop of turns, the game rewritten to return | No: every modal window and every animation loop of 258,000 lines would change, and with them the order of things. |
| JSPI (`-sJSPI`) | Not now: Firefox and Safari do not have it in their released versions, and Emscripten's fibers, which the tasks need, are built on Asyncify. It would allow WebAssembly's own exceptions and a smaller program. |
| Asyncify (`-sASYNCIFY`) | Yes: it is what Heroes III's port runs on, with fibers for the tasks, C++ exceptions through JavaScript, and a wrapped `exit`. |

Only `src/platform/web` names Asyncify: a turn of the page, a wait for
data, a switch of fibers. A change to JSPI later touches that folder and
the link options.

The installed game is 950 MB and is not downloaded as a whole. The page
reads it in pieces of 256 KB as the game asks for them, from a folder that
the player chooses or from a server that answers range requests; a read
waits through Asyncify for its pieces, and at most 96 MB of them are kept.
The player's folder is in IndexedDB. No threads of the browser are used, so
the page needs no special headers.

### The page

[web/shell.html](../web/shell.html) becomes `build/web/heroes4.html`. What
a player does:

1. `nix run .#web` builds `build/web`, and `node web/serve.mjs build/web`
   serves it and prints its address. Any server of files will do for the
   page itself.
2. The page asks for the installed game: "Choose your Heroes IV folder…",
   then the folder with `Data` and `Maps`. Its files are read where they
   are. Chromium, Chrome and Edge keep the choice, and the next visit shows
   Start, which asks for leave to read the folder again; that second visit
   has not been tried here. Another browser gets the same folder through a
   file input.
3. The click on the button is also the gesture that a page needs before it
   may play sound. The game then runs in the largest 4:3 box of the page.
4. Saved games and settings are in the browser's storage for the page's
   address. They are written when the game closes a file and are there
   again after the page is loaded anew. Clearing the site's data removes
   them.
5. For the full screen the player uses the browser's own command; a page
   may not take it by itself, and the game's request is ignored.
6. Quit, or an error, ends the program. The page then says so and offers
   to start again.

A server can also hold the installed game for its own use:
`python3 tools/package_web_data.py --game-data <folder> --output build/web`
puts it beside the page (`--link` links it instead of copying), and the
page then shows Start at once. That server has to answer range requests,
as web/serve.mjs does.

Two things that the browser's runtime needed, both in the platform:

- The page forbids the runtime to end before the game says so
  (`noExitRuntime`, taken back in `homm4_exited` of web/library.js).
  Emscripten ends a program, and destroys its static objects, the first
  time it waits for the browser with no timer of Emscripten's own running.
  The game went on with its own object destroyed.
- A flow's C stack starts at a multiple of 16
  ([flow.cpp](../src/platform/web/flow.cpp)). The compiler counts on that
  and adds a small number to an address on the stack by setting bits. On
  a stack that started 8 bytes off, a table of zlib was written 8 bytes
  off, and the music's stream failed or left the memory.

## The original's behaviour

The port keeps the feel of the game, the rules that a player sees, and the
files: maps, campaigns and saved games of Complete 3.0 open, and a game
saved here opens again. It does not keep equal last digits, the order of
equal things or equal random results. Where the old source only copied a
quirk of Visual C++ 6.0, or read beside a table, the game has a plain form
here; [Divergences of the source](#divergences-of-the-source) has the list.

`HOMM4_FIX_BUGS` is ON by default on this branch: the bugs of the original
that the engine branch repairs behind that switch are repaired in the game
that is built here. `-DHOMM4_FIX_BUGS=OFF` builds the game with them.

[The game's source](#the-games-source) lists what the source still keeps
of the original's compiler and library. The platform's part:

- every `rand()` is the Microsoft runtime's generator, and the game's own
  generator is seeded from `platform::current_time`;
- the clock, the desktop and the memory that the game asks about do not
  depend on the host under a replay;
- the installed game is found without regard to case, and files are
  listed in Windows' order.

## The game's source

The game's files (`src/game`, `include/game`) include `platform/*.h` and
the C++ standard library, nothing of a system, and have no `#if` for a
system or a compiler. They are C++20 for Clang with libstdc++ (Linux) and
libc++ (the browser), and they are merged from `engine-complete-3.0` again
and again, so a line that need not change does not.

### Changes that a script makes

[tools/standard_cxx.py](../tools/standard_cxx.py) makes the changes that
touch many files. `convert` can run again and then changes nothing;
`check` lists what it would change.

| Original | Here | Why |
| --- | --- | --- |
| `enum t_x` | `enum t_x : i32` | All enums of Visual C++ 6.0 are `int`. Without the type Clang makes an enum without negative values `unsigned int`: it cannot be declared before it is defined (41 places do), a bit-field of it is unsigned, and a -1 kept in it becomes 4294967295 on the way into a 64-bit integer or a `double`. In a file it has four bytes either way. |
| `std::_cpp_min`, `std::_cpp_max` | `std::min`, `std::max` | names of the old library |
| `std::_BADOFF` | `std::streamoff(-1)` | the old library's name for the place that a stream does not have |
| `stricmp`, `strnicmp`, `memicmp`, `_vsnprintf` | `platform::stricmp` ... | The Microsoft runtime's functions, with the same results (`platform/runtime.h`). |
| `std::auto_ptr<t_x>`, `std::auto_ptr<t_x>(NULL)` | `std::unique_ptr<t_x>`, `std::unique_ptr<t_x>()` | libc++ has no `auto_ptr` in C++20. One place hands such a pointer on and says `std::move`. |

The integers have the names of their size (`int` is `i32`, `unsigned
short` `u16`, `long` `i32`; [Integer types](integer-types.md)). That is
the engine's rule and the engine's script, tools/fixed_ints.py, which
`standard_cxx.py` runs after its own rules, so a file gets the same names
on both branches. `long` has 64 bits on 64-bit Linux, and the game writes
it into maps, saved games and messages.

**Merging the engine.** Every such line would conflict with the next
change of the engine in it. So merge with

```sh
python3 tools/standard_cxx.py merge engine-complete-3.0
git commit
```

`merge` converts the common ancestor and the incoming branch first and
merges those, so only real changes meet; the commit still has the engine's
commit as its second parent. A file that this branch has not converted is
merged as it is. At the end `tools/after_merge.sh` removes again what this
branch does not have.

### Changes by hand

- Members of a base class that depends on a template parameter are named
  through `this->`, dependent types say `typename`, and
  `read_resource` (abstract_resource_cache.h) finds the `read` of a cached
  type by the type of its data.
- **Iterators are no pointers.** Where the game took the iterator of a
  vector or a string for a pointer it asks for `data()`, and
  `data() + size()` for the end.
- **A list position that is none** was `0`. It is a new iterator
  (`std::list<...>::iterator()`), which both libraries compare with a
  position in a list without complaint in a release build.
- **`std::vector<bool>`** was an ordinary vector in the old library: its
  elements had addresses, and the game writes it into maps and saved games
  as memory. [bool_vector.h](../include/game/bool_vector.h) has
  `t_bool_vector`, a byte for each flag with pointers as iterators. The
  flag arrays of maps, the footprints of combat and the visited places of
  a hero and of a creature bank use it. The other vectors of bool are only
  set and asked and stay the library's.
- An owning pointer that goes on into a call, a member or a list says
  `std::move`. The campaign editor does it in some sixty places.
- `setp` has two arguments, `bitset::at` is `test`, `what()` is
  `noexcept`, `requires` (a keyword of C++20) is `required` in three
  locals of town.cpp, and files include `<string.h>`, `<cmath>` and
  `<algorithm>` themselves, which the old `<string>` brought along.
- A size that goes into a stream says `u32(x.size())`: `size_t` has 64
  bits, and the stream has no operator for it any more.
- `k_text_communications_failure` is declared `extern` and was defined
  `static` in combat_window.cpp, which Visual C++ 6.0 took for the extern
  one. It is that.

### What the old library decided

[vc6_algorithm.h](../include/game/vc6_algorithm.h) has the algorithms
whose result the standard leaves open, done as the library of Visual C++
6.0 did them: `vc6_sort` (which of two equal elements comes first),
`vc6_push_heap`, `vc6_pop_heap` and `t_vc6_priority_queue` (which of two
equally near points a path search takes first) and `vc6_random_shuffle`
(which numbers it asks the generator for). They are written from what
the original program's own instantiations of these functions do. Those
instantiations, run in an emulator on 146 cases (sorts with many equal
keys, series of pushes and pops, shuffles), give the same result as this
header on Linux and as wasm32. With the same cases libstdc++'s
`std::sort` differs in 56 of 102, and libc++'s heap in 16 of 35 too.

**Not done yet: no call uses the header.** The calls and what is known of
them:

| Call | Equal elements | Use |
| --- | --- | --- |
| `std::priority_queue` of the adventure and the combat path finder | everywhere | `t_vc6_priority_queue`: decides paths |
| `std::push_heap`, `std::pop_heap` in carryover_data.cpp | heroes of equal power | `vc6_`: decides who comes along |
| `std::random_shuffle` in metatile_map.cpp | | `vc6_random_shuffle`: the look of the terrain |
| sorts by one number: gate pairs (adv_subterranean_gate.cpp, by distance), production options (player.cpp, adventure_ai.cpp, by value; sold-out ones are all 0), terrain costs (combat_terrain_map.cpp), icons of the world view (dialog_view_world.cpp, by depth), players by team (dialog_network_setup.cpp), servers (dialog_network_join.cpp) | common | `vc6_sort` |
| attack angles (ai_combat_data_cache.cpp) | two targets seen under the same angle from one cell | `vc6_sort` |
| sorts by a name without regard to case: layers (bitmap_group.cpp, bitmap_pool.cpp), spells (mage_guild_window.cpp, spellbook_window.cpp), skills (skill_properties.cpp), string table (string_table.cpp) | if the data has a name twice | `vc6_sort` |
| heroes for the lord of a town (dialog_choose_lord.cpp) | equal power and priority | `vc6_sort` |
| setups of a new map, creatures by experience (score_computer.cpp), metatiles by ordinal (metatile_map.cpp), biographies (default_heroes.cpp), skills of the creature display | none: the comparison ends with a number that is different for each | stays `std::sort` |
| the lists of maps and of saved games (new_map_dialog.cpp, dialog_file.cpp), profile.cpp | common | `vc6_sort`; files of the platform side |
| `std::stable_sort` in dialog_caravan_creation.cpp | | has one right result; stays |

**Order of evaluation.** Visual C++ 6.0 evaluates the arguments of a call
from right to left, Clang on Linux and for the browser from left to
right. A scan of every call and construction for two arguments that draw
a random number, read a stream or change a variable finds one that
matters, `t_map_point_2d offset(random_number_generator() % 3,
random_number_generator() % 3)` in metatile_map.cpp (the original draws
the column first); the 46 other statements with two reads or draws are
ordered by `&&`, `||` or `if`. Not changed yet. Calls whose effects have
other names than `random*`, `rand`, `get<>`, `read*`, `++`, `--`, `pop*`
and `next` were not looked for.

**Order between files.** The original makes the global objects of its
files in link order, and the build keeps that order (the list of
src/game/CMakeLists.txt). A scan of the initializers finds no global that is made from a global of
another file. What depends on the order:
the factories of map objects and of combat spells register themselves,
and for one type the last registration wins (object_registration.cpp);
the processors of network messages are asked in the order of their files.

**Containers ordered by an address.** Some 25 maps and sets have a pointer or
a counted pointer as key, and `t_counted_ptr_base::operator<` compares
addresses. Where the game walks through one, the order is that of the
memory manager's addresses: in the original another one after each start,
and not to be repeated by any port. Open: which of them are walked through
and decide something (candidates: the creatures of an area effect
(`t_combat_creature_set`), `t_effect_map` of an attack, the losers of a
day in town.cpp, the visiting armies of the town window), and an order
that does not depend on the host for those.

### Numbers with a point

The game's sources are compiled with `-ffp-eval-method=double`: a float
expression is worked out in double and rounded where it is stored, as on
the x87 of the original. Clang then also gives the expression the *type*
double: `sizeof(a * b)` is 8 for two floats, and a template or an
overloaded function sees a double. For a file or a message that would be
eight bytes for four, without a word from the compiler. How it was looked
for, by the compiler:

- every source compiled twice without optimization, with
  `-ffp-eval-method=double` and `=source`, and the functions of the two
  sets of objects compared: they are the same, so no template and no
  overloaded function is chosen differently (three calls of `maximum` and
  `std::max` were, and say `<float>` since the first link);
- the syntax tree of every source asked ([tools/float_types.cq](../tools/float_types.cq))
  for `sizeof` of such an expression, for calls of a template made for
  double, and for `<<` and `>>` with a number with a point: nothing in
  the game's code but `pow(4.0, i)`.

Floats go into files through `put<float>` and `get<float>` alone, seven
times in three files, each with its type. So that it stays so,
streambuf_operators.h deletes `put` for a double without a named type and
`<<` and `>>` for every number with a point, and
[tests/float_types.cpp](../tests/float_types.cpp) is compiled with the
game's options in every build: it fails if a float expression is not a
double, or if one of those calls compiles.

The library differs too: Visual C++ 6.0 has `sqrt` for double only, the
host's `<math.h>` also for float. `sqrt(float(x))` therefore took the
float one in four places of hero.cpp and ai_value.cpp and says
`sqrt(double(float(x)))` now. No other function of `<math.h>` is called
with a float (the objects name the functions they call).

### The values of numbers with a point

Measured, not changed yet. The engine's test of 26 kinds of float
expression (its numbers are those of Visual C++ 6.0) was run with the
game's options on x86_64 and as wasm32:

| Source | x86_64 | wasm32 |
| --- | --- | --- |
| as the game writes it | 13 of 26 kinds differ | 14 |
| spelled out (`double` where the original kept a value unrounded) | 1 | 2 |
| that, with `sqrt(double(x))` and `u32(i64(x))` | 0 | 0 |

So the options alone do not give the original's numbers; the source has
to say what the original did. What that needs, counted in the syntax
tree of the game and in the original's code:

| What | Where | Needs |
| --- | --- | --- |
| A float function returns what a calculation left, unrounded | 78 of the 199 float functions (122 `return` statements, 81 of them in ai_value.cpp), and 17 more that return what one of those returned; in the original 66 of its 155 float functions that are not inlined | the result type `double`. It follows from the source alone and can be done by a script; a virtual function changes with all its versions; a caller that gives the result to a template says `<float>`, which is where the original rounded |
| A float local that the original kept in a register | 333 float locals in 154 functions, 114 of them fed by a calculation. By the original's code, roughly: 60 functions (109 locals) keep no float in their frame, 25 (36) store as many as they have, 41 (138) fewer, 28 (50) are inlined | `double` for the local. Only the old code says which: the 60 by a script, the 41 one by one, the 28 with the function they are inlined into |
| A number too large for an `int` or below 0 for an unsigned | 157 conversions to a signed integer, 5 to an unsigned one (sorted_clip_list.cpp, town.cpp, adventure_path_finder.cpp) | the original keeps the low 32 bits. x86_64 gives -2147483648 for a signed one and the same as the original for an unsigned one; wasm32 gives the nearest limit for both. `i32(i64(x))` and `u32(i64(x))` are right everywhere: the 5 at once, the signed ones where a run with `-fsanitize=float-cast-overflow` reports one |
| `<math.h>` | `log` 10 calls, `atan2` 5, `sin` 4, `pow` 4, `cos` 3, `exp` 2 | `sqrt`, `pow`, `floor` and `ceil` agree with the original on the test's values with glibc and with musl. The others are not in the test yet |

A division by a constant is a multiplication by the reciprocal on the
engine already. The test and its numbers are the engine's
(decomp-notes); the two spellings of the last row of the first table are
this port's addition.

### Open

- The browser build: 127 of 638 sources passed the syntax check with
  libc++ before `auto_ptr` went; the rest was that and what follows from
  it. Left: `binary_function` (adv_map_point.h), `std::bind2nd` (hero.cpp),
  and a new pass.
- Tasks not begun: sizes of what goes into files with 64-bit pointers
  ([engine_types.cpp](../tests/engine_types.cpp) is still the 32-bit one:
  its checks of library classes, pointers to members and `long` have to
  go, the records stay), a `bool` inside a record that is read whole
  (`::read(stream, &record, sizeof(record))`) and holds a byte that is
  neither 0 nor 1, bit-fields and `-mms-bitfields`, `%ld` in texts of the
  data, code pages and the case of letters.

### Divergences of the source

| Behaviour | Original | Here | Why |
| --- | --- | --- | --- |
| The weight the combat AI gives to freeing its creatures from an enemy (`t_combat_ai::get_zoc_change_weight`) | starts from a variable that was never set: the address of the target, another number in each run | starts from 16,777,216 | an address has 64 bits here, and a combat has to go the same way each time it is replayed |
| The order of the keys of the combat AI's attack angles (`t_attacker_defender_key`) | two attackers of one target are each smaller than the other | the smaller address is the smaller key | that is no order: the map of today's library lost entries, handed out its own head as an entry, and the angles were written over the battlefield. The game ended when the computer weighed a ranged attack |
| The factories of the scripts' actions and expressions (`k_factory`) | made because Visual C++ 6.0 read every virtual function of a class it saw | each class names its factory in a type ([names_static_member.h](../include/game/names_static_member.h)) | standard C++ makes a static member of a template only where something uses it. Without the factories no script could be read: a saved game or a map with one ended the program |
| The table of the values of Tactics, read by the computer players from one place in front of it to five behind it (ai_value.cpp) | finds the numbers that stand beside the table in the program: 0.25, 0.3 and five that read as almost 0 | `tactics_value` gives 0.25, 0.3 and 0 | what stands beside a table is another thing in each build |
| The growth of the creatures of level 4 (`t_player::m_weekly_creature_growth`) | written one place behind the array | written to the place of its level | behind the array stands another member here. Nothing that is left in the game reads the value |
| An empty place of an army in `t_army::compute_initial_alignment_and_xp` | adds its 0 one place in front of a table | adds nothing | the same |
| A byte of a file that stands for a `bool` and is neither 0 nor 1 | true | true, made 1 on the way in (`get<bool>`) | a `bool` of today's compilers holds 0 or 1, and code made for it reads anything from another byte |
| Four members that are read before anything sets them (the adventure frame's mode, the map renderer's animation flag, a film's due flag, the enemy marker's army) | whatever the memory held | false, true, false and no army | with a byte that was neither 0 nor 1 the adventure frame read 190 places beside its two selections |
| The copy of a picture whose lines lie wholly beside it (`t_bitmap_layer_16::copy`) | asks its vector for a negative number of rows, which the library takes for a small one | asks for none | today's library ends the program. It did when the computer attacked a town |
| The cast in `t_counted_ptr` | a C cast, which Visual C++ 6.0 made with the class it had seen in full | `static_cast`, and the headers that were missing | where the class was only declared, Clang took the address as it was, 8 bytes off: the town hall showed wrong materials |
| The buffer of a shared file | an array freed as one object | freed as an array | the two are different calls |
| The end of the thread that loads a fight's animations (`t_sequence_loader`) | stopped after its queue, locks and signal are gone | stopped first | the resting thread's condition looks at the signal here, so a fight out of a saved game ended with a crash |
| The logarithm of a speed of 0 in the options dialog | the smallest integer, by the conversion of x86 | the smallest integer, said so | no integer holds it; the text it goes to is replaced at once |

## Build and run

```sh
nix run .                               # builds build/linux/heroes4 and runs the tests
nix run .#play -- /path/to/heroes4      # the game, on your installed Heroes IV Complete
nix run .#web                           # builds build/web: heroes4.html, .js, .wasm
```

By hand: `nix develop`, then `cmake --preset linux` and `cmake --build
--preset linux`; `nix develop .#web` and `emcmake cmake --preset web` for
the browser. `HOMM4_DATA` names the installed game. The preset
`linux-asan` builds the same game with the sanitizers for addresses,
undefined behaviour and conversions of a number with a point that no
integer holds.

A run without a window, as the tests do it (here the program that stands in the game's place; the game takes the
same variables):

```sh
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy HOMM4_DATA=... HOMM4_USER_DATA=build/player \
  HOMM4_INPUT_REPLAY=tests/replay/window.replay HOMM4_SCREENSHOT=out/ build/linux/homm4_window
```

A replay runs on the game's clock alone and opens no sound device, so two
runs of one replay show the same pictures; `HOMM4_AUDIO_RENDER` still
writes its sound to a file. SDL's `dummy` video driver is the one to use:
on the machine of this work its `offscreen` driver went through the NVIDIA
OpenGL driver and grew by the size of a frame, 3 MB, with every picture
shown, in the game and in a program of 40 lines without the game alike.
Whether a window on a screen grows too is not known.

## Stages

1. This design. Done.
2. The build: presets `linux` and `web`, the flake, the old compilers out.
   Done.
3. The interface and the hosted library. Done: the whole game compiles
   and links on Linux (`build/linux/heroes4`), with the clock, the tasks,
   the files, the settings, the window, the input, the screen, the sound,
   MP3 and the films behind `include/platform`. The tests `platform`,
   `window` and `one_door` pass; `tests/window.cpp` also links for the
   browser.
4. The main menu without a window. Done for the menu: on an installed
   Heroes IV Complete the game shows the two logos and the film of Winds
   of War, to their ends or cut short by Escape, then the main menu at
   1024x768 with its pointer; a button opens its list, Quit asks and ends
   the program with status 0. Two runs of one replay give the same
   screenshots, and the rendered sound is not silent.
5. The game itself, by recorded input without a window. Done on Linux,
   with `HOMM4_FIX_BUGS` on, and each replay also in the `linux-asan`
   build, where the sanitizers report nothing after the repairs:
   - a new game on a single map: the map opens, a hero leaves the town,
     walks and picks up gold, the town builds and recruits, and 31 turns
     end with the computer players' moves and the dialog of the new month;
   - a fight when the computer attacks the town, played by hand and then
     by the computer to the results, and the same fight by Quick Combat;
   - a game saved here opens again from the main menu and plays on; a
     game saved by the Windows game opens and plays on; the autosaves of a
     turn are written;
   - the first map of the first campaign with its opening text and a text
     that a script shows on day 3, and the tutorial with its texts.
6. The browser. Done: the whole game is `build/web/heroes4.wasm`, 17 MB
   with its page and script, through `src/platform/web` and
   `web/library.js` behind the same interface. It was played in a headless
   Chromium with the sound muted, each recorded session to its end:
   - the main menu and its lists, and Quit from the menu and from a game;
   - the two logos and the film, with their sound written to a file;
   - a new game with a walking hero, ends of turns and a save, then the
     page loaded again and that save loaded and played on;
   - a save of the Linux game and one of the Windows game loaded, the
     second into a fight that runs to the Combat Results and back to the
     map; a save of the browser opens on Linux;
   - the first map of the first campaign with its texts;
   - the page as a player starts it: a real click on Start, real pointer
     and key, and the sound's device running.

   With the same saved game and settings the screenshots are those of
   Linux, byte for byte (32 of 32 in six sessions); the sound of the logos
   and the film differs in 1,792 of 13 million bytes. At the host's pace a
   session keeps up with the game's clock in a browser that draws with the
   processor. The test `browser` of the web preset repeats the new game,
   the reload and the start by hand. Not tried: Firefox and Safari, a
   folder remembered from an earlier visit, network games.

Open, and known:

- At the main menu a click on the picture of a line presses it; a click
  on its words does nothing. The source says so (the text lies over the
  button and hands the click to the menu), but the original has to be
  watched for it.
- The first two seconds of the rendered sound, the first logo's, reach
  the limit of 16 bits.
- `-ffp-eval-method=double` is honoured by Clang for x86_64 and by
  Emscripten for wasm32 alike (`FLT_EVAL_METHOD` is 1, and a sum of three
  floats keeps the bit that single precision loses). But Clang gives a
  float expression the type `double`: a template or an overloaded function
  that gets such an expression sees a double. Three calls of `maximum` and
  `std::max` said so at compile time; the silent cases are being looked
  for. The engine branch has a test with the numbers of Visual C++ 6.0 for
  26 kinds of expression, which is to be run here for x86_64 and wasm32.
- The sound thread refills its buffers when the main task waits. A load
  that takes longer than about 1.7 s without a wait would leave a gap in
  the music. Measured on a busy machine: a single map, the first map of a
  campaign, the tutorial and a saved game each load in 0.1 to 0.4 s, and
  in a run at the host's pace with the sound device open no buffer ran
  dry. On the adventure map the game shows 45 pictures in a second of its
  clock, and one costs about 1 ms.
- The loader of a fight's animations loads everything in one turn
  (Threads, above). The fight at a town's walls opened without a pause
  that the measurements show.
- The course of a game depends on where its memory lies: with one heap
  arena instead of several the computer players moved otherwise from the
  fourth week on. Something is ordered by its address. Random results
  need not repeat, so that stays. Two runs of one build repeat; another
  build can play another game from the same replay, as the fight at the
  town's walls did after a change elsewhere.
- One round of valgrind's memcheck over a new game and the end of a turn:
  besides what is repaired above, a saved game holds the bytes between the
  members of records that are written whole, which nothing sets (the
  original's saves hold such bytes too), and a scaled picture has points
  that nothing sets and that the change of its colours reads
  (scale_bitmap.cpp, hue_pixel.cpp). Fights, films and the campaign were
  not run under memcheck.
- A game that went on and the same game saved and loaded show the same
  day, the same gold and the same map after six turns; their pictures
  differ in the steps of animations, and their saves of the seventh day
  differ in size by 2 %. Saving a loaded game at once gives the file that
  was loaded but for 71 places: four bytes in its head, one number of two
  bytes in 54 records, a place on the map in a dozen records that had
  none before, two counters, and eight bytes more.
- Clang works out the arguments of a call from left to right, the original
  from right to left.
- Names of saved games with letters outside ASCII: Linux takes the bytes
  as they are; the browser's files have Unicode names and need a
  translation.
- Without `HOMM4_DATA` the Linux program takes the folder that
  `nix run .#play` remembered, or its own. It does not ask with a dialog
  yet.
