# Saved games

The layouts that the matched `read` and `write` functions of the game's objects show, one table for each class. All
numbers are little-endian. A text is an `int16` length and its bytes. "From 13" means: only if the version of that
object is at least 13. The game always writes the newest version; it refuses an object with a newer one.

## Kind of an adventure object

`write` 0x00466260, `read` 0x00465E50. A temporary bonus keeps the object that gave it.

| Type | Meaning |
|---|---|
| `int16` | version, 0 |
| `int16`, text | the type (0 to 104) and its keyword |
| `int16`, text | the first number of the kind and its keyword |
| `int16`, text | the second number and its keyword |

When number and keyword disagree, the keyword decides.

## Stack of an army: the part that creatures and heroes share

`write_header` 0x00653410, `read_header` 0x00652F90.

| Type | Meaning |
|---|---|
| `uint16` | version, 23 |
| 16 × `int32` | what the permanent bonuses add to each attribute; before 7 only 8 |
| `float` | adventure movement left, without the bonuses of the army; before 18 an `int32` |
| `uint16` n | temporary bonuses |
| n × | `int32` amount, `int32` attribute, kind of the object that gave it |
| `uint16` n | from 6: bonuses for some days |
| n × | `int32` amount, `uint8` attribute, kind of the object, `uint16` days left |
| `uint16` n | artifacts in the backpack |
| n × | artifact |
| 188 bits | from 13: the spells that work on the stack |

## Creatures

`write` 0x0063DF50, `read` 0x0063E000.

| Type | Meaning |
|---|---|
| | the shared part |
| `int32` | creature |
| `int32` | number |
| `uint16` | from 2: what grew beyond the number, in 1/256 of a creature |

## Creature array: army or garrison

`write` 0x006403B0, `read_version` 0x00640680.

| Type | Meaning |
|---|---|
| `uint16` | version, 3 |
| 7 × | `uint8`: 0 empty place, 1 creatures, 2 hero; then the creatures or the hero |
| `int32`, `int32` | from 1: row and column where the army stood first |
| `int8` | from 1: 0 surface, 1 underground, -1 not on the map |
| `uint8` | from 1: last part of the position, 0 or 1 |
| `uint8` | from 1: how it patrols |
| `int8` | from 1: how far it goes, -1 without a limit |
| `int8` | from 2: formation |
| `int32` | from 3: importance for the computer player |
