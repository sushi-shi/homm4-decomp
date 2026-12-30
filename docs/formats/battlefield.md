# Battlefields

[File formats](README.md) | [Sprites](sprites.md) | [Images](images.md) | [Tables](tables.md) | [Creatures and heroes](actors.md)

Most battlefields are made up anew for each combat. Three kinds of members say what must be there: the walls of a castle,
the decks of ships and a bridge, and the list from which the game takes trees and stones.

All numbers are little-endian. A text is a `uint16` length and its characters, except in the list of obstacles, where the
length has 4 bytes.

## Rows, columns and parts of a cell

A battlefield is a square of 102 rows and 102 columns that stands on its corner. A cell is 32 x 16 pixels large. Only the
cells that touch the picture of 1180 x 1024 pixels exist.

```text
                  row 0, column 0
                         +                       row   first column   end column   cells
                       /   \                       0        37            38          1
                     /       \                     1        36            39          3
               +-----------------+                 .         .             .
             / |                 | \              37         0            75         75
           /   |                 |   \            38         1            76         75
  row     +    |   1180 x 1024   |    +  column    .         .             .
  101      \   |                 |   /   101      64        27           102         75
             \ |                 | /              65        28           101         73
               +-----------------+                 .         .             .
                     \       /                   101        64            65          1
                       \   /
                         +                       4,838 cells of 10,404
```

[`t_isometric_map_base_base::base_initialize`](../../src/game/isometric_map.cpp) works the rows out of four numbers: the
size, the height of a cell, and width and height of the picture. The map of the adventure has the same form.

Places are counted finer, in sixteenths of a cell: row 768 is the upper right edge of the cells of row 48, because 768 /
16 = 48.

## `castle`

What stands on the battlefield when a town or a garrison is attacked. Each of the six towns has a fort, a citadel and a
castle, and there is `castle.garrison.garrison` for places that are no town.
[`t_combat_castle::read`](../../src/game/combat_castle.cpp) takes the versions 0 and 1; all 19 files have version 1.

```text
version(1)  parts(2)   part  part  part ...
                        |
                        +-->  length(2) characters    a member of the kind combat_object
                              row(4)  column(4)       its upper corner, in sixteenths of a cell
```

Version 0 has the whole name of the member, `combat_object.NAME.h4d`, and the game cuts off both ends. The beginning of
`castle.life.castle`, which has 85 parts and 3,056 bytes:

```text
 0   01                                          version
 1   55 00                                       85 parts
 3   1E 00 "castle.life.castle.gate.intact"      30 characters
35   00 03 00 00   E0 02 00 00                   row 768, column 736: the cell 48, 46
43   17 00 "castle.life.castle.bldg"
68   10 00 00 00   70 02 00 00                   row 16, column 624: the cell 1, 39
```

66 of the 85 parts are pieces of the ground. The others, by the cells of their upper corners:

```text
column      11 12 14     22      31 34 35 39  45 46      55 57      65      73      82
row  1                                    building
    20         s
    21                                           t
    29         s
    32                              t                       t
    38         s
    47      c
    48            f      f       f     f      p  GATE    p  f       f       f       f
            ----------------------------------------------------------------------------
            the attacker comes from the greater rows, on the screen from the lower left

c corner tower    f front wall    s side wall    t tower for archers    p gate post
```

What [the game](../../src/game/battlefield.cpp) does with it:

- The ground under all parts gets one height, and its cells become grass.
- The part whose model is of the type `castle_gate` becomes the gate that opens and breaks.
- The last row that a part covers is the end of the castle. No obstacle is put into the rows up to there, and from a
  citadel on the moat lies in front of it, four cells wide.
- A town without a member of its own would get the castle of Order.

## `battlefield_preset_map`

A battlefield that comes as one picture. [`t_battlefield_preset_map::read`](../../src/game/battlefield_preset_map.cpp)
reads the cells ([`t_battlefield_passablity_map::read`](../../src/game/battlefield_passablity_map.cpp)) and then the
picture.

```text
offset  bytes
   0      4    version, 1; nobody looks at it
   4      4    version of the cells, 1; nobody looks at it either
   8      4    size: rows and columns                 102
  12      4    height of a cell in pixels             16
  16      8    width and height of the picture        1180, 1024
  24   4,838   one byte for each cell: the last row first, in a row from its first column on
4862           layers, as a member of the kind layers
```

The layout of the [layers](images.md) is that of all images. Each file has one, `backdrop`, and the game draws the first
one only. A deck that fills the picture has no alpha and takes always 1,222,175 bytes:

```text
4,862  +  2 number of layers
       +  4 + 256 * 3 colors  +  10 name  +  1 depth of alpha  +  16 rectangle
       +  1,024 * 8 rows  +  1,180 * 1,024 pixels                                    =  1,222,175
```

A cell is a signed byte:

| Value | A creature may stand there | An obstacle may |  |
| ---: | --- | --- | --- |
| -1 | no | no | the grid is not shown there |
| 0 | as before | as before | on a bridge: no creature, but obstacles, for the ground beside it |
| 1 | yes | yes, but not on a bridge | the cell becomes grass |
| 2 | yes | no | the cell becomes grass |

The files are not checked against each other. The game passes over a map of another size, and over a row that begins or
ends elsewhere than in its own battlefield.

### Which one is taken

```text
both sides on ships                    one side on a ship              on a bridge

+---------------------------+         +---------------------------+   +---------------------------+
|        ship of the        |         |                           |   |  0 0 0 0 +-----+ 0 0 0 0  |
|  defender: TOWN.upper     |         |       TOWN.single         |   |  0 0 0 0 |     | 0 0 0 0  |
|  - - - - - - - - - - - -  |         |                           |   |  0 0 0 0 |     | 0 0 0 0  |
|        ship of the        |         |                           |   |  0 0 0 0 +-----+ 0 0 0 0  |
|  attacker: TOWN.lower     |         |                           |   |                           |
+---------------------------+         +---------------------------+   +---------------------------+
```

With two ships the map of the defender comes first and that of the attacker second. Each has 0 where the other ship lies,
so together they make one battlefield. In `Life.Lower` these are 2,161 of the 4,838 cells. On water the game draws no
ground of its own.

[The names](../../src/game/combat_window.cpp) are made of the town whose ship it is and `lower`, `upper` or `single`. Four
files are never used: `neutral.lower`, `neutral.upper` and `neutral.single`, since no ship is neutral, and
`bridge.evil.single`. `Bridge.single` is only another name for `bridge.normal.single`.

## The list of obstacles

`combat_header_table_cache.combat_header` is the only member of its kind. It has the names and the properties of 838
members of the kind `combat_object`, so that the game can choose obstacles without opening each of them.
[`t_combat_header_table::read`](../../src/game/combat_header_table.cpp) reads the frame,
`t_combat_object_model_base::read` in [combat_object_model.cpp](../../src/game/combat_object_model.cpp) the properties.

```text
offset  bytes
   0     20    when the file was made: month(4) day(4) year(4) hour(4) minute(4); the game does not use it
  20      4    number of obstacles
  24           obstacle  obstacle ...

obstacle       name          length(4) characters, without the kind in front
               version       2 bytes, 0 to 2
               rows          1 byte   \  the footprint in cells;
               columns       1 byte   /  before version 2 there is one byte for both
               height        1 byte, pixels
               speed         1 byte, pictures in a second
               underlay      1 byte, 1 if it lies on the ground below everything else
               5 x yes/no    from 1: see below                      (all no)
               type          from 1: number(2)  length(2) keyword   (special)
```

The first obstacle in the file of 1 March 2002, 10:45:

```text
24   0F 00 00 00 "trees.Autumn.17"
43   02 00               version 2
45   02 02               2 x 2 cells
47   44  0A  00          68 high, 10 pictures in a second, stands up
50   01 01 00 00 00      blocks the way, can be destroyed
55   00 00  0B 00 "autumn_tree"          type 0
70   next obstacle: 4 + 15 + 7 + 5 + 15 = 46 bytes were taken
```

The five answers, in their order; anything but 0 is a yes:

1. It blocks the way.
2. It can be destroyed. Nothing in the game depends on it.
3. A spell can summon it.
4. It is brush: it slows creatures down, and helps those that are at home on its ground.
5. It gives cover: shots across it do half the damage.

The number of the type is that of [`t_obstacle_type`](../../include/game/obstacle_type.h), 0 `autumn_tree` to 37
`special`. If the number and the keyword do not agree, the keyword counts, as long as the game knows it. How often each
type comes, and beside which others, says [the table `combat_obstacles`](tables.md#obstacles-of-the-battlefield).

A member of the kind [`combat_object`](sprites.md) begins with the same properties, from the version to the keyword, and
goes on with its pictures. The list is only for the choice: for the obstacle that it has chosen, the game opens the member
and takes the properties from there.

`obstacles.cactus.14` has 0x24 and 0x32 for its first two answers, here and in its own member. For the game that is a yes
as every other.
