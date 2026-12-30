# Models of creatures and heroes

[File formats](README.md) | [Sprites](sprites.md) | [Tables](tables.md) | [Battlefields](battlefield.md) | [Sounds](sounds.md)

A model says which pictures show a creature, a hero, a ship or a missile, and how it walks. It has no pictures of its own
but the names of members of the kind [`actor_sequence`](sprites.md). There are two kinds: `adv_actor` for the map and
`combat_actor` for the battlefield, which know different actions and measures.

All numbers are little-endian. A text is a `uint16` length and its characters. "From 2" means: only if the version is at
least 2. What stands in brackets is what the game takes for an older file.

## `adv_actor`

[`read`](../../src/game/adv_actor_model_definition.cpp) takes the versions 0 to 3. All 146 files have version 3.

```text
offset  bytes
   0      2     version
   2      1     footprint: cells along one side; 1 in all files
   3      6     from 2: lengths of prewalk, walk and postwalk, uint16 each      (16, 32, 16)
   9      2     number of actions
  11            action  action ...
   .      8     from 1: offset of the pictures, x(4) y(4)                       (0, 0)
   .      8     from 3: place of the flag, x(4) y(4)                            (0, 0)

action          name       text
                speed      1 byte, pictures in a second
                sequences  8 texts, one for each direction; empty for none
```

`adv_actor.Gold Golem` has 1,104 bytes. Its actions take 171, 173, 190, 163, 199 and 181 bytes, so the two offsets stand
at 11 + 1,077 = 1,088 and 1,096.

```text
   0   03 00                 version 3
   2   01                    one cell
   3   04 00  20 00  04 00   prewalk 4, walk 32, postwalk 4
   9   06 00                 6 actions
  11   04 00 "wait"  0A      10 pictures in a second
  18   13 00 "Gold Golem.stand.ne"   12 00 "Gold Golem.stand.e"   ...   12 00 "Gold Golem.stand.n"
 ...
1088   04 00 00 00  F8 FF FF FF      pictures 4 to the right and 8 up
1096   F4 FF FF FF  DA FF FF FF      flag 12 to the left and 38 up
```

## `combat_actor`

[`read`](../../src/game/combat_actor_model_definition.cpp) takes the versions 0 to 6. 160 files have version 6 and 7 have
version 5.

```text
offset  bytes
   0      2     version
   2      1     footprint: cells along one side                    (version 0 has the byte, but the game takes 0)
   3      1     from 2: height of the figure in pixels                          (0)
   4      6     from 3: lengths of prewalk, walk and postwalk, uint16 each      (16, 64, 16)
  10     96     from 6: where a missile starts, 8 x { row(4) column(4) height(4) }
 106      2     number of actions
 108            action  action ...
   .      8     from 4: offset of the pictures, x(4) y(4)                       (0, 0)

action          name       text
                speed      1 byte, pictures in a second
                key frame  1 byte, from 5: the picture in which a blow or a shot takes effect     (0)
                sequences  8 texts, one for each direction; empty for none
```

The offsets on the left are those of version 6; in version 5 the actions begin at 12. The blow comes with the picture that
has the number of the key frame, counted from 0, or with the last one if the sequence is too short.

## Actions

The name of an action can have large or small letters. A record with a name that the game does not know is read and left
out. An action without a record has 10 pictures in a second and no sequences.

| Map | Battlefield |  |
| --- | --- | --- |
| `wait` | `wait` | stands |
| `fidget` | `fidget` | moves a little now and then |
| `prewalk`, `walk`, `postwalk` | `prewalk`, `walk`, `postwalk` | starts, goes, stops |
| `attack` | `melee`, `melee_up`, `melee_down` | strikes, also at somebody who stands higher or lower |
|  | `ranged` | shoots |
|  | `block`, `flinch`, `die`, `cast_spell` |  |
| `base_frame` | `base_frame` | one picture between the others |
| `wait_and_base`, `full_walk` | `wait_and_base`, `full_walk` | nobody asks for them |

- `stand` is another word for `wait` on the map, but for `base_frame` on the battlefield.
- On the map nobody asks for `base_frame`, either.
- After reading a `combat_actor` the game makes `wait_and_base` out of `wait`, and `full_walk` out of `walk`, whatever the
  file has for them. It takes the speed, sets the key frame to 0 and puts the new name in place of the old one in each
  sequence: from `gold golem.combat.walk.ne` comes `gold golem.combat.full_walk.ne`.

## Directions

The eight sequences, the eight places of missiles and [all directions](../../src/game/direction.cpp) in the game begin in
the northeast and go on clockwise. A row of a map goes down to the right, its number grows to the lower left.

```text
              7 n                      row, column
                |                      0  ne  -1   0       4  sw  +1   0
     6 nw       |       0 ne           1  e   -1  +1       5  w   +1  -1
          \     |     /                2  se   0  +1       6  nw   0  -1
            \   |   /                  3  s   +1  +1       7  n   -1  -1
              \ | /
  5 w  ---------+---------  1 e
              / | \                    even: over an edge of the cell
            /   |   \                  odd:  over a corner, one and a half times as far
          /     |     \
     4 sw       |       2 se
                |
              3 s
```

A file can give the same sequence for several directions. The gold golem dies in four, and for e it takes the pictures of
se.

## Where the pictures go

The place of an actor on the screen is the upper corner of its footprint. A cell is 64 x 32 pixels large on the map and 32
x 16 on the battlefield. A [sequence](sprites.md) has an offset that moves the place where the figure stands to (0, 0).
The game puts this place in the middle of the footprint and adds the offset of the model.

```text
                 (0, 0)
                   +                      map, footprint 1
                 /   \
               /       \                  middle           (0, 1 * 32 / 2)  =  (0, 16)
             /           \                gold golem       + (4, -8)        =  (4,  8)
           +       x       +
             \           /                battlefield, footprint 4
               \       /
                 \   /                    middle           (0, 4 * 16 / 2)  =  (0, 32)
                   +                      gold golem       + (-2, 0)        =  (-2, 32)
```

The place of the flag counts from the upper corner, without the offset. That of the gold golem, (-12, -38), is to the
upper left of the figure. The base point of [the flag's animation](sprites.md) goes there.

## Lengths of a walk

[On the map](../../src/game/army_mover.cpp) the way to the next cell is 32 long, over a corner 48.
[In combat](../../src/game/play_combat_walk.cpp) it is 16 and 24. The three lengths of a model are measured the same way:
32 is one cell on the map, but two on the battlefield. They need not fit the way: the game chooses how many times `walk`
is shown and stretches the steps, so that the last picture of `postwalk` comes at the goal.

```text
gold golem on the map, two cells to the northeast:  way 64

  prewalk 4     walk 32     postwalk 4         64 - 4 - 4 = 56   once 32, 24 are left
                                               24 is more than twice (4 + 4), so walk is shown twice
  |4|       32       |       32       |4|      72 in pictures for a way of 64: each step is 64/72 of its length
```

A missile flies with the action `walk`, and the length is how far it goes at a time: 64, four cells.

## Where a missile starts

Row and column are counted in sixteenths of a cell from the upper corner of the footprint, the height in pixels from the
ground. A creature with 4 cells has 64 parts on each side and its middle at (32, 32).

```text
                        + (0, 0)
                nw  /    n  \   ne              combat_actor.Elf, footprint 4
                /               \
            / w                   e \               row column height         row column height
(64, 0) +               x               + (0, 64)    ne  -5    27     99      sw  53    22     99
            \   sw             se  /                 e   6    46     99       w  42     2     99
                \      s        /                    se  26    53     99      nw  22    -5     99
                    \       /                         s  46    42     99       n   2     6     99
                        + (64, 64)
```

For a file before version 6 the game takes half the footprint, half the footprint and half the height. But the footprint
is a number of cells: a creature with 4 cells gets the parts (2, 2) and would shoot from its upper corner, not from the
middle. This never shows: the seven files of version 5 are missiles, two effects of spells and a hero for tests.

## Names

| Member | Who |
| --- | --- |
| `adv_actor.CREATURE`, `combat_actor.CREATURE` | a creature, by its word in [the table](tables.md#creatures) |
| `adv_actor.hero.TOWN_might_SEX`, `..._magic_SEX` | a hero, as `hero.life_magic_male` |
| `combat_actor.hero.TOWN_fighter_SEX`, `..._archer_SEX`, `..._mage_SEX` | a hero in combat |
| `adv_actor.hero.NAME`, `combat_actor.hero.NAME` | one of the [ten heroes](tables.md#heroes-and-skills) with a model of their own |
| `adv_actor.ships.TOWN` | an army at sea |
| `combat_actor.missile.NAME` | a missile |

In combat a creature or hero [without a model](../../src/game/combat_actor_model_cache.cpp) looks like a mage, a missile
without one like `missile.magic`. Many old names are kept as second names of members, such as `adv_actor.Cerebus` for
`adv_actor.Cerberus`.
