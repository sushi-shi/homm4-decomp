# Saved games

[File formats](README.md) | [Archives](archives.md) | [Maps and campaigns](maps.md) | [Scripts](scripts.md) | [Network messages](network.md)

A file `*.h4s` is one stream of gzip, packed like the members of [an archive](archives.md). This page shows how it is built
and what its fields cannot tell. The fields themselves stand in [homm4-save](../../tools/homm4-save/src/lib.rs), one list
for each class of the game, in the order of the file; the program reads and writes with the same lists:

    creatures: Versioned<CreatureArray<'a>> [2..],     only from version 2 of this class
    old_terrain: Buffer<'a, Tiles> [26..54],           from version 26 to 53

All numbers are little-endian. A text is an `int16` length and its bytes. The game keeps no lengths of parts and no marks
between them, so one wrong field moves everything behind it.

In the drawings a number in brackets is the size of a field in bytes: `day(2)`. `name(text)` is a text, `n(2)` a number of things
that follow, `n x (...)` these things. A number in front of a bracket is a value that always stands there, mostly the version of the
part: `23(2)`. The drawings show what the game writes; [Versions](#versions) says what older files do not have.

    homm4-oracle show Game.h4s                  every value with its path
    homm4-oracle rebuild Game.h4s               reads, writes again, compares
    homm4-oracle compare One.h4s Other.h4s      what is different, by names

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

| Part | Read by | Types |
|---|---|---|
| header | 0x006B1B90 | [header.rs](../../tools/homm4-save/src/header.rs) |
| order of the map | `t_adventure_map::read` 0x004D44A0 | [game.rs](../../tools/homm4-save/src/game.rs) |
| cells, corners, shroud | `t_abstract_tile::read` | [land.rs](../../tools/homm4-save/src/land.rs) |
| players | `t_player::read` 0x007E2600 | [player.rs](../../tools/homm4-save/src/player.rs) |
| events | the readers of each class | [event.rs](../../tools/homm4-save/src/event.rs) |
| scripts | `read` of each action and condition | [script.rs](../../tools/homm4-save/src/script.rs) |
| objects | `read` of each kind | [object.rs](../../tools/homm4-save/src/object.rs) |
| armies | `t_army::read` 0x00523640 | [army.rs](../../tools/homm4-save/src/army.rs) |
| stacks, bonuses, the kind of an object | `t_creature_array::read_version` 0x00640680 | [stack.rs](../../tools/homm4-save/src/stack.rs) |
| heroes | `t_hero::read` 0x0072E990 | [hero.rs](../../tools/homm4-save/src/hero.rs) |
| artifacts | | [artifact.rs](../../tools/homm4-save/src/artifact.rs) |
| towns | `t_town::read` 0x0089BF40 | [town.rs](../../tools/homm4-save/src/town.rs) |
| computer player | `t_adventure_ai::read` 0x00480CC0 | [ai.rs](../../tools/homm4-save/src/ai.rs) |
| caravans and copies | `t_caravan::read` 0x005B7F20 | [caravan.rs](../../tools/homm4-save/src/caravan.rs) |
| replay | 0x004D5D60 | [replay.rs](../../tools/homm4-save/src/replay.rs) |
| campaign | `t_carryover_data::append` 0x005BC000 | [carryover.rs](../../tools/homm4-save/src/carryover.rs) |
| combat | `t_saved_combat::read` 0x0080DAF0 | [combat.rs](../../tools/homm4-save/src/combat.rs) |

[part.rs](../../tools/homm4-save/src/part.rs) has what they are made of: lists, sets of bits, versions, numbers with a word.

A game on the map "Hell hath no fury", saved on its first day during a combat. It has 222,839 bytes unpacked and 53,835 packed:

```text
      0   "H4_SAVE_GAME" 00   3A 00 00 00        13 bytes and the version, 58
     17   header                                 446 bytes
    463   whose turn, day                        10
    473   cells                                  2,964 of them, 39,623 bytes
 40,096   heights                                3,117
 43,213   artifacts that are in the game         35
 43,248   heroes that are in the game            312 and 505 numbers
 46,520   02, the players                        5,788 and 5,790 bytes, nearly all of it their packed maps
 58,099   shroud                                 one team, 3,165 bytes
 61,264   00
 61,265   events of the map, and all the rest up to the combat
222,710   victory, places of the obelisks, time of the turn: always the last 129 bytes
```

## Versions

The game writes version 58 and reads 12 to 58. Most classes have a version of their own in front, which moves on by itself:
an army is at 9, a hero at 23, a town at 19, a player at 12, an artifact at 10001. A version that the game does not know
ends the loading. The numbers of one map share the version of the file:

| From | What is new |
|---:|---|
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

## Header

```text
 expansion(4)   random numbers(4)   kind(1)  campaign(text)   map(2)   one of several(1)   name(text)
 size(2)   levels(1)   seed of the terrain(4)   difficulty of the map(1)   description(text)   difficulty(1)
 time for a turn(4)   guards move(1)   network game(1)
 6(4)   6 x plays(1)   6 x can be human(1)   6 x is out(1)   6 x alignment(4)   6 x team(4)
 words for defeat(text)   words for victory(text)   with passwords(1)

 kind      0  a file, and the text is its path         1  a campaign of the game, and the text is its word
```

The header of the game above. The red and the blue player are there; for the others alignment and team are what lay in memory:

```text
     17   01 00 00 00   E7 F9 CC DE                The Gathering Storm
     25   00   40 00 and 64 characters             from a file
     92   00 00   00                               the first map, and the only one
     95   14 00 "Hell hath no fury..."
    117   4C 00   01   19 08 00 00                 76 x 76, one level
    124   01   97 00 and 151 characters            intermediate, description
    278   01   00 00 00 00   01   00               intermediate, no limit, guards move, no network game
    285   06 00 00 00   01 01 00 00 00 00          red and blue play
    295   00 01 00 00 00 00   00 00 00 00 00 00    blue can be a human, nobody is out
    307   03 00 00 00   01 00 00 00   26 5C 92 00 ...      chaos, order, not set ...
    331   01 00 00 00   00 00 00 00   FF FF FF FF ...      team 1, team 0, not set ...
    355   3C 00 and 60 characters   2B 00 and 43 characters
    462   00                                       no passwords
```

## The map

```text
 whose turn(1)   player at this computer(1)   turn of the armies without a player(1)   next number for a place(4)   day(2)
 the campaign lets one choose the position(1)

 cells x cell                                        as in a map from version 26 on, see Maps
 corners x height(1)
 artifact set                                        those that are in the game already
 n(2)  n x count(4)     n(2)  n x count(4)           how often each portrait and each biography is in the game
 n(1)  n x player
 teams(1)   for each team, for each cell:  n(1)  n x ( seen(1)  picture(2)  masks(1) )        the edges of the shroud
 0(1)
 events of the map
 n(2)  n x ( name(text)  value(2) )                  variables with a number
 n(2)  n x ( name(text)  value(1) )                  variables that are true or false
 n(2)  n x ( name(text)  n(2)  n x place(13) )       places that a script can clear
 12 x  n(4)  n x ( 0(2)  row(4)  column(4)  level(1)  radius(2) )       by color of the obelisks: where a treasure can lie
       0(2)  needed(2)  n(2)  n x ( 0(2)  keyword(text)  what  number(4) )                     and what it is
 artifact set   n(2)  n x allowed(1)   skill set   spell set               what the map allows
 6 x ( words for defeat(text)  words for victory(text) )
 creature of the last month(2)   creature of the next month(2)
 n(2)  [ 0(2)  n x ( alignment(1)  creature experience(4)  growth(4)  hero experience(4)  on water(1)
                     radius(1)  patrol(1)  place(13) ) ]                   places where creatures come again
 1(1)   part of the map that is land(4, a float)   levels of spells for an immunity(4)            the computer player
 3 x ( 0(2)  n(2)  n x ( which(2)  importance(1) ) )             artifacts, parchments, scrolls
 2 x ( 0(2)  text  picture(text)  voice(text) )                  scenes
 2 x artifact set                                                what comes in, what goes out
 campaign(1)  [ pool that came in   pool that goes out ]         see From one scenario to the next
 n(2)  n x hero                                                  defeated ones
 n(4)  n x object
 next caravan(4)   n(4)  [ 3(2)  n x caravan ]
 0(2)  n(4)  n x ( number(4)  there(1)  [ buffer  version(2) ] )     copies of caravans before the last events
 n(4)  n x ( number(4)  there(4)  [ buffer ]  not used(1) )          copies of objects before the last events
 n(4)  n x event of the replay
 next number of an object(4)   tick(4)
 combat(1)  [ combat ]
 standard victory(1)   days to it(4)   team that has won(4)
 treasures placed(2)   treasures found(2)   12 x ( row(4)  column(4)  level(1) )
 time for a turn(4)   time of the turn(4)

 place(13)           row(4)  column(4)  level(4)  on a bridge(1)
 place(16)           the same and 3 bytes that nobody sets
```

What stands in square brackets is there only if the number or the flag in front of it is not 0.

## Players

```text
 12(2)   name(text)   color(1)   alignment(1)   computer(1)   7 x material(4)   team(1)
 6 x key(1)   12 x obelisks seen(1)   highest level(1)  [ level(2) ]   computer in the network(4)   importance(1)
 has lost(1)   to be put out(1)   texts of buildings already seen(6)   can be human(1)   last event seen(4)
 buffer: shroud   buffer: cells   password(1)  [ text ]

 "Player", 5,788 bytes
   0C 00   06 00 "Player"   01   01   00                                blue, order, a human
   98 3A 00 00   0F 00 00 00   0F 00 00 00   07 00 00 00 ...            15,000 gold, 15 wood, 15 ore, 7 crystal ...
```

The two buffers are the shroud and the cells as the player has last seen them, see [Packed parts](#packed-parts).

## Objects

```text
 place(13)   version(2)   number(4)   army(1)
                                       |
         +-----------------------------+
         | 1                           | 0
         v                             v
       army                          model(text)   0(2)   3 x ( number(2)  keyword(text) )   data of the kind

 1C 00 00 00  38 00 00 00  00 00 00 00  00      row 28, column 56, level 0, not on a bridge
 00 00   DC 00 00 00   00                       version 0, number 220, no army
 11 00 "Scholars.Sorcerer"   00 00
 59 00  07 00 "teacher"    07 00  08 00 "sorcerer"    00 00  00 00
 07 00 00 00                                    the skill that he teaches; together 72 bytes
```

The number stays with the object as long as it exists, and others name it by that number. 0 stands for none. The numbers of the
kinds have moved when new kinds came: the same teacher has 88 in the file of the map and 89 (`59 00`) here. The keyword decides.

What the kinds have behind their type. The number is the version, `owner(1)` the number of a player in the list, or -1, `visited`
is `n(2) n x (1)`, a byte for each player, and the events of a place are those [below](#events-of-an-object). The random kinds are
something else once the map has begun.

```text
 abandoned_mine                               4   stacks   visited   events
 academy, arena, coliseum, keymaster_tent,    0   number(4) by which heroes remember that they have been there
   mercenary_camp, sacred_grove, sphinx, training_grounds
 artifact                                     0   artifact
 artifact_pile                                0   n(2)  n x artifact   visited: the teams that see it
 blacksmith, conservatory                     2   number(4)   9 x artifact: 5 potions, 3 items, a weapon   visited
 border_gate, border_guard                    0   0(4)
 campfire                                     0   gold(4)   material(4)  amount(4)
 cartographer, hut_of_the_magi, tower         1   the colors that have been there(1)
 creature_bank                                4   kind(4)   stacks   n(1)  n x ( creature(4)  growth(4) )   value(4)
                                                  n(1)  n x visited(1)   7 x material(4)   n(1)  n x artifact   days empty(1)
 creature_dwelling                            6   owner(1)   events with a name   stacks   creatures(4), in parts of 14
 event_trigger, ferry, gateway, whirlpool,    1   name(text)
   pandoras_box, teleporter_entrance, teleporter_exit
 flotsam                                      0   gold(4)   wood(4)
 garrison                                     6   a place with a garrison
 lighthouse, shipyard                         2   owner(1)   events with a name
 magic_gem                                    0   which of the four(4)
 mana_recharger: mana_vortex                  1   days until it is full(1)
 material_pile                                0   material(4)   amount(4)
 medicine_wagon                               0   n(1)  n x potion(4)
 mine                                         5   a place with a garrison
 obelisk                                      1   n(4)  n x visited(1)
 ocean_bottle, sign                           2   text   visited
 outpost                                      1   owner(1)
 blattner_stone, buoy, clover_field,          1   luck or morale(1)
   dolphin_school, faerie_ring, two of the fountains, idol_of_fortune, oyster, rainbow
 port, sanctuary                              3   owner(1)   6 x has paid today(1)   stacks
 prison                                       1   hero
 quest_gate                                   2   quest
 quest_guard                                  3   3(2)   quest   question(text)   script of the end
 school: magic_university, war_college        2   4 x skill(1)   visited
 school: school_of_magic, school_of_war       2   0(4)  number(4)   2 x skill(1)   visited
 school: library, war_institute               1   0(4)   skills it can teach(6)   skills it prefers(6)   number(4)
 school: witchs_hut, beastmasters_hut         1   skill(1)   visited
 seers_hut                                    3   as quest_guard   afterwards(text)
 shipwreck_survivor                           1   artifact(4), only its kind
 shrine                                       1   spell(4)   visited
 subterranean_gate                            2   name(text)   number of the other gate(4)
 tavern                                       0   empty(1)   days(1)
 teacher                                      0   skill(4)
 town                                        19   see below
 treasure: travelers_backpack, mages_chest,   0   artifact(4), only its kind
   and corpse
 treasure: treasure_chest, sea_chest          0   artifact(4), only its kind   gold(4)
 tree_of_knowledge                            1   number(4)   0 for gold, 1 for gems(1)   visited, which nobody uses
 weekly_material_generator                    1   owner(1)   events with a name   days(1)
 windmill                                     1   owner(1)   events with a name   material(1)  amount(1)  days(1)
 all others                                   0   nothing

 a place with a garrison     5(2)   owner(1)   stacks   events   the owner may take the creatures out(1)
 quest                       3(2)   name(text)  log(text)  first visit(text)  later(text)   visited(2)   done(2)
                             6(2)   script of the first visit   condition
```

## Armies and stacks

An army has the version 9:

```text
 frame shown since(4)  time of a frame(4)  frames(2)  frame(2)  beside the cell: x(4) y(4)  direction(4)  movement(4)
 owner(1)   ship(1)   stacks   where it goes(16)   events
 alignment(1)  creature experience(4)  growth(4)  hero experience(4)        as it began, for when it comes again
 wanders to(1)   importance(1)

 stacks    3(2)   seven times one of these
                  00                                                                   nobody
                  01   23(2)  shared   creature(4)  number(4)  fraction(2)
                  02   hero
           where it stood first: row(4) column(4) level(1) bridge(1)   patrol(1) radius(1)   formation(1)   importance(4)

 shared    16 x bonus(4)   movement left(4, a float)
           n(2)  n x ( amount(4)  value(4)  type of the object that gave it )                 until used up
           n(2)  n x ( amount(4)  value(1)  type of the object that gave it  days(2) )        for some days
           n(2)  n x artifact                                                                 backpack
           spells(25) that work on it
```

Creatures without bonuses and without a backpack have 1 + 2 + 99 + 10 = 112 bytes: 64 of the bonuses, 4 of the movement, three times
`00 00`, 25 of the spells, then for example `16 00 00 00  19 00 00 00  03 00`: 25 fire elementals and 3 parts in 256 of one more.

Directions and movements have the numbers of [direction.h](../../include/game/direction.h) and
[adv_actor_action.h](../../include/game/adv_actor_action.h). A set of spells has one byte for its version, 2, and 188 bits in 24 bytes, as [in a map](maps.md#the-map-itself). `ship` is the
kind of town whose ship it is, -1 on land. `patrol` is 0 for none, 1 for a guard and 2 for one that wanders.

## Heroes

```text
 23(2)   shared   alignment(4)   14 x artifact
 biography(text)  its number(2)   class(4)   shown as one who casts spells(1)   experience(4)   male(1)   level(2)
 name(text)   portrait(2)   36 x mastery(4)
 n(2)  n x ( university(4)  4 x ( skill(4)  mastery(4) ) )                                   what it learned where
 known spells(25)   spell points(2)   points for summoning(2)   dead(1)   wounds(2)
 n(4)  n x visited(1)            by the numbers of the places that work once for a hero
 n(4)  n x army(4)               armies that the hero has eluded
 level of the last magic well(1)   sphinxes(1)   imprisoned(1)   named by the map(1)
 town where the hero is lord(4)   rank among those who want to be(4)   level of the last offer of toughness(2)
 events   importance(1)   knows of the highest level(1)   model that shoots(text)   model(text)

 the 14 artifacts    bow, feet, head, left ring, misc 1 to 4, neck, right ring, left hand, shoulders, torso, right hand
 the 16 bonuses      0 luck      1 morale     4 defense     5 movement on the map     6 speed    7 spell points
                     2 attack    3, 15 not used     8 to 14 grass, rough, swamp, volcanic, snow, sand, dirt
```

A mastery is -1 for none or 0 to 4, in the order of [skill_type.h](../../include/game/skill_type.h).

## Artifacts

```text
 10001(2)   kind(2)          kind -1: no artifact, and nothing follows
 level(1)   n(2)  n x effect   help(text)   name(text)   name with its article(text)   words when found(text)   part of a set(1)

 effect     kind(1)   whom(1)   0(1)   amount(4)   then by its kind:
     0 movement                                    land(1)  sea(1)
     1 bonus of an alignment                       town(1)  number(2)  number(1), whose use is not known
     4 scroll, 20 parchment, 43 spell, 58 once     spell(2)
     7 growth of creatures                         4 x more in a week(4)
     9 magic weapon                                melee(1)  ranged(1)  bonus(2)  levels for each(1)  damage(1)
     10 defense, 11 demon slayer, 55 weapon        melee(1)  ranged(1)
     13 fragment                                   whole artifact(2)  its parts(1)
     17 immunity, 44 spell book, 45 spell power    n(2)  n x spell(2)
     18 income                                     7 x material(4)
     46 spell charges                              spell(2)  points(2)  points in a round(1)
     47 cost of spells                             n(2)  n x spell(2)   percent(1)
     49 spell with each hit                        spell(2)  melee(1)  ranged(1)
     50 skill, 51 level of a skill                 skill(2)
     56 ability                                    ability(1)
     59 a set of artifacts                         instead of whom and amount:  n(2)  n x effect   n(2)  n x artifact(1)
     2, 12, 14 and 41, use not known               melee(1)  ranged(1)
     all others                                    nothing

 whom       0 who wears it   1 creatures of the enemy   2 heroes of the enemy   3 own creatures   4 own heroes   5 all
```

So a saved game keeps the texts and effects of an artifact, not only its number. The Flaming Arrow has 321 bytes:

```text
 11 27   46 00   05   01 00                  version 10001, artifact 70, a relic, one effect
 38   00   00   00 00 00 00   02             effect 56, for the one who wears it: ability 2, damage in an area
 4A 00 and 74 characters   0D 00 "Flaming Arrow"   0F 00 "a Flaming Arrow"   C3 00 and 195 characters
 00                                          no part of a set
```

## Towns

```text
 owner(1)   buildings that stand(6)   buildings allowed(6)   stacks   name(text)   named by the map(1)   kind(4)   events
 importance(1)
 8 x creatures to hire(4), in parts of 700   terrain(4)
 n(1)  n x ( spell(4)  open(1)  3 bytes that nobody sets )        mage guild
 creature of the portal(2)   its price in experience(4)   days until the tavern has somebody(1)
 n(1)  n x skill(1)                                               school
 [ number(4) ]   only with a grove, an arena or an academy        [ number(4) ]   only with training grounds
 n(1)  n x ( player(4)  hero )                                    prisoners
 last income of the treasury(4), in parts of 256   days of the mana vortex(1)   days until it can build(1)
```

Each day a dwelling adds a seventh of what it grows in a week, and growth is counted in percent; so one creature has 700 parts.
Before version 17 of a town it had 256.

## Events of an object

The scripts of one object have one version in front, 6. A script looks as in [Scripts](scripts.md#the-same-tree-in-a-saved-game).

```text
 6(2)   standard events: 3 of an army or a hero, 4 of a town or a place with a garrison
 n(2)  n x timed   n(2)  n x triggerable   n(2)  n x continuous

 happening      script   message(text)   7 x gift(4)
 owners         colors and nobody(1)   humans(1)   computers(1)

 standard       happening   owners
 timed          happening   first day(2)   every(2)   owners   has run(1)
 triggerable    happening   name(text)   owners
 continuous     script   owners   only in the owner's turn(1)

 events with a name    6(2)   n(2)  n x triggerable
 events of the map     6(2)   n(2)  n x timed   n(2)  n x triggerable   n(2)  n x continuous   n(2)  n x placed
                       timed: nothing about whether it has run     triggerable: no owners     continuous: only the script
                       placed: happening   owners   name(text)
```

The names of timed and continuous events do not get here from the map. A place with a garrison has its lists in this order, too,
other than [in a map](maps.md#the-map-itself).

## Packed parts

The replay shows the map as it was and then what has happened. For that a saved game holds whole parts of itself once more,
in a `t_memory_buffer`:

```text
number of blocks(4)  size of a block(4)  blocks { size(4)  bytes }
```

Its reader is [buffer.rs](../../tools/homm4-save/src/buffer.rs), in the game
[memory_buffer.cpp](../../src/game/memory_buffer.cpp).

The bytes of the blocks one after the other are

| Where | What |
|---|---|
| player | the edges of the shroud, and the cells, each a stream of gzip |
| copy of an object, update, remove | the state of the object: without place, version and number, gzip |
| place, remove | the whole object, gzip |
| copy and events of a caravan | the caravan, not packed |

```text
 an object       | place(13) | version(2) | number(4) | army(1)   model   type   data |
                 |<---------------------- whole object ------------------------------>|
                                                      |<--------- its state --------->|

 the shroud of the player above, 217 bytes for 3,165
 02 00 00 00   D0 07 00 00                             two blocks; a new one begins at 2,000 bytes
 BF 00 00 00   1F 8B 08 00 ... 00 00 FF FF             191 bytes: the beginning of a gzip stream
 0A 00 00 00   03 00   B2 67 E8 D4   5D 0C 00 00       10 bytes: its end, CRC-32, size 3,165
```

Most buffers of the replay stand behind an `uint32`: 1 if there is one, 0 if not. **None and an empty buffer are the same.**
An object that goes away without a copy of its state has a 0. When the game loads that, it makes an empty buffer, and
writes 1 and a buffer with 0 blocks the next time.

## The replay

What has happened since the last turn of each player, in this order. The computers of a network game send each other
[the same events](network.md#the-map-and-the-turns).

```text
 kind(4)   what the kind needs   object(4)   player(4)   tick(4)

  1 move           from(13)  to(13)   first direction(4)  last direction(4)   0(2)  n(4)  n x step
  2 place          there(4)  [ buffer: whole object ]
  3 remove         there(4)  [ buffer: whole object ]   there(4)  [ buffer: its state before ]   has a state(1)
  4 teleport       from(13)   to: row(4) column(4) level(4)
  5 update         there(4)  [ buffer: old state ]   there(4)  [ buffer: new state ]   another picture(1)
  6 visibility     direction(4)   place(13)   by which object(4)
  7 action         movement of the picture(4)
  8 owner          1 for an army, 2 for others(4)   new owner(4)   old owner(4)
  9 spell effect   army(4)   effect(4)   the game waits for it(1)
 10 look           direction(4)
 11, 12 caravan leaves, is gone      buffer: caravan   its number(4)   version(2)
 13 caravan changes                  buffer: new state   buffer: old state   its number(4)   new version(2)   old version(2)

 caravan           stacks   day of arrival(4)   owner(1)   town it goes to(4)   where it comes from(text)   its number(4)

 step              0(2)   place(16)   0(2)   direction(4)  the same with the enemy(4)  with the enemies in sight(4)
                   place before(16)   how it goes(4)   barrier, danger, value: 3 floats(12)
                   reached(4)  blocked by an enemy(4)  visited(4)  enemy near(4)  its distance(4)
                   enemy in sight can attack(4)  dangerous(4)  enemy in sight near(4)  its distance(4)
                   cost with penalties(4)  cost(4)  movement left(4)  number of steps(4)
```

A step has 20 + 96 = 116 bytes, so a move over one cell has 4 + 26 + 8 + 6 + 116 + 12 = 172.

## A combat

Ground and battlefield have the shape of the map, cut by a picture of 1180 x 1024 pixels in place of a square one: 51 rows
of tiles with 64 x 32 pixels, and cells of 32 x 16. A place of an object is in parts of a cell, 16 to a side, with its height.

The objects of a combat point at each other. Each has a number, from 1 in the order in which they come; 0 stands for none
(`t_combat_writer::write` 0x0060F750). Where a number comes for the first time, the kind and the object itself follow, and
the objects that it points to can come for the first time inside it:

```text
5  creature  { ...  6  label  { ...  5 }  ...  0  ...  0 }     6
|                   |               |                          |
the fifth object    the sixth       the creature around it     the label again: only the number
```

The order of the objects changes when a creature moves, and these numbers with it. `show` and `compare` call the objects by
the numbers that the battlefield has given them (`creature #3`, `stationary #458`), which stay.

A creature of an army has its side and place there, and not its own number; one that was summoned has kind and number.

```text
 2(2)   who fights   0(2)  ground   0(2)  ways out   random numbers(4)   battlefield

 who fights   0(1)   1(2)  common   army(4)   defender(4)                                    for a place on the map
              1(1)   0(2)  1(2)  common   army(4)   defender(4)   where it came from(16)     army against army
              5(1)   0(2)  common   coliseum(4)   army(4)   stacks   stacks   hero(1)   creatures
 common       1(2)   garrison(4)   town(4)   pointer seen(1)   place(16)

 ground       4(2)   1,267 x cell as on the map   1,370 x height(1)

 ways out     twice, attacker and defender:   retreat(2)   surrender(2)   town gate(2)       0 open, else 1 + the reason
                 for each that is open:       town(text)   row(4) column(4) level(1) bridge(1)   its number(4)
                 for an open surrender also:  gold(4)
              type of the object that is in the defender's way, only if there is one

 battlefield  6(2)   height(2)   castle(1)   row of the castle(2)   row inside(2)
              1(2)   rows(2)   cells x ( terrain(1)  texture(1)  closed(1)  without a grid(1) )
              rows(2)   corners x height(2)
              what a click does(1)   at sea(1)   the defender was last(1)   2 x change of morale(4)   2 x retreat asked(1)
              next number of a creature(4)   next number of a thing(4)
              1(2)   n(4)  n x object       object: whose turn it is      n(4)  n x object: obstacles that can fall
                     object: gate           2 x hit points at the beginning(4)
                     n(4)  n x object: chosen creatures   turn(4)         n(4)  n x object: parts of the castle
              2 x magic dampener(1)   2 x ( speed(4)  last turn(4) ) of Sanctuary
```

The field of the combat above has 102 rows: 4,838 cells and 5,043 corners. The rows begin and end where the picture cuts them, by the same function as
[those of a map](maps.md#cells-and-heights).

An object is its number and, the first time, its kind and data:

```text
 number(4)   0: none     known: nothing follows     the next one: kind(2)  and

 1 picture of parts    0(2)   moves(1)   under the others(1)   model(text)   row(4)  column(4)  height(4)
 2 creature            3(2)   0(2)  look  movement   1(2)  state   origin   turn
 3 label               0(2)   look   object: creature   chosen(1)
 4 gate                0(2)   0(2) and a picture of parts   object: its middle   wounds(2)   hit points(2)
                              level(1)   kind of town(1)   row(4)  column(4)
 5 quicksand           0(2)   look   movement
 6 thing that stands   1(2)   look   frame(2)   model(text)   object: the picture it is a part of   number(4)

 look        opacity(1)   highest opacity(1)   row(4)  column(4)  height(4)
 movement    brightness(2)   action(1)   direction(1)   frame(1)   change of color(2)   color(2)   saturation(2)   shadow(1)
 origin      place in the army 0 to 6(1)   side(1)         or  FF   creature(2)   number(4)

 state       side(1)   has moved(1)   has struck back(1)   resistance to magic(2)   number(4)   place at first(1)
             lost for good(4)   shots(2)   n(2)  n x immunity   spell points(4)
             188 x spell   wounds(4)   n(2)  n x immunity
   spell     works(1)  turns(1)  2 unset  strength(4)  cast(1)  by an artifact(1)  by a creature near(1)  1 unset
   immunity  spell(2)   spell(2)   artifact(text)

 turn        object: shadow of the one whose turn it is   2 x weight for the computer player(8)
             more movement(2)   price of an artifact's spell(2)   8 unset   chance to block(2)   usual spell(2)
             defends(1)   more defense(2)   2 x factor for defense(4)
             bad luck, bad morale, good luck, good morale: 4 x (1)   has leeched(1)   has healed(1)   guardian's robe(2)
             number(4)   n(2)  n x ability(2)   under the others(1)   object: label
             luck(2)   object: whom it leeches   more resistance(2)
             n(2)  n x object: whom it protects as martyr   object: who protects it
             morale(2)   more morale(2)   dice for morale(1)   morale shown(1)   more movement(2)   usual opacity(1)
             n(2)  n x own ability(2)   more attack(2)   plague asked(1)   poison asked(1)   favorite kind of attack(1)
             when it can strike back(4)   chosen(1)   object: shadow of a target   more speed(2)   waits(1)   raised(1)
```

The spells take 188 x 12 = 2,256 bytes for each creature.

## What a campaign keeps

A saved game of a campaign has it twice: what came into the map, and what will go out of it. For other campaigns it stands in
`Data/carryover.dat`, an [archive](archives.md) that the game makes itself. Each campaign that is won gets a member with its
name (`t_multi_scenario_campaign_file_header::save_carryover_data` 0x005AA960), also one that gives nothing away:

```text
cross_campaign_carryover.internal.<name of the campaign>.h4d
    version 1(2)  1(1)  buffer { artifacts, heroes, 0 scores }     others may take its heroes
    version 1(2)  0(1)                                             it is only won
```

The pool with its heroes and artifacts is drawn in [From one scenario to the next](campaigns.md#datacarryoverdat).

## What is written without being set

Two saved games of the same moment differ in their bytes. The lists call the fields that do it `Unset`, `Sometimes` and
`Clock`; `show` marks them, and `compare` only counts them. Two runs with the same moves and the same random numbers saved
13 games each: no two files had the same bytes, and all 13 pairs were equal but for these fields.

| Where | What | Why |
|---|---|---|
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
whole map from an image in the form of a saved game (`net_map_replace` 0x004A8F10, `net_map_delta` 0x004A9230).

### Lost, and one can notice it

| Class and `write` | Member | What follows |
|---|---|---|
| `t_player` 0x007E21E0 | `m_battle_score`, `m_battles_won`, `m_quests_completed` | the score at the end counts only what came after the last loading |
| `t_adventure_map` 0x004D2190 | `m_cheater` | who has cheated is an honest player again |
| `t_army` 0x005232E0 | `m_sleeping` | sleeping armies are awake |
| `t_army` 0x005232E0 | `m_trigger_location`, where the army has set off the events last | `read` 0x00523640 takes `m_position` for it, but only `place` sets that, afterwards. So closing the window of the army sets off a placed event or a quest gate under it once more |
| `t_adv_dwelling` 0x0043CD50 | `m_visited` | a right click no longer tells how many creatures wait there |
| `t_weekly_generator` 0x008CCD20 | `m_production` | what the next week brings is drawn again. The same file always draws the same, because the state of the random numbers is in it; a game that is loaded and saved again draws anew |
| `t_adv_windmill` 0x00478A80 | none: material and amount are in the file | `place` 0x00478720 draws them again all the same. Only the days until it has something again survive |
| `t_adventure_ai` 0x00480DA0 | `m_rough_coverage` | Pathfinding is worth nothing to computer players |
| `t_abstract_combat_creature` 0x0040D7F0 | `m_influence_immunities` | the creature's own immunities stand in their place, so the Helm of Seeing protects only the one who wears it |
| `t_combat_creature` 0x005FA430 | who gives an influence and who receives it, `m_in_water`, `m_terrain_bonus` | bonuses stay when the hero who gives them dies, and go wrong when one moves; moat and brush count only from the next step |
| `t_battlefield` 0x00578F20 | `m_used_town_gate`, `m_removed_creatures` | an army that has left by Town Gate is lost with the combat |
| `t_saved_combat` 0x0080DEA0 | how far the end of the day had come | see below |

A combat can also begin when all players have ended their turns, because an army without a player attacks. If that one is
saved, the map knows only that it is the turn of these armies (`m_is_neutral_turn`). After the combat
`t_adventure_map::resume_turn` 0x004E5D80 ends the day:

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
|---|---|---|
| variables of the scripts, 0x004DE900 | 16 bits of 32 | 100,000 is -31,072 after loading |
| script that takes creatures from a dwelling, 0x0081F7C0 | 16 bits without a sign | a loss of 5 becomes a gain of 65,531 |
| script that takes luck or morale | 8 bits without a sign | a loss of 1 becomes a gain of 255 |
| script for attributes of heroes, 0x0081DC90 | 8 bits | only -128 to 127 survive |
| combat in a coliseum, 0x005EA8B0 | two armies without their players | the game breaks off when it loads this |

### Lost, and hardly anybody will notice

| Class | Member | What follows |
|---|---|---|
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
|---|---|
| `read` | class of a hero, spells from the artifacts of a hero, set of a combined artifact, kind of a script |
| `place` of each object | all lists by player, by team and by map (armies, towns, mines, garrisons, dwellings, sanctuaries, lighthouses, obelisks, gateways, whirlpools, shipyards); what lies on a cell, and the height of a bridge; color of border guards and keymasters; income |
| `read_postplacement`, when all are placed | what points to another object: the town of a hero with Nobility, places with a name, partners of subterranean gates |
| `update_state` | picture and range of sight of an army |
| when needed | the way of an army, from its destination |
| `t_adventure_ai::start_turn` | all that the computer player thinks about the map, but for the two fields that it saves and `m_rough_coverage` |
| `t_battlefield::read` 0x005780A0 | the objects on each cell, walls and gate, creatures by side; the stack of a creature by side and place, or by kind and number |
| `t_combat_window` 0x0062AB90 | labels, models, active spells, what threatens what |

Cursors, windows, pictures, sounds, shaders and marks belong to the screen and are not in the file. The one exception is the
kind of cursor in a combat, `m_cursor_mode`: it is saved, and then `set_acting` 0x00567EF0 sets the usual one of the creature.

### In the file, but nobody asks for it

| Class | Member |
|---|---|
| `t_player`, `t_hero`, `t_abstract_town`, `t_adventure_map` | `m_ai_importance` of a player, a hero, a town; `m_artifact_importance`, `m_parchment_importance`, `m_scroll_importance`. The author of a map can choose them, but only the importance of an army has an effect: the computer player does not divide its creatures among others (`build_initial_armies` 0x00484DA0) |
| `t_adv_windmill` | material and amount, see above |
| `t_battlefield`, `t_saved_combat` | `m_cursor_mode`, see above; `m_seed`, which `choose_action` 0x00573EF0 draws again outside of network games |
| `t_castle_gate` | hit points: `read` 0x005C09D0 takes those of its level |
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

## What was checked

164 saved games of version 58, no two the same, come back byte for byte, with all that is packed in them. 146 are from two
maps of the game with one level, and hold 31 kinds of objects; three of these were saved during a combat of two armies. 18 are
from [our map for tests](../tooling/test-map.md): two levels with a gate, ships, a combat on land with two heroes, one at sea,
one for a castle, summoned creatures, a caravan under way, and the replay of its arrival.

None of them has a defeated hero, a network game, or a campaign past its first map; the campaign of ours for that was not
played. These parts, and every version before 58, follow the game's code alone.

What a campaign keeps was tried on a `carryover.dat` that a game of version 2 wrote: six campaigns, five with their heroes, up to
73, and one that is only won. All six come back byte for byte. Its lists have version 4 and its heroes version 2, where Complete
writes 5 and 3.

    homm4-oracle list Data/carryover.dat
    homm4-oracle show Data/carryover.dat "cross_campaign_carryover.internal.<name>.h4d"
