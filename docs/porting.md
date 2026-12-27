# Porting

New World moves the game from Win32 to Linux (x86_64) and the browser
(wasm32). Both play the same game as Complete 3.0: the same random
sequence, file formats, saved games and campaigns, and the same order of
everything a player can notice. This page is the plan. What is done says
so under [Stages](#stages).

There is one build: CMake, Ninja and Clang, C++20, the host's own standard
library. Visual C++ 6.0, Wine, clang-cl and the 1998 library are not part of
this branch.

## Layers

```text
src/game, include/game       the game. It calls platform:: and never asks which system it runs on
include/platform/            what the game asks of the system, written like the game (snake_case, t_, k_)

src/platform/hosted/         that interface on every system: clock, tasks, files, settings, sound mixer,
                             replay and recording, the session folder
  sdl3/                      the window, input, the screen and the sound output through SDL3
  ffmpeg/                    Bink films and MP3 through FFmpeg
  system.h                   what Linux and the browser each do in a way of their own
src/platform/linux/          that for Linux: threads that take turns, folders, the crash report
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

Each header says what the game asks for. The files named are the game's
that call it; before the port they called Windows or a library themselves.

| Header | The game asks | Called by |
| --- | --- | --- |
| `clock.h` | the millisecond clock (`timeGetTime`), a sleep, the time of day | `game_time.cpp`, `sound.cpp`, `random.cpp`, `dialog_file.cpp`, `campaign_file_header.cpp` |
| `random.h` | the Microsoft runtime's `rand` and `srand`, one state for each task | six files that pick a picture with `rand()` |
| `runtime.h` | the Microsoft runtime's names that the host's C library lacks: `stricmp`, `strnicmp`, `memicmp`, `itoa`, `_vsnprintf` | throughout |
| `file.h` | to open a game path as a `FILE*` or by a handle, the host's name of a game path for a stream, the current folder, a folder's entries, to delete a file | `os_file.cpp`, `standard_c_file.cpp`, `resource_dir.cpp`, `dialog_file.cpp`, `new_map_dialog.cpp`, `directory_changer.h`, `windows_game.cpp`, every file that opens a `std::fstream` |
| `settings.h` | named numbers and texts under a key, for the user or for the computer | `configuration.cpp`, `heroes4.cpp` |
| `notice.h` | a message outside the game's screen and the end of the program, a line for the developer, another program to start | `windows_game.cpp` (`fatal_error`, `run_program`), `debug_message.cpp`, `profile.cpp` |
| `task.h` | a thread, a signal to wait for, a lock that one thread may take twice | `thread.cpp`, `signal.cpp`, `data_lock.cpp` |
| `window.h` | the one window with its title, the next event of the mouse, the keys and the window itself, a wait for one, the place of the mouse, which keys are down | `windows_game.cpp`, `override_input_handler.cpp`, `text_edit_window.cpp` |
| `keys.h` | the numbers of Windows' virtual keys under their Windows names (`VK_BACK`), which the game's tables hold | the same three |
| `screen.h` | a screen of a size, in a window or full, and a copy of pixels to it | `windows_game.cpp` |
| `sound.h` | a buffer of samples that plays once or in a loop, its position, volume and balance; a decoder that turns MP3 data into samples | `sound.cpp`, `mp3_stream.cpp` |
| `movie.h` | a Bink film at a place in an open file: its size, whether the next picture is due, the picture as 16-bit pixels, what it changed, a sound track, the volume, a pause | `bink_wrapper.cpp` |
| `memory.h` | how much memory the computer has and how much the game holds | `memory_manager.cpp` |

The game keeps its own classes above these (`t_thread`, `t_signal`,
`t_data_lock`, `t_os_file`, `t_paint_surface`, `t_sound_player`,
`t_bink_wrapper`, `t_network_peer`): the original was cut from Windows
there, and what the game does with an event or a sound is not Windows' own.

## What goes out of the tree

`cmake/vc6-wine.*`, `cmake/clang-*.cmake`, `cmake/windows-rules.cmake`,
`tools/clang_*.py`, `tools/retail_inputs.py` with `tools/heroes4` and
`cmake/pictures.tsv`, `src/heroes4.dsw`, `src/game/heroes4.dsp`,
`src/game/heroes4.rc`, `src/game/clang_vc6.cpp`, `src/libraries` (the import
files of Bink and Miles), `vendor/bink-1.0j`, `vendor/miles-6.1c`,
`vendor/smartheap-6.01` and `include/smrtheap.h`. The memory comes from the
host's `operator new`. zlib 1.1.3 stays in `vendor`: saved games and maps
are written with it.

The game's menu bar goes with the resource script. Its File menu repeats
buttons of the game. The cheat menu, which the original shows with a
command line argument, is not there yet, and the game says so when asked
for it.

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
the half that was played. The platform has the same kind of buffer, and a
mixer that plays all buffers through SDL at 44.1 kHz. A buffer's position
is reckoned from the game's clock, not from what the host has played, so
the game does the same thing whether or not anyone listens. Volumes are
hundredths of a decibel as in DirectSound. `HOMM4_AUDIO_RENDER` writes the
mix to a WAV file instead of a device. FFmpeg's MP3 decoder stands where
Miles' was; its samples may differ in the last bit, and the game never
reads them back.

### Films

`t_bink_wrapper` opens a film at its place in a resource file. FFmpeg's
Bink demuxer and decoder read it from there, with the arithmetic of
`binkw32.dll` for the colours and Bink's own schedule on the game's clock
(Heroes III's port has both, checked against the original pictures). The
film's sound is a buffer of the mixer; a film with several sound tracks
plays the one the game selects.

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
waits through Asyncify for its pieces. The player's folder is in IndexedDB.
No threads of the browser are used, so the page needs no special headers.

## The original's behaviour

The source keeps what the original's compiler and library decided where a
player can notice it; [the game's source](#the-games-source) lists how.
The platform's part:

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
| `enum t_x` | `enum t_x : int` | All enums of Visual C++ 6.0 are `int`. Without the type Clang makes an enum without negative values `unsigned int`: it cannot be declared before it is defined (41 places do), a bit-field of it is unsigned, and a -1 kept in it becomes 4294967295 on the way into a 64-bit integer or a `double`. In a file it has four bytes either way. |
| `long`, `unsigned long`, `1L` | `i32`, `u32`, `1` | `long` has 64 bits on 64-bit Linux and 32 in the browser. The game writes it into maps, saved games and messages (235 `get` and `put`), wraps it in its random numbers and counts times with it. The names come from [fixed_ints.h](../include/game/fixed_ints.h), which `precompiled.h` includes. |
| `__int64` | `long long` | |
| `std::_cpp_min`, `std::_cpp_max` | `std::min`, `std::max` | names of the old library |
| `stricmp`, `strnicmp`, `memicmp`, `_vsnprintf` | `platform::stricmp` ... | The Microsoft runtime's functions, with the same results (`platform/runtime.h`). |
| `std::auto_ptr<t_x>`, `std::auto_ptr<t_x>(0)` | `std::unique_ptr<t_x>`, `std::unique_ptr<t_x>()` | libc++ has no `auto_ptr` in C++20. One place hands such a pointer on and says `std::move`. |

**Merging the engine.** Every such line would conflict with the next
change of the engine in it. So merge with

```sh
python3 tools/standard_cxx.py merge engine-complete-3.0
sh tools/after_merge.sh
git commit
```

`merge` converts the common ancestor and the incoming branch first and
merges those, so only real changes meet; the commit still has the engine's
commit as its second parent. A file that this branch has not converted is
merged as it is.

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

### Open

- The browser build: 127 of 638 sources passed the syntax check with
  libc++ before `auto_ptr` went; the rest was that and what follows from
  it. Left: `binary_function` (adv_map_point.h), `std::bind2nd` (hero.cpp),
  and a new pass.
- `-ffp-eval-method=double` gives a float expression the type `double`.
  Three calls of `maximum` and `std::max` no longer compile and say
  `<float>` (platform branch). To find: a float expression that goes to an
  overloaded or templated function and silently takes the `double` one
  (`put(stream, a * b)`, `stream << a * b`, `abs`, `minimum`).
- The engine's float work (functions that return a float unrounded, float
  locals that the original kept in a register, numbers too large for an
  `int`) and its test of 26 kinds of expression come by a merge.
- All integers by size (`int` to `i32` and so on) come from the engine
  with its `fixed_ints.py`; `standard_cxx.py` then leaves the integers to
  it and keeps fixed_ints.h identical to the engine's.
- Tasks not begun: sizes of what goes into files with 64-bit pointers
  ([engine_types.cpp](../tests/engine_types.cpp) is still the 32-bit one:
  its checks of library classes, pointers to members and `long` have to
  go, the records stay), `get<bool>` of a byte that is neither 0 nor 1,
  bit-fields and `-mms-bitfields`, `%ld` in texts of the data, code pages
  and the case of letters.

### Divergences of the source

| Behaviour | Original | Here | Why |
| --- | --- | --- | --- |
| The weight the combat AI gives to freeing its creatures from an enemy (`t_combat_ai::get_zoc_change_weight`) | starts from a variable that was never set: the address of the target, another number in each run | starts from 16,777,216 | an address has 64 bits here, and a combat has to go the same way each time it is replayed |

## Build and run

```sh
nix run .                               # builds build/linux/heroes4 and runs the tests
nix run .#play -- /path/to/heroes4      # the game, on your installed Heroes IV Complete
nix run .#web                           # builds build/web: heroes4.html, .js, .wasm
```

By hand: `nix develop`, then `cmake --preset linux` and `cmake --build
--preset linux`; `nix develop .#web` and `emcmake cmake --preset web` for
the browser. `HOMM4_DATA` names the installed game.

A run without a window, as the tests do it:

```sh
SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy HOMM4_DATA=... HOMM4_USER_DATA=/tmp/player \
  HOMM4_INPUT_REPLAY=tests/replay/menu.replay HOMM4_SCREENSHOT=out/ build/linux/heroes4
```

## Stages

1. This design.
2. The build: presets `linux` and `web`, the flake, the old compilers out.
3. The interface and the hosted library: files, clock, random, settings,
   notices, tasks; then window, input, screen; then sound, MP3 and films.
   The game links on Linux.
4. The main menu without a window, with a screenshot. Then a new game, the
   end of a turn, a fight, save and load, by recorded input under the
   virtual clock.
5. The browser.
