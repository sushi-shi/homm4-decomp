# Ground: terrains and transitions

[File formats](README.md) | [Pictures and fonts](images.md) | [Animations and objects](sprites.md) | [Maps](maps.md)

Two kinds of members make the ground of the adventure map and of the battlefield. A `terrain` is a large picture of one kind of
ground, cut into tiles. The member `transition` has the shapes in which one kind of ground runs into its neighbor.

All numbers are little-endian; a text is a `u16` length and its bytes. As everywhere in the game, a step to the next **row** of
the map goes down to the left on the screen, and one to the next **column** down to the right.

## A tile

A tile is a diamond in a rectangle of 64 columns and 31 rows. The next row of tiles lies 32 pixels aside and 16 below, so that
the diamonds cover the ground without gaps and without lying over each other. In the drawing a sign stands for two columns, and
every second row is left out:

```text
   0             31 32          63    column
                 ####                  row 1: columns 28 to 35
               ########
             ############
           ################
         ####################
       ########################
     ############################
   ################################    row 15: all 64 columns
     ############################
       ########################
         ####################
           ################
             ############
               ########
                 ####                  row 29
```

The files keep only what lies inside, **column by column** from the left, each from its top. Columns come in pairs that are
equally long:

```text
   columns              0, 1    2, 3    4, 5    6, 7    ...    28, 29    30, 31
                       63, 62  61, 60  59, 58  57, 56   ...    35, 34    33, 32
   first row            15      14      13      12      ...      1         0
   pixels                1       3       5       7      ...     29        31        1,024 in all
```

## `terrain`: 10 by 10 tiles

```text
   100 tiles, tile number = column * 10 + row
      4          S, bytes of the pixels
      S          the 64 columns
      64 * 4     where each column begins in these bytes, u32

   behind the last tile
      4          N, number of colors
      3 * N      colors: blue, green, red
```

[t_metatile_texture_24::read](../../src/game/metatile_texture.cpp) reads it. There is no version, and all 61 members have 256
colors.

### A column

A column is made of runs, in turns: pixels that are left out, and pixels that are drawn. The first run is always one that is
left out. A run begins with a byte for its length. Behind the length of a drawn one stand its pixels, a byte each. The column
ends when it is full; what a last run has too much is cut off. Two columns of `terrain.grass.1.1`, from the tile in row 2,
column 1:

```text
   column 10: 11 pixels, rows 10 to 20

   00                               leaves out 0
   08   EA E3 45 48 60 0B 6C 28     draws 8              rows 10 to 17
   01                               leaves out 1         row  18
   02   B4 4E                       draws 2              rows 19 and 20

   column 1: 1 pixel, row 15

   01                               leaves out 1: nothing is seen
```

A tile without holes has 2 bytes for each column besides its pixels: 64 * 2 + 1,024 = 1,152. An empty one has 64, a single byte
for each column.

### The whole picture

The edge of the picture is torn, so that no square is seen where one lies over another. `#` is a tile without holes, `o` one
with holes, `-` an empty one:

```text
   terrain.grass.1.1                           terrain.magic.all

                      row 0, column 0
                      -                                          -
                    -   -                                      -   -
                  o   o   o                                  -   -   -
                o   o   o   o                              -   -   -   -
              o   o   #   o   o                          -   -   -   -   -
            o   o   #   #   o   o                      -   -   -   -   -   -
          o   o   #   #   #   o   o                  -   -   -   #   -   -   -
        o   o   #   #   #   #   o   o              -   -   -   #   #   -   -   -
      o   o   #   #   #   #   #   o   -          -   -   -   #   #   #   -   -   -
    -   o   #   #   #   #   #   #   o   -      -   -   -   #   #   #   #   -   -   -
      -   o   #   #   #   #   #   o   o          -   -   -   #   #   #   -   -   -
        o   o   #   #   #   #   o   o              -   -   -   #   #   -   -   -
          o   o   #   #   #   o   o                  -   -   -   #   -   -   -
            o   #   #   #   o   o                      -   -   -   -   -   -
              o   o   #   o   o                          -   -   -   -   -
                o   o   o   o                              -   -   -   -
                  o   o   o                                  -   -   -
                    -   -                                      -   -
                      -                                          -
                      row 9, column 9
```

58 members look like the left one: the 6 by 6 tiles in the middle are whole, and two on each side have holes. `magic.all`,
`magic.life` and `magic.order` have only 4 by 4 whole tiles. The size of `terrain.magic.all`:

```text
   100 tiles * (4 + 256)         26,000
   16 whole tiles * 1,152        18,432
   84 empty tiles * 64            5,376
   4 + 256 * 3                      772
                                 50,580 bytes
```

### Where it lies on the map

The map is divided into squares of 4 by 4 tiles. Each has one such picture, a metatile, which is moved by 0 to 2 tiles in each
direction and lies over its neighbors. Along one direction, `#` whole and `.` with holes:

```text
   tile of the square   -4  -3  -2  -1 | 0   1   2   3 | 4   5   6   7
   moved by 0            .   .   #   # | #   #   #   # | .   .
   moved by 1                .   .   # | #   #   #   # | #   .   .
   moved by 2                    .   . | #   #   #   # | #   #   .   .
```

So the whole tiles always cover the own square. Which of two metatiles lies on top is random, and so is which of the pictures
of a terrain it shows: the last number in the name, `grass.1.1` or `grass.1.2`. The random numbers begin with one that stands
in the [header of the map](maps.md), and the ground looks the same every time. `magic.all`, `magic.life` and `magic.order` are
always moved by 1 and fit side by side. [metatile_map.h](../../include/game/metatile_map.h) and
[draw_terrain.h](../../include/game/draw_terrain.h) do this,
[metatile_texture_cache.cpp](../../src/game/metatile_texture_cache.cpp) has the names.

On a hill the four corners of a tile stand at different heights. The game then stretches or squeezes each column between the
upper and the lower edge of the tile.

## `transition`: the masks

There is one member, `transition.Transitions`, with 15 sets of 93 masks. A mask says for each pixel of a tile how much is seen
of the ground that comes over from the neighbor.

```text
   bytes                    field
   1                        number of sets, 15

   for each set
   2 + length               name, such as "land 1"
   4                        number of masks, 93; the game takes 0 to 1,000

      for each mask
      4                     code: the corners of the tile that the ground reaches into
      1                     bits for a pixel, 1 or 4
      160 or 544            the 64 columns
```

[t_transition_mask::read](../../src/game/transition_mask.cpp) reads a mask. Each column begins with a new byte, and its upper
pixels have the lower bits. A column of 5 pixels:

```text
   1 bit                              4 bits, a level from 0 to 15

        7 6 5 4 3 2 1 0               7-4  3-0     7-4  3-0     7-4  3-0      bits
       +---------------+             +---------+  +---------+  +---------+
       |- - - 4 3 2 1 0|             |  1    0 |  |  3    2 |  |  -    4 |    pixel, 0 is the uppermost
       +---------------+             +---------+  +---------+  +---------+
            byte 0                      byte 0       byte 1       byte 2
```

So one bit takes 1 to 4 bytes for a column and four bits take 1 to 16. In the left half of the tile, the right one is its
mirror:

```text
   columns           0-1   2-3   4-5   6-7   8-9  10-11 12-13 14-15 16-17   ...   24-25   ...   30-31
   pixels             1     3     5     7     9    11    13    15    17     ...    25     ...    31
   bytes, 1 bit       1     1     1     1     2     2     2     2     3     ...     4     ...     4       160 in all
   bytes, 4 bits      1     2     3     4     5     6     7     8     9     ...    13     ...    16       544 in all
```

The whole member has 1 + 148 letters + 15 * 6 + 9 * 93 * 165 + 6 * 93 * 549 = 444,686 bytes: nine sets have one bit and six
have four.

A mask of one bit cuts the ground out with a sharp edge. One of four bits mixes it, by the [rule for the alpha of a
layer](images.md#how-much-of-a-pixel-is-seen). Both masks are for ground that comes in over the northeast side. On the left `land 1`, and on the right
`land_to_water 1` with its levels, `a` to `f` for 10 to 15; every second column and row is left out:

```text
                  ##                                    ff
                ######                                deffff
              ..########                            8abcdeffff
            ....###.######                        5679abbcddefff
          .......###########                    33456789aabccdefff
        ........##############                1123345677899aabccefff
      ............##############            ....11234556678899abbcefff
    ....................##########        ........122344556778899abcdfff
    ......................########        ..........112234456677889abdef
      ........................##            ..........11223345556678ab
        ......................                ...........11223344567
          ..................                    ............122334
            ..............                        ...........122
              ..........                            ..........
                ......                                ......
                  ..                                    ..
```

### The code of a mask

The code is a number of four **decimal** digits, one for each corner of the tile. Going around the tile clockwise, 1 means that
the ground comes from the tile before the corner, 2 from the tile behind it, 3 from both.

```text
                     north  ...d
                         /\
                        /  \                       code       a b c d
                       /    \
         west  ..c.   <      >   east  a...        1002       east 1, north 2: from the northeast
                       \    /                      2100       east 2, south 1: from the southeast
                        \  /                        210       south 2, west 1: from the southwest
                         \/                          21       west 2, north 1: from the northwest
                     south  .b..                   3333       from all sides

   as a byte      7 6     5 4     3 2     1 0
                 north    west   south    east                1002  =  10 00 00 01  =  129
```

The ground can also touch a corner only from the tile across, and from none of the sides. That is a mask of its own, with a 4:
4000 for the east corner, 400 south, 40 west and 4 north. Behind the 256 values of a byte they have the numbers 256 to 259.

89 of the 93 masks have such a byte and four are for a corner alone. More are not needed: tried with every arrangement of three
kinds of ground around a tile, and with 400,000 of up to six, exactly these 89 came out.

All sets have the masks in the same order, that of `k_transition_coordinates` in
[transition_coordinates.cpp](../../src/game/transition_coordinates.cpp). The masks of a set were cut out of one drawing, 928 by
512 pixels with all its tiles, and the list still says where each lay in it. Some codes stand there more than once; the first
counts. The number of a mask is its place without these. The first ones are:

```text
   number     0      1      2      3      4      5      6      7      8     ...    38     ...    89     90     91     92
   code      33    201     30   3333   1233    300   3000   1010    212     ...  1002     ...   400   4000     40      4
```

The game reads the code of a mask for one question: whether so much land reaches into a tile of water that one can walk there.

## How a transition is cut

For the adventure map the campaign editor has done the first three steps. The result stands in the map, in the
[cells](maps.md):

```text
   terrain(1)  variant(1)  number of the mask(2)  number of the set(1)          as often as something reaches into the cell
```

The game does all of it for the battlefield, and for the edges of what a player has not seen yet.
[transition_calculator.cpp](../../src/game/transition_calculator.cpp) does the work.

### 1. What reaches into which corner

The game goes around the four corners of a tile T: east, south, west, north. At each it looks at three neighbors: L before the
corner, R behind it, and C across. Beyond the border of the map the next tile of the map counts.

```text
   east corner of T, the left one           water w, grass g; grass is higher

      /\                  /\                  /\                  /\                  /\
     /L \                /w \                /g \                /g \                /w \
    /\  /\              /\  /\              /\  /\              /\  /\              /\  /\
   /T \/C \            /w \/g \            /w \/g \            /w \/w \            /w \/g \
   \  /\  /            \  /\  /            \  /\  /            \  /\  /            \  /\  /
    \/R \/              \/g \/              \/g \/              \/g \/              \/w \/
     \  /                \  /                \  /                \  /                \  /
      \/                  \/                  \/                  \/                  \/

                      2 from grass        3 from grass        3 from grass        nothing
```

| Around the corner | What reaches into T |
| --- | --- |
| L and R are like T, or one of them and C | nothing |
| only L is like T | R with 2, if it is higher than T; C with 4, if it is another ground than R and higher than both |
| only R is like T | the same from the other side: L with 1, C with 4 |
| L, R and C are one ground, T is another | that ground, with 3, also if it is **lower**: the corner of T is rounded off |
| only C is like T | nothing, if T is higher than L and R **crosswise**. Else L and R: 3 if they are the same, else each that is higher than T |
| none is like T, L and R are the same | only they, with 3, if they are crosswise higher than T and C. Else they with 3, if they are higher than T, and C with 4, if it is higher than all |
| all are different | L with 1 and R with 2 if they are higher than T; C with 4 if it is higher than all |

What is higher, from the lowest to the highest:

```text
   river, lava, ice, water, swamp, grass, rough, volcanic, snow, sand, dirt, subterranean,
   then the magic grounds: all, life, order, death, chaos, nature, combat
```

Crosswise, where two grounds meet in one point, the order is the same, but river, lava and ice are the highest: a narrow river
is not cut in two. Of the two variants of a terrain the first is higher.

### 2. The mask

The corners make a byte for each kind of ground that reaches in, and the byte gives the number of the mask. A corner that is
only touched is a transition of its own, behind the others.

T is water, and grass lies to the north, the northeast and the east. At the north corner L is water, R and C are grass: 2. At
the east corner L and C are grass and R is water: 1. The other two corners have only water. The code is 1002, the mask number
38: the one drawn above.

### 3. The set

Five sets go with each pair of grounds, and one of them is taken at random, so that the edges do not repeat. The sets have 20
numbers; some share a set of the file:

```text
   number     name in the file             bits     for
    0  1      water_to_land 1              4        T is land and the other one water, swamp, river, lava or ice
    2  3      water_to_land 2
    4         water_to_land 3
    5  6      land_to_water 1              4        T is water, swamp, river, lava or ice
    7  8      land_to_water 2
    9         land_to_water 3
   10 11      road 1                       1        a road and ground without a road
   12 13 14   road 2
   15         land 1                       1        two kinds of land
   16 17      land 2
   18 19      land 3
```

- Two variants of one terrain take a soft set, too: `land_to_water` if T is the first variant, else `water_to_land`. Two kinds
  of roads do so by their numbers.
- For the edge of what a player has not seen, `land_to_water` stands where T is seen less than the neighbor.
- The file has four more sets, `water 1`, `water 2`, `river 1` and `river 2`. No number leads to them.

### 4. Drawing

```text
   the ground of T                 terrain of T, all metatiles that show on the tile
     + for each transition         the same place of the other terrain, through its mask
     + the road                    mixed on its own first, then laid over
```

The transitions are drawn in the order of the list of terrains in the editor: rivers first, then water, the lands, and the
magic grounds.

The roads have pictures like the terrains, such as `terrain.road.dirt.1`. For them, ground **without** a road counts as the
highest kind. So it reaches into the tiles of the road and not the other way round: its masks cut pixels out of the road, and
the ground below is seen there. A tile in the middle of a road has no ground below. Crosswise, ground without a road is the
lowest: two tiles of a road that only touch in a corner hang together.

## What the game does with other values

- The number of bits of a mask: 4 means four bits, every other number one bit. With 0 the game has no room for the pixels and
  writes to a place that it does not own.
- A set with more than 1,000 masks is refused, and so is a `terrain` that ends too early. Nothing checks the pixels of a mask.
- Nothing checks whether a column of a tile stays inside its bytes, or whether a color is in the table.
- The cells of a map can name a set from 0 to 31 and a mask from 0 to 511. The game does not check them against the 20 sets and
  93 masks.

## Read from

| What | In the game | In Rust |
| --- | --- | --- |
| `terrain` | `t_metatile_texture_24::read` 0x00797260, `t_adventure_tile_texture::read` 0x00797050 | [tile.rs](../../tools/homm4-image/src/tile.rs) |
| `transition` | `t_transition_mask::read` 0x008c4e70, `read(streambuf &, t_transition_set_array &)` 0x008c4f20 | [tile.rs](../../tools/homm4-image/src/tile.rs) |
| corners | `t_calculator_base::calculate_transitions`, called in 0x008c1e90 and 0x008c2520 | |
| choice of the set | `choose_set` 0x008c1780, names 0x00a86e88 | |

The numbers of members and the examples are from the files of GOG Complete 3.0. The arrangements around a tile were tried with
a copy of the rules above in a small program, not with the game.
