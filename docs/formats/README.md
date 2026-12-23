# File formats

Every format of the game exists twice here, written independently:

    src/      the game's own C++, matched against heroes4.exe            the reader the game has
    tools/    a Rust crate, written from the code of the exe             the reader to check it against

The two are compared on the game's own files, as in homm2-decomp and homm3-decomp. Neither side may be written by
translating the other: a mistake would then be in both and never show.

- Rust: `homm4-read`, `homm4-h4r` and the crates of the formats have no dependencies, no allocation and no unsafe
  code. `homm4-oracle` has the files, gzip and reports.
- `homm4-resource` has the small kinds and `high_scores.dat`.
- `homm4-map` has campaigns and the maps in them, from the header to the last height. It gives the packed maps as
  bytes, and `homm4-oracle` unpacks them. It also has the two files of the campaign editor, whose objects are stored
  as on a map.
- C++: the usual matching loop. A decoder that is byte-exact is the retail decoder, so agreement with it is agreement
  with the game.

## Checks

    cd tools
    cargo build --release
    target/release/homm4-oracle census DATA                  every member of every archive in the folder DATA
    target/release/homm4-oracle census --kind font DATA      one kind
    target/release/homm4-oracle census MAPS                  the files outside the archives that have a reader
    target/release/homm4-oracle show DATA/text.h4r table.skills.h4d      one member as text

A reader passes when it accepts every member and stops at its last byte. That shows the layout is right, not that
each field has the right value. For that:

    homm4 parity DATA                                        both readers of every kind that has both
    homm4 parity --kind table DATA

    archives --homm4-oracle pack--> <kind>.members --parity.exe-->          <kind>.cxx  \
                                                   --homm4-oracle fields--> <kind>.rust /  equal, line for line?

`parity.exe` is `tools/parity/parity.cpp` linked with the objects that `homm4 build` compares with heroes4.exe, and
runs under Wine. It must come from the original compiler: that way the bytes that read the file are the game's. To add
a kind, print its fields in `parity.cpp` and in `homm4-oracle/src/fields.rs`, each from its own reader's result.

DATA is `Data` of GOG Complete 3.0 (installer 76223). Its archives:

| archive | members | what it holds |
| --- | ---: | --- |
| `heroes4.h4r` | 17,523 | the base game |
| `text.h4r` | 18 | tables and texts |
| `music.h4r`, `movies.h4r` | 27, 24 | MP3 and Bink |
| `updates.h4r` | 128 | patches |
| `storm.h4r`, `storm_override.h4r` | 124, 1,142 | The Gathering Storm |
| `x2.h4r`, `x2_override.h4r` | 220, 2,121 | Winds of War |

## Formats

The first word of a member's name is its kind. "Read by" is the function that takes the member's bytes; addresses are
those of `heroes4.exe`. Members that are only another name for a member are not counted.

| kind | members | read by | Rust | compared |
| --- | ---: | --- | --- | --- |
| archive index | 9 | `t_resource_file_dir::read` 0x00801450 | `homm4-h4r` | |
| `actor_sequence` | 14,450 | `t_actor_sequence_24::read` 0x0041bf80 | | |
| `adv_object` | 2,511 | `t_adv_object_model_24::read` 0x0044d860 | | |
| `sound` | 1,061 | `t_sound_header::read` 0x0085b6c0 | `homm4-resource` | |
| `combat_object` | 1,037 | `t_combat_object_model_24::read` 0x00606eb0 | | |
| `layers` | 855 | `t_bitmap_group_24::read` 0x0058e2e0 | | |
| `animation` | 250 | `t_animation_24::read` 0x0051f4e0 | | |
| `combat_actor` | 167 | `read(streambuf &, t_combat_actor_model_definition &)` 0x005defd0 | `homm4-resource` | |
| `adv_actor` | 146 | `read(streambuf &, t_adv_actor_model_definition &)` 0x0042cfc0 | `homm4-resource` | |
| `terrain` | 61 | not looked up yet | | |
| `game_maps` | 25 | `t_multi_scenario_campaign_file_header::read` 0x005a9c30, `t_adventure_map::read_from_map` 0x004d12d0 | `homm4-map` | |
| `battlefield_preset_map` | 23 | `t_battlefield_preset_map::read` 0x00584930 | `homm4-resource` | |
| `bink` | 22 | `binkw32.dll` | outside the game | |
| `font` | 21 | `t_font::read` 0x0071bee0 | | |
| `castle` | 19 | `t_combat_castle::read` 0x005e8b30 | `homm4-resource` | |
| `table` | 17 | `t_table::read` 0x0087d820 | `homm4-resource` | yes |
| `bitmap_raw` | 9 | `t_bitmap_raw_24::read` 0x00599710 | | |
| `strings` | 7 | `t_string_table::read` 0x008796e0 | `homm4-resource` | yes |
| `transition` | 1 | `t_transition_mask::read` 0x008c4e70, `read(streambuf &, t_transition_set_array &)` 0x008c4f20 | | |
| `combat_header_table_cache` | 1 | `t_combat_header_table::read` 0x005ff650 | `homm4-resource` | |

Outside the archives:

| file | read by | Rust |
| --- | --- | --- |
| `maps/*.h4c`, `maps/Contest Maps/*.h4c` | as `game_maps`, without the buffer around the file | `homm4-map` |
| `high_scores.dat` | `read_high_scores_file` 0x007433a0 | `homm4-resource` |
| `*.aop` | the campaign editor, `campaign_editor.exe` 0x0042d5e0 | `homm4-map` |
| `default.pbg` | the campaign editor, 0x0060d8d0 | `homm4-map` |
| saved games | not looked up yet | |

heroes4.exe does not name the files of the editor.
