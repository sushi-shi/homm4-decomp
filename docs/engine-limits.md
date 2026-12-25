# Limits of the engine

How much of everything Complete 3.0 can hold, and what happens first when there is more. For those who make maps or
change the program. Read in the source; the link behind a number is the file that sets it. The bytes of the files are in
[maps](formats/maps.md) and [saved games](formats/saved-games.md).

## Fixed numbers

| What | Most | Where |
| --- | --- | --- |
| Players | 6, each with a color | [player_color.h](../include/game/player_color.h) |
| Armies of one player on the map | 8; caravans that find their town lost can make [more](research/towns.md#what-becomes-of-them) | [player.h](../include/game/player.h) |
| Groups in an army or a garrison | 7 | [creature_array.h](../include/game/creature_array.h) |
| Level of a hero | 70 | [hero.cpp](../src/game/hero.cpp) |
| Primary skills of a hero | 5 of 9, with three secondary skills each | [skill.h](../include/game/skill.h) |
| Places for artifacts on a hero | 14; the backpack has no limit | [artifact_type.h](../include/game/artifact_type.h) |
| Dwellings of a town | 8, two for each level of creatures | [town.h](../include/game/town.h) |
| Luck and morale | -10 to 10 | [stat_type.h](../include/game/stat_type.h) |
| Colors of keymasters | 6 | [player.h](../include/game/player.h) |
| Colors of oracles (obelisks) | 12 | [obelisk_color.h](../include/game/obelisk_color.h) |
| Score of a scenario, of a campaign | 1,000 and 5,000 | [score_computer.h](../include/game/score_computer.h) |
| Entries in the list of high scores | 10 | [high_scores.h](../include/game/high_scores.h) |
| Screen | 800 x 600, 1024 x 768 or 1280 x 1024, with 16 bits for a pixel | [screen_resolution.h](../include/game/screen_resolution.h) |

## The lists of the game

A new entry needs a number in the program, a row in the table of `text.h4r` and its pictures. Many tables of the program
have one place for each number, so they grow with it.

| List | Entries | Where |
| --- | --- | --- |
| Creatures | 74 | [creature_type.h](../include/game/creature_type.h) |
| Artifacts | 248, of which 40 [never appear](research/dead-code.md#artifacts) | [artifact_type.h](../include/game/artifact_type.h) |
| Spells, with those of artifacts and potions | 188 | [spell.h](../include/game/spell.h) |
| Skills | 36 | [skill_type.h](../include/game/skill_type.h) |
| Classes of heroes | 48, of which 11 are for the start | [hero_class.h](../include/game/hero_class.h) |
| Buildings of towns | 43 | [town_building.h](../include/game/town_building.h) |
| Types of objects on the map | 105 | [adv_object_type.h](../include/game/adv_object_type.h) |

## The size of a map

A map is a square of tiles that stands on its corner, with one or two levels. The four sizes only sort the maps and set
the points for the score: small goes up to 76 tiles on a side, medium to 152, large to 228, and what is larger is extra
large ([map_size.h](../include/game/map_size.h)). A map has its size as 16 bits without a sign, and the reader checks no
upper limit.

Positions are whole numbers of 32 bits in memory and in saved games, not bytes as in Heroes III. So the size meets the
memory first: each tile has its lists of layers of ground and roads, its objects and what each team sees of it.

## Numbers that a saved game keeps in fewer bits

In memory nearly all numbers have 32 bits. These are cut when the game is saved, and come back wrong when it is loaded.

| Number | Bits | What comes back above the limit |
| --- | --- | --- |
| Variables of a script | 16, with a sign | 40,000 becomes -25,536 ([adventure_map.cpp](../src/game/adventure_map.cpp)) |
| Change of luck or morale by a script | 8, without a sign | -1 becomes 255 |
| Change of the creatures in a dwelling by a script | 16, without a sign | -5 becomes 65,531 |
| Change of an attribute of a hero by a script | 8, with a sign | 200 becomes -56 |
| Day | 16, without a sign | day 65,536 becomes 0 |
| Level of a hero, spell points, wounds | 16, with a sign | not reached in play |
| Prisoners in a town, spells in its guild | 8, without a sign | 256 are saved as 0, and the rest of the file is then read wrongly |
| Obelisks of a color that a player has seen | 8, without a sign | 256 become 0 |

The number of creatures in a group, the experience of a hero and the materials of a player have 32 bits in the file too.

## Where the game stops counting exactly

- **Damage.** For each blow the damage of the first 10 creatures is rolled; from the tenth on the sum is multiplied to
  the size of the group ([combat_creature.cpp](../src/game/combat_creature.cpp)). So the damage of a large group spreads
  as much as that of ten creatures. The product has 32 bits, so a group whose damage is 100 for each creature gets a
  negative number from about 2.1 million creatures on.
- **The Treasury.** It counts the gold of its owner in parts of 256 with 32 bits. From 8,388,608 gold on it brings nothing
  ([town.cpp](../src/game/town.cpp)).
- **Attack against defense.** The factor between the two is never less than 1/20 and never more than 20
  ([creature_stack.cpp](../src/game/creature_stack.cpp)).
- **Stone gaze.** 100 attackers are tried, and the result is multiplied ([attack.cpp](../src/game/attack.cpp)).
- **Chance.** The generator gives 32,768 values. A roll between limits that lie further apart never reaches the upper
  ones ([random.h](../include/game/random.h)).
- **Creatures that come back** on the map after a month: a group counts for at most 700 experience
  ([respawn_point.cpp](../src/game/respawn_point.cpp)).

## Networks

- A message is cut into pieces of 450 bytes over TCP/IP, 5,120 as the default, and is packed with zlib
  ([network_manager.cpp](../src/game/network_manager.cpp)). The port is 6515 ([main_menu.cpp](../src/game/main_menu.cpp)).
- A turn can last 1, 2, 4, 6, 8, 10, 15, 20, 25 or 30 minutes, or as long as the player likes
  ([dialog_network_setup.cpp](../src/game/dialog_network_setup.cpp)).

## Memory

- Pictures and sounds that nobody uses stay in memory up to an eighth of the memory of the computer, at least 2,000 KB
  ([cache_base.cpp](../src/game/cache_base.cpp)).
- A sound of more than 100 KB is read from the disk while it plays ([sound_cache.cpp](../src/game/sound_cache.cpp)).
