# The editor as a second image: what is open

[How the image works](../tooling/images.md). [What to match in the editor](editor.md) is another page.

## Functions of the shared units that are not exact

Of the 2,828 functions that our objects of the editor's units have there, 2,815 are exact and 13 are open (27 December 2026;
all but four of the units are the shared ones). Each cause stands once:

| Function | Unit | What differs |
| --- | --- | --- |
| `sleep_for` | `game_time` | The editor calls `t_signal::wait_for_message` where our source calls `wait`. The code is the same otherwise. |
| `draw_tile_passability` | `map_renderer` | Other code (89%). Only the editor reaches this function. |
| `get_skill_alignment` | `skill_properties` | Two fields name `k_primary_skill` where ours name `k_skill_alignments`. |
| `get_keyword(t_skill const&)` | `skill_properties` | One field of `k_skill_properties` lies 16 bytes further on. |
| `is_ocean_transition_code` | `transition_coordinates` | One of two fields of `k_ocean_transition_codes` is 4 bytes off. |
| `get_flag_animation` | `adv_object_flag` | Other bytes outside of the fields. |
| `get_properties(t_spell)` | `spell_properties` | Not looked at yet (99.99%). |
| one initializer, `_$E104` | `abstract_adventure_map` | Not looked at yet (99.75%). |
| `~t_abstract_cache<t_bitmap_group>` and three of its callers | `creature_traits`, `bitmap_group_cache`, `bitmap_layer_cache` | The callers go to `0x4ce6b0`, which our destructor is not. LINK may have folded it with a function of the editor's own; the border of `creature_traits` is to be checked first. |
| `t_abstract_resource_cache_data<t_actor_sequence>`'s deleting destructor | `actor_sequence_cache` | The destructor that it calls has no name yet. |

The first six are the editor's source: it was compiled from a text that differs from the game's in these places. To do: look
whether the older programs have the editor's form (`homm4 debug-map --versions`). An `#ifdef` goes in only where the editor's
project is known to have defined a name; else the editor's form is a note at the function.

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

The two CRC functions lead into their own `ctype<wchar_t>::id` initializer at `0x00496700`.
The compiler emits one for each of the surrounding objects too. Eleven other objects
named `unit_<rva>` have just this initializer in the image. All 32 bytes agree with the
one at `0x00637940` in `stdafx`, allowing for the distance of the call to `atexit`.
They share the guard at `0x0085afe0` and the exit function at `0x00555d40`. Each has
its own entry in the initializer table. The manifest compiles the single include in
`stdafx.cpp` once for each object. Their original filenames and any discarded code
are unknown.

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

- `config/retail/editor/source-times.tsv` does not exist, so the number in the name of an unnamed namespace
  (`?%C:\Work\campaign_editor\terrain.cpp189819903`) is not the editor's, and the variables of such a namespace stand in another
  order in `.bss` than in the editor. The comparison does not see it; the link will. The numbers stand in the editor's type
  information, as the game's do.
- The census of the editor's funclets is in the build (`build/editor/gen/funclets.tsv`: 15,958 funclets, 4,999 stubs); no table
  of it is tracked, as for the game.
