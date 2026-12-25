# Saved games

[File formats](README.md) | [Archives](archives.md) | [Maps and campaigns](maps.md) | [Scripts](scripts.md)

A file `*.h4s` is one stream of gzip, packed like the members of [an archive](archives.md). This page shows how it is built and what
its fields cannot tell. The fields themselves, in the order of the file, are what the function `read` of each class reads.

All numbers are little-endian. A text is an `int16` length and its bytes. The game keeps no lengths of parts and no marks between them,
so one wrong field moves everything behind it.

## The order of the file

```text
H4_SAVE_GAME 0(13)  version(4)
+-- header            the campaign or the file of the map, name, size, players: all that the list of games shows
+-- map
    +-- whose turn, day
    +-- cells, then the heights of their corners
    +-- artifacts and heroes that are in the game already
    +-- players       each with the map as it was when the player last saw it, packed
    +-- shroud        the edges of what the teams have not seen
    +-- events of the map, variables of the scripts, places with a name
    +-- obelisks
    +-- rules         allowed artifacts, heroes, skills, spells; conditions; creatures of the month
    +-- what the computer player knows and finds important
    +-- scenes, what the campaign carries over, defeated heroes
    +-- objects       place, version, number, then an army or a thing with the data of its kind
    +-- caravans, copies of caravans and of objects before the last events, the events for the replay
    +-- next number of an object, tick of the events
    +-- combat        if one goes on
    +-- victory, places of the obelisks, time of the turn
```

| Part | Read by |
| --- | --- |
| header |  |
| order of the map | `t_adventure_map::read` |
| cells, corners, shroud | `t_abstract_tile::read` |
| players | `t_player::read` |
| events | the readers of each class |
| scripts | `read` of each action and condition |
| objects | `read` of each kind |
| armies | `t_army::read` |
| stacks, bonuses, the kind of an object | `t_creature_array::read_version` |
| heroes | `t_hero::read` |
| artifacts |  |
| towns | `t_town::read` |
| computer player | `t_adventure_ai::read` |
| caravans and copies | `t_caravan::read` |
| replay |  |
| campaign | `t_carryover_data::append` |
| combat | `t_saved_combat::read` |

## Versions

The game writes version 58 and reads 12 to 58. Most classes have a version of their own in front, which moves on by itself:
an army is at 9, a hero at 23, a town at 19, a player at 12, an artifact at 10001. A version that the game does not know
ends the loading. The numbers of one map share the version of the file:

| From | What is new |
| ---: | --- |
| 13 | what the map allows: artifacts, heroes, skills, spells |
| 14 | what each team knows of a cell, 2 bits for each |
| 15 | what the computer player has found out about the land |
| 16 | the texts for defeat and victory |
| 17 | the shroud |
| 18 | creatures of the month, places where creatures come again |
| 19 | a version for the scripts of the map |
| 20 | caravans |
| 21 | numbers of the objects, their copies, the events of the replay |
| 22, 23 | difficulty; duration of a turn. The game reads both and forgets them, up to 28 and 50 |
| 24 | the next number of an object |
| 26 to 53 | the packed cells and shroud, which the game reads and forgets; the players have theirs |
| 27, 28 | ticks of the events; state of an object that went away; what is important to the computer players |
| 29 | scenes before and after the map |
| 30, 31 | campaign and number of the map in it |
| 32 | what the campaign carries over; 38: also what goes on to the next map |
| 33 | whether guards can move |
| 34 | a combat that goes on |
| 35 | standard victory, time to it, the team that has won |
| 36 | 3 bits for each team and cell, with the creatures that hide |
| 37 | the turn of the armies without a player |
| 39 | defeated heroes |
| 41, 43, 47 | which treasures of the obelisks are placed and found, and where they lie |
| 42 | a way of the replay field by field, no more as it lies in memory |
| 44 | scores of the campaign, only in this version |
| 46 | the texts for defeat and victory for each color |
| 48, 49 | network game, players, their alignments and teams |
| 50, 51 | a number that the game forgets; duration of a turn in 4 bytes |
| 53 | duration and time of the turn |
| 54 | caravans in the replay |
| 55 | whether an update changes the picture |
| 56, 57, 58 | passwords; number of the expansion; choice of a position |

Version 25 has no new field: before it, the game works out again which subterranean gates belong together. 40 and 52 leave
no trace but that 52 no longer has the number of 50.

A set of artifacts or spells has the number of its bits in front. A game that knew fewer things wrote fewer, and for the
others the game takes what a new map would have.

## Packed parts

The replay shows the map as it was and then what has happened. For that a saved game holds whole parts of itself once more,
in a `t_memory_buffer`:

```text
number of blocks(4)  size of a block(4)  blocks { size(4)  bytes }
```

The bytes of the blocks one after the other are

| Where | What |
| --- | --- |
| player | the edges of the shroud, and the cells, each a stream of gzip |
| copy of an object, update, remove | the data of the object without place and kind, gzip |
| place, remove | the object with place and kind, gzip |
| copy and events of a caravan | the caravan, not packed |

Most buffers of the replay stand behind an `uint32`: 1 if there is one, 0 if not. **None and an empty buffer are the same.**
An object that goes away without a copy of its state has a 0. When the game loads that, it makes an empty buffer, and
writes 1 and a buffer with 0 blocks the next time.

## A combat

Ground and battlefield have the shape of the map, cut by a picture of 1180 x 1024 pixels in place of a square one: 51 rows
of tiles with 64 x 32 pixels, and cells of 32 x 16. A place of an object is in parts of a cell, 16 to a side, with its height.

The objects of a combat point at each other. Each has a number, from 1 in the order in which they come; 0 stands for none
(`t_combat_writer::write`). Where a number comes for the first time, the kind and the object itself follow, and
the objects that it points to can come for the first time inside it:

```text
5  creature  { ...  6  label  { ...  5 }  ...  0  ...  0 }     6
|                   |               |                          |
the fifth object    the sixth       the creature around it     the label again: only the number
```

The order of the objects changes when a creature moves, and these numbers with it.

A creature of an army has its side and place there, and not its own number; one that was summoned has kind and number.

## What a campaign keeps

A saved game of a campaign has it twice: what came into the map, and what will go out of it. For other campaigns it stands in
`Data/carryover.dat`, an [archive](archives.md) that the game makes itself. Each campaign that is won gets a member with its
name (`t_multi_scenario_campaign_file_header::save_carryover_data`), also one that gives nothing away:

```text
cross_campaign_carryover.internal.<name of the campaign>.h4d
    version 1(2)  1(1)  buffer { artifacts, heroes, 0 scores }     others may take its heroes
    version 1(2)  0(1)                                             it is only won
```

    homm4-oracle list Data/carryover.dat
    homm4-oracle show Data/carryover.dat "cross_campaign_carryover.internal.<name>.h4d"

## What is written without being set

Two saved games of the same moment differ in their bytes. Two runs with the same moves and the same random numbers saved
13 games each: no two files had the same bytes, and all 13 pairs were equal but for these fields.

| Where | What | Why |
| --- | --- | --- |
| header | alignment and team of each color that does not play | the game sets only those that play, and writes six |
| places that are written as they lie in memory (`RawPoint`) | 3 bytes | behind the `bool` for a bridge |
| spells of a mage guild | 3 bytes for each | behind a `bool` too |
| spells on a creature in a combat | 2 and 1 bytes for each | between numbers of different size |
| creature in a combat | 8 bytes | two numbers that nothing sets or asks for |
| creature in a combat | when it can strike back again, and what that takes off the price of an attack | `Sometimes`: set when it strikes back, and when the computer player reckons |
| steps of a way in the replay | 3 numbers | `Sometimes`: only the search for a computer player sets them |
| the same before version 42 | also the address of a creature | the step was written as it lay in memory |
| army | when its action began | `Clock`: milliseconds since the computer was started |

They come again in the packed parts. The random numbers are not among them: the header has their state, and the game goes on
from there. Games with other random numbers differ in much more.

## What a saved game forgets

A field that `write` leaves out has the value after loading that the constructor or `place` gives it. All 241 classes that
write themselves were compared with their members: 955 members, of which about 350 are not in the file. For most of them that
is right, because they are worked out again or belong to the screen. The tables say what happens to the others.

**In a network game all of this happens at every change of the turn**, because the computer whose turn begins takes the
whole map from an image in the form of a saved game (`net_map_replace`, `net_map_delta`).

### Lost, and one can notice it

| Class and `write` | Member | What follows |
| --- | --- | --- |
| `t_player` | `m_battle_score`, `m_battles_won`, `m_quests_completed` | the score at the end counts only what came after the last loading |
| `t_adventure_map` | `m_is_cheater` | who has cheated is an honest player again |
| `t_army` | `m_sleeping` | sleeping armies are awake |
| `t_army` | `m_trigger_location`, where the army has set off the events last | `read` takes `m_position` for it, but only `place` sets that, afterwards. So closing the window of the army sets off a placed event or a quest gate under it once more |
| `t_adv_dwelling` | `m_visited` | a right click no longer tells how many creatures wait there |
| `t_weekly_generator` | `m_production` | what the next week brings is drawn again. The same file always draws the same, because the state of the random numbers is in it; a game that is loaded and saved again draws anew |
| `t_adv_windmill` | none: material and amount are in the file | `place` draws them again all the same. Only the days until it has something again survive |
| `t_adventure_ai` | `m_rough_coverage` | Pathfinding is worth nothing to computer players |
| `t_abstract_combat_creature` | `m_influence_immunities` | the creature's own immunities stand in their place, so the Helm of Seeing protects only the one who wears it |
| `t_combat_creature` | who gives an influence and who receives it, `m_in_water`, `m_terrain_bonus` | bonuses stay when the hero who gives them dies, and go wrong when one moves; moat and brush count only from the next step |
| `t_battlefield` | `m_used_town_gate`, `m_removed_creatures` | an army that has left by Town Gate is lost with the combat |
| `t_saved_combat` | how far the end of the day had come | see below |

A combat can also begin when all players have ended their turns, because an army without a player attacks. If that one is
saved, the map knows only that it is the turn of these armies (`m_is_neutral_turn`). After the combat
`t_adventure_map::resume_turn` ends the day:

```text
without loading                              after loading
the armies that are left move                all of them, also those that had moved, with what they have left
new day, next player                         the same
Mire halves the movement of a hero           -    it does a day later
message of the month, days to victory        -
timed events of the new day                  -    they never come
caravans arrive                              -    they come a day later
automatic save                               -
```

### Saved, but too short

| Where | In the file | What follows |
| --- | --- | --- |
| variables of the scripts | 16 bits of 32 | 100,000 is -31,072 after loading |
| script that takes creatures from a dwelling | 16 bits without a sign | a loss of 5 becomes a gain of 65,531 |
| script that takes luck or morale | 8 bits without a sign | a loss of 1 becomes a gain of 255 |
| script for attributes of heroes | 8 bits | only -128 to 127 survive |
| combat in a coliseum | two armies without their players | the game breaks off when it loads this |

### Lost, and hardly anybody will notice

| Class | Member | What follows |
| --- | --- | --- |
| `t_player` | `m_fractional_funds` | less than one gold piece |
| `t_town` | `m_last_visiting_army` | the window of the town chooses the army itself |
| `t_adventure_map` | `m_spell_counts` | how often each spell was handed out: a creature bank that fills up can give one that came before |
| `t_continuous_event` | `m_name` | nobody asks for it once the map is read |
| shrines, universities, Beastmaster's Huts, schools of magic | the skills and spells that the map allows, prefers or demands | what they teach is drawn already, and is saved |
| `t_magi_hut`, `t_mine`, `t_adv_idol_of_fortune` | `m_guards_text`, `m_gives_luck` | they are set at each visit |
| `t_battlefield` | the order of `m_creatures` | of two stacks of one side with the same speed the other one can come first, if both stand equally far down on the screen |
| `t_battlefield_cell` | `m_has_gate`: the bridge of an open gate lies here | the cell counts as moat, and to go over a moat costs what grass does |
| `t_combat_creature` | `m_cheating_state` | a hero whom a cheat has changed looks and fights like before |
| `t_battlefield` | `m_auto_combat`, a spell being aimed | nothing: both are off whenever one can save |
| `t_combat_creature_ai_data` | `is_nudged`: the creature was asked to make way | it can be asked again |

### Worked out again

| When | What |
| --- | --- |
| `read` | class of a hero, spells from the artifacts of a hero, set of a combined artifact, kind of a script |
| `place` of each object | all lists by player, by team and by map (armies, towns, mines, garrisons, dwellings, sanctuaries, lighthouses, obelisks, gateways, whirlpools, shipyards); what lies on a cell, and the height of a bridge; color of border guards and keymasters; income |
| `read_postplacement`, when all are placed | what points to another object: the town of a hero with Nobility, places with a name, partners of subterranean gates |
| `update_state` | picture and range of sight of an army |
| when needed | the way of an army, from its destination |
| `t_adventure_ai::start_turn` | all that the computer player thinks about the map, but for the two fields that it saves and `m_rough_coverage` |
| `t_battlefield::read` | the objects on each cell, walls and gate, creatures by side; the stack of a creature by side and place, or by kind and number |
| `t_combat_window` | labels, models, active spells, what threatens what |

Cursors, windows, pictures, sounds, shaders and marks belong to the screen and are not in the file. The one exception is the
kind of cursor in a combat, `m_cursor_mode`: it is saved, and then `set_acting` sets the usual one of the creature.

### In the file, but nobody asks for it

| Class | Member |
| --- | --- |
| `t_player`, `t_hero`, `t_abstract_town`, `t_adventure_map` | `m_ai_importance` of a player, a hero, a town; `m_artifact_importance`, `m_parchment_importance`, `m_scroll_importance`. The author of a map can choose them, but only the importance of an army has an effect: the computer player does not divide its creatures among others (`build_initial_armies`) |
| `t_adv_windmill` | material and amount, see above |
| `t_battlefield`, `t_saved_combat` | `m_cursor_mode`, see above; `m_seed`, which `choose_action` draws again outside of network games |
| `t_castle_gate` | hit points: `read` takes those of its level |
| `t_combat_creature` | `m_unused_values` |
| `t_army`, `t_respawn_point` | `m_initial_growth`, `m_growth`: the experience that the army should gain in a day |
| `t_ownable_timed_event` | `m_has_executed` |
| `t_adv_tree_of_knowledge`, `t_adventure_object_memory_cache` | `m_unused_flags`, `m_unused_flag` |
| `t_fragment`, `t_aligned_bonus_base` | what the pieces of the Statue of Legion belong to, and what the five supreme artifacts give to the creatures of an alignment |

### Older versions

The readers follow the version of the file, so an older order or size does no harm. These parts lose something:

- 21 and 22 have the events of the replay in front of the copies of the objects, from 23 on it is the other way round.
- Before 30 the start and the destination of a way in the replay, and the origin of a Teleport, are read and lost: the game
  writes them into a copy.
- Before 38 what goes on to the next map is what came from the one before.
- 44 alone has the scores of a campaign in the map. Their days count as 0.
- Before 53 the turn begins with its full time.
- Combats: before version 2 of `t_saved_combat` the random numbers are drawn anew. Before version 2 of `t_battlefield` the
  inside of a castle begins 3 rows behind the wall, before 5 the objects get new numbers, and before 6 the game takes the
  sides that have a creature under Sanctuary for those that have cast it.

## What the game makes of odd files

- Where the number and the word of a kind do not agree, the word decides.
- An unknown word for the picture or the voice of a scene counts as none.
- The reader of a town does not look at the results of its parts: a town with a broken part is taken over.
- The hero that a campaign keeps in a file of version 1 has the version 1, whatever its number says.
- A variable of a script has two bytes in the file and four in the game.
- A creature in a combat writes its own immunities a second time in place of those that others give it.
