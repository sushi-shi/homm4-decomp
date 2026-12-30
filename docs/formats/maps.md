# Maps and campaigns

[File formats](README.md) | [From one scenario to the next](campaigns.md) | [Scripts](scripts.md) | [Saved games](saved-games.md)

What the matched readers of the game show.

All numbers are little-endian. A text is an `int16` length and its bytes. "From 13" means: only if the version is at least
13, that of the map where nothing else is said. "Bits" are packed, the first one in the lowest bit.

In the drawings a number in brackets is the size of a field in bytes: `version(2)`. `name(text)` is a text, `n(2)` a number of
things that follow, `n x (...)` these things, and `[...]` stands only under the condition beside it. A flag has one byte, 0 or 1.

```text
 *.h4c ----------------------+
                             +---> campaign ---> one packed map  ------------------------+
 member game_maps: blocks ---+         |                                                 +---> map, unpacked
                                       +-------> name, texts, lengths, packed maps ------+         |
                                                                                                   v
                      header | events | obelisks | rules | objects | cells of the ground | heights of their corners
```

## Campaign file: `*.h4c`

`create_campaign_file_header` 0x005AB3E0. A `game_maps` resource (`t_campaign_file::read` 0x005A85A0) holds the same file
cut into blocks: `int32` version, which is not looked at, `uint32` number of blocks, `uint32` size of a block, and for each
block its `uint32` length and bytes.

| Type | Meaning |
|---|---|
| 10 bytes | `H4CAMPAIGN` |
| `int32` | version, 21 or 22 |
| `bool` | whether it has several maps |

```text
 member     version(4)   blocks(4)   size of a block(4)   blocks x ( length(4)  bytes )
                                                                                  |
 the bytes of all blocks, one after the other, are the file: <--------------------+

 0              10           14          15
 +--------------+------------+-----------+----------------------------------------------------+
 | "H4CAMPAIGN" | version(4) |  0        |  one packed map, up to the end of the file         |
 +--------------+------------+-----------+----------------------------------------------------+
 | "H4CAMPAIGN" | version(4) |  1        |  version(2) name(text) ... lengths | map | map ... |
 +--------------+------------+-----------+----------------------------------------------------+
```

With one map, the rest of the file is the packed map. With several, `t_multi_scenario_campaign_file_header::read`
0x005A9C30 reads:

| Type | Meaning |
|---|---|
| `uint16` | version, 0 to 3 |
| text | name |
| text | from 1: description |
| `bool` | from 2: whether it takes over heroes and artifacts; if so, a list of the campaigns that they come from |
| `bool` | from 2: whether other campaigns can take over its heroes and artifacts |
| | from 3: the choice of a position |
| `uint16` n | maps, at least one |
| n x `int32` | length of each packed map |
| | the packed maps, one after the other |

The member of "The Gathering Storm" has 166,097 bytes: 16 for its one block, and this file:

```text
      0   "H4CAMPAIGN"   16 00 00 00   01        version 22, several maps
     15   02 00                                  version 2, so without the choice of a position
     17   13 00 "The Gathering Storm"
     38   64 01 and 356 characters               description
    396   01   05 00   five texts                it takes over from "Masters of Magic", "A Matter of Life and Death" ...
    504   00                                     and gives nothing to others
    505   03 00                                  three maps
    507   05 C7 00 00   93 F2 00 00   22 CD 00 00
    519   first map,  50,949 bytes, 421,491 unpacked
 51,468   second map, 62,099 bytes, 332,191 unpacked
113,567   third map,  52,514 bytes, 423,668 unpacked
166,081   end
```

A map begins where the lengths before it end: 519 + 50,949 = 51,468. Each packed map is a file of gzip, as in
[an archive](archives.md#how-a-member-is-read).

What becomes of the heroes and artifacts is in [From one scenario to the next](campaigns.md).

The choice of a position, `t_campaign_position_choice::read` 0x005AD6F0:

| Type | Meaning |
|---|---|
| `uint16` | version, 0 or 1 |
| `bool` | whether there is a choice; if not, nothing follows |
| text | the question |
| `uint8` | how many people can play at most |
| 6 x | by color: `bool` whether it can be chosen; if so, `int32` portrait and, from 1, `bool` whether it has texts of its own; if so, the short text beside the pointer and that of a right click. Without them both are the name that belongs to the portrait |

```text
 version(2)   choice(1)   question(text)   people(1)
 red          can be chosen(1)  [ portrait(4)  own texts(1)  [ short(text)  long(text) ] ]
 blue         ...
 green, orange, purple, teal

 "The Last Bastion"    01 00   01   16 00 "Choose your conqueror!"   01
 red                   01      35 01 00 00   00          portrait 309
 blue                  01      37 01 00 00   00                   311
 green                 01      36 01 00 00   00                   310
 orange                01      33 01 00 00   00                   307
 purple                00                                cannot be chosen
 teal                  01      34 01 00 00   00                   308
```

## Header of a map

A packed map is a deflate stream. `read(streambuf &, t_map_header &, t_progress_handler *)` 0x0077A420 reads its beginning.

| Type | Meaning |
|---|---|
| `uint16` | version, 20 to 29; the game refuses all others |
| `uint16` | from 28: the addition to the game that the map needs |
| `uint16` | size: rows, and columns |
| `uint8` | levels |
| `uint32` | the start of the random numbers that choose the terrain's pictures |
| `uint8` n | players, 1 to 6 |
| n x | `uint8` color, `bool` a human can play it, a byte that the game skips (0 for nearly all colors, also for those that only the computer plays), then `uint8` version 0 and a byte of bits: the alignments to choose from |
| text | name |
| `uint8` | difficulty |
| text | description |
| `uint16` | version of the teams, 0 |
| `uint8` n | teams |
| n x `uint8` | bits: the colors of the team; each player is in exactly one |
| `bool`, text | whether the map has its own text for defeat; if so, the text |
| `bool`, text | the same for victory |
| `bool` | from 25, else true: the standard victory condition: the last player left or a team with all towns wins |
| 2 x | from 24: `bool`; if set, the scene before or after the map |
| text | from 27: what can be taken over to the next map |
| `bool` | from 29: whether it is a map for several people; the list of maps shows another picture for it |

At least one player must be open to humans. A scene is an `uint16` version 0, a text, the keyword of a picture and the
keyword of a voice.

```text
 version(2)   from 28: expansion(2)   size(2)   levels(1)   seed(4)
 players(1)   players x | color(1) | human(1) | skipped(1) | 0(1) | alignments(1) |
 name(text)   difficulty(1)   description(text)
 0(2)   teams(1)   teams x colors(1)
 own words for defeat(1)  [text]    own words for victory(1)  [text]
 from 25: standard victory(1)
 from 24: scene before(1)  [scene]   scene after(1)  [scene]        scene:  0(2)  text  picture(text)  voice(text)
 from 27: what goes on(text)
 from 29: for several people(1)

 bit             7   6   5       4        3        2        1       0
 colors          -   -   teal    purple   orange   green    blue    red
 alignments      -   -   might   nature   chaos    death    order   life
```

The first 282 bytes of the map "Harpy Horde":

```text
   0   1D 00   01 00   98 00   02   18 65 00 00      version 29, The Gathering Storm, 152 x 152, two levels
  11   03
  12   00 01 00 00 3F                                red, open to humans, all six alignments
  17   01 01 00 00 3F                                blue, the same
  22   03 00 00 00 08                                orange, only for the computer, chaos
  27   0B 00 "Harpy Horde"   01   E1 00 and 225 characters
 268   00 00   03   08 01 02                         three teams: orange, red, blue
 274   00   00   01   00   00                        the usual words, standard victory, no scenes
 279   00 00   00                                    nothing goes on, not for several people
 282                                                 the events begin
```

## The map itself

`t_adventure_map::read_from_map` 0x004D12D0. The reader still knows the forms of maps below version 20, which the header
no longer lets through; they are left out here.

| Type | Meaning |
|---|---|
| 4 x `uint16` n, events | the timed, triggerable, continuous and placed events |
| 12 x | by color, what the obelisks give; see below |
| n x | for each player: `uint8` color; `bool` whether heroes have a highest level; if so, `uint16` level; from 23 `uint8` importance for the computer players, which nobody asks for |
| `bool`, set | whether the artifacts allowed are not the usual ones; if so, `uint16` version, `uint16` number, bits |
| `bool`, array | the same for heroes: `uint16` number, one byte each, by portrait |
| `bool`, set | the same for skills: `uint8` version, bits |
| `bool`, set | the same for spells: `uint16` number, at most 188, bits |
| 2 x | versions 21 to 23, which had no scenes in the header: `bool`; if set, the scene |
| 2 x set | from 22: sets of artifacts, as above: those that carry over from the maps before, and those that carry over to the next ones |
| 3 x | from 23: importance for the computer of artifacts, of parchments by their spell and of scrolls by their spell: `uint16` version, `uint16` number, for each `uint16` which one, `uint8` importance, 1 high or 2 vital; nobody asks for them |
| `int32` n | objects |
| n x | object; see below |
| | the cells, level by level and row by row; before version 26 in their form 3, from then on in form 4 |
| `uint8` x | the heights of the corners, level by level; there is one row more than rows of cells |

The same map from its first byte to its last:

```text
      0   header
    282   timed events             n(2) = 1, one event of 214 bytes
    498   triggerable, continuous and placed events     three times n(2) = 0
    504   obelisks                 12 x 5 bytes, all of them usual
    564   players                  3 x | color(1) | highest level(1) [level(2)] | importance(1) |
    573   artifacts, heroes, skills, spells             four times 0: the usual ones
    577   what comes in and what goes out               2 x artifact set, 35 bytes each
    647   importance of artifacts, parchments, scrolls  3 x ( 0(2)  n(2) = 0 )
    659   n(4) = 2,884             objects
225,378   cells                    23,408 of them, 278,156 bytes
503,534   heights                  24,018 bytes
527,552   end
```

The sets in it:

```text
 artifacts        version(2), which nobody looks at   bits n(2)   (n + 7) / 8 bytes      n = 248: 2 + 2 + 31 = 35 bytes
 heroes           n(2)   n x allowed(1)
 skills           0(1)   36 bits in 5 bytes
 spells           bits n(2)   (n + 7) / 8 bytes
 spells of a hero, a town or a place     version(1)   0: 184 bits in 23 bytes, in an older order
                                                      1: 186 bits in 24 bytes    from 2: 188 bits in 24 bytes
 importance       0(2)   n(2)   n x ( which(2)  importance(1) )
```

What the obelisks of a color give, `t_obelisk_data::read_from_map`: `uint16` version 0; `bool` whether the list is not
the usual one; `uint16` how many obelisks must be seen, 65535 for all; then, only if the list is not the usual one,
`uint16` number and the rewards. A reward, `t_obelisk_reward::read_from_map` 0x007C7130: `uint16` version 0; the keyword
`artifact` or `material`; then an artifact and an `uint32` number, or an `uint8` material and an `uint32` amount.

```text
 obelisks of a color     0(2)   own rewards(1)   needed(2)   [ n(2)  n x reward ]        usual: 00 00   00   FF FF
 reward                  0(2)   "artifact"(text)   artifact   number(4)
                         0(2)   "material"(text)   material(1)   amount(4)
 artifact                kind(2)   [ only 124, a parchment, and 166, a scroll:  spell(2) ]
```

The events and the scripts in them are described in [Scripts](scripts.md). An event of the map or of an object, each part of it
in the order of the file:

| Sort | Parts |
|---|---|
| built-in | `uint16` version 0, script, message, 7 x `int32` gifts, owners |
| timed | version 0, script, message, gifts, text name, `uint16` first day, `uint16` interval or 0, players |
| triggerable | version 0, script, message, gifts, text name; for an object the owners |
| continuous | version 0, script, text name; for an object `bool` whether only in the owner's turn, and the owners |
| placed | version 0 or 1, script, message, gifts, from 1 the players, text name of the places |

Players and owners are two bytes of bits: the colors, with nobody as the seventh; and humans, computers. The game has no use for
the names of timed and continuous events, which the campaign editor shows.

```text
 bit                7   6        5      4        3        2       1           0
 first byte         -   nobody   teal   purple   orange   green   blue        red          3F: all who play
 second byte        -   -        -      -        -        -       computers   humans       03: both

 the timed event of "Harpy Horde"
 284   00 00                                 version
 286   02 00   03 00 "seq"   00 00           script of version 2: no action, 9 bytes
 295   9A 00 and 154 characters              message
 451   7 x 00 00 00 00                       no gifts
 479   0B 00 "Day 1 Text."                   name
 492   01 00   00 00                         on day 1, never again
 496   3F 03                                 all colors, humans and computers
 498
```

An army, a hero, a town, a mine and a garrison have their built-in events first and then three lists, each behind its `n(2)`. The
order is not the same for all:

```text
 army, hero        3 built-in   timed        triggerable   continuous       Begin, Defeated, Victorious
 town              4 built-in   timed        triggerable   continuous       Attacked, Captured, Victorious, Entered
 mine, garrison    4 built-in   continuous   timed         triggerable      the same four
```

A built-in event in which nothing happens has 2 + 9 + 2 + 28 + 2 = 43 bytes. So an army without events of its own has
3 x 43 + 3 x 2 = 135 bytes of them.

A quest: texts for its name, the list of quests, the first visit and later ones; the script of a visit; `uint16` version and
condition. A guard or a hut goes on with a text to ask, the script for the end, and for huts a text for later; in version 1 of
a hut the last two are the other way round, and a guard of version 1 has no script for the end.

```text
 quest_gate     name(text)  log(text)  first visit(text)  later(text)   script of a visit   version(2) condition
 quest_guard    the same    question(text)   from 2: script of the end
 seers_hut 2    the same    question(text)   script of the end   afterwards(text)
 seers_hut 1    the same    question(text)   afterwards(text)    script of the end
```

An object, `read_objects` in the same unit:

| Type | Meaning |
|---|---|
| 3 x `int32` | row, column, level |
| `bool` | whether it is an army |
| text | not for an army: name of its model, which says what the object is |
| kind | not for an army: `int16` version 0, then three times an `int16` and its keyword: type, first and second number of the kind; the keyword decides, for the numbers have moved when new kinds came. It must be that of the model |
| | what `read_from_map` of the object's class reads |

The first object of "Harpy Horde" is a decoration of 75 bytes:

```text
  +0   1D 00 00 00   33 00 00 00   00 00 00 00      row 29, column 51, level 0
 +12   00                                           no army
 +13   1A 00 "water objects.Ice flows.09"           the model: the member adv_object.water objects.Ice flows.09.h4d
 +41   00 00                                        version of the kind
 +43   16 00   0A 00 "decorative"                   type 22
 +57   13 00   08 00 "ice_flow"                     first number 19
 +69   00 00   00 00                                second number 0, no keyword
 +73   00 00                                        version of its data: 0, nothing follows
 +75
```

### Data of an object

Behind the kind stands an `uint16` version, and behind it what the kind needs. With 0 nothing follows and the game takes what is
usual; only a town must have its data. All kinds that are not in the drawing have only the 0. The number beside the kind is the last
version that the game reads.

```text
 abandoned_mine                         1    events as those of a mine   garrison(1) [stacks]
 artifact: scroll or parchment          1    spell(4)
 carryover_hero                         2    owner(1)  name(text)   from 2: patrol(1) [way(1) radius(1)]  events of a hero
 conservatory                           1    spells it can have   spells it has for sure
 random_conservatory                    2    from 2: the same two sets   link
 creature_dwelling, lighthouse,         2    owner(1)   from 2: n(2)  n x triggerable event
   shipyard, windmill, weekly_material_generator, random_weekly_material_generator
 random_creature_dwelling               3    owner(1)   from 3: n(2)  n x triggerable event   from 2: link
 deletion_marker, event_trigger,        1    name(text)
   ferry, gateway, pandoras_box, subterranean_gate, teleporter_entrance, teleporter_exit, whirlpool
 garrison, mine                         2    see below
 obelisk_marker                         1    radius(2) of the circle in which the treasure can lie
 ocean_bottle, sign                     1    text
 outpost                                1    owner(1)
 prison                                 1    hero
 quest_gate                             1    quest, see above
 quest_guard, seers_hut                 2    quest, see above
 random_monster, random_random_monster  4    from 3: patrol(1) [way(1) radius(1)]   from 2: events of an army   link
                                             from 4: least(4)  most(4)
 random_shrine                          3    spells   from 3: link
 shrine                                 2    spells it can teach; in version 1 without the version of the set
 random_teacher                         1    9 bits in 2 bytes, the skills it can teach   link
 random_temple                          1    link
 school                                 1    skills it can teach   skills it prefers
 town                                   4    spells its guild must have   spells it can have   version(2)  town
 random_town                            7    link   version(2)  town

 link      0(2)  keyword(text)    "player": color(1)     "town": name(text)     any other: nothing
```

- A link makes a random object fit a player or the town with this name. A random town cannot follow another town.
- `least` and `most` are the strength of a random monster, counted in peasants: 10 and 20 stand for creatures worth the
  experience of 10 to 20 peasants. 0 and 0 leave it to the game.
- What the set of a `shrine` or `school` and the rules of the map both allow comes first. If that is nothing, the game leaves out the
  set of the shrine, but for a school the rules of the map.
- Before version 7 a random town has no link, and its version is that of the town, too.

After reading, lava closes its cells. The objects then get their turn in passes until none asks for another
(`preplacement`), are placed, and are initialized.

## Cells and heights

A map is a square that stands on its corner, and only a rectangle in its middle exists. Row 0 begins at the upper corner; the rows go
down to the left, the columns down to the right. Which cells a row has is worked out by `t_isometric_map_base_base::base_initialize`
in [isometric_map.cpp](../../src/game/isometric_map.cpp); the file has only these, without a mark between the rows.

```text
            /\                 a cell has 64 x 32 pixels
          /    \
        +--------+             size s: the rectangle has 32s x 16s pixels, half of the square each way
      / |########| \
    /   |########|   \         row r of the upper half:   columns s/2 - 1 - r   to   s/2 + r
    \   |########|   /         row r of the lower half:   columns r - s/2       to   s/2 + s - 1 - r
      \ |########| /
        +--------+             cells of a level       s x (s + 2) / 2
          \    /               corners of a level     (s x s + 6s + 2) / 2
            \/

 size 8, cells               corners, one row more
 col 0 1 2 3 4 5 6 7         col 0 1 2 3 4 5 6 7 8
  0  . . . # # . . .          0  . . . + + + . . .
  1  . . # # # # . .          1  . . + + + + + . .
  2  . # # # # # # .          2  . + + + + + + + .
  3  # # # # # # # #          3  + + + + + + + + +
  4  # # # # # # # #          4  + + + + + + + + +
  5  . # # # # # # .          5  + + + + + + + + +
  6  . . # # # # . .          6  . + + + + + + + .
  7  . . . # # . . .          7  . . + + + + + . .
                              8  . . . + + + . . .
```

The formulas hold for even sizes, and all maps of the game have one. A map of 152 has 152 x 154 / 2 = 11,704 cells and
(23,104 + 912 + 2) / 2 = 12,009 corners on each level.

A cell, [`t_abstract_tile::read`](../../src/game/abstract_tile.cpp):

```text
 terrain(1) texture(1)   road(1)   rock(1)   edge of rock(1)   seen(4)      before 26: seen(2)
 n(1)   n x | terrain(1) | texture(1) | picture(2) | masks(1) |             ground of the neighbors that reaches in
 m(1)   m x | road(1) | picture(2) | masks(1) |                             their roads

 seen, from 26:  bit  31 ... 21   20-18     17-15    14-12    11-9     8-6      5-3      2-0
                      0           the rest  team 5   team 4   team 3   team 2   team 1   team 0
 seen, before:   bit  15 ... 12             11-10    9-8      7-6      5-4      3-2      1-0
```

A cell has 11 + 5n + 4m bytes. `masks` is the [number of a set](terrain.md#3-the-set), and `picture` the mask in it that gives the
shape. A road of the kind 0 among those of the neighbors cuts a piece out of the road below. Three bits say how much a team knows: 0
nothing, 1 the ground as it was, 2 what is there now, 3 to 7 also creatures that hide, the more the better the team finds them. The
highest three are for those without a team; in all maps of the folder `maps` they are 2, and all others 0. A cell from "Harpy Horde":

```text
 01 00   01   00   00   00 00 08 00      grass, a road, no rock, no team has seen it
 01      08 00   44 00   0F              one neighbor: subterranean ground, mask 68 of set 15, `land 1`
 01      00      21 00   0E              a cut in the road: mask 33 of set 14, `road 2`            11 + 5 + 4 = 20 bytes
```

The heights are one byte for each corner, in the same order: level by level, row by row, the columns from left to right.

## Army in a map

`t_army::read_from_map` 0x00523A30.

| Type | Meaning |
|---|---|
| `uint16` | version, at most 9; 0 for an army without data |
| `uint8` | from 2: color of the owner, 6 for nobody |
| `uint8` | only 1 and 2: not 0 if only the first stack follows |
| creature array | in the form of the map |
| `uint8` | from 5: 0 if nothing is set for patrols: then an army without an owner goes 3 cells far and others do not patrol |
| `int8` | from 4, unless the byte above is 0: way of patrol, less 1 |
| `int8` | from 4, unless the byte above is 0: how far; less than 0 for no patrol |
| events | from 6: 3 built-in, then lists of timed, triggerable and continuous events |
| `int8` | from 7: alignment of the ship, -1 on land |
| `uint8` | from 8: importance for the computer player: high and vital both mean that it does not divide the army among others |
| `bool` | from 9: the army gets start creatures of its town |

If the way of patrol is "within a radius", the game always sets the radius to 3.

```text
 version(2)   owner(1)   stacks   patrol(1) [ way(1) radius(1) ]   events, 3 built-in   ship(1)   importance(1)   start creatures(1)

 stacks        0(2)   seven times one of these
                 FF                                                    nobody
                 00   version(2)  kind(2)  number(2)   from 1: n(2)  n x artifact
                 01   hero, see below
 ways          0  guard: 3 cells round its place, whatever the radius says         1  wander inside the radius
```

A number of 0 creatures leaves it to the game: it takes as many as a random monster of this level has. The army of row 40, column 64
in "Hell hath no fury" has 380 bytes:

```text
  +0   09 00   00                version 9, red
  +3   00 00                     stacks
  +5   01 and 229 bytes          a hero, see the next section
+235   FF FF FF FF FF FF         six empty places
+241   00                        nothing set for patrols
+242   135 bytes                 events, all empty
+377   FF   00   01              no ship, normal importance, with start creatures
+380
```

## Hero in a map

`t_hero::read_from_map` 0x0072F4E0. It takes the versions 8 to 10.

| Type | Meaning |
|---|---|
| `uint16` | version |
| `int16` | portrait, -1 for a random hero |
| `int8` | class, -1 for a random one |
| `int8` | 1: male, 0: female, -1: random |
| `uint8` | level, 0 for the level that fits the skills |
| 2 x (`uint16`; from 10 `uint8`) | bonus on attack, bonus on defence |
| `uint8` | bonus on speed |
| `uint8` | bonus on spell points |
| `uint16`, characters | biography, empty for the usual one |
| `uint16`, characters | name, empty for the usual one |
| `uint8`, 36 x `int8` | 1 if skills follow: mastery of each skill |
| spell set | known spells |
| 14 x (`uint8`, artifact) | 1 if the slot has an artifact, then the artifact |
| artifacts | backpack |
| events | built-in, timed, triggerable and continuous |
| `uint8` | from 9: importance for the computer player, which nobody asks for |

The hero in the army above. Thief is the class 6; a mastery is -1 for none or 0 to 4 from basic to grandmaster:

```text
  +0   0A 00   FF FF   06   01   00         version 10, any portrait, thief, a man, level by the skills
  +7   04 04 00 00                          4 attack, 4 defence
 +11   00 00   00 00                        usual biography and name
 +15   01   FF 00 02 FF ... 36 bytes        skill 1 basic, skill 2 expert ...
 +52   02 and 24 bytes 00                   no spells
 +77   14 x 00                              nothing worn
 +91   00 00                                empty backpack
 +93   135 bytes                            events, all empty
+228   00                                   normal importance
+229
```

## Town in a map

`t_abstract_town::read_map_data` 0x00417990, versions 6 to 8. The version stands in front, `uint16`.

| Type | Meaning |
|---|---|
| `uint8` | color of the owner, 6 for nobody |
| `uint16`, characters | name, empty for a name that the game chooses |
| `bool`, creature array | 1 if a garrison follows |
| `bool` | 1 if the buildings are set: then 6 bytes for those that stand and 6 bytes for those that may be built; otherwise a `bool` for a fort |
| events | 4 built-in, then lists of timed, triggerable and continuous events |
| `bool`, 2 x skill set | from 7: 1 if the skills of the school are set: then the skills it may teach and those it must, each as `uint8` version and one bit for a skill |
| `uint8` | from 8: importance for the computer player, which nobody asks for |

```text
 version(2)   owner(1)   name(text)   garrison(1) [stacks]
 buildings(1)   1:  stand(6)  may be built(6)     0:  fort(1)
 events, 4 built-in   from 7: school(1) [ skills it may teach(6)  skills it must teach(6) ]   from 8: importance(1)
```

A town in "Harpy Horde", row 85, column 109, with 199 bytes. In front of it stand the two sets of spells of its guild, 25 bytes
each: none that it must have, all that it can have.

```text
  +0   08 00   06   00 00   00              version 8, nobody's, a name that the game chooses, its usual garrison
  +6   01   0A 10 00 00 00 00               town hall (1), fort (3) and the first dwelling (12) stand
 +13        FF FF FF FF FF 07               all 43 buildings are allowed
 +19   4 x 43 bytes   00 00  00 00  00 00   events, all empty
+197   00   00                              any skills, normal importance
+199
```

## Mine or garrison in a map

`read_from_map` 0x007D3F60, `read_data_from_map` 0x007D3FB0.

| Type | Meaning |
|---|---|
| `uint16` | version, at most 2 |
| `uint8` | from 1: color of the owner, 6 for nobody |
| `bool` | from 2, unless nobody owns it: the owner may take the garrison away |
| events | from 2: 4 built-in, then lists of continuous, timed and triggerable events |
| `bool`, creature array | from 2: 1 if a garrison follows |

```text
 version(2)   owner(1)   [ owner is not 06:  may take away(1) ]   events, 4 built-in   garrison(1) [stacks]

 a sawmill that belongs to nobody      02 00   06   4 x 43 bytes   00 00  00 00  00 00   00       = 182 bytes
```

## Object with an owner and events in a map

A map gives the color of the owner (`uint8`, 6 for nobody) in place of the number, no version of the scripts, and the
events in the form of the map (0x007D7270).
