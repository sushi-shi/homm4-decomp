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

## Player

`write` 0x007E21E0, `read` 0x007E2600. A map holds the same with version 0: no version, no name, no color, and the
alignment as an `int32`.

| Type | Meaning |
|---|---|
| `uint16` | version, 12 |
| text | from 2: name |
| `uint8` | from 1: color |
| `uint8` | alignment |
| `bool` | played by the computer |
| 7 × `int32` | gold, wood, ore, crystals, sulfur, mercury, gems |
| `uint8` | team |
| 6 × `bool` | from 3: the keys of the keymasters |
| 12 × `uint8` | from 4: obelisks seen, by color |
| `bool`, `uint16` | from 5: whether heroes have a highest level; if so, the level |
| `uint32` | from 6: number of the computer in a network game |
| `uint8` | from 7: importance for the computer players |
| `bool`, `bool` | from 8: out of the game; to be put out of the game |
| 43 bits | from 9: buildings whose help text the player has seen, one bit each in 6 bytes |
| `bool` | from 10: unknown |
| `uint32` | from 11: turn up to which the player has seen the events |
| 2 × buffer | from 11: shroud and terrain for the replay of the other turns |
| `bool`, text | from 12: whether there is a password; if so, the password |

## Object that a player can own

`write` 0x0075E510 (the linker kept one copy for several classes), `read` 0x007D6C70.

| Type | Meaning |
|---|---|
| `int8` | number of the owner, -1 for nobody |

## Object with an owner and events

`write` 0x007D7190, `read` 0x007D7130. The version is that of the object's class.

| Type | Meaning |
|---|---|
| `int8` | from 1: number of the owner, as above |
| `uint16` | from 2: version of the scripts |
| `uint16` | from 2: number of events |
| events | from 2: triggerable events with owner filter |

A map gives the color of the owner (`uint8`, 6 for nobody) in place of the number, no version of the scripts, and the
events in the form of the map (0x007D7270).

## Events

Every event begins with its script. The parts follow each other in this order; a class has only the parts that its row
names.

| Part | Type | Meaning |
|---|---|---|
| all | script | the action, with the version of the scripts that stands before the list |
| triggerable, timed, built-in | text | message (0x00705EA0) |
| triggerable, timed, built-in | 7 × `int32` | gold, wood, ore, crystals, sulfur, mercury, gems |
| triggerable | text | name |
| with owner filter | bits | the colors that it happens for, bit 6 for nobody |
| with owner filter | `bool` | happens for human players |
| with owner filter | `bool` | happens for computer players |

## Army on the adventure map

`write_object` 0x005232E0, `read` 0x00523640. The version, now 9, stands in front of the object with the map's data. The
first eight rows are the part of everything that moves: `t_actor::write_object` 0x0041B310, `t_actor::read` 0x0041B490.

| Type | Meaning |
|---|---|
| `uint8` | 1: the object moves; the map reads this byte |
| `uint32` | time when the action began; in version 0 another 4 bytes stand before it |
| `int32` | milliseconds from one frame to the next |
| `uint16` | number of frames |
| `uint16` | frame |
| 2 × `int32` | place of the picture beside its cell, x and y; in version 0 twice |
| `int32` | direction |
| `int32` | action |
| `int8` | number of the owner, -1 for nobody |
| `int8` | from 2: alignment of the ship, -1 on land |
| creature array | before 5 its version 0 without the version, before 9 its version 1 without the version |
| 3 × `int32`, 4 bytes | from 3: where the army goes, row, column and level, and whether over a bridge; row -1 for nowhere. Before 3 without the last part |
| `uint16` | from 4: version of the scripts |
| 3 × event | from 4: built-in events; the second is defeat, the third victory |
| `uint16`, events | from 4: timed events with owner filter |
| `uint16`, events | from 4: triggerable events with owner filter |
| `uint16`, events | from 4: continuous events with owner filter |
| `int8` | from 5: alignment with which the army comes back |
| `int32` | from 5: experience of the creatures that come back |
| `int32` | from 5: how much that experience grows in a week |
| `int32` | from 5: experience of the heroes that come back |
| `int8` | from 6: direction in which the computer player lets the army wander, -1 for none |
| `uint8` | from 8: importance for the computer player at the start |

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
| `uint8` | from 8: importance for the computer player |
| `bool` | from 9: the army gets start creatures of its town |

If the way of patrol is "within a radius", the game always sets the radius to 3.
