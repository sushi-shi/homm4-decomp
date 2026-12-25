# What the add-ons changed in the rules and the program

Heroes IV Complete 3.0 is the first release of March 2002 with two add-ons, The Gathering Storm and Winds of War, and with
the corrections of a year. This page says what is different in the program: what a player meets, and what somebody who
makes maps or changes the game should know. The texts and tables of the game lie in other files and were not compared.

**How we know.** Each function of the reconstructed source was searched in the program of the first release and in that
of 1.1 (July 2002). For a change named here the code of both was read, or its texts and classes are missing in the old
programs. A name such as `sanctuary_ended` is a function of our source, the address behind it, such as `0x0057BF80`, its
place in `heroes4.exe` of Complete. All of this is read from the code, not tried in the game. A difference between two
programs says that something changed, not in which patch.

**1.1 has next to nothing of it.** Two functions are as in Complete there and not in the first release: a dialog that shows
damage, and the wrapping of text in a window (`0x0055B530`, `0x008868A0`). All the rest on this page is later.

## The short version

- **Sanctuary needs a pause.** A side whose Sanctuary has ended waits three turns before it can cast the next one.
- **A hypnotized creature cannot be sacrificed.**
- **Displacement and Teleport can be resisted**, and some spells are resisted by enemies only.
- **Heroes who learn magic at the University or the Seminary** also learn the spells of the town's guild at once.
- **Passing an army unseen** gives a human player more experience on the easiest level, and less on the hard ones.
- **Computer players** have hardly another way of playing. They exchange creatures with the garrison of a town more often
  and use the artifact that makes creatures cheaper when they defend a town.
- **New:** 7 creatures, 4 abilities of creatures, 16 artifacts, 2 kinds of places on the map, 12 campaigns.
- **The network game** was written anew.
- **Old errors stayed.** Of the 64 functions that the first [list of errors](../research/bugs.md) and [cut features](../research/dead-code.md)
  named, 35 are the same in the first release.

## Rules of combat

- **Sanctuary.** In the first release a hero could cast it again as soon as it ended. Now a side has to wait: the next one
  is possible three turns after the last creature lost its protection. The game says so if one tries too early. The computer
  keeps to the rule as well. `sanctuary_cast` `0x0057BF40`, `sanctuary_ended` `0x0057BF80`,
  `t_spell_sanctuary::begin_casting` `0x0078DC40`
- **Sacrifice.** A creature that is hypnotized fights for somebody else, and it could be sacrificed. Now it cannot.
  `check_ownership` `0x005B3F80`
- **Displacement and Teleport** always worked in the first release. Now the target gets its chance to resist, as with other
  spells. `t_spell_displacement::cast_and_mirror` `0x008604E0`, `t_teleport_spell::cast_and_mirror` `0x0087E840`
- **Spells that only an enemy resists** are a new kind. One's own creatures take such a spell without a throw of the dice.
  Which spells these are stands in the tables of the game. `get_spell_chance` `0x005F2230`, `check_resistance` `0x00575DC0`,
  `0x005B59E0`
- **The last shot.** A shooter that shoots twice counted for two shots even if only one was left. Now it has as many as its
  ammunition allows. `t_combat_creature::get_attacks` `0x005F2160`
- **No room for a summoned creature.** The spell did nothing and the game was silent. Now there is a message.
  `place_summoned_creature` `0x0087BAC0`
- **A town that is too near.** To retreat or surrender one needs a town at least 10 squares away. That rule is old. But the
  first release said that there is no town at all; now the game names the reason, also for Town Gate.
  `t_combat_escape_data::find_towns` `0x007E6740`, `can_retreat` `0x0057A5B0`, `can_surrender` `0x0057B1F0`

**Unchanged** are the damage, hit points, speed and shots of a hero (`0x0072A040` to `0x0072A2F0`), the spell power
(`0x0072DB90`), and the way in which resistance and protections add up (`0x0040CAC0`).

## Heroes and towns

- **University and Seminary.** When the window closes, the heroes in the town and in the visiting army now learn the spells
  of the town's guild that their new skills allow, and the display of the Nobility bonus follows. In the first release
  nothing happened at that moment. `university` `0x008B88B0`, `seminary` `0x008B87A0`
- **Stealth.** A hero gets a quarter of the experience that a wild army is worth if he or she passes it unseen. For a human
  player this is now divided by the factor for the strength of monsters: 0.67, 1, 1.5, 2 or 3, from the easiest level to the
  hardest. The experience for a victory was divided so in the first release already.
  `t_army_mover::mark_eluded_army` `0x00546050`
- **No ship in a foreign town.** The shipyard of a town refuses a player who is not in the owner's team, and says why.
  `t_town_window::build_ship` `0x008B8F10`
- **No mage guild for a Stronghold.** When a town comes from a map or a saved game, mage guilds and libraries are struck from
  a Stronghold, built or allowed. `t_town::remove_mage_guilds` `0x0089ACB0`
- **Charm and Diplomacy of an enemy.** If a hero of another player takes creatures from an army, its owner now gets a
  message. `t_army::do_charm` `0x00521780`, `show_enemy_charm_result` `0x00711C40`, `0x00711E50`

## The computer player

- **Exchange in towns.** An army that comes to a town now takes the better creatures of the garrison and leaves weaker ones.
  Before, that happened only in a town under threat. `t_adventure_ai::visit_town` `0x00482BC0`
- **Towns under threat** get new creatures. There is an artifact that makes them cheaper, and the computer now looks whether
  a hero in the town or next to it has it. Before, it paid in full. `reinforce_threatened_town` `0x0047C870`
- **Its income** still has the error of the first release: the difficulty counts only if all humans are in the first team.
  `t_adventure_map::process_new_day` `0x004D8910`

## The adventure map

- **Creatures, 67 to 74.** Dark champion, evil sorceress, gargantuan and goblin knight are named in the program of The
  Gathering Storm already. Mega dragon, catapult and frenzied gnasher came with Winds of War, and with them the dwellings of
  all seven. `do_new_month` `0x004D8C50`, `t_creature::read_from_map` `0x0063E0F0`, `0x0045F530`
- **Abilities of creatures, 82 to 86:** to ignore magic resistance; a large area effect; breath in an arc; no penalties at
  range. `has_ability` `0x0063DA30`, `t_combat_creature::get_arc_attack`
- **Artifacts, 232 to 248,** all of them with The Gathering Storm: Aiffe's Mandolin, Angelfeather Cloak, Archmage's Hat,
  Cloak of Darkness, Flame of Chaos, Frost Hammer, Harmonic Chainmail, Ice Scales, Necklace of Balance, Necklace of Muses,
  Ring of Flares, Ring of Light, Staff of Disruption, Tiger Armor, Tiger Helm, Wayfaring Boots. `0x004D0750`
- **Places, 102 to 105:** the Coliseum, the Conservatory, and the random Conservatory for makers of maps. `0x00463630`
- **Old maps stay old.** Artifacts, potions, creatures and dwellings that the game chooses by chance now have the number of
  their add-on. On a map for the first release only the old ones appear. `get_expansion_version` `0x005510D0`,
  `get_random_potion` `0x004D9C30`, `t_random_adv_dwelling::preplacement` `0x0043F5B0`

## Campaigns

- **The program knows 19 campaigns,** the first release 7. Each add-on has its own window to choose one.
  `t_campaign_file_ref::read` `0x005AD240`
- **Heroes go on into another campaign.** What they carry is kept in a file of its own, and there are messages if it is
  missing or cannot be written (`campaign.carryin_data_not_available`, `campaign.carryout_data_save_failed`).
- **Cut scenes of the scenarios:** the two lists of them grew from 24 to 74 and from 38 to 72 entries. `0x00816B70`,
  `0x00816CD0`

## The network game

- **All of it is new:** the windows to host, join and set up a game, the search in the local network, by address and through
  GameSpy, the chat, passwords for games and players, a time limit for turns, players who can be thrown out, and saved network
  games. The classes `t_network_manager`, `t_network_setup`, `t_host_game`, `t_chat_window` and their texts are in neither old
  program. Those have a beginning only, a class `t_network_session` with English words in the code: "Waiting for a game to
  start.", "Hosting", "Fix/Localize This!". Whether one could get there was not looked at.
- **The turns of others** are sent as events and played back on each screen. `t_adventure_map::send_event` `0x004E31D0`
- **Combat between two computers** needs the same chance on both sides. So combat has a generator of random numbers of its
  own, where the first release took the one of the C library. `t_combat_creature::process_new_turn` `0x005ED400`
- **Surrender asks the opponent**, who may refuse. Then the game proposes to retreat. `ai_check_retreat` `0x005E2060`

## Windows and options

- **Grid in combat**, with an option and a key. `t_battlefield_window::show_combat_grid` `0x00588B60`
- **Shading of the squares** that a creature can reach, also an option. `show_movement_shading` `0x0057BAE0`
- **Quit from a combat**, with the choice to save first. `t_dialog_combat_options::quit_game_clicked` `0x006A9160`
- **Retire** in the menu of the adventure map: one of several human players gives up, and the computer takes over.
  `t_adventure_frame::retire` `0x004A7F80`
- **Words that stood in the program** can be translated now, for example "Split %s", "Blacksmith" and "Build all buildings",
  the entry in the menu of cheats.

## Files, for those who change the game

- **More archives.** Beside those of the first release the game opens `storm.h4r` and `x2.h4r`, one for each add-on, and
  `storm_updates.h4r`, `storm_override.h4r`, `x2_updates.h4r` and `x2_override.h4r`. Without one of the first two it says
  which is missing.
- **Maps.** The header has version 29 instead of 27. From version 28 on it names the add-on that the map needs, and without
  that add-on the map is refused. `0x0077A420`
- **Saved games.** Many records have a newer version. Complete still knows the older ones.

| Record | First release | Complete | Function |
|---|---|---|---|
| head of the file | 1 | 4 | `0x006B2400` |
| player | 9 | 12 | `0x007E2600` |
| creatures of an army | 22 | 23 | `0x00652F90`, `0x00653410` |
| caravan | 2 | 3 | `0x005B7F20` |
| events played back | 9 | 12 | `0x004D5D60` |
| combat | 2 | 6 | `0x00578F20` |
| creature in combat | 1 | 3 | `0x005F97A0` |

- **A new table** `spell_artifact_costs` has the prices of scrolls and parchments by the level of their spell.

## The tables and texts

The tables and texts of 1.1 (July 2002), of The Gathering Storm and of 2.2.2 (January 2003) were compared with those of
Complete, row by row and column by column. There were none of the first release, and the texts of 1.1 were read in a
translation.

**Almost no number was ever changed.** Prices, damage, hit points, growth and levels of creatures, buildings, artifacts and
skills, the guards of treasures and the classes of heroes are in Complete what they were in 1.1. Three spells changed, all
with The Gathering Storm:

| Spell | 1.1 | Since The Gathering Storm |
|---|---|---|
| Displacement | marked as one that can be resisted, but the program did not ask | an enemy can resist |
| Teleport | nobody can resist | an enemy can resist |
| Plague | not marked as a spell of combat | marked |

The column for spells that only an enemy resists is new. Displacement and Teleport are the only two that use it.

**Six artifacts became better with Complete.** Axe, Axe of Legends, Spear of the Centaur, Throwing Spear, Thunder Hammer and Chain
Mail always promised 8 points of attack or defense. The program gave 7.5, still so in 2.2 (October 2002), and gives 8 since
Complete. These numbers stand in the code, `0x00659450`, where no other number has changed since the first release. The tables
of numbers inside the program are the same in 2.2 and Complete.

**What came.** Nothing that a player sees went away.

| Table | With The Gathering Storm | Later |
|---|---|---|
| Creatures | 4 | 3 |
| Abilities of creatures | none | 3 |
| Artifacts | 16 | none |
| Heroes | 5 | 5 |
| Entries for things on the map | 58: Coliseum, Conservatory, obelisks, eyes and huts of the magi by colour, ships by alignment | 10, with the new dwellings and the random Conservatory |

The ten new heroes have figures of their own in combat, for which the table got two columns. One old hero, Blackdog, now appears by
chance, too.

**The rest of the data of 1.1 is unchanged.** `heroes4.h4r`, `movies.h4r` and `music.h4r`, with the pictures, films and music, are
the same files in Complete; all that is new lies in the archives of the add-ons and in `updates.h4r`. Of its 31 single maps, 30
differ in the language alone. In "Last Man Standing" the ground is a little higher or lower in one small place, too.

**Texts.** From 2.2.2 to Complete not one description was corrected: what is wrong in a text of Complete was wrong there, too.
Between 1.1 and 2.2.2 some promises changed. "Always" means that the program of the first release had the number already, so the
text was brought in line with the game:

| Text | 1.1 | 2.2.2 and Complete | The game |
|---|---|---|---|
| Despair | 2 morale less | 10 less | 10, always |
| Statesman's Medal | 5% more Diplomacy | 10% | 10%, always. The Ankh of Life has the same mistake and kept it |
| Deadwood Staff | 2 spell points in each round | 4 | 4, always |
| Vial of Acid | 25% less defense | 20%, as the spell Acid said | 20% |
| Potion of Quickness | for 1 round | 2 rounds, as the spell Quickness said | 2 rounds |
| Acid on a dead creature | destroys 100 hit points | destroys the stack | the stack |
| Resurrection of an archangel | 72 hit points for each | "a certain number" | 92 |
| Arrow of Slaying | 50% more damage to level 4 | "the Slayer ability", which is 50% | twice the damage |
| Sanctuary | ends with everything but "defend" | with everything but "defend", "wait" and "move" | as the new text |
| Sulfur Vein, for somebody who cannot pay | 10 wood | 20 wood | 10. Here the new text is the wrong one |

## The rest

Of 22,016 functions that we have exactly as in Complete, 18,708 are the same in the campaign editor or in one of the two old
games, or differ only in where a member lies or in a number. 1,816 have other code, 759 have no counterpart there, and 733
are too short to be found. This page names 49 of those with other code or none. The rest were not judged one by one.
Most that we looked at belong to the network game, to the recording of turns, or to the new windows. How the search works
stands in [the second target](../matching/second-target.md#all-functions-against-three-programs-with-gr).
