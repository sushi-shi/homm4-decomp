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

Eight more of the objects that kept only this initializer are files of the game, too. Each stands where the alphabet puts
the file, and in the game most of them keep the same single initializer.

| Address | File | What says so |
| --- | --- | --- |
| `0x0040c3c0` | `abstract_file` | the only file of the game between `abstract_bitmap` and `abstract_resource_cache` that the editor can link; `os_file` derives from its class |
| `0x00494d10`, `0x00494d30`, `0x00494d50` | `color_count`, `color_cube`, `color_sum` | three objects between `clip_list` and `complex_scriptable_event_category`, as in the game. `t_color_sum::get_delta` names `__alldiv` and `__allmul`: their objects stand in the runtime between those that `capitalize` and `dialog_template_data` ask for, and nothing calls them |
| `0x005fff40` | `missile_type` | the names of its missiles, `0x008100b8` to `0x00810173`, between the data of `mini_map_window` and `new_campaign_dialog` |
| `0x00615c30` | `palette_creator` | uses the three color files; the only file in question between `ownable_owner_pane` and `patrol_info_pane` |
| `0x00618690` | `progress_handler` | the alphabet alone: between `profile` and `prompt_for_file_name` |
| `0x0062cf40` | `skill` | the alphabet alone: between `simple_adv_object_image` and `skill_properties` |

The object at `0x00401000` is a second copy of `stdafx`: the same two pointers to SmartHeap's variables stand in front of the
data of all objects, at `0x007dd230`, and at the place of `stdafx`, at `0x00814898`. All 32 bytes of these initializers agree
with the one at `0x00637940` in `stdafx`, allowing for the distance of the call to `atexit`. They share the guard at `0x0085afe0`
and the exit function at `0x00555d40`. Each has its own entry in the initializer table.

`artifact_properties` lacks a table. Between `k_parchment_text` at `0x00826e10` and the end of the unit at `0x0082db01` the original has
0x800 bytes that no code refers to: 0x3e0 from `0x00826e28`, 0x400 from `0x00827220` and 0x20 from `0x0082dae0`. The variables of our
dropped `get_icon` and `get_potion_effect` fill 0x420 of them. The other 0x3e0 are four bytes for each of the 248 artifacts, so a
function that LINK dropped has a table of its own there, as `s_effects` is one. The game has no such table, and no symbol names it.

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

## The link

The [normal Windows link](../tooling/images.md#linking-the-editor) builds a working
`campaign_editor.exe` from the editor and shared game sources, the SDK, and the two
[Stingray libraries](../reference/editor-libraries.md#linking-the-stingray-libraries)
from the user's original program. This link resolves all symbols without `/FORCE`.
In Wine the rebuilt editor opened a scenario, toggled the grid, opened Map Properties
and saved a copy. The original editor saved the same 48,859 bytes from the same input.
The imports agree, their names (515 in 13 DLLs), the order in which LINK met them and their places in the tables, and so
does the Rich header with its 1,538 objects by compiler. What decides this is in
[editor-libraries.md](../reference/editor-libraries.md#the-order-of-loading).
The entire resource section agrees, including the 357 compiled resources and padding.

The file still differs. Separate the remaining work into three measurements.

1. For the compiled sources check current function bytes and the functions the compiler
   omitted from the expected object. Use `homm4 --image editor status functions --non-exact --cur`
   and the unit's missing and extra reports.
2. Use `homm4 --image editor link-diff UNIT` to distinguish changed object order,
   different folds and different lengths. Check library selection and section order
   against the program's layout before recording a linker decision. Keep one source
   definition for each operation even when the linker folded several copies.
3. Compare headers, exception data, addresses, imports and sections with
   `homm4 --image editor link-diff --write`. Record the first difference that still
   requires a linker decision. Compare every byte, including padding and resources,
   before reporting an exact link.

## Smaller things

- [source-times.tsv](../../config/retail/editor/source-times.tsv) gives the seconds of the 67
  compilations whose unnamed namespaces the editor names in type information. The second
  for `map_renderer` puts `g_water_color` and `g_impassable_color` on four-byte boundaries.
  VC6 loads these with a 32-bit instruction and `g_trigger_color` with a 16-bit one in
  `draw_tile_passability` at `0x005d3fd0`. Other variables still stand in a different
  [order in .bss](../matching/README.md#what-bss-says).
- The census of the editor's funclets is in the build (`build/editor/gen/funclets.tsv`: 15,958 funclets, 4,999 stubs); no table
  of it is tracked, as for the game.
