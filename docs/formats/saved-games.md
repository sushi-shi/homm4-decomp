# Saved games

[File formats](README.md) | [Archives](archives.md) | [Maps and campaigns](maps.md) | [Scripts](scripts.md)

A file `*.h4s` is one stream of gzip, packed like the members of [an archive](archives.md). This page shows how it is built and what
its fields cannot tell. The fields themselves, in the order of the file, are what the function `read` of each class reads.

All numbers are little-endian. A text is an `int16` length and its bytes. The game keeps no lengths of parts and no marks between them,
so one wrong field moves everything behind it.

## The order of the file

```text
H4_SAVE_GAME 0(13)  version(4)
+-- header            the campaign or the file of the map, name, size, players: all that the list of games shows
+-- map
    +-- whose turn, day
    +-- cells, then the heights of their corners
    +-- artifacts and heroes that are in the game already
    +-- players       each with the map as it was when the player last saw it, packed
    +-- shroud        the edges of what the teams have not seen
    +-- events of the map, variables of the scripts, places with a name
    +-- obelisks
    +-- rules         allowed artifacts, heroes, skills, spells; conditions; creatures of the month
    +-- what the computer player knows and finds important
    +-- scenes, what the campaign carries over, defeated heroes
    +-- objects       place, version, number, then an army or a thing with the data of its kind
    +-- caravans, copies of caravans and of objects before the last events, the events for the replay
    +-- next number of an object, tick of the events
    +-- combat        if one goes on
    +-- victory, places of the obelisks, time of the turn
```

| Part | Read by |
| --- | --- |
| header |  |
| order of the map | `t_adventure_map::read` |
| cells, corners, shroud | `t_abstract_tile::read` |
| players | `t_player::read` |
| events | the readers of each class |
| scripts | `read` of each action and condition |
| objects | `read` of each kind |
| armies | `t_army::read` |
| stacks, bonuses, the kind of an object | `t_creature_array::read_version` |
| heroes | `t_hero::read` |
| artifacts |  |
| towns | `t_town::read` |
| computer player | `t_adventure_ai::read` |
| caravans and copies | `t_caravan::read` |
| replay |  |
| campaign | `t_carryover_data::append` |
| combat | `t_saved_combat::read` |

## Versions

The game writes version 58 and reads 12 to 58. Most classes have a version of their own in front, which moves on by itself:
an army is at 9, a hero at 23, a town at 19, a player at 12, an artifact at 10001. A version that the game does not know
ends the loading. The numbers of one map share the version of the file:

| From | What is new |
| ---: | --- |
| 13 | what the map allows: artifacts, heroes, skills, spells |
| 14 | what each team knows of a cell, 2 bits for each |
| 15 | what the computer player has found out about the land |
| 16 | the texts for defeat and victory |
| 17 | the shroud |
| 18 | creatures of the month, places where creatures come again |
| 19 | a version for the scripts of the map |
| 20 | caravans |
| 21 | numbers of the objects, their copies, the events of the replay |
| 22, 23 | difficulty; duration of a turn. The game reads both and forgets them, up to 28 and 50 |
| 24 | the next number of an object |
| 26 to 53 | the packed cells and shroud, which the game reads and forgets; the players have theirs |
| 27, 28 | ticks of the events; state of an object that went away; what is important to the computer players |
| 29 | scenes before and after the map |
| 30, 31 | campaign and number of the map in it |
| 32 | what the campaign carries over; 38: also what goes on to the next map |
| 33 | whether guards can move |
| 34 | a combat that goes on |
| 35 | standard victory, time to it, the team that has won |
| 36 | 3 bits for each team and cell, with the creatures that hide |
| 37 | the turn of the armies without a player |
| 39 | defeated heroes |
| 41, 43, 47 | which treasures of the obelisks are placed and found, and where they lie |
| 42 | a way of the replay field by field, no more as it lies in memory |
| 44 | scores of the campaign, only in this version |
| 46 | the texts for defeat and victory for each color |
| 48, 49 | network game, players, their alignments and teams |
| 50, 51 | a number that the game forgets; duration of a turn in 4 bytes |
| 53 | duration and time of the turn |
| 54 | caravans in the replay |
| 55 | whether an update changes the picture |
| 56, 57, 58 | passwords; number of the expansion; choice of a position |

Version 25 has no new field: before it, the game works out again which subterranean gates belong together. 40 and 52 leave
no trace but that 52 no longer has the number of 50.

A set of artifacts or spells has the number of its bits in front. A game that knew fewer things wrote fewer, and for the
others the game takes what a new map would have.

## Packed parts

The replay shows the map as it was and then what has happened. For that a saved game holds whole parts of itself once more,
in a `t_memory_buffer`:

```text
number of blocks(4)  size of a block(4)  blocks { size(4)  bytes }
```

The bytes of the blocks one after the other are

| Where | What |
| --- | --- |
| player | the edges of the shroud, and the cells, each a stream of gzip |
| copy of an object, update, remove | the data of the object without place and kind, gzip |
| place, remove | the object with place and kind, gzip |
| copy and events of a caravan | the caravan, not packed |

Most buffers of the replay stand behind an `uint32`: 1 if there is one, 0 if not. **None and an empty buffer are the same.**
An object that goes away without a copy of its state has a 0. When the game loads that, it makes an empty buffer, and
writes 1 and a buffer with 0 blocks the next time.

## A combat

Ground and battlefield have the shape of the map, cut by a picture of 1180 x 1024 pixels in place of a square one: 51 rows
of tiles with 64 x 32 pixels, and cells of 32 x 16. A place of an object is in parts of a cell, 16 to a side, with its height.

The objects of a combat point at each other. Each has a number, from 1 in the order in which they come; 0 stands for none
(`t_combat_writer::write`). Where a number comes for the first time, the kind and the object itself follow, and
the objects that it points to can come for the first time inside it:

```text
5  creature  { ...  6  label  { ...  5 }  ...  0  ...  0 }     6
|                   |               |                          |
the fifth object    the sixth       the creature around it     the label again: only the number
```

The order of the objects changes when a creature moves, and these numbers with it.

A creature of an army has its side and place there, and not its own number; one that was summoned has kind and number.

## What is written without being set

Two saved games of the same moment differ in their bytes. Two runs with the same moves and the same random numbers saved
13 games each: no two files had the same bytes, and all 13 pairs were equal but for these fields.

| Where | What | Why |
| --- | --- | --- |
| header | alignment and team of each color that does not play | the game sets only those that play, and writes six |
| places that are written as they lie in memory (`RawPoint`) | 3 bytes | behind the `bool` for a bridge |
| spells of a mage guild | 3 bytes for each | behind a `bool` too |
| spells on a creature in a combat | 2 and 1 bytes for each | between numbers of different size |
| creature in a combat | 8 bytes | two numbers that nothing sets or asks for |
| creature in a combat | when it can strike back again, and what that takes off the price of an attack | `Sometimes`: set when it strikes back, and when the computer player reckons |
| steps of a way in the replay | 3 numbers | `Sometimes`: only the search for a computer player sets them |
| the same before version 42 | also the address of a creature | the step was written as it lay in memory |
| army | when its action began | `Clock`: milliseconds since the computer was started |

They come again in the packed parts. The random numbers are not among them: the header has their state, and the game goes on
from there. Games with other random numbers differ in much more.

## What the game makes of odd files

- Where the number and the word of a kind do not agree, the word decides.
- An unknown word for the picture or the voice of a scene counts as none.
- The reader of a town does not look at the results of its parts: a town with a broken part is taken over.
- The hero that a campaign keeps in a file of version 1 has the version 1, whatever its number says.
- A variable of a script has two bytes in the file and four in the game.
- A creature in a combat writes its own immunities a second time in place of those that others give it.
