# The editor as a second image: what is open

[How the image works](../tooling/images.md). [What to match in the editor](editor.md) is another page.

## Recognizing functions of the shared units

Matching the instructions outside the linker's fields gives several candidates for these
functions. The fields tell them apart.

- At `0x0062e7a0` the reader and the accessor both give `0x0084b14c` for `k_primary_skill`.
  The same reader sets `k_skill_alignments` at `0x0084df30`. At `0x0062ef80` the address of
  `k_skill_properties` must stay `0x0084b230`, which selects `get_name(t_skill const&)`.
- The loop at `0x0064a820` walks the 49 land codes at `0x0074c4b4`. The table of ocean codes
  has only 48 entries and the river table has other values.
- The immediate at `0x00636197` sets the bit mask `k_spell_property_resisted` alongside the
  column number. It happens to be the address of a string in the editor. See
  [numbers.tsv](../../config/retail/editor/numbers.tsv).
- The editor reaches `sleep_for`, unlike the game. The call at `0x005c2dd6` goes to
  `t_signal::wait_for_message`.

## Borders of `link-order.tsv`

A unit's stretch is used twice: a function that only its unit can define is looked for there, and the build lists the functions
of the stretch. Four borders were wrong by the functions that an object writes behind its template initializer (the tables'
functions of its classes): they belong to the object in front. `editor_adv_object`, `editor_stationary_adv_object`,
`editor_gateway` and `editor_placed_event_trigger` are corrected by hand. The same shift is likely at other borders between
two objects of the editor's own. No table says which class belongs to which object, so no check finds them yet. A lead: the
first function of an object is often the initializer of its first constant, and the functions in front of it are named by the
tables of the classes of the object before.

The thunks from `0x0040e8d0` through `0x0040ea80` adjust the pointer for
`t_abstract_stationary_adv_object`. The first initializer of `abstract_tile` follows at
`0x0040ea90`. The same evidence places the end of `adv_actor_model` at `0x004176b0`
and of its cache at `0x0041a140`. The destructors for the table in `adv_object_strings`
extend through the thunk at `0x0043b280`. The shrine properties start `adv_object_type`
at `0x0043b290`.

Four more files now come from the game. Compare the addresses of their data and their neighbours as well as their code.

- `circle_calculator` fits between `child_frame` and `clip_list`. All 11,544 bytes of the game's constant section occur
  together at `0x007245d8`. The obstacle brush uses the offsets eight bytes in, then the two ring tables.
- The twelve default obelisk rewards at `0x00732ad8` follow `default_heroes`. Its own initializer is at `0x004d5c80`.
  The next one, `0x004d5e30`, fits `default_obelisk_rewards` before `dialog_template_data`.
- The conservatory dialog reads the five spell counts at `0x007273a8`. They stand between the data of `compressed_filter`
  and `convert_16_bit`. There is only one initializer of `ctype<wchar_t>::id` there, at `0x00496700`. The shared file
  emits it. The two wrappers of `crc32` use just the C interface of zlib. The initializer alone cannot tell which file
  included `<string>`. The same bytes also appear in `configuration` in the game.
- `hero_class_properties` refers to `get_alignment_relationship` from a hiring routine that the editor never uses. Only
  the initializer fits at `0x0044e730`. Its position between `ai_data_property_page` and `animation` supports this file
  without proving its name.

Nine objects named `unit_<rva>` still have just this initializer in the image. All 32 bytes agree with the
one at `0x00637940` in `stdafx`, allowing for the distance of the call to `atexit`.
They share the guard at `0x0085afe0` and the exit function at `0x00555d40`. Each has
its own entry in the initializer table. The manifest compiles the single include in
`stdafx.cpp` once for each object. Their original filenames and any discarded code
are unknown.

The last thunk of `main_frame` at `0x005d1890` adjusts the receiver by `0x228` and goes
to the deleting destructor at `0x005cba90`. The first initializer of `map_renderer`
follows at `0x005d18a0`. The first function of `transition_coordinates` is
`translate_transition_code` at `0x0064a7d0`, just before the check for land.

The editor also compiles `debug_message`, `direction`, `profile` and `script_target_type`
from the game sources. The log stream at `0x00839d18`, the eight direction names at
`0x00839e30`, the vector at `0x00849160` and the four target tests at `0x0062b210`
through `0x0062b240` identify them.

The four overloads of `get_target_name` start another object at `0x005b2db0`. We call it
`editor_script_target_names`. The two copies of the `ctype` initializer at `0x005b09e0` and
`0x005b3290` enclose the end of the expression factories and the four ordinary functions.
The last factory refers to the constructor at `0x005b2ca0`. Compiling the overloads on their
own reproduces both initializers, all four functions and the string operations in the callers
at `0x005aa140` through `0x005aafa0`.

The action dialogs extend to the start of the first ordinary function of the expression
dialogs at `0x004b5740`. The last simple player action's deleting destructor calls
`0x004b56c0`. The actions at `0x0049c5d0` and `0x004a3b90` use the thunk at `0x004b5720`.
The message map of the set-variable dialog already refers to the shared thunk at
`0x004b5730` in its entry at `0x00727834`.

The expression dialogs end immediately before the initializer of the creature table at
`0x004ce740`. The two dialog replacements call `0x004cde30` and `0x004cdea0`. The arithmetic
constructors behind them use `0x004cdfa0`, and the message maps of the binary dialogs still
refer to the thunk at `0x004ce730` for the button that edits the right operand.

The object starting at `0x0061c650` is `rock_terrain`. The first initializer sets the
tile dimensions. The tables at `0x00749ac8`, `0x00749cc0` and `0x00749d20` associate
twelve groups of edge masks with cavern and stone wall models. The campaign document
calls `0x0061d830` from `0x004665c0` for each affected tile. The getter at `0x0061ee30`
and its visitor at `0x0061ee50` identify a wall among the objects on that tile.

## The link: `homm4 --image editor link`

Not begun. The plan, in the order in which each step can be checked:

1. Objects. Every unit of `link-order.tsv` gets an object: ours where the unit has source, else a stand-in that the build cuts
   out of the player's own `campaign_editor.exe`, as the delink step already does for the comparison
   (`build/editor/objdiff/raw/UNIT.obj`: code, relocations and names from the census). Nothing of these bytes goes into Git. The
   game's link did this for SmartHeap before it had source: `git log --grep "stand-in"` shows how (commit 5979b5691 and those
   around it), and `homm4.core.placeholders` is what is left of it.
2. Data. The stand-ins need the data that their code names: the delink step writes code only. The stretches of `.rdata`, `.data`
   and `.bss` between the names of `placements.tsv` and of the census's relocation targets have to be cut the same way, each
   into the object whose code names it first.
3. Libraries. `NAFXCW.LIB`, `CTL3D32S.LIB`, `LIBCMT.LIB` and `LIBCPMT.LIB` are in the toolchain.
   The editor builds eleven zlib objects, its MFC version of SmartHeap and the two HTML Help functions from source.
   The Objective Toolkit has no library file. Its stretches
   (`config/retail/editor/library-zones.tsv`) become stand-ins, one for each group of `toolkit-classes.tsv` where the borders
   allow it, so that one group after the other can be replaced by source of `vendor/objective-toolkit`.
4. Resources. `src/campaign_editor/campaign_editor.rc` gives all 357 resources byte for byte with `RC.EXE /r` when the build
   first writes the 44 binary files that its statements name into `res\`, each from the executable's resource of that kind and
   id (`homm4.core.resources` does it for the game), and when `INCLUDE` has MFC's headers and `vendor/objective-toolkit/resources`.
5. The link itself with the stock `LINK.EXE` and the order of `link-order.tsv`; then `link-diff` per section, with one figure
   more: how many bytes still come from the player's file.

`homm4.build.link`, `link_diff` and `homm4.match.link_state` take their paths from `homm4.core.image` only in part: `link` and
`link-diff` are not among the commands that know another image yet.

## Smaller things

- [source-times.tsv](../../config/retail/editor/source-times.tsv) gives the seconds of the 67
  compilations whose unnamed namespaces the editor names in type information. The second
  for `map_renderer` puts `g_water_color` and `g_impassable_color` on four-byte boundaries.
  VC6 loads these with a 32-bit instruction and `g_trigger_color` with a 16-bit one in
  `draw_tile_passability` at `0x005d3fd0`. Other variables still stand in a different
  [order in .bss](../matching/README.md#what-bss-says).
- The census of the editor's funclets is in the build (`build/editor/gen/funclets.tsv`: 15,958 funclets, 4,999 stubs); no table
  of it is tracked, as for the game.
