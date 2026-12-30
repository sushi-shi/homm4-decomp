# Tables and texts

[File formats](README.md) | [Archives](archives.md) | [Creatures and heroes](actors.md) | [Battlefields](battlefield.md)

The numbers of the creatures, spells, artifacts and buildings and nearly all words of the game lie in tables that were
made from spreadsheets. There are two kinds of members: `table`, which the game goes through row by row, and `strings`, in
which it looks for a word by its key.

All numbers of the file are little-endian. A text is a `uint16` length and its characters, one byte each, without a zero
at the end. The numbers of the game are texts, too: `25` stands there as two digits, an empty cell counts as 0, and in "12
gold" the game reads 12.

## `table`

[`t_table::read`](../../src/game/table.cpp) reads the number of rows, and [`read`](../../src/game/string_vector.cpp) each
row.

```text
table     rows(4)   row  row  row ...
                     |
                     +-->  cells(2)   cell  cell ...
                                       |
                                       +-->  length(2)  characters
```

The beginning of `table.spell_artifact_costs`, which has 11 rows and 240 bytes:

```text
offset   bytes                                   meaning
   0     0B 00 00 00                             11 rows
   4     03 00                                   row 0 has 3 cells
   6     0D 00 "Artifact type"                   13 characters
  21     0B 00 "Spell Level"
  34     04 00 "Cost"
  40     03 00                                   row 1
  42     06 00 "scroll"  01 00 "1"  03 00 "500"
  58     03 00                                   row 2
  60     06 00 "scroll"  01 00 "2"  03 00 "750"
```

- Rows can have different lengths. [`t_table_row`](../../include/game/table.h) gives an empty text for a cell behind the
  end of its row. Two loaders do not ask it and take the bare list, those of `creature_banks` and `combat_obstacles`: a
  row that is too short would make them read outside of it. All rows of these two are full.
- The file does not say which rows are titles. Each loader knows how many it has to pass over.
- A row whose first cell is empty or has a word that the game does not know is passed over without a message. So the
  tables can have remarks between their rows, such as "Expansion 1 Creatures below". Whether a word has large or small
  letters does not matter.

The game reads each table once, when it first needs something from it. If several archives have the same table, the first
one in the order in which [the game opens them](../../src/game/heroes4.cpp) counts: `updates.h4r` stands before
`text.h4r`, and that before `heroes4.h4r`. So of the three copies of `combat_obstacles` the game uses that of
`updates.h4r`. The one in `text.h4r` has other words in four cells, which the game never sees.

## `strings`

[`t_string_table::read`](../../src/game/string_table.cpp) reads a table as above. Behind it stands an index: the numbers
of the rows that are entries, in the order of their keys. The first cell of a row is the key, the second one the text. The
game does not look at further cells.

```text
strings   rows(4)  row ...    entries(4)   number of a row(4) ...

          strings.intro voice over text: 10 rows, 5 entries

row   key                          text                     index
 0    HEROES 4 - INTRO MOVIE ...   Proper Names ...           0
 1    Intro Movie                  To all things comes ...    1
 2    Storm Intro Movie            Inside a humble ...        3    <- "intro movie sound track"
 3    intro movie sound track      0                          2    <- "Storm Intro Movie"
 4    WoW Intro Movie              Mongo...  great ...        4
 5    (no text)
 ..                                                           no entries
 9    (no text)
```

`strings.Text` has 1,471 rows and 1,348 entries. The index is the end of the file: 4 + 1,348 * 4 = 5,396 of its 98,572
bytes.

A row belongs in the index if it has at least two cells and its first one is neither empty nor begins with `//`. The rest
are titles and remarks. The source still has the function that makes the index in this way, but the game never calls it.
It takes the index as it is: it does not check the order, and a number that is too large makes it read outside of the
table. In an index with a wrong order it would not find some of the texts.

[`t_external_string`](../../src/game/external_string.cpp) joins the tables `Text`, `intro voice over text` and `Credits`
to one list. A text of the game starts as its key, such as `system_menu`, and becomes "System Menu" when somebody first
asks for it. If no table has the key, the key itself appears on the screen. If a key stands there twice, the entry that
comes first counts.

The other two tables belong to the campaign editor. It adds `.camp_ed` to each key of `campaign_editor.text`, so that they
cannot meet those of the game, and [looks up](../../src/campaign_editor/dialog_template_data.cpp) the words of its dialogs
in `campaign_editor.dialogs`.

## Which columns the game reads

Rows and columns count from 0, titles included. "Titles" is the number of rows that the loader passes over.

| Table | Titles | Columns | First column | Read by |
| --- | ---: | ---: | --- | --- |
| `creatures` | 2 | 28 | creature | [creature_traits.cpp](../../src/game/creature_traits.cpp) |
| `creature_abilities` | 0 | 3 | ability | [creature_ability_properties.cpp](../../src/game/creature_ability_properties.cpp) |
| `creature_banks` | 2 | 34 | kind of bank | [creature_bank.cpp](../../src/game/creature_bank.cpp) |
| `heroes` | 1 | 8 | hero | [default_heroes.cpp](../../src/game/default_heroes.cpp) |
| `skills` | 0 | 3 | skill and mastery | [skill_properties.cpp](../../src/game/skill_properties.cpp) |
| `skill_weights` | row 0 has the skills | 37 | class of hero | [hero_class_properties.cpp](../../src/game/hero_class_properties.cpp) |
| `Spells` | 2 | 44 | spell | [spell_properties.cpp](../../src/game/spell_properties.cpp) |
| `Artifacts` | 2 | 11 | artifact | [artifact_properties.cpp](../../src/game/artifact_properties.cpp) |
| `spell_artifact_costs` | 0 | 3 | `scroll` or `parchment` | [spell_artifact_cost.cpp](../../src/game/spell_artifact_cost.cpp) |
| `buildings` | 1 | 10 | building | [building_traits.cpp](../../src/game/building_traits.cpp) |
| `random_names` | 0 | 2 | list | [random_names.cpp](../../src/game/random_names.cpp) |
| `Adventure Object` | 1 | 5 | type of object | [adv_object_strings.cpp](../../src/game/adv_object_strings.cpp) |
| `Interface` | 1 | 4 | window | [interface_help.cpp](../../src/game/interface_help.cpp) |
| `combat_grid_colors` | 2 | 10 | terrain | [combat_grid_colors.cpp](../../src/game/combat_grid_colors.cpp) |
| `combat_obstacles` | row 0 has the obstacles | 38 | section | [combat_obstacle_placer.cpp](../../src/game/combat_obstacle_placer.cpp) |

A table with 0 passes over nothing: its row of titles goes the way of all rows with an unknown word.

Costs always stand in seven columns, in the order of [the materials](../../include/game/material.h):

```text
gold  wood  ore  crystal  sulfur  mercury  gems
```

### Creatures

```text
col   0         creature                         14       shots
      1, 2      name, name with article          15, 16   spell points, spell power
      3, 4      plural, plural with article      17       growth in a week
      5         level                            18..24   cost
      6         alignment                        25       experience
      7         hit points                       26       help text, short
      8, 9      damage, low and high             27       help text
      10, 11    attack and defense, times ten
      12, 13    movement in combat, speed
```

The bandit has 9 in column 10: its attack is 0.9. An alignment that is no [kind of town](../../src/game/town_type.cpp)
makes the creature neutral. What a creature can do does not stand here, nor in `creature_abilities`, which only has the
name (column 1) and the help text (column 2) of each ability. Which creature has which ability, its missile and its
dwelling are in the source.

### Creature banks

```text
col   0    keyword of the bank
      1    2    3      number at the start, growth in a day, creature
      4    5    6      the same for a second kind
      7    8    9      and a third one
      10 .. 16  17     shares of the first reward:    materials, artifacts
      18 .. 24  25     shares of what is added later: materials, artifacts
      26, 27           most parchments, most scrolls, for each of the five levels
      28, 29, 30       most potions, items, treasures
      31, 32           most minor and major artifacts
      33               most of all artifacts together; with 0 the bank has none

bandit_camp   40  1.00  bandit   ...   100 % gold   ...   added: 50 gold, 50 artifacts   3 treasures, 2 minor, 5 in all
```

The game counts the growth in parts of 256. A growth of 0.08 becomes 20 of 256: with that the three dragons of a dragon
city become four after 13 days, as long as the difficulty does not change the growth. A kind without a creature that the
game knows is left out. Shares are compared with each other, they need not be 100 in all.

### Heroes and skills

```text
heroes          0  hero             1  name          2  "male"; anything else is a woman
                3  class, or "generic"               4  biography
                5  a mark if maps allow the hero without being asked
                6  model with a weapon in the hand   7  model of an archer

skills          0  skill_mastery, as "tactics_basic" 1  name          2  help text

skill_weights   row 0      Class       tactics   offense   defense  ...
                row 1      barbarian      1         1         1     ...
                           class       how often the hero is offered the skill
```

A **mark** is any character that is no space. "no" counts as a mark, too. Ten heroes have models of their own, such as
`Bohb`, a mage with the model `hero.Archmage`. The columns of `skill_weights` are found by the names in row 0, so their
order is free. That holds for `combat_obstacles`, too, but for no other table.

### Spells

```text
col   0   spell              3  level               6  power                   33  help text
      1   name               4  cost                7  more power              34  flavor text
      2   short name         5  alignment           8  for so many levels      35  text in the mage guild
                                                    9  creature it summons     36  text in the spell book

      marks: any text in the cell means yes

      10  adventure          16  bodies             22  can be the default     29  mind
      11  blessing           17  elementals         23  cannot be dispelled    30  can be resisted
      12  combat             18  enemies            24  cold                   31  resisted by enemies
      13  curse              19  friends            25  fear                   32  can be taught
      14  damage             20  mechanical         26  fire
      15  summoning          21  undead             27  healing
      what sort of spell     whom it can touch      28  line of sight

      for the computer player
      37  important  38  sort  39  defense  40  magic  41  mass effect  42  offense  43  value
```

A cell of a mark counts even if it says "no" or 0; only an empty one means no. Column 38 is a word, column 43 a number.
For a hero of the level `n` the power is `[6] + n * [7] / [8]`, before skills and artifacts change it. Sparks, the row
`burning hands`, has 20, 2 and 1: a hero of level 5 does 20 + 5 * 2 / 1 = 30 damage. If column 7 or 8 is 0, the level does
not matter.

### Artifacts

```text
col   0  artifact            4  slot                8  text when it is found
      1  file of pictures    5  cost                9  history, which the game reads and never shows
      2  name                6  level              10  a mark if maps allow it without being asked
      3  name with article   7  help text
```

Column 1 is `armor`, `item`, `special` or `weapon`: the icon is in the file of that name, `layers.icons.artifacts.armor`
for example. Forty artifacts have a number in the game but were never finished. They stand in a list in the source, and
the loader passes over their rows.

`spell_artifact_costs` has a level from 1 to 5 in column 1 and the cost in column 2. A level without a row costs twice as
much as the one below it, and the first one 500.

### Buildings

```text
col   0  building       1  name       2..8  cost       9  help text

row     0         titles
        1         ""  "Life Town"         no keyword, but no block has begun yet
        2.. 31    30 buildings            Life
       32, 33     empty, ""  "Order"      the first row without a keyword ends the block
       34.. 62    29                      Order
       65.. 93    29                      Death
       96..125    30                      Chaos
      128..157    30                      Nature
      160..183    24                      Might
```

The place of a row matters here. The blocks have the order of [the towns](../../include/game/town_type.h), and a row
without a keyword inside of a block would give all buildings behind it to the next town. The keyword is the name of the
building's layer in the picture of the town.

### Names, objects and windows

```text
random_names       0  list, as "Life_Town" or "Ferry"      1  a name for it
Interface          0  window    1  item    2  name (balloon)    3  help text (right click)
Adventure Object   0  type      1  subtype    2  second subtype    3  key    4  text

                   abandoned_mine   abandoned_ore_pit   ""   Name      Abandoned Ore Pit
                   abandoned_mine   ""                  ""   Initial   This %object_name is ...
```

For an object the game first looks for a text with both subtypes, then with the first, then with none. So the text
"Initial" above is that of all abandoned mines, and each has its own name. Words such as `%object_name` are replaced when
the text is shown.

### Colors of the battlefield's grid

```text
col   0         1        2      3    4      5     6      7    8      9
      terrain   alpha    clear  red  green  blue  clear  red  green  blue
                0..15    +---- odd cells -----+   +---- even cells ----+
```

"clear" is `yes` for cells without color. The row `bridge` is for battles on a bridge, whatever the ground is.

### Obstacles of the battlefield

A matrix in three sections. The word in column 0 begins a section and holds for the rows below it. Column 1 names the row,
and row 0 the columns.

```text
row   0     Obstacle Type   ""            autumn_tree   black_rock   bones   ...
      1     Terrain         water         never         never        never         ground
      ..                    grass         seldom        never        never
     10     Adjacent        autumn_tree   usually       never        never         within 3 cells
     11                     black_rock    never         usually      rare
     ..
     46     Overlap         autumn_tree   never         never        never         on the same cell
                            ^             ^
                            |             the obstacle that stands there already
                            the one that could come next
```

In the section for the terrain the column is the obstacle that could come. The words become numbers:

|  | never | rare | seldom | common | usually |
| --- | ---: | ---: | ---: | ---: | ---: |
| Terrain | 0 | 5 | 10 | 20 | 30 |
| Adjacent | -5,000 | 0 | 10 | 30 | 100 |
| Overlap | -5,000 | 0 | 10 | 30 | 30 |

What nobody names keeps the weight 0, and for terrain that means never. The table has a column `snow logs`, "rare" on
snow, but the game's own word is `snow_log`. So it passes over the column, and the 25 logs and trunks of this sort in
[the list of obstacles](battlefield.md#the-list-of-obstacles) never lie on a battlefield. `fungal tree` and `snow_stump`
have no obstacle at all. In the last section the rows `burnt logs`, `swamp logs` and `swamp shrub` are misspelled as well.
