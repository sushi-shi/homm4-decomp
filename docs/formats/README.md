# File formats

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

## Two readers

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
  as on a map. It writes [scripts](scripts.md) as text, too, and turns the text into their bytes again.
- `homm4-save` has [saved games](saved-games.md). `homm4-oracle` opens the parts that lie packed in them, and compares two
  of them by names.
- C++: the usual matching loop. A decoder that is byte-exact is the retail decoder, so agreement with it is agreement
  with the game.

## Checks

    cd tools
    cargo build --release
    target/release/homm4-oracle census DATA                  every member of every archive in the folder DATA
    target/release/homm4-oracle census --kind font DATA      one kind
    target/release/homm4-oracle census MAPS                  the files outside the archives that have a reader
    target/release/homm4-oracle show DATA/text.h4r table.skills.h4d      one member as text
    target/release/homm4-oracle dump DATA/heroes4.h4r terrain.grass.1.1.h4d grass.png        an image, drawn
    target/release/homm4-oracle scripts --check DATA MAPS    every script of every map as text and back
    target/release/homm4-oracle rebuild DATA MAPS            every member and file taken apart and put together again
    target/release/homm4-oracle rebuild --kind font DATA     one kind
    target/release/homm4-oracle rebuild GAMES                the same for saved games and what lies packed in them
    target/release/homm4-oracle compare ONE.h4s OTHER.h4s    what is different in two saved games
    target/release/homm4-oracle repack DATA MAPS             every packed stream and directory, there and back

A reader passes when it accepts every member and stops at its last byte. That shows the layout is right, not that
each field has the right value. For that:

    homm4 parity DATA                                        both readers of every kind that has both
    homm4 parity --kind table DATA

    archives --parity.exe-->          <kind>.cxx  \
             --homm4-oracle fields--> <kind>.rust /  equal, line for line?

`parity.exe` is `tools/parity/parity.cpp` linked with the objects that `homm4 build` compares with heroes4.exe, and
runs under Wine. It must come from the original compiler: that way the code that opens an archive, unpacks a member
and reads it is the game's, byte for byte. The kind `archive` is the directory of an archive itself. To add
a kind, print its fields in `parity.cpp` and in `homm4-oracle/src/fields/`, each from its own reader's result.

DATA is `Data` of GOG Complete 3.0 (installer 76223).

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

Two columns say what was measured, and the first does not imply the second:

- **read**: the reader in C++ and the one in Rust find the same values in every member and stop at its last byte. Nothing was
  written.
- **there and back**: a member is taken apart, put together again from its parts, and has the same bytes. `rebuild` does
  it, without a difference in any member of a kind that says yes here. The gzip around the members comes back the same in
  every kind; see [archives](archives.md).

The first word of a member's name is its kind. "Read by" is the function that takes the member's bytes; addresses are
those of `heroes4.exe`. Members that are only another name for a member are not counted.

| kind | members | read by | Rust | read | there and back |
| --- | ---: | --- | --- | --- | --- |
| [archive index](archives.md) | 9 | `t_resource_file_dir::read` 0x00801450 | `homm4-h4r` | yes | yes, [with its members](archives.md) |
| [`actor_sequence`](sprites.md) | 14,450 | `t_actor_sequence_24::read` 0x0041bf80 | `homm4-image` | yes | yes |
| [`adv_object`](sprites.md) | 2,511 | `t_adv_object_model_24::read` 0x0044d860 | `homm4-image` | yes | yes |
| [`sound`](sounds.md) | 1,061 | `t_sound_header::read` 0x0085b6c0 | `homm4-resource` | yes | yes |
| [`combat_object`](sprites.md) | 1,037 | `t_combat_object_model_24::read` 0x00606eb0 | `homm4-image` | yes | yes |
| [`layers`](images.md) | 855 | `t_bitmap_group_24::read` 0x0058e2e0 | `homm4-image` | yes | yes |
| [`animation`](sprites.md) | 250 | `t_animation_24::read` 0x0051f4e0 | `homm4-image` | yes | yes |
| [`combat_actor`](actors.md) | 167 | `read(streambuf &, t_combat_actor_model_definition &)` 0x005defd0 | `homm4-resource` | yes | yes |
| [`adv_actor`](actors.md) | 146 | `read(streambuf &, t_adv_actor_model_definition &)` 0x0042cfc0 | `homm4-resource` | yes | yes |
| [`terrain`](terrain.md) | 61 | `t_metatile_texture_24::read` 0x00797260 | `homm4-image` | yes | yes |
| [`game_maps`](maps.md) | 25 | `t_multi_scenario_campaign_file_header::read` 0x005a9c30, `t_adventure_map::read_from_map` 0x004d12d0; [layout](maps.md), [scripts](scripts.md) | `homm4-map` | 11 values of each header | yes |
| [`battlefield_preset_map`](battlefield.md) | 23 | `t_battlefield_preset_map::read` 0x00584930 | `homm4-resource` | yes | yes |
| [`bink`](sounds.md) | 22 | `binkw32.dll` | outside the game | | no: a film, which the game hands to the library as it is |
| [`font`](images.md) | 21 | `t_font::read` 0x0071bee0 | `homm4-image` | yes | yes |
| [`castle`](battlefield.md) | 19 | `t_combat_castle::read` 0x005e8b30 | `homm4-resource` | yes | yes |
| [`table`](tables.md) | 17 | `t_table::read` 0x0087d820 | `homm4-resource` | yes | yes |
| [`bitmap_raw`](images.md) | 9 | `t_bitmap_raw_24::read` 0x00599710 | `homm4-image` | yes | yes |
| [`strings`](tables.md) | 7 | `t_string_table::read` 0x008796e0 | `homm4-resource` | yes | yes |
| [`transition`](terrain.md) | 1 | `t_transition_mask::read` 0x008c4e70, `read(streambuf &, t_transition_set_array &)` 0x008c4f20 | `homm4-image` | yes | yes |
| [`combat_header_table_cache`](battlefield.md) | 1 | `t_combat_header_table::read` 0x005ff650 | `homm4-resource` | yes | yes |

Outside the archives:

| file | read by | Rust | read | there and back |
| --- | --- | --- | --- | --- |
| `maps/*.h4c`, `maps/Contest Maps/*.h4c` | as `game_maps`, without the [blocks](maps.md) around the file | `homm4-map` | 11 values of each header | yes |
| [`high_scores.dat`](settings.md#datahigh_scoresdat) | `read_high_scores_file` 0x007433a0 | `homm4-resource` | yes | yes |
| `*.aop`, [objects for the editor](settings.md#aop) | the campaign editor, `campaign_editor.exe` 0x0042d5e0; it writes `current.aop` | `homm4-map` | | yes |
| `default.pbg`, [its brushes](settings.md#defaultpbg) | the campaign editor, 0x0060d8d0; it writes `current.pbg` | `homm4-map` | | yes |
| `*.h4s`, [saved games](saved-games.md) | `t_adventure_map::read` 0x004d44a0 | `homm4-save` | | yes, for version 58; no file of an older one was there to try |
| `data/carryover.dat`, [heroes for later campaigns](campaigns.md#datacarryoverdat) | `create_carryover_data` 0x005aa580 | | | |

heroes4.exe does not name the files of the editor.

What the computers of a network game send each other is no file, but it is read and written the same way: [messages](network.md).

### Put together again

What `rebuild` puts together comes from the values that the readers give, not from the old bytes: numbers of things and
lengths, where the rows of a layer and the columns of a tile start, the runs of a tile, the summary of the alpha and the
numbers of the base layers are worked out anew. What the files have besides them:

- A layer has one byte too many behind the summary of its alpha if its number of pixels, divided by 128, leaves 125, 126, 127 or 0:
  5,192 of the 171,611 layers that have a summary. The formula for the length gives that, `(pixels + 131) / 128`. In some files
  the byte is not 0: probably what lay in the memory of the tool that wrote it.
- `combat_object.obstacles.cactus.14` answers two of its five questions with 0x24 and 0x32 instead of 0 or 1, and
  `combat_header_table_cache` has the same bytes.
- Eight members of `animation` have a number for a base point that they say is not given.
- An `adv_object` without edges that trigger it has bits for its cells instead, which the game skips.
- In the 208 maps, 162 armies have a patrol with a radius of -1, for which the game drops the way of patrol. It is 1 in all of
  them.

A map goes the whole way: each of its events, objects and cells is written from its values, the map is packed again, and the
campaign is put together around it. Apart from those armies the maps have nothing that the game would read as something
else: every yes is 1, every word of a script or link has the game's spelling, and no number has bits that the game cuts off.

## Images

The kind `terrain_drawn` compares pixels: the game's own code draws every tile of the 61 terrains into memory, once whole
and once through the next of the transition masks, on a ground of one color of 16 bits. Rust draws the same with colors cut
to 5, 6 and 5 bits. All rows are equal.

The kind `layers_drawn` does the same for each layer of the kind `layers`, alone in a bitmap of its own size on the same
ground: once at full opacity (`row`), once with an opacity of 7 of 15 (`faint row`). `t_bitmap_group`'s constructor
0x0058e510 turns every layer of a file into a `t_paletted_16_layer`, whatever its alpha depth; the game makes a
`t_bitmap_layer_16` only when it scales a layer. A layer without width or height has no rows. All rows are
equal here, too.

Every image but `bitmap_raw`, `font`, `terrain` and `transition` is made of layers, `t_bitmap_layer_24::read` 0x00595880.
The layouts are drawn in [Pictures and fonts](images.md), [Animations and objects](sprites.md) and [Ground](terrain.md). Versions in
the files:

| kind | versions |
| --- | --- |
| `actor_sequence` | 2; image sequence 2 and 3 |
| `adv_object` | 6, and 19 members of 3, 4 and 5; image sequence 1, 2 and 3 |
| `combat_object` | 2, and 6 members of 0; image sequence 2 and 3 |
| `animation` | 1 and 2 |
| `font` | 1 |

- 32 pixels of a layer with alpha have a summary (clear, solid, keyed, mixed) that decides how the game draws them.
  The census computes it again from the alpha: all files agree.
- The game sorts the layers of an image by name. The frames of an `animation` count in that order; `actor_sequence`,
  `adv_object` and `combat_object` find their frames by name. 57 members of `adv_object` are not sorted in the file.
- 15 members of `layers` have a name twice, 14 of them with two different pictures, such as `cowl_of_resistance` in
  `layers.icons.artifacts.armor`. All have more than 16 layers, where the `std::sort` of Visual C++ 6 does not keep the
  order of the file. `homm4_image::sort` gives the order of the game.
- `homm4-oracle fields` prints layers in that order. `tools/homm4-oracle/src/fields/image.rs` says what the lines mean;
  labels that start with `file.` are values that the game does not keep.
- Numbers and names of types in `adv_object` and `combat_object` do not always agree. The name wins.
