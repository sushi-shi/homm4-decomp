# Maps and campaigns

What the matched readers of the game show. All numbers are little-endian. A text is an `int16` length and its bytes.
"From 13" means: only if the version is at least 13, that of the map where nothing else is said. "Bits" are packed, the
first one in the lowest bit.

## Campaign file: `*.h4c`

`create_campaign_file_header` 0x005AB3E0. A `game_maps` resource (`t_campaign_file::read` 0x005A85A0) holds the same file
cut into blocks: `int32` version, which is not looked at, `uint32` number of blocks, `uint32` size of a block, and for each
block its `uint32` length and bytes.

| Type | Meaning |
|---|---|
| 10 bytes | `H4CAMPAIGN` |
| `int32` | version, 21 or 22 |
| `bool` | whether it has several maps |

With one map, the rest of the file is the packed map. With several, `t_multi_scenario_campaign_file_header::read`
0x005A9C30 reads:

| Type | Meaning |
|---|---|
| `uint16` | version, 0 to 3 |
| text | name |
| text | from 1: description |
| `bool` | from 2: whether it takes over heroes and artifacts; if so, a list of the campaigns that they come from |
| `bool` | from 2: whether other campaigns can take over its heroes and artifacts |
| | from 3: the choice of a position |
| `uint16` n | maps, at least one |
| n × `int32` | length of each packed map |
| | the packed maps, one after the other |

What becomes of the heroes and artifacts is in [From one scenario to the next](campaigns.md).

The choice of a position, `t_campaign_position_choice::read` 0x005AD6F0:

| Type | Meaning |
|---|---|
| `uint16` | version, 0 or 1 |
| `bool` | whether there is a choice; if not, nothing follows |
| text | the question |
| `uint8` | number of positions |
| 6 × | by color: `bool` whether it can be chosen; if so, `int32` portrait and, from 1, `bool` whether it has texts of its own; if so, name and biography |

## Header of a map

A packed map is a deflate stream. `read(streambuf &, t_map_header &, t_progress_handler *)` 0x0077A420 reads its beginning.

| Type | Meaning |
|---|---|
| `uint16` | version, 20 to 29; the game refuses all others |
| `uint16` | from 28: the addition to the game that the map needs |
| `uint16` | size: rows, and columns |
| `uint8` | levels |
| `uint32` | the start of the random numbers that choose the terrain's pictures |
| `uint8` n | players, 1 to 6 |
| n × | `uint8` color, `bool` a human can play it, a byte that the game skips (0 for nearly all colors, also for those that only the computer plays), then `uint8` version 0 and a byte of bits: the alignments to choose from |
| text | name |
| `uint8` | difficulty |
| text | description |
| `uint16` | version of the teams, 0 |
| `uint8` n | teams |
| n × `uint8` | bits: the colors of the team; each player is in exactly one |
| `bool`, text | whether the map has its own text for defeat; if so, the text |
| `bool`, text | the same for victory |
| `bool` | from 25, else true: the standard victory condition: the last player left or a team with all towns wins |
| 2 × | from 24: `bool`; if set, the scene before or after the map |
| text | from 27: what can be taken over to the next map |
| `bool` | from 29: whether it is a map for several people; the list of maps shows another picture for it |

At least one player must be open to humans. A scene is an `uint16` version 0, a text, the keyword of a picture and the
keyword of a voice.

## The map itself

`t_adventure_map::read_from_map` 0x004D12D0. The reader still knows the forms of maps below version 20, which the header
no longer lets through; they are left out here.

| Type | Meaning |
|---|---|
| 4 × `uint16` n, events | the timed, triggerable, continuous and placed events |
| 12 × | by color, what the obelisks give; see below |
| n × | for each player: `uint8` color; `bool` whether heroes have a highest level; if so, `uint16` level; from 23 `uint8` importance for the computer players, which nobody asks for |
| `bool`, set | whether the artifacts allowed are not the usual ones; if so, `uint16` version, `uint16` number, bits |
| `bool`, array | the same for heroes: `uint16` number, one byte each, by portrait |
| `bool`, set | the same for skills: `uint8` version, bits |
| `bool`, set | the same for spells: `uint16` number, at most 188, bits |
| 2 × | versions 21 to 23, which had no scenes in the header: `bool`; if set, the scene |
| 2 × set | from 22: sets of artifacts, as above: those that carry over from the maps before, and those that carry over to the next ones |
| 3 × | from 23: importance for the computer of artifacts, of parchments by their spell and of scrolls by their spell: `uint16` version, `uint16` number, for each `uint16` which one, `uint8` importance, 1 high or 2 vital; nobody asks for them |
| `int32` n | objects |
| n × | object; see below |
| | the cells, level by level and row by row; before version 26 in their form 3, from then on in form 4 |
| `uint8` × | the heights of the corners, level by level; there is one row more than rows of cells |

What the obelisks of a color give, `t_obelisk_data::read_from_map`: `uint16` version 0; `bool` whether the list is not
the usual one; `uint16` how many obelisks must be seen, 65535 for all; then, only if the list is not the usual one,
`uint16` number and the rewards. A reward, `t_obelisk_reward::read_from_map` 0x007C7130: `uint16` version 0; the keyword
`artifact` or `material`; then an artifact and an `uint32` number, or an `uint8` material and an `uint32` amount.

The events and the scripts in them are described in [Scripts](scripts.md). An event of the map or of an object, each part of it
in the order of the file:

| Sort | Parts |
|---|---|
| built-in | `uint16` version 0, script, message, 7 × `int32` gifts, owners |
| timed | version 0, script, message, gifts, text name, `uint16` first day, `uint16` interval or 0, players |
| triggerable | version 0, script, message, gifts, text name; for an object the owners |
| continuous | version 0, script, text name; for an object `bool` whether only in the owner's turn, and the owners |
| placed | version 0 or 1, script, message, gifts, from 1 the players, text name of the places |

Players and owners are two bytes of bits: the colors, with nobody as the seventh; and humans, computers. The game has no use for
the names of timed and continuous events, which the campaign editor shows.

A quest: texts for its name, the list of quests, the first visit and later ones; the script of a visit; `uint16` version and
condition. A guard or a hut goes on with a text to ask, the script for the end, and for huts a text for later; in version 1 of
a hut the last two are the other way round, and a guard of version 1 has no script for the end.

An object, `read_objects` in the same unit:

| Type | Meaning |
|---|---|
| 3 × `int32` | row, column, level |
| `bool` | whether it is an army |
| text | not for an army: name of its model, which says what the object is |
| kind | not for an army: `int16` version 0, then three times an `int16` and its keyword: type, first and second number of the kind; the keyword decides. It must be that of the model |
| | what `read_from_map` of the object's class reads |

After reading, lava closes its cells. The objects then get their turn in passes until none asks for another
(`preplacement`), are placed, and are initialized.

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
| `uint8` | from 8: importance for the computer player: high and vital both mean that it does not divide the army among others |
| `bool` | from 9: the army gets start creatures of its town |

If the way of patrol is "within a radius", the game always sets the radius to 3.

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
| `uint8` | from 9: importance for the computer player, which nobody asks for |

## Town in a map

`t_abstract_town::read_map_data` 0x00417990, versions 6 to 8.

| Type | Meaning |
|---|---|
| `uint8` | color of the owner, 6 for nobody |
| `uint16`, characters | name, empty for a name that the game chooses |
| `bool`, creature array | 1 if a garrison follows |
| `bool` | 1 if the buildings are set: then 6 bytes for those that stand and 6 bytes for those that may be built; otherwise a `bool` for a fort |
| events | 4 built-in, then lists of timed, triggerable and continuous events |
| `bool`, 2 × skill set | from 7: 1 if the skills of the school are set: then the skills it must teach and those it may not, each as `uint8` version and one bit for a skill |
| `uint8` | from 8: importance for the computer player, which nobody asks for |

## Mine or garrison in a map

`read_from_map` 0x007D3F60, `read_data_from_map` 0x007D3FB0.

| Type | Meaning |
|---|---|
| `uint16` | version, at most 2 |
| `uint8` | from 1: color of the owner, 6 for nobody |
| `bool` | from 2, unless nobody owns it: the owner may take the garrison away |
| events | from 2: 4 built-in, then lists of continuous, timed and triggerable events |
| `bool`, creature array | from 2: 1 if a garrison follows |

## Object with an owner and events in a map

A map gives the color of the owner (`uint8`, 6 for nobody) in place of the number, no version of the scripts, and the
events in the form of the map (0x007D7270).
