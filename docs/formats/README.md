# File formats

[Source guide](../README.md) | [Archives](archives.md) | [Maps and campaigns](maps.md) | [From one scenario to the next](campaigns.md) | [Scripts](scripts.md) | [Saved games](saved-games.md) | [Network messages](network.md)

Which files the game reads, and the function that reads each. The [archives](archives.md) (`*.h4r`) lie in the folder `Data`:

| Archive | Members | What it holds |
| --- | ---: | --- |
| `heroes4.h4r` | 17,523 | the base game |
| `text.h4r` | 18 | tables and texts |
| `music.h4r`, `movies.h4r` | 27, 24 | MP3 and Bink |
| `updates.h4r` | 128 | patches |
| `storm.h4r`, `storm_override.h4r` | 124, 1,142 | The Gathering Storm |
| `x2.h4r`, `x2_override.h4r` | 220, 2,121 | Winds of War |

## Formats

The first word of a member's name is its kind. Members that are only another name for a member are not counted.

| kind | members | read by |
| --- | ---: | --- |
| archive index | 9 | `t_resource_file_dir::read` |
| `actor_sequence` | 14,450 | `t_actor_sequence_24::read` |
| `adv_object` | 2,511 | `t_adv_object_model_24::read` |
| `sound` | 1,061 | `t_sound_header::read` |
| `combat_object` | 1,037 | `t_combat_object_model_24::read` |
| `layers` | 855 | `t_bitmap_group_24::read` |
| `animation` | 250 | `t_animation_24::read` |
| `combat_actor` | 167 | `read(streambuf &, t_combat_actor_model_definition &)` |
| `adv_actor` | 146 | `read(streambuf &, t_adv_actor_model_definition &)` |
| `terrain` | 61 | `t_metatile_texture_24::read` |
| `game_maps` | 25 | `t_multi_scenario_campaign_file_header::read`, `t_adventure_map::read_from_map`; [layout](maps.md), [scripts](scripts.md) |
| `battlefield_preset_map` | 23 | `t_battlefield_preset_map::read` |
| `bink` | 22 | `binkw32.dll` |
| `font` | 21 | `t_font::read` |
| `castle` | 19 | `t_combat_castle::read` |
| `table` | 17 | `t_table::read` |
| `bitmap_raw` | 9 | `t_bitmap_raw_24::read` |
| `strings` | 7 | `t_string_table::read` |
| `transition` | 1 | `t_transition_mask::read`, `read(streambuf &, t_transition_set_array &)` |
| `combat_header_table_cache` | 1 | `t_combat_header_table::read` |

Outside the archives:

| file | read by |
| --- | --- |
| `maps/*.h4c`, `maps/Contest Maps/*.h4c` | as `game_maps`, without the [blocks](maps.md) around the file |
| `high_scores.dat` | `read_high_scores_file` |
| `*.aop` | the campaign editor, `campaign_editor.exe` |
| `default.pbg` | the campaign editor |
| `*.h4s`, [saved games](saved-games.md) | `t_adventure_map::read` |
| `data/carryover.dat`, [heroes for later campaigns](campaigns.md#datacarryoverdat) | `create_carryover_data` |

heroes4.exe does not name the files of the editor.

What the computers of a network game send each other is no file, but it is read and written the same way: [messages](network.md).
