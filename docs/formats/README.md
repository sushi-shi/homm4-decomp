# File formats

[Source guide](../README.md) | [Limits of the engine](../engine-limits.md) | [What changed since the first release](../versions.md)

Every file and record that the game or its campaign editor reads, with a drawing of its bytes and an example from the files of the
game.

## Start with the file you have

```text
 on the disk                 first                         then

 Data/*.h4r ----------> find the name, unpack ------> member; the first word of its name is its kind
                                                       |
     table, strings  <---------------------------------+------> layers, bitmap_raw, font
     names, texts and numbers                          |        pictures and letters
                                                       |
     terrain, transition  <----------------------------+------> animation, actor_sequence, adv_object, combat_object
     the ground and its edges                          |        what moves, and what stands on a map
                                                       |
     adv_actor, combat_actor  <------------------------+------> castle, battlefield_preset_map,
     which pictures a creature has                     |        combat_header_table_cache: battlefields
                                                       |
     sound, bink  <------------------------------------+
     samples, MP3, films                               | game_maps
                                                       v
 maps/*.h4c ----------> texts and lengths ----------> packed maps ---> map ---> events ---> scripts
                                                                        |
                                                                        +-----> objects, ground, heights
                                                                                    |  the game goes on
                                                                                    v
 games/*.h4s ---------> unpack ---------------------> header ---> cells, players, objects, replay, combat
                                                                                    |
 another computer <---- packets <---- messages <------------------------------------+  what has changed

 Data/carryover.dat --> an archive that the game writes ---> heroes and artifacts for a later campaign
 Data/high_scores.dat --> unpack ---> best results           *.aop, *.pbg ---> objects and brushes of the editor
```

A campaign can lie in an archive or in a file of its own; a saved game has the whole map in it, in another form than the map that it
began with.

### Archives and what is in them

| File or kind of member | Start here |
| --- | --- |
| `*.h4r`, `data/carryover.dat` | [Directory, members, aliases, which archive wins](archives.md) |
| `table`, `strings` | [Rows, cells and keys, and which columns the game reads by their number](tables.md) |
| `layers`, `bitmap_raw`, `font` | [Pictures of layers, colors and alpha, letters](images.md) |
| `animation`, `actor_sequence`, `adv_object`, `combat_object` | [Frames, their places, footprints and depths](sprites.md) |
| `terrain`, `transition` | [Tiles, masks, and how one ground runs into the next](terrain.md) |
| `adv_actor`, `combat_actor` | [Which pictures and measures a creature, hero or ship has](actors.md) |
| `castle`, `battlefield_preset_map`, `combat_header_table_cache` | [Walls, decks and bridges](battlefield.md), [the list of obstacles](battlefield.md#the-list-of-obstacles) |
| `sound`, `bink` | [Samples, MP3 and films](sounds.md) |
| `game_maps` | [Campaigns and maps](maps.md) |

### Maps, campaigns and saved games

| File or record | Start here |
| --- | --- |
| `*.h4c` | [Campaign file](maps.md#campaign-file-h4c), [header of a map](maps.md#header-of-a-map), [the map itself](maps.md#the-map-itself) |
| objects of a map | [Data by kind](maps.md#data-of-an-object), [army](maps.md#army-in-a-map), [hero](maps.md#hero-in-a-map), [town](maps.md#town-in-a-map) |
| ground of a map | [Cells and heights](maps.md#cells-and-heights), [terrain](terrain.md) |
| events and quests | [Scripts](scripts.md), their [bytes](scripts.md#the-tree-in-bytes) and [words](scripts.md#words) |
| `*.h4s` | [Saved games](saved-games.md): [objects](saved-games.md#objects), [heroes](saved-games.md#heroes), [replay](saved-games.md#the-replay), [combat](saved-games.md#a-combat) |
| `data/carryover.dat` | [What a campaign takes along](campaigns.md), [its bytes](campaigns.md#datacarryoverdat) |
| network game | [Packets and messages](network.md) |

### Settings and the editor's files

| File or record | Start here |
| --- | --- |
| `data/high_scores.dat` | [Best results](settings.md#datahigh_scoresdat) |
| registry | [What the game keeps there](settings.md#registry-the-game), and [the editor](settings.md#registry-the-campaign-editor) |
| `*.aop` | [The objects that the editor offers](settings.md#aop); it reads and writes `current.aop` |
| `*.pbg` | [Its brushes](settings.md#defaultpbg); it reads and writes `current.pbg` |

### Reading a drawing

All numbers of the files are little-endian, and offsets begin at 0. Each page says at its top how a text is stored; nearly all are a
length of two bytes and as many characters, without a zero at the end.

```text
 version(2)          a field of two bytes                  name(text), name: text    length and characters
 n(2)  n x hero      a number, and as many heroes          [ level(2) ]              only if what is in front says so
 u8 u16 u32          numbers of 1, 2 and 4 bytes           i8 i16 i32                the same with a sign

 05 00  48 65 6C 6C 6F   2A 00
 | 5 |  H  e  l  l  o  | 42 |      a text and a number of two bytes
```

## Formats

The archives lie in the folder `Data`:

| archive | members | what it holds |
| --- | ---: | --- |
| `heroes4.h4r` | 17,523 | the base game |
| `text.h4r` | 18 | tables and texts |
| `music.h4r`, `movies.h4r` | 27, 24 | MP3 and Bink |
| `updates.h4r` | 128 | patches |
| `storm.h4r`, `storm_override.h4r` | 124, 1,142 | The Gathering Storm |
| `x2.h4r`, `x2_override.h4r` | 220, 2,121 | Winds of War |

The first word of a member's name is its kind. Members that are only another name for a member are not counted.

| kind | members | read by |
| --- | ---: | --- |
| [archive index](archives.md) | 9 | `t_resource_file_dir::read` |
| [`actor_sequence`](sprites.md) | 14,450 | `t_actor_sequence_24::read` |
| [`adv_object`](sprites.md) | 2,511 | `t_adv_object_model_24::read` |
| [`sound`](sounds.md) | 1,061 | `t_sound_header::read` |
| [`combat_object`](sprites.md) | 1,037 | `t_combat_object_model_24::read` |
| [`layers`](images.md) | 855 | `t_bitmap_group_24::read` |
| [`animation`](sprites.md) | 250 | `t_animation_24::read` |
| [`combat_actor`](actors.md) | 167 | `read(streambuf &, t_combat_actor_model_definition &)` |
| [`adv_actor`](actors.md) | 146 | `read(streambuf &, t_adv_actor_model_definition &)` |
| [`terrain`](terrain.md) | 61 | `t_metatile_texture_24::read` |
| [`game_maps`](maps.md) | 25 | `t_multi_scenario_campaign_file_header::read`, `t_adventure_map::read_from_map`; [layout](maps.md), [scripts](scripts.md) |
| [`battlefield_preset_map`](battlefield.md) | 23 | `t_battlefield_preset_map::read` |
| [`bink`](sounds.md) | 22 | `binkw32.dll` |
| [`font`](images.md) | 21 | `t_font::read` |
| [`castle`](battlefield.md) | 19 | `t_combat_castle::read` |
| [`table`](tables.md) | 17 | `t_table::read` |
| [`bitmap_raw`](images.md) | 9 | `t_bitmap_raw_24::read` |
| [`strings`](tables.md) | 7 | `t_string_table::read` |
| [`transition`](terrain.md) | 1 | `t_transition_mask::read`, `read(streambuf &, t_transition_set_array &)` |
| [`combat_header_table_cache`](battlefield.md) | 1 | `t_combat_header_table::read` |

Outside the archives:

| file | read by |
| --- | --- |
| `maps/*.h4c`, `maps/Contest Maps/*.h4c` | as `game_maps`, without the [blocks](maps.md) around the file |
| [`high_scores.dat`](settings.md#datahigh_scoresdat) | `read_high_scores_file` |
| `*.aop`, [objects for the editor](settings.md#aop) | the campaign editor, `campaign_editor.exe`; it writes `current.aop` |
| `default.pbg`, [its brushes](settings.md#defaultpbg) | the campaign editor; it writes `current.pbg` |
| `*.h4s`, [saved games](saved-games.md) | `t_adventure_map::read` |
| `data/carryover.dat`, [heroes for later campaigns](campaigns.md#datacarryoverdat) | `create_carryover_data` |

heroes4.exe does not name the files of the editor.

What the computers of a network game send each other is no file, but it is read and written the same way: [messages](network.md).
