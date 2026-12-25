# What changed since the first release

[Source guide](README.md) | [Errors in the original game](bugs.md) | [File formats](formats/README.md)

Heroes IV Complete 3.0 is the first release of March 2002 with two add-ons, The Gathering Storm and Winds of War, and with
the corrections of a year. This page says what is different in the program: what a player meets, and what somebody who
makes maps or changes the game should know. The texts and tables of the game lie in other files and were not compared.

The code of the programs was compared, not the running games. A name such as `sanctuary_ended` is a function of this source.
Nearly all of it is later than version 1.1 of July 2002.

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
- **Old errors stayed.** Of the 64 functions that the first [list of errors](bugs.md) and [cut features](cut-features.md)
  named, 35 are the same in the first release.

## Rules of combat

- **Sanctuary.** In the first release a hero could cast it again as soon as it ended. Now a side has to wait: the next one
  is possible three turns after the last creature lost its protection. The game says so if one tries too early. The computer
  keeps to the rule as well. `sanctuary_cast`, `sanctuary_ended`,
  `t_spell_sanctuary::begin_casting`
- **Sacrifice.** A creature that is hypnotized fights for somebody else, and it could be sacrificed. Now it cannot.
  `check_ownership`
- **Displacement and Teleport** always worked in the first release. Now the target gets its chance to resist, as with other
  spells. `t_spell_displacement::cast_and_mirror`, `t_teleport_spell::cast_and_mirror`
- **Spells that only an enemy resists** are a new kind. One's own creatures take such a spell without a throw of the dice.
  Which spells these are stands in the tables of the game. `get_spell_chance`, `check_resistance`
- **The last shot.** A shooter that shoots twice counted for two shots even if only one was left. Now it has as many as its
  ammunition allows. `t_combat_creature::get_attacks`
- **No room for a summoned creature.** The spell did nothing and the game was silent. Now there is a message.
  `place_summoned_creature`
- **A town that is too near.** To retreat or surrender one needs a town at least 10 squares away. That rule is old. But the
  first release said that there is no town at all; now the game names the reason, also for Town Gate.
  `t_combat_escape_data::find_towns`, `can_retreat`, `can_surrender`

**Unchanged** are the damage, hit points, speed and shots of a hero, the spell power, and the way in which resistance and protections add up.

## Heroes and towns

- **University and Seminary.** When the window closes, the heroes in the town and in the visiting army now learn the spells
  of the town's guild that their new skills allow, and the display of the Nobility bonus follows. In the first release
  nothing happened at that moment. `university`, `seminary`
- **Stealth.** A hero gets a quarter of the experience that a wild army is worth if he or she passes it unseen. For a human
  player this is now divided by the factor for the strength of monsters: 0.67, 1, 1.5, 2 or 3, from the easiest level to the
  hardest. The experience for a victory was divided so in the first release already.
  `t_army_mover::mark_eluded_army`
- **No ship in a foreign town.** The shipyard of a town refuses a player who is not in the owner's team, and says why.
  `t_town_window::build_ship`
- **No mage guild for a Stronghold.** When a town comes from a map or a saved game, mage guilds and libraries are struck from
  a Stronghold, built or allowed. `t_town::remove_mage_guilds`
- **Charm and Diplomacy of an enemy.** If a hero of another player takes creatures from an army, its owner now gets a
  message. `t_army::do_charm`, `show_enemy_charm_result`

## The computer player

- **Exchange in towns.** An army that comes to a town now takes the better creatures of the garrison and leaves weaker ones.
  Before, that happened only in a town under threat. `t_adventure_ai::visit_town`
- **Towns under threat** get new creatures. There is an artifact that makes them cheaper, and the computer now looks whether
  a hero in the town or next to it has it. Before, it paid in full. `reinforce_threatened_town`
- **Its income** still has the error of the first release: the difficulty counts only if all humans are in the first team.
  `t_adventure_map::process_new_day`

## The adventure map

- **Creatures, 67 to 74.** Dark champion, evil sorceress, gargantuan and goblin knight are named in the program of The
  Gathering Storm already. Mega dragon, catapult and frenzied gnasher came with Winds of War, and with them the dwellings of
  all seven. `do_new_month`, `t_creature::read_from_map`
- **Abilities of creatures, 82 to 86:** to ignore magic resistance; a large area effect; breath in an arc; no penalties at
  range. `has_ability`, `t_combat_creature::get_arc_attack`
- **Artifacts, 232 to 248,** all of them with The Gathering Storm: Aiffe's Mandolin, Angelfeather Cloak, Archmage's Hat,
  Cloak of Darkness, Flame of Chaos, Frost Hammer, Harmonic Chainmail, Ice Scales, Necklace of Balance, Necklace of Muses,
  Ring of Flares, Ring of Light, Staff of Disruption, Tiger Armor, Tiger Helm, Wayfaring Boots.
- **Places, 102 to 105:** the Coliseum, the Conservatory, and the random Conservatory for makers of maps.
- **Old maps stay old.** Artifacts, potions, creatures and dwellings that the game chooses by chance now have the number of
  their add-on. On a map for the first release only the old ones appear. `get_expansion_version`,
  `get_random_potion`, `t_random_adv_dwelling::preplacement`

## Campaigns

- **The program knows 19 campaigns,** the first release 7. Each add-on has its own window to choose one.
  `t_campaign_file_ref::read`
- **Heroes go on into another campaign.** What they carry is kept in a file of its own, and there are messages if it is
  missing or cannot be written (`campaign.carryin_data_not_available`, `campaign.carryout_data_save_failed`).
- **Cut scenes of the scenarios:** the two lists of them grew from 24 to 74 and from 38 to 72 entries.

## The network game

- **All of it is new:** the windows to host, join and set up a game, the search in the local network, by address and through
  GameSpy, the chat, passwords for games and players, a time limit for turns, players who can be thrown out, and saved network
  games. The classes `t_network_manager`, `t_network_setup`, `t_host_game`, `t_chat_window` and their texts are in neither old
  program. Those have a beginning only, a class `t_network_session` with English words in the code: "Waiting for a game to
  start.", "Hosting", "Fix/Localize This!". Whether one could get there was not looked at.
- **The turns of others** are sent as events and played back on each screen. `t_adventure_map::send_event`
- **Combat between two computers** needs the same chance on both sides. So combat has a generator of random numbers of its
  own, where the first release took the one of the C library. `t_combat_creature::process_new_turn`
- **Surrender asks the opponent**, who may refuse. Then the game proposes to retreat. `ai_check_retreat`

## Windows and options

- **Grid in combat**, with an option and a key. `t_battlefield_window::show_combat_grid`
- **Shading of the squares** that a creature can reach, also an option. `show_movement_shading`
- **Quit from a combat**, with the choice to save first. `t_dialog_combat_options::quit_game_clicked`
- **Retire** in the menu of the adventure map: one of several human players gives up, and the computer takes over.
  `t_adventure_frame::retire`
- **Words that stood in the program** can be translated now, for example "Split %s", "Blacksmith" and "Build all buildings",
  the entry in the menu of cheats.

## Files, for those who change the game

- **More archives.** Beside those of the first release the game opens `storm.h4r` and `x2.h4r`, one for each add-on, and
  `storm_updates.h4r`, `storm_override.h4r`, `x2_updates.h4r` and `x2_override.h4r`. Without one of the first two it says
  which is missing.
- **Maps.** The header has version 29 instead of 27. From version 28 on it names the add-on that the map needs, and without
  that add-on the map is refused.
- **Saved games.** Many records have a newer version. Complete still knows the older ones.

| Record | First release | Complete |
| --- | --- | --- |
| head of the file | 1 | 4 |
| player | 9 | 12 |
| creatures of an army | 22 | 23 |
| caravan | 2 | 3 |
| events played back | 9 | 12 |
| combat | 2 | 6 |
| creature in combat | 1 | 3 |

- **A new table** `spell_artifact_costs` has the prices of scrolls and parchments by the level of their spell.
