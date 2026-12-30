# Pictures and fonts

[File formats](README.md) | [Animations and objects](sprites.md) | [Ground](terrain.md) | [Archives](archives.md)

Nearly every picture of the game is made of **layers**: a small picture with a name, a table of colors, and a place in a larger
one. This page shows the layer first, then the three kinds of members that hold still pictures: `layers`, `bitmap_raw` and
`font`. What moves is made of the same layers and stands in [Animations and objects](sprites.md).

All numbers are little-endian. A text is a `u16` length and its bytes, without a zero at the end. A color is three bytes: blue,
green, red. A rectangle is four `i32`: left, top, right, bottom; right and bottom are the first column and row that no longer
belong to it. `u8`, `u16`, `u32` are numbers without a sign, `i16` and `i32` numbers with one.

## A layer

[t_bitmap_layer_24::read](../../src/game/bitmap_layer.cpp) takes the parts one after the other. Nothing says how long a layer
is: each part gives the length of the next.

```text
   bytes          field
   2              n, number of colors
   2              version: 0, or 1 with the summary of the alpha
   3 * n          colors: blue, green, red
   2 + length     name
   1              alpha depth: 0, 1 or 4
   16             rectangle in the whole picture

                  only if the rectangle has a height h:
   8 * h          rows: left u16, right u16, start i32
   P              pixels: a byte each, the number of a color
   (P + 1) / 2    alpha, half a byte for each pixel              only with a depth from 4 on
   (P + 131) / 128   summary of the alpha, 2 bits for 32 pixels    only with a depth from 4 on, and not in version 0
```

Divisions are rounded down. P is not in the file. It is where the last row ends: its `start` and its length together.

The smallest layers of the game have one pixel. `hot_spot` in `layers.cursor.blocked` says with its place, and not with its
color, which point of the mouse pointer clicks. Its 46 bytes:

```text
   02 00                                               2 colors
   01 00                                               version 1
   00 00 00   75 75 D0                                 color 0, color 1
   08 00 68 6F 74 5F 73 70 6F 74                       "hot_spot"
   00                                                  alpha depth 0
   0C 00 00 00  0D 00 00 00  0D 00 00 00  0E 00 00 00  left 12, top 13, right 13, bottom 14
   00 00  01 00  00 00 00 00                           the only row: from 0 to 1, starts at pixel 0
   01                                                  its pixel: color 1
```

A layer without a height ends behind the rectangle. Many shadows are such a layer: the name is there, and nothing to draw.

### Rows

A row stores one run of pixels and leaves out what lies left and right of it. `left` and `right` count from the left side of
the layer, `start` counts pixels from the first one of the layer. The rows lie one behind the other without gaps, so `start` is
the sum of the lengths above it. This is the arrow of the mouse pointer in combat, `layers.cursor.combat.normal`, 10 by 18
pixels with an alpha depth of 1:

```text
   row  left right start     0         10
                             +----------+
    0     0    2     0       |##        |
    1     0    3     2       |###       |
    2     0    4     5       |####      |
    3     0    5     9       |#####     |
    4     0    6    14       |######    |
    5     0    7    20       |#######   |
    6     0    8    27       |########  |
    7     0    9    35       |######### |
    8     0    6    44       |######    |
    9     0    7    50       |##.####   |     #  a color
   10     0    7    57       |#..####   |     .  color 0, which is not seen here
   11     4    8    64       |    ####  |        nothing is stored
   12     4    8    68       |    ####  |
   13     5    9    72       |     #### |
   14     5    9    76       |     #### |
   15     6   10    80       |      ####|
   16     6   10    84       |      ####|
   17     7   10    88       |       ###|
                             +----------+
```

The last row starts at 88 and has 3 pixels, so P is 91. The layer has 44 colors and the name `Layer 1`: 4 + 132 + 9 + 1 + 16 +
144 + 91 = 397 bytes.

### How much of a pixel is seen

The alpha depth is the number of bits that say it:

| Depth | Stored | What is seen |
| ---: | --- | --- |
| 0 | nothing | every pixel of a row |
| 1 | nothing | every pixel but those of color 0 |
| 4 | alpha and its summary | each pixel by a level of its own, from 0, nothing, to 15, all of it |

A layer with another depth is read and never drawn. No member has one.

The alpha has two pixels in a byte, the first one in the lower half. It counts from the first pixel of the layer, not of a row,
so a row can begin in the upper half of a byte.

```text
   pixel      0     1     2     3     4            5 pixels: 3 bytes
            +-----+-----+-----+-----+-----+-----+
   bits     | 3-0 | 7-4 | 3-0 | 7-4 | 3-0 | 7-4 |
            +-----+-----+-----+-----+-----+-----+
   byte     |     0     |     1     |     2     |
```

On the screen a level counts as sixteenths. From 8 on it is one more, so that 15 covers all:

```text
   w      = level + level / 8                    0 to 16
   result = (below * 16 + (color - below) * w) / 16     for red, green and blue each
```

A picture can also be drawn with a level for the whole of it. That one is multiplied with the level of the pixel and divided by
15 first.

### The summary of the alpha

Most pixels are seen wholly or not at all. The summary lets the game skip or copy them without a look at the alpha. It has two
bits for each 32 pixels of the layer, which are counted through all rows:

```text
   bits of a byte     7 6   5 4   3 2   1 0
   block               3     2     1     0

   0   nothing is seen                          skipped
   1   all of it is seen                        copied
   2   each pixel wholly or not at all          copied, but for the pixels of color 0
   3   something between                        mixed, pixel by pixel
```

The hourglass, `layers.cursor.wait`, is 20 by 24 pixels. Each letter is the level of a pixel, `f` for 15. Its first rows:

```text
   row   start
    0       0      ffffffffffffffff          pixels   0 to  31, rows 0 and 1    all f      1
    1      16    ffffffffffffffffffff        pixels  32 to  63, rows 1 to 3     f and 0    2
    2      36    ffffffffffffffffffff        pixels  64 to  95, rows 3 to 5     f and 0    2
    3      56     ff0ffffffffffff0ff         pixels  96 to 127, rows 5 and 6    an e, too  3
    4      74     ff0ffffffffffff0ff
    5      92     ff0ffffffffffff0ff
    6     110     fe0ffffffffffff0ff
    7     128     fe0ffffffffffff0ff
   ...

   the first byte   3 2 2 1  =  11 10 10 01  =  E9
```

The layer has 432 pixels, so 14 blocks and 4 bytes: `E9 FF FF 05`.

The length `(P + 131) / 128` is one byte more than needed if P, divided by 128, leaves 125, 126, 127 or 0. That byte means
nothing, and not all files have a 0 there. The game does not check the summary. In version 0 it is not stored, and
`t_bitmap_layer::set_block_alpha` works it out.

## `layers`: several pictures with names

```text
   +0     N, number of layers: u16
   +2     layer 0
          layer 1        each begins where the one before ends
          ...
          layer N - 1
```

[t_bitmap_group_24::read](../../src/game/bitmap_group.cpp) reads them, and [t_bitmap_group](../../include/game/bitmap_group.h)
keeps them in the colors of the screen. The game asks for a layer by its name; capital and small letters are the same.

The layers of a member can stand for one another or belong side by side. A button has four that lie on the same place,
`Disabled`, `Highlighted`, `Pressed` and `Released`, and its window shows one of them. A dialog is one large picture whose
layers are its frame, its parts and the places for its buttons and texts. `layers.dialog.split_creatures`, 561 by 432 pixels:

```text
   +----------------------------------------------------------+
   |        +---------------------------------------+         |
   |        |                 title                 |         |      layer          left  top right bottom
   |        +---------------------------------------+         |
   |     +---------------------+  +---------------------+     |      frame             0    0  561  432
   |     |                     |  |                     |     |      Background       28   20  533  358
   |     |                     |  |                     |     |      title            81   27  466   68
   |     |      left_box       |  |      right_box      |     |      left_box         57   93  266  307
   |     |                     |  |                     |     |      right_box       291   93  500  307
   |     |                     |  |                     |     |      source_number   109  324  212  344
   |     +---------------------+  +---------------------+     |      dest_number     348  324  451  344
   |          +-----------+             +-----------+         |      cancel_button    30  357   96  391
   |          source_number             |dest_number|         |      scrollbar       134  359  424  394
   |          +-----------+             +-----------+         |      ok_button       474  354  540  388
   | +--------+  +------------------------------+    +------+ |
   | | cancel |  |          scrollbar           |    |  ok  | |
   | +--------+  +------------------------------+    +------+ |
   +----------------------------------------------------------+
```

After reading the game sorts the layers by name, and numbers of layers count in that order. If two layers have one name, `find`
gives the one that comes first after the sorting. 15 members have such names.

## `bitmap_raw`: the background of the main menu

One picture without a table of colors and without alpha, in three sizes: `bitmap_raw.menu.main.0800`, `.1024` and `.1280`.

```text
   offset   bytes   field
   0        4       version, 1 in all files; the game does not look at it
   4        4       height
   8        4       width
   12       4       bytes of the pixels: width * height * 3
   16       *       rows from the top, each width * (blue, green, red)
```

Height comes before width. For 800 by 600 pixels the member has 16 + 800 * 600 * 3 = 1,440,016 bytes. The row y begins at 16 +
y * 2,400.

[t_bitmap_raw_24::read](../../src/game/bitmap_raw.cpp) makes room for `width * height` pixels and then reads as many bytes as
the fourth number says. If that number is too large, it writes behind the picture; if it is too small, the rest of the picture
is what lay in the memory before.

## `font`: letters with a shadow

```text
   offset   bytes   field
   0        2       version, 1 in all files
   2        1       first character, 31 or 32
   3        1       height of a line
   4        1       greatest width of a letter: the game does not use it
   5        1       rows above the line on which the letters stand: the game does not use it
   6        1       N, number of letters
   7        *       N letters, for the characters first, first + 1, ...

   each letter
   +0       +4        +8         +12         +16
   | width  | height  | leading  | trailing  | width * height pixels |
   +--------+---------+----------+-----------+-----------------------+
     i32      i32       i32        i32         a byte each, rows from the top
```

[t_font::read](../../src/game/font.cpp) reads all of it. A character that the font does not have looks like its first letter.

A pixel has two levels of 0 to 15: the upper half of the byte is for the letter, the lower half for its shadow. `F0` is the
letter alone, `0F` the shadow alone. A font has no colors; the game chooses both when it writes a text. It mixes the shadow
first and the letter over it, by the same rule as the alpha of a layer.

The R of `font.Small Fonts7`, 8 by 12 pixels:

```text
   row  0   . . . . . . . .
        1   . . . . . . . .
        2   . F F F F F . .        F   F0   letter
        3   . F s s s s F .        s   0F   shadow
        4   . F s . . . F s        .   00   what is below stays
        5   . F F F F F . s
        6   . F s s s s F .
        7   . F s . . . F s
        8   . F s . . . F s
       ------------------------    the line: 9 rows are above it
        9   . . s . . . . s
       10   . . . . . . . .
       11   . . . . . . . .
```

In every font of the game the shadow is the letter, moved by one pixel to the right and down, and left out where the letter
covers the ground wholly. The fonts `Prose_Antique` and `Script` have soft edges, with all levels between 0 and 15.

`font.Small Fonts7` has 224 letters from the space on, and all together are 1,308 pixels wide: 7 + 224 * 16 + 1,308 * 12 =
19,287 bytes.

### A line of text

`leading` and `trailing` are the pixels left free before and behind a letter. Both can be less than 0: then the letter reaches
into its neighbor, as the slanted ones of `Script` do.

```text
          first letter          second letter
         +---------+           +-----------+
         |  width  | trailing  |           | trailing
   ------+---------+-----+-----+-----------+----->
         ^               ^  ^
         pen             |  leading
                         pen
```

The `leading` of the first letter does not count, nor, when the game measures a text, the `trailing` of the last one. The lines
of a longer text stand `height` rows apart. `t_font::wrap_text` breaks it at spaces, and a word that is too long for the width
at any letter.

### An older form

If the first two bytes, taken as one number, are 256 or more, they are no version. The font then begins with the first
character and the height, and its pixels have three values: 0 nothing, 1 shadow, 2 letter. The game turns 1 into `0F` and 2
into `F0`. It does so for a font of version 0, too, which has the layout above. No member has either form.

```text
   offset   bytes   field
   0        1       first character
   1        1       height of a line
   2        *       from here on as above, from the greatest width on
```

## What the game does with other values

- `layers` and `font` do not say when the file ends too early inside of colors, pixels or alpha: the game goes on with what it
  has.
- A pixel with a color that the table does not have gives a color from the memory behind the table.
- A version of a layer other than 0 counts as 1, and a version of a font from 1 to 255 as 1.

## Read from

| What | In the game | In Rust |
| --- | --- | --- |
| layer | `t_bitmap_layer_24::read` 0x00595880, `set_block_alpha` 0x00590740 | [layer.rs](../../tools/homm4-image/src/layer.rs) |
| drawing | `t_paletted_16_layer::draw` 0x00593a80, 0x00593f10 | [layer.rs](../../tools/homm4-image/src/layer.rs), [surface.rs](../../tools/homm4-image/src/surface.rs) |
| `layers` | `t_bitmap_group_24::read` 0x0058e2e0 | [layer.rs](../../tools/homm4-image/src/layer.rs) |
| `bitmap_raw` | `t_bitmap_raw_24::read` 0x00599710 | [raw.rs](../../tools/homm4-image/src/raw.rs) |
| `font` | `t_font::read` 0x0071bee0, `t_font_bitmap::read` 0x0071baa0 | [font.rs](../../tools/homm4-image/src/font.rs) |

The numbers of the examples are from the files of GOG Complete 3.0. The rule for the shadow of the letters was compared with
every pixel of the 21 fonts, that for the spare byte of the summary with the 171,611 layers that have one.
