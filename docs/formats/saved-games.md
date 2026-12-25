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

## Mine or garrison: what they share

`t_ownable_garrisonable_adv_object::write` 0x007D4F20, `read_version` 0x007D4850.

| Type | Meaning |
|---|---|
| `uint16` | version, 5 |
| `int8` | number of the owner, as above |
| creature array | from 1: the garrison; before 4 in its oldest form without a version, 4 in the next one |
| events | from 2: `uint16` version of the scripts, then 4 built-in events (attacked, taken, attack beaten back, visited; `begin_combat`, `lose_combat`, `win_combat`, `entered` in the campaign editor) and, each with a `uint16` count, the timed, triggerable and continuous events |
| `bool` | from 3: the owner may take the garrison away; before that always |

A garrison (`t_adv_garrison::read` 0x004423A0) has the version 6 of its own in front. Below 6 this part has no version:
it is the garrison's less 1, and a garrison of version 0 has no data.

In a map (`read_from_map` 0x007D3F60, `read_data_from_map` 0x007D3FB0):

| Type | Meaning |
|---|---|
| `uint16` | version, at most 2 |
| `uint8` | from 1: color of the owner, 6 for nobody |
| `bool` | from 2, unless nobody owns it: the owner may take the garrison away |
| events | from 2: 4 built-in, then lists of continuous, timed and triggerable events |
| `bool`, creature array | from 2: 1 if a garrison follows |

## Town: the part that placed and random towns share

`t_abstract_town::write` 0x00416600, `t_abstract_town::read` 0x004167E0. The version is that of the town.

| Type | Meaning |
|---|---|
| `int8` | number of the owner, as above |
| 6 bytes | bits of the buildings that stand |
| 6 bytes | bits of the buildings that may be built |
| creature array | the garrison; before 14 in its oldest form without a version, 14 to 18 in the next one |
| `uint16`, characters | name |
| `bool` | from 10: the map gave the name; before that, if the name is not empty |
| `int32` | alignment |
| events | from 5: from 6 `uint16` version of the scripts, then 4 built-in events (attacked, taken, attack beaten back, visited; `begin_combat`, `lose_combat`, `win_combat`, `entered` in the campaign editor) and, each with a `uint16` count, the timed, triggerable and continuous events; older forms before 9 |
| `uint8` | from 16: importance for the computer player |

The game takes a town over although a part of it cannot be read: it does not look at the results.

In a map (`t_abstract_town::read_map_data` 0x00417990; versions 6 to 8):

| Type | Meaning |
|---|---|
| `uint8` | color of the owner, 6 for nobody |
| `uint16`, characters | name, empty for a name that the game chooses |
| `bool`, creature array | 1 if a garrison follows |
| `bool` | 1 if the buildings are set: then 6 bytes for those that stand and 6 bytes for those that may be built; otherwise a `bool` for a fort |
| events | 4 built-in, then lists of timed, triggerable and continuous events |
| `bool`, 2 × skill set | from 7: 1 if the skills of the school are set: then the skills it must teach and those it may not, each as `uint8` version and one bit for a skill |
| `uint8` | from 8: importance for the computer player |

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

## Hero

`t_hero::write` 0x0072E230, `t_hero::read` 0x0072E990.
The version, now 23, stands in the part that the stacks share.

| Type | Meaning |
|---|---|
| stack part | the part that creatures and heroes share, with the backpack |
| `int32` | alignment |
| 14 × artifact | what the hero wears, by slot |
| `uint16`, characters | biography |
| `int16` | from 15: number of the biography, -1 for none |
| `int32` | class |
| `uint8` | from 16: 1 for the model of a spell caster |
| `int32` | experience |
| `uint8` | 1: male |
| `uint16` | level |
| `uint16`, characters | name |
| `uint16` | portrait |
| 36 × `int32` | mastery of each skill, -1 for none |
| `uint16`, each `int32` + 32 bytes | from 17: diplomas of the universities, by the number of the university |
| spell set | known spells |
| `uint16` | spell points |
| `uint16` | from 21: summoning points |
| `uint8`, `uint16` | from 3: 1 for a dead hero; wounds |
| `int32`, bytes | places that the hero has used, one byte for each number |
| `int32`, each `int32` | from 19: numbers of the armies that the hero has eluded |
| `uint8` | level of the last well |
| `uint8` | how many sphinxes the hero has visited; each gives 500 experience more than the one before |
| `uint8` | from 20: 1 for a prisoner |
| `uint8` | from 8: 1 if the map gave the name |
| `uint32` | from 14: number of the town with the hero's title, 0 for none; 9 to 13: its place, three `int32` |
| `int32` | from 11: priority of the title |
| `uint16` | from 12: level at which the hero was last offered toughness |
| events | from 4: from 5 `uint16` version of the scripts, then 3 built-in events and, each with a `uint16` count, the timed, triggerable and continuous events; older forms before 10 |
| `uint8` | from 14: importance for the computer player |
| `uint8` | from 22: 1 if the player has heard that the hero is at the highest level |
| 2 × (`uint16`, characters) | from 23: name of the model with a ranged weapon, name of the other model |

## Hero in a map

`t_hero::read_from_map` 0x0072F4E0. The source is not exact yet, but reads the same. It takes the versions 8 to 10.

| Type | Meaning |
|---|---|
| `uint16` | version |
| `int16` | portrait, -1 for a random hero |
| `int8` | class, -1 for a random one |
| `int8` | 1: male, 0: female, -1: random |
| `uint8` | level, 0 for the level that fits the skills |
| 2 × (`uint16`; from 10 `uint8`) | bonus on attack, bonus on defence |
| `uint8` | bonus on speed |
| `uint8` | bonus on spell points |
| `uint16`, characters | biography, empty for the usual one |
| `uint16`, characters | name, empty for the usual one |
| `uint8`, 36 × `int8` | 1 if skills follow: mastery of each skill |
| spell set | known spells |
| 14 × (`uint8`, artifact) | 1 if the slot has an artifact, then the artifact |
| artifacts | backpack |
| events | built-in, timed, triggerable and continuous |
| `uint8` | from 9: importance for the computer player |

## What the obelisks of a color give

`t_obelisk_data::read` 0x007C60A0; the version is that of the saved game. Before 10 the game takes the usual artifact of the
color and wants all obelisks.

| Type | Meaning |
|---|---|
| `uint16` | from 10: version, 0 |
| `uint16` | from 10: how many obelisks must be seen, 65535 for all |
| `uint16` n | from 10: rewards |
| n × reward | |

A reward, `t_obelisk_reward::read` 0x007C7040, `write` 0x007C7450 and 0x007C7600:

| Type | Meaning |
|---|---|
| `uint16` | version, 0 |
| text | `artifact` or `material` |
| artifact, `uint32` | an artifact and how many of it |
| `uint8`, `uint32` | or a material and how much of it |

## Smaller parts of the state of a game

| Part | Type | Meaning |
|---|---|---|
| `t_bool_array` | `uint16` n, n × `bool` | the heroes that are allowed, by portrait |
| `t_scenario_cut_scene_info` | `uint16`, text, text, text | version 0, the text, the keywords of the picture and of the voice; an empty keyword and an unknown one both mean none |
| `t_campaign_file_ref` | `bool`, text | 1 and the keyword of a campaign of the game, or 0 and the name of a file |
| old timed event, 0x004CAB30 | `uint16`, `uint16`, script | first day and interval; from version 1 two `bool` before the script, which are skipped. For saved games in which the events had no version of their own |
