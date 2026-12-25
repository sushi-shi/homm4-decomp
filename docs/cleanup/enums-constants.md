# Enumerations and constants

A value that names a kind, such as a town, a skill or an answer of a dialog, has an enumeration, and variables, parameters
and members have that type. A number that means something has a name. Two values that happen to agree keep two names.

## What proves them

- The decorated names of the debug map have the enumeration in them, `W4` and its name: `?get_keyword@@YA?AV...@W4t_town_type@@@Z`.
- `config/symbols/variables.tsv` has the constants that take a place in memory, with their names, and the texts of the
  asserts, which quote the source: `m_gender != k_gender_unknown`.
- The keywords of the tables name the values of many enumerations, in their order.

Enumerations are called `t_...` and their values `k_...`, as in the debug map. A name of ours says so in the comment above:
[naming](../matching/naming.md).

## Steps and sums

Visual C++ 6 does not add a number to an enumeration without a cast. The authors had three helpers for it, which the debug map
names; they stand in [enum_operators.h](../../include/game/enum_operators.h):

| Instead of | Write |
| --- | --- |
| `for (...; color = t_player_color(color + 1))` | `for (...; enum_incr(color))` |
| `level = t_skill_mastery(level - 1)` | `enum_decr(level)` |
| `t_town_building(k_building_library_1 + i)` | `enum_add(k_building_library_1, i)` |

The debug build also shows where they are not: `homm4 sema shape` lists the calls of a function there, and `enum_add` is one of
them. Where it is missing, the authors wrote a cast, and it stays.

## Numbers

A number needs no name if the code beside it says what it is: a percentage of 100, seven days of a week, a mask, a version of
a file, a place on the screen, the length of a text in quotes, the size of a font in `get_font`, a color. Everything else gets
a constant at the top of the file, or in the header of its owner if two units use the same thing. Before you join two
constants, look at what makes and what reads each value; the prices of three buildings are not one constant because all are
1,000.

A dialog gives an `int` back, and each dialog has its own enumeration for it, so `m_modal_result` stays an `int`. The number
beside a keyword in a table stays one too.

## How to search

```sh
homm4 debt --sites "number for an enum"
homm4 debt --sites "enum kept as int"
homm4 debt --sites "needless cast:step of an enum"
homm4 debt --sites "bare number" | less
homm4 debt --sites "same constant twice"
```

On 25 December 2026: no number in place of an enumeration (1 stays, a mistake of the game itself), no enumeration kept as `int`
(23 stay), 651 bare numbers in 158 files (1,879 stay). 22 constants stand in several files: a header of their own would change
what the compiler has seen before the code, and nothing says that there was one.
[Reconstruction debt](../todos/reconstruction_debt.md) has the numbers of the last round.
