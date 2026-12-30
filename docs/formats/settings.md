# Settings, high scores and the editor's own files

[File formats](README.md) | [Archives](archives.md) | [Maps and campaigns](maps.md) | [Saved games](saved-games.md)

What the game and the campaign editor remember outside of maps and saved games: a small file with the best results, values
in the registry of Windows, and two sorts of files with the objects that the editor offers.

All numbers of the files are little-endian. A text is a `uint16` length and its characters.

## `data\high_scores.dat`

The ten best results of single maps and the ten best of campaigns.
[`read_high_scores_file` and `write_high_scores_file`](../../src/game/high_scores.cpp) handle it as one stream of gzip,
packed like a [saved game](saved-games.md).

```text
version(2) = 0   map 1 .. map 10   campaign 1 .. campaign 10
                 |
                 +-->  creature   int32   the rank that the score was worth, -1 for none
                       days       text    \
                       score      text     |  the two numbers are texts, too
                       player     text     |
                       map        text    /   or campaign
```

The file that comes with the game has 577 bytes, 824 unpacked. The first result takes 47 of them:

```text
 0   00 00                        version 0
 2   17 00 00 00                  creature 23
 6   02 00 "15"                   days
10   03 00 "294"                  score
15   09 00 "Maranthea"            player
26   15 00 "Beowulf Meets Grendel"
49   31 00 00 00                  creature 49, the next result
```

- The places are in the order of the file. A new result goes in front of the first one that has fewer points, and the last
  one drops out. With as many points as another it stays behind it.
- The names of the players, the maps and the campaigns that nobody has beaten yet are texts of the game, and so are
  written into the file in its language.
- Without a file, or with another version, the game takes its own twenty results. If the file ends inside of a text, the
  game takes the results up to there. If it is empty, or ends where the number of a creature should stand, the game ends
  with it.
- A creature with a number that the game does not have becomes -1.

## Registry: the game

[`t_game::initialize`](../../src/game/heroes4.cpp) names the key, and all values go through
[configuration.cpp](../../src/game/configuration.cpp).

```text
HKEY_CURRENT_USER
  SOFTWARE\New World Computing\Heroes of Might and Magic IV
    army_speed        REG_DWORD   150
    music_volume      REG_DWORD   0
    Multiplayer_IP    REG_SZ      ...

HKEY_LOCAL_MACHINE
  SOFTWARE\New World Computing\Heroes of Might and Magic IV\1.0
    apppath           REG_SZ      folder of the game, asked only if the current folder has no folder "data"

HKEY_CURRENT_USER
  Software\GameSpy\GameSpy Arcade
    InstDir           REG_SZ      folder of GameSpy Arcade, of another maker
```

A value with another type counts as missing, and then the default holds. The game makes a key that is not there. It writes
a value as soon as the player changes it, not when it ends.

### Numbers

Most are read at the start by [`load_options`](../../src/game/options.cpp). "Yes" is any number but 0.

| Name | Default | Meaning |
| --- | ---: | --- |
| `army_speed` | 150 | speed of the own armies on the map, in percent |
| `enemy_speed` | 200 | speed of the others |
| `combat_speed` | 150 | speed in combat |
| `sound_volume`, `music_volume` | 0 | hundredths of a decibel: 0 is the loudest, -10000 is silent; films take that of the music |
| `quick_combat` | 0 | yes: a combat is worked out at once, without a battlefield |
| `guards_move` | 1 | yes: guards wander on the map; the last choice for a new game |
| `adventure_animations` | 1 | yes: objects on the map move |
| `show_enemy_moves` | 1 | yes: one sees the moves of the others |
| `show_move_path` | 1 | yes: the way of an army is shown |
| `show_coordinates` | 1 | yes: the place under the mouse is shown |
| `army_movement_reminder` | 1 | yes: the game asks at the end of a turn if an army can still move |
| `show_combat_damage`, `show_combat_deaths` | 1 | yes: these numbers fly up in combat |
| `show_other_combat_text` | 1 | yes: other words fly up, too |
| `show_combat_grid` | 0 | yes: the grid of the battlefield |
| `show_combat_movement_shading` | 0 | yes: the cells that a creature can reach |
| `enable_shroud` | 1 | 0: the whole map is open; only the cheat menu can do that, and a network game undoes it as long as it lasts |
| `resolution` | 1024 | width: 800, 1024 or 1280; anything else counts as 1024 |
| `full_screen` | 1 | 0: in a window, if the desktop is wider than the game |
| `game_intro`, `storm_intro`, `wow_intro` | 0 | 1 once the introduction was shown, one for each edition |
| `chat_window_x`, `chat_window_y` |  | place of the chat; without both it is centered at the bottom |

The windows for the options have scroll bars with other numbers. Their speeds go from -2 to 6, their volumes from 0 to
100:

```text
position      -2    -1     0     1     2     3     4     5     6
speed         50    71   100   141   200   283   400   566   800      = 100 * 2 ^ (position / 2)
                                                             800 for the others also sets show_enemy_moves to 0

volume, 50 of 100   ->   log2(0.50) * 1000 = -1000
```

So the default speed of 150 lies between two positions. The window shows 1, and the 150 stays until somebody moves the
bar.

### Texts

| Name | Default | Meaning |
| --- | --- | --- |
| `Multiplayer_Player_Name` | the label of the field | name in a network game |
| `Multiplayer_Session_Name` | the label of the field | name of an own network game |
| `Multiplayer_Password` | empty | its password, as it was typed |
| `Multiplayer_Player_Count` | `6` | most players, as a text |
| `Multiplayer_Port_Number` | `4377` | its port, as a text |
| `Multiplayer_IP` | empty | the address of the last direct connection |

They are read and written by the windows for a [new network game](../../src/game/dialog_network_host_game.cpp), for
[joining one](../../src/game/dialog_network_join.cpp) and for the
[direct connection](../../src/game/dialog_network_direct_connect.cpp). A text comes back one character longer than it was:
the game counts the zero at its end.

## Registry: the campaign editor

The library MFC keeps these under
`HKEY_CURRENT_USER\Software\New World Computing\Heroes of Might and Magic IV Campaign Editor`, with the list of the last
files. The editor adds:

| Section | Name | Type | Meaning |
| --- | --- | --- | --- |
| `layout` | `window_placement` | bytes | a `WINDOWPLACEMENT`: place of the main window. The editor of this branch writes its place and its bars into a [file of its own](../../src/editor/settings.cpp) |
| `layout` | `last_layout_version` | number | who wrote the bars: 0 the first game, 1 The Gathering Storm, 2 Winds of War |
| `bar_state` and others that begin with it |  |  | the bars, as the library stores them |
| `adv_object_palette` | `metagroup`, `bar` | number | the page and the group that were open in the window with the objects |

Winds of War brought new bars. If an older edition wrote the last layout, the editor of Winds of War does not read the
bars.

## `*.aop`

The objects in the editor's window, in pages with groups. The editor looks in the folder `data` for `current.aop`, then
for `default.aop`, and writes `current.aop` when it ends. "Reset" reads `default.aop` again. The game reads none of the
files. They are not packed.

```text
file      version(2)  0 or 1
          edition(1)  from 1: 0, 1 The Gathering Storm, 2 Winds of War               (0)
          pages(2)    page ...
                      |
page                  +-->  version(2) 0   name: text   groups(2)   group ...
                                                                    |
group                       +---------------------------------------+
                            +-->  version(2) 0 to 3   name: text   entries(2)   entry ...
                                                                                |
entry     +---------------------------------------------------------------------+
          +-->  length(2)   sort(1)   0  model: text   type of the object   its data
                                      1  the data of an army
```

[File](../../src/campaign_editor/adv_object_palette_metagroup.cpp),
[page](../../src/campaign_editor/adv_object_palette_group.cpp), [group](../../src/campaign_editor/adv_object_palette.cpp)
and [entry](../../src/campaign_editor/editor_adv_object_io.cpp) have a reader each. An entry has the form of
[an object on a map](maps.md#the-map-itself) without its place: the type is an `int16` version and three pairs of an
`int16` and its keyword.

The beginning of `winds.aop`, 1,182 bytes with 1 page, 2 groups and 10 entries:

```text
 0   01 00                              version 1
 2   02                                 has the objects of Winds of War
 3   01 00                              1 page
 5   00 00  0C 00 "Winds of War"        its version and name
21   02 00                              2 groups
23   03 00  11 00 "Adventure Objects"   version of the entries, name
44   07 00                              7 entries
46   5D 00                              the first has 93 bytes
48   00                                 an object, no army
49   1D 00 "creature generators.Beast_pen"
80   00 00                              version of the type
82   15 00  11 00 "creature_dwelling"
```

An older version of a group says how much of an entry is there:

| Version of the group | Entry |
| ---: | --- |
| 0 | sort and name of the model; for an army the model decides |
| 1 | for objects also the data |
| 2 | for armies also the data, and no model |
| 3 | for objects also the type |

If the model has another type today than the entry says, the editor asks the user what to do. The entries are read
later, while the editor has nothing else to do, so one that cannot be read does not keep the rest of the file from
opening.

The edition makes old files complete. A file with 0 gets the pages of `storm.aop` behind its own, one with 0 or 1 those of
`winds.aop`, as far as the addition is installed. So `default.aop` (edition 1, 5 pages, 2,243 entries) becomes
`current.aop` (edition 2, 6 pages, 2,253 entries).

## `default.pbg`

The brushes with which the editor of Winds of War scatters trees, stones and other things over an area. It looks for
`current.pbg`, then for `default.pbg`, and writes `current.pbg` when the user has changed the brushes. The file is one
stream of gzip, 3,240 bytes and 46,632 unpacked.

```text
file      version of the file(2)  brushes(2)  layers(2)  items(2)     all 0
          version of the objects(4)                                   3, as in a group above
          brushes(4)   brush ...
                       |
brush                  +-->  name: text   description: text   layers(2)   layer ...
                                                                          |
layer     +---------------------------------------------------------------+
          +-->  reach(1)  width(2)  filled(1)   items(4)   item ...
                                                           |
item                         +-----------------------------+
                             +-->  an entry as above, without its length   weight(4)
```

[obstacle_paint_brush_list.cpp](../../src/campaign_editor/obstacle_paint_brush_list.cpp) reads the frame, and beside it
stand [the brush](../../src/campaign_editor/obstacle_paint_brush.cpp),
[the layer](../../src/campaign_editor/obstacle_paint_brush_layer.cpp) and
[the item](../../src/campaign_editor/obstacle_paint_brush_layer_entry.cpp).

```text
 0   00 00  00 00  00 00  00 00         versions
 8   03 00 00 00
12   16 00 00 00                        22 brushes
16   17 00 "Desert Brush, scattered"
41   38 00 "Assortment of desert vegetation and misc. other objects."
99   01 00                              1 layer
101  00  01 00  0F                      reach 0, width 1, 15 percent filled
105  30 00 00 00                        48 items
109  00  0F 00 "trees.Desert.13" ...    an object
```

The layers go from the edge of the area to its middle. The last one takes all that the others leave, whatever its width
says. The distance to the edge counts 1 for a cell beside and 1.41 for one over the corner.

```text
. . . . . . . .
. 1 1 1 1 1 1 .        layer 1 with width 1
. 1 2 2 2 2 1 .        layer 2, the last one
. 1 2 2 2 2 1 .
. 1 1 1 1 1 1 .
. . . . . . . .        cells that were not painted
```

- **filled**: the editor puts objects into the layer until so many percent of its cells are covered, or none fits any
  more.
- **weight**: how often an item is taken, compared with the others. In the brush above a tree has 100 and a crow 10.
- **reach**: by how many cells an object may stand out of its layer.
