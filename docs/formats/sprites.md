# Animations and objects

[File formats](README.md) | [Pictures and fonts](images.md) | [Ground](terrain.md) | [Actors](actors.md) | [Battlefield](battlefield.md)

What moves, and what stands on a map. Four kinds of members, all made of the [layers](images.md#a-layer) of a picture:

```text
   animation         layers + the order and the time to show them         spells, flags, effects
   actor_sequence    image sequence + who uses it                         a creature or hero doing one thing in one direction
   adv_object        cells + kind + image sequence + depths               what stands on the adventure map
   combat_object     cells + kind + image sequence                        what stands on the battlefield
```

Numbers and texts are stored as in [Pictures and fonts](images.md): little-endian, a text is a `u16` length and its bytes. A
point is two `i32`, x and y. The game calls the two directions of a map row and column. On the screen a step to the next
**row** goes down to the left, and one to the next **column** down to the right.

## `animation`

```text
   bytes      field
   *          layers: their number and one after the other, as in a member `layers`
   2          version, 1 or 2
   2          milliseconds that a frame is shown
   4          N, number of frames
   4 * N      for each frame the number of its layer
                                                       from version 2:
   1          whether the x of the base point is given
   1          whether the y of the base point is given
   8          base point
```

[t_animation_24::read](../../src/game/animation.cpp) reads it. The numbers of the layers count in the order of their names,
which the game sorts, and not in that of the file. A layer can be shown more than once: `animation.spell.Town Gate` has 15
layers and 25 frames. Its gate grows, stays open for 11 frames, and closes:

```text
   0 1 2 3 4 5 6 7   8 8 8 8 8 8 8 8 8 8 8   9 10 11 12 13 14          each for 100 milliseconds
```

With N = 0 each layer is shown once, in the order of the names.

The base point is the place of the picture that stands where the animation is played. In `animation.spell.berserk`, 46 by 57
pixels, it is (24, 57), the middle of the lower edge:

```text
   (0,0) +-----------------+
         |                 |
         |     frames      |
         |                 |
         |                 |
         +--------@--------+  (46,57)          @ (24,57) comes to the place on the screen
```

If x is not given, the game takes the middle of the picture. If y is not given, effects, flags and rings of the adventure map
take the middle, too, and the ones on a creature in combat take the lower edge.

The parts behind the layers of `animation.spell.berserk`, whose four layers end at byte 13,383:

```text
   02 00                         version 2
   64 00                         100 milliseconds
   04 00 00 00                   4 frames
   00 00 00 00  01 00 00 00  02 00 00 00  03 00 00 00
   01 01                         x and y are given
   18 00 00 00  39 00 00 00      24, 57                    13,383 + 34 = 13,417 bytes
```

If the version is above 10, the game reads nothing behind it and shows each layer once. The oldest files had no version, but
the time in its place. The game forgets that time and waits 0 milliseconds. No member is so old.

## The image sequence

The other three kinds hold their pictures in this form. A frame has two layers, its picture and its shadow, and the **names**
of the layers say which:

```text
   name of a layer         what it is
   frame 001               the picture of frame 1
   frame 002 005           the picture of the frames 2 and 5
   shadow 001 002 003      the shadow of the frames 1, 2 and 3
   base_frame              lies below the picture of every frame
   base_shadow             lies below the shadow of every frame
   anything else           is left out
```

Capital and small letters are the same. The first frame has the number 1, and the highest number in a name is the number of
frames. A frame can lack a picture or a shadow. If two layers want to be the picture of one frame, or its shadow, or if there
is no frame at all, the game refuses the member.

```text
   bytes          field
   2              version, 1 to 3
                                                    from version 3:
   2              1, or 2 with a base frame or a base shadow
   2              number of the base frame, i16, -1 for none
   2              number of the base shadow, i16, -1 for none

   *              layers: their number and one after the other
   8              offset: a point
                                                    only in version 1:
   2 + length     name of an owner
```

[t_image_sequence_24::read](../../src/game/image_sequence.cpp) reads the three numbers of version 3 and forgets them, and
`set_frames` finds them out again from the names.

`adv_object.Skill Enhancer.War College` has a building that stands still, and lights that change:

```text
   layer                                 left  top right bottom   pixels
   base_frame                              46    0  235  150      18,755      the whole house
   frame 001                              106   91  108   96           7      a light
   frame 002                               77   43  189  115         229
   frame 003                               77   49  182  115         326
   frame 004                               77   43  189  115         230
   frame 005                               77   42  189  111         242
   frame 006                               60   42  182  108         321
   shadow 001 002 003 004 005 006           0   33  182  149       2,888      one shadow for all six

   frame 4 on the screen:    the shadow, then base_frame, then frame 004
```

### The offset

The layers were cut from large drawings, and their rectangles still count in these. The offset is added to every rectangle. It
moves the place where the thing stands to the point (0, 0). `actor_sequence.Cyclops.attack.e` has the offset (-362, -347):

```text
   layer          in the file              with the offset
   frame 001      351  313  397  359       -11  -34   35   12
   shadow 001     334  336  373  359       -28  -11   11   12

   (0,0) of the drawing
     +---------------------------------------
     |
     |              (351,313) +-----------+
     |                        |           |
     |                        |           |
     |                        |           |
     |                        |  @        |        @ (362,347): here the Cyclops stands
     |                        +-----------+ (397,359)
```

## `actor_sequence`

What one actor does in one direction. The name of the member says who, what and where to:

```text
   actor_sequence.Cyclops.attack.e            on the adventure map
   actor_sequence.Ballista.combat.stand.sw    in combat
```

```text
   bytes              field
   2                  version, 2 in all files
   *                  image sequence, with its own version in front
   2                  N, number of owners
   N times:
     2 + length       name of the owner
     2                how often it uses the sequence
```

[t_actor_sequence_24::read](../../src/game/actor_sequence.cpp) reads it. The owners were for the tool that made the files: the
game reads them and does not use them. More than two thirds of the members have none. It refuses a member with an owner without
a name or without a use.

The offset is (-361, -347) in 14,400 of the 14,450 members. How long a frame is shown does not stand here, but with the
[actor](actors.md), which can also move its pictures by another offset.

`actor_sequence.Cyclops.attack.e` has 3,447 bytes:

```text
   02 00                                   version 2
   03 00   01 00  FF FF  FF FF             image sequence: version 3, without a base
   02 00                                   2 layers
   ...                                     frame 001, 2,645 bytes; shadow 001, 759 bytes
   96 FE FF FF  A5 FE FF FF                offset -362, -347
   01 00                                   1 owner
   11 00 "adv_actor.Cyclops"  01 00        uses it once
```

Before version 2 the image sequence has no version of its own: that of the member counts for it, too. So version 1 has the name
of one owner behind the offset, and version 0 has none.

## `adv_object`

What stands on the adventure map: mountains, mines, dwellings, artifacts, bridges. In front of the pictures stand the cells
that the thing covers. [t_adv_object_model_24::read](../../src/game/adv_object_model.cpp) reads the member. This is version 6,
which nearly all have; R and C are the rows and columns of its cells, and "bits" are packed, the first one in the lowest bit,
up to the next whole byte.

```text
   bytes                       field
   2                           version
   1                           frames in a second
   2                           version of the cells, 1
   2                           R, rows
   2                           C, columns
   R * C bits                  the cells that cannot be entered
   R * (C + 1) bits            left edges that trigger the object
   (R + 1) * C bits            right edges that trigger the object
   2 * R * (C + 1) bits        left edges that are blocked, two bits each
   2 * (R + 1) * C bits        right edges that are blocked, two bits each
   (R + 1) * (C + 1)           heights of the corners, a byte each
   2                           version of the kind, 0
   3 times 2 + 2 + length      type, major and minor subtype: a number and its name
   1                           which cells are flat: 0 none, 1 those that cannot be entered, 2 all
   1                           whether it has a flag
   8                           place of the flag, only if it has one
   1                           0 overlay, 1 underlay
   2                           version of the overlay, 2, or of the underlay, 1
   2                           version of the picture, 1
   *                           image sequence, with its own version in front
   4 + 2 * K                   only for an overlay: number of columns K, and an i16 for each: its depth
```

### Cells, edges and corners

Every cell has two upper edges of its own, a left and a right one. Its lower edges are the upper ones of its neighbors. So
there is one more row and one more column of edges and corners than of cells. With 2 rows and 2 columns, and all numbers as
row, column:

```text
              (0,0)  /\
                    /  \
         left 0,0  /    \  right 0,0
                  /      \
                 /        \
         (1,0)  /\   0,0  /\  (0,1)
               /  \      /  \
    left 1,0  /    \    /    \  right 0,1
             /      \  /      \
            /        \/        \
     (2,0)  \   1,0  /\   0,1  /  (0,2)
             \      /  \      /
   right 2,0  \    /    \    /  left 0,2
               \  /      \  /
                \/        \/
          (2,1)  \   1,1  /  (1,2)
                  \      /
        right 2,1  \    /  left 1,2
                    \  /
                     \/  (2,2)
```

The corner (0, 0) is the point (0, 0) of the pictures. A cell is 64 pixels wide and 32 high. In each list the things have this
place, counted from 0:

| List | Place of (row, column) |
| --- | --- |
| cells, left edges | R * column + row |
| right edges | C * row + column |
| corners | (C + 1) * row + column |

In the lists of two bits the place counts double. The first bit is for those who are on a bridge, the second for those on the
ground.

- An army cannot enter an **impassable** cell.
- The object is **triggered** by a step over one of these edges: that is how one visits a building.
- A **blocked** edge cannot be crossed.
- The **heights** make a bridge: they are added to the height of the ground, and an army can walk on top.
- The object stands as high as the ground below its **flat** cells is on average, or below all its cells if none is flat.

`adv_object.moral-luck boosters.luck Stone` covers 2 by 2 cells. The first 70 of its 10,924 bytes:

```text
   06 00                             version 6                                  /\
   0A                                10 frames in a second                     /  \
   01 00                             version of the cells                     /    \
   02 00  02 00                      2 rows, 2 columns                       /  0,0 \
   0F                                all four cells are impassable          /\      /\
   20                                left edge 5 triggers: 1, 2            /  \    /  \
   20                                right edge 5 triggers: 2, 1          /    \  /    \
   00 00   00 00                     no edge is blocked                  /  1,0 \/  0,1 \
   00 00 00 00 00 00 00 00 00        nine corners without a height       \      /\      /
   00 00                             version of the kind                  \    /  \    /
   06 00  0E 00 "blattner_stone"     type 6                                \  /    \  /
   00 00  00 00                      no major subtype                       \/  1,1 \/
   00 00  00 00                      no minor subtype                        #      #
   01                                flat where impassable                    #    #       # one goes in here
   00                                no flag                                   #  #
   00                                overlay                                    ##
   02 00                             version of the overlay
   01 00                             version of the picture
   03 00   01 00  FF FF  FF FF       image sequence: version 3, without a base
   02 00                             2 layers
```

A ramp shows blocked edges and heights. `adv_object.movement modifiers.Bridge.ramp 1` has 1 row and 2 columns. The numbers are
the heights of the corners:

```text
           50  /\
              /  \
   left 0,0  /    \  right 0,0          left edges      02         bits 0 1 0 0 0 0
            /      \                    right edges     FF         all closed
           /        \
       50  \   0,0  /\  26              heights         32 1A 00  32 1A 00
            \      /  \
             \    /    \  right 0,1     left 0,0        open for those on the bridge, who come at a height of 50,
              \  /      \                               closed on the ground
               \/        \              left 0,2        open for both: here the ramp begins
            26  \   0,1  /  0           right edges     the sides, closed for both
                 \      /
                  \    /  left 0,2
                   \  /
                    \/  0
```

### The kind

Type, major and minor subtype have a number and a name each, such as 18 `creature_dwelling`, 53 `skeleton_dwelling` and no
minor subtype. The name counts: if it does not belong to the number and the game knows it, the game takes the number of the
name. Bridges have the type 9 in some members and 10 in others, and `bridge` in all.
[adv_object_type.cpp](../../src/game/adv_object_type.cpp) has the names.

### Depths

An **underlay** lies flat on the ground and is drawn below everything else. An **overlay** stands up, and an army can be in
front of one end of it and behind the other. So the game cuts its picture into columns of 32 pixels, and each has a depth of
its own.

The columns begin at multiples of 32, counted from the point (0, 0). They go from the first that the pictures of all frames
touch to the last; the shadow does not count. The pictures of the `luck Stone` reach from x = -60 to 55:

```text
   x              -64       -32         0        32        64
                   |  +------|---------|---------|------+  |
                   |  |      |         |         |      |  |
                   |  |      |         |         |      |  |
                   |  +------|---------|---------|------+  |
   column              -2        -1         0         1
   depth               -2        -3        -3        -2

   04 00 00 00  FE FF  FD FF  FD FF  FE FF           the last 12 bytes of the member
```

To compare two things the game takes the depth less the row and the column of the cell that the thing stands on. An army of one
cell has a depth of -1. The smaller result is drawn later and covers the other; if both are the same, what was placed last
does. If the stone stands on (10, 10), an army beside its left corner is drawn right on both sides:

```text
   army on (11, 9)               -11 -  9 - 1  =  -21        drawn first
   column -2 of the stone        -10 - 10 - 2  =  -22
   army on (12,10)               -12 - 10 - 1  =  -23        drawn last
```

A flag gets the depth of the foremost column that it touches.

### Versions

| From version | What is new | Before |
| ---: | --- | --- |
| 1 | a version of the overlay or underlay | the pictures have no version: no version of the picture, no version of the sequence, no name behind the offset |
| 2 | the kind | an object of no kind |
| 3 | a version of the cells | version 0 of the cells |
| 4 | flat cells | flat where impassable; none is flat if the object has only one cell |
| 5 | the flag | no flag |
| 6 | blocked edges and heights | all edges are open, no height |

- In version 0 of the cells the edges that trigger are missing. In their place stands a bit for each cell, which the game
  skips: nothing triggers the object.
- Version 1 of an overlay counts the columns that picture and shadow touch together. The game drops those of the shadow alone.
  Version 0 does the same and has no version of the picture. If the number of columns does not fit, the game refuses the
  member.
- Of the 2,511 members 2,492 have version 6, 17 version 5, and one each 4 and 3. All overlays have version 2, all underlays
  version 1.
- The game refuses a version above 6, one of the cells above 1, a number for the flat cells above 2, and a third sort of
  picture.

## `combat_object`

What stands on the battlefield: rocks, trees, and the walls, gates and towers of castles.
[t_combat_object_model_24::read](../../src/game/combat_object_model.cpp) reads it.

```text
   offset   bytes          field
   0        2              version, 2
   2        1              R, rows
   3        1              C, columns
   4        1              height, in pixels
   5        1              frames in a second
   6        1              whether it is drawn below others
   7        1              blocks movement
   8        1              can be destroyed: the game does not use it
   9        1              can be summoned
   10       1              hinders movement: its cells count as brush
   11       1              obscures vision
   12       2              type
   14       2 + length     name of the type
            *              image sequence, with its own version in front
```

A cell of the battlefield is 32 pixels wide and 16 high, half as large as one of the adventure map in each direction. The edges
and corners have no data here. The point (0, 0) of the pictures is the upper corner of the first cell.

`combat_object.Obstacles.Rocks.Jagged.05`, a rock of 2 rows and 3 columns, 7,686 bytes:

```text
   02 00                            version 2                                 /\
   02  03                           2 rows, 3 columns                        /  \
   18                               24 pixels high                          /\  /\
   0A                               10 frames in a second                  /  \/  \
   00                               stands up                              \  /\  /\
   01 01 00 00 00                   blocks movement, can be destroyed       \/  \/  \
   0D 00  09 00 "gray_rock"         type 13                                  \  /\  /
   02 00                            image sequence: version 2                 \/  \/
   02 00                            2 layers: 5,358 and 2,291 bytes            \  /
   ...                                                                          \/
   B0 FE FF FF  B2 FE FF FF         offset -336, -334
```

The name of the type counts and not the number, as for the objects of the adventure map. A number that the game does not have
becomes `special`. [obstacle_type.cpp](../../src/game/obstacle_type.cpp) has the 38 names.

### Squares

In combat everything that stands somewhere covers a square, creatures as well.
[t_compound_object_model](../../src/game/compound_object_model.cpp) cuts an object that is not square into the largest squares
that fit, by the greatest common divisor of R and C. Each square gets its part of the pictures, so that a creature can stand in
front of one end and behind the other. An object that creatures can walk through is cut into single cells, unless it is drawn
below others or has the type `special` or `castle_tower`.

```text
   2 rows, 4 columns:        2 rows, 3 columns:          3 rows, 3 columns:
   two squares of 2 by 2     six squares of 1 by 1       one square

         /\                        /\                            /\
        /  \                      /  \                          /  \
       /    \                    /\  /\                        /    \
      /      \                  /  \/  \                      /      \
      \      /\                 \  /\  /\                    /        \
       \    /  \                 \/  \/  \                  /          \
        \  /    \                 \  /\  /                  \          /
         \/      \                 \/  \/                    \        /
          \      /                  \  /                      \      /
           \    /                    \/                        \    /
            \  /                                                \  /
             \/                                                  \/
```

From a size of 5 on the corners of a square are left out:

```text
    size 4         size 5          size 7               size 9

   # # # #       . # # # .      . . # # # . .      . . # # # # # . .
   # # # #       # # # # #      . # # # # # .      . # # # # # # # .
   # # # #       # # # # #      # # # # # # #      # # # # # # # # #
   # # # #       # # # # #      # # # # # # #      # # # # # # # # #
                 . # # # .      # # # # # # #      # # # # # # # # #
                                . # # # # # .      # # # # # # # # #
                                . . # # # . .      # # # # # # # # #
                                                   . # # # # # # # .
                                                   . . # # # # # . .
```

### Versions

| From version | What is new | Before |
| ---: | --- | --- |
| 1 | the five answers and the type | no to all, `special` |
| 2 | C | one number for rows and columns |

1,031 of the 1,037 members have version 2 and six have version 0. The game refuses a version above 2. It divides 1,000 by the
number of frames in a second and does not check whether that is 0.

## Read from

| What | In the game | In Rust |
| --- | --- | --- |
| `animation` | `t_animation_24::read` 0x0051f4e0 | [animation.rs](../../tools/homm4-image/src/animation.rs) |
| image sequence | `t_image_sequence_24::read` 0x00749b20, `read_version` 0x00749c80, `set_frames` 0x007492b0 | [sequence.rs](../../tools/homm4-image/src/sequence.rs) |
| `actor_sequence` | `t_actor_sequence_24::read` 0x0041bf80 | [sequence.rs](../../tools/homm4-image/src/sequence.rs) |
| `adv_object` | `t_adv_object_model_24::read` 0x0044d860, `t_adv_object_model_base_base::read` 0x0044cea0 | [object.rs](../../tools/homm4-image/src/object.rs) |
| its picture | `t_overlay_adv_object_image_24::read_version` 0x007cdc20, `t_underlay_adv_object_image_24::read_version` 0x008c98e0 | [object.rs](../../tools/homm4-image/src/object.rs) |
| `combat_object` | `t_combat_object_model_24::read` 0x00606eb0, `t_combat_object_model_base::read` 0x00606aa0 | [object.rs](../../tools/homm4-image/src/object.rs) |

The numbers of members and the examples are from the files of GOG Complete 3.0.
