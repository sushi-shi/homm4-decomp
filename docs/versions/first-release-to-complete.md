# What the add-ons changed in the rules and the program

Heroes IV Complete 3.0 is the first release of March 2002 with two add-ons, The Gathering Storm and Winds of War, and with
the corrections of a year. This page says what is different in the program: what a player meets, and what somebody who
makes maps or changes the game should know. [The tables and texts](#the-tables-and-texts) have a section of their own.

**When it came** stands in brackets at the end of each entry:

| Mark | Meaning |
|---|---|
| (1.3) | the patch of May 2002. Its list of changes names it |
| (2.0) | the patch of August 2002, with the network game. Its list names it. The Gathering Storm has it, too |
| (2.2) | no list names it, but the program 2.2 of October 2002 has it. So it came with a patch or with The Gathering Storm |
| (Winds of War) | new in Complete, December 2002. 2.2 does not have it |

**How we know.** Each function of the reconstructed source was searched in the program of the first release, in those of
1.1 and in 2.2. For a change named here the code of the old and of the new was read, or its texts and classes are missing
in the old programs. A name such as `sanctuary_ended` is a function of our source, the address behind it, such as
`0x0057BF80`, its place in `heroes4.exe` of Complete. All of this is read from the code, not tried in the game.

**1.1 has next to nothing of it.** The two programs of this number that we have, of July 2002 and January 2003, are
localized ones and go on from the first release. Two functions are as in Complete there and not in the first release: a
dialog that shows damage, and the wrapping of text in a window (`0x0055B530`, `0x008868A0`). Not even the changes of 1.3
are in them.

## The short version

- **With the patches and The Gathering Storm** came nearly everything on this page: the network game, the pause after
  Sanctuary, the chance to resist Displacement and Teleport, spells of the guild for those who learn at the University,
  the grid in combat, and creatures, artifacts and places.
- **Winds of War** brought three creatures with abilities of their own, six campaigns, and a dozen corrections: the
  last shot, the Phoenix and the Guardian Angel, breath against Sanctuary, the Goblin Knight, six weapons and armors that
  were a little too weak.
- **Computer players** have hardly another way of playing, but in quick combat they hit wild creatures harder than before,
  up to half as much again.
- **Weak enemies no longer step back.** Up to 2.2 an army with a fifth of the worth of yours avoided it on the map.
- **Old errors stayed.** Nearly all [errors](../research/bugs.md) of Complete are in the first release already.
  [Eighteen others](#old-errors-and-new-ones) were corrected on the way, and four came with a correction.

## Rules of combat

- **Sanctuary.** In the first release a hero could cast it again as soon as it ended. Now a side has to wait: the next one
  is possible three turns after the last creature lost its protection. The game says so if one tries too early. The
  computer keeps to the rule as well. `sanctuary_cast` `0x0057BF40`, `sanctuary_ended` `0x0057BF80`,
  `t_spell_sanctuary::begin_casting` `0x0078DC40` (2.0)
- **Breath spares Sanctuary.** A dragon that strikes the one in front no longer burns a creature under Sanctuary behind
  it. `get_breath_targets` `0x0056D620` (Winds of War)
- **Sacrifice.** A creature that is hypnotized fights for somebody else, and it could be sacrificed. Now it cannot.
  `check_ownership` `0x005B3F80` (2.0)
- **Hypnotize** can be cast on a creature that is hypnotized already, and sets it free. `check_existing` `0x005B5D10`
  (2.0)
- **Martyr** ends when the one who protects changes sides, and it cannot be cast on a creature that somebody else
  controls. `t_combat_creature::set_spell` `0x005F0220`, `check_ownership` `0x005B3F80` (2.0)
- **Displacement and Teleport** always worked in the first release. Now an enemy gets the chance to resist, as with other
  spells; one's own creatures take them without a throw of the dice. `t_spell_displacement::cast_and_mirror` `0x008604E0`,
  `t_teleport_spell::cast_and_mirror` `0x0087E840`, `check_resistance` `0x00575DC0`, `0x005B59E0` (2.0)
- **The last shot.** A shooter that shoots twice counted for two shots even if only one was left. Now it has as many as
  its ammunition allows. `t_combat_creature::get_attacks` `0x005F2160` (Winds of War)
- **Phoenix.** It rises only if its spell, Rebirth, can affect it. So the illusion of a Phoenix no longer rises, as that
  spell does nothing for what is mechanical, and an illusion counts so. `can_use_rebirth` `0x005EBED0`, `animate_death`
  `0x005F53C0` (Winds of War)
- **Guardian Angel.** It no longer brings back those who are lost for good, as after Disintegrate. Before, it could do
  that for as many as it has the power for. `resolve_damage` `0x005EF290`, `kill_permanently` `0x005F3D20` (Winds of War)
- **The Goblin Knight resists magic,** 50%, as its text promises since The Gathering Storm. In the program of 2.2 it has
  nothing. `t_creature::get_magic_resistance` `0x0063E700` (Winds of War)
- **Six weapons and armors give 8 instead of 7.5.** [They stand below](#the-tables-and-texts). `0x00659450` (Winds of War)
- **No room for a summoned creature.** The spell did nothing and the game was silent. Now there is a message.
  `place_summoned_creature` `0x0087BAC0` (2.2)
- **A town that is too near.** To retreat or surrender one needs a town at least 10 squares away. That rule is old. But
  the first release said that there is no town at all; now the game names the reason (1.3), also for Town Gate (2.0).
  `t_combat_escape_data::find_towns` `0x007E6740`, `can_retreat` `0x0057A5B0`, `can_surrender` `0x0057B1F0`
- **Quick combat against wild creatures.** The army of a computer player now does 1, 1.3, 1.37, 1.44 or 1.5 times its
  damage, from the easiest level to the hardest. The first release knew no such help. It is used only if the computer
  fights creatures of nobody. `run_combat` `0x0080A080` (2.2)

**Unchanged** are the damage, hit points, speed and shots of a hero (`0x0072A040` to `0x0072A2F0`), the spell power
(`0x0072DB90`), and the way in which resistance and protections add up (`0x0040CAC0`).

## Heroes and towns

- **University and Seminary.** When the window closes, the heroes in the town and in the visiting army now learn the
  spells of the town's guild that their new skills allow, and the display of the Nobility bonus follows. In the first
  release nothing happened at that moment. `university` `0x008B88B0`, `seminary` `0x008B87A0` (2.0)
- **Stealth.** A hero gets a quarter of the experience that a wild army is worth if he or she passes it unseen. For a
  human player this is now divided by the factor for the strength of monsters: 0.67, 1, 1.5, 2 or 3, from the easiest
  level to the hardest. The experience for a victory was divided so in the first release already.
  `t_army_mover::mark_eluded_army` `0x00546050` (2.0)
- **No ship in a foreign town.** The shipyard of a town refuses a player who is not in the owner's team, and says why.
  `t_town_window::build_ship` `0x008B8F10` (2.2)
- **No mage guild for a Stronghold.** When a town comes from a map or a saved game, mage guilds and libraries are struck
  from a Stronghold, built or allowed. `t_town::remove_mage_guilds` `0x0089ACB0` (1.3)
- **Charm and Diplomacy of an enemy.** If a hero of another player takes creatures from an army, its owner now gets a
  message. `t_army::do_charm` `0x00521780`, `show_enemy_charm_result` `0x00711C40`, `0x00711E50` (2.0)
- **The window with all creatures of a town** tells their price and how many come in a week. In the first release it told
  neither. `t_castle_window::update_creature_stats` `0x005C5C00` (2.2)
- **The dead cast no spells on the map.** The game asks for it at the moment of casting; before, it did not.
  `cast_adventure_spell` `0x00508FD0` (Winds of War)

## The computer player

- **Exchange in towns.** An army that comes to a town now takes the better creatures of the garrison and leaves weaker
  ones. Before, that happened only in a town under threat. `t_adventure_ai::visit_town` `0x00482BC0` (2.2)
- **Towns under threat** get new creatures. There is an artifact that makes them cheaper, and the computer now looks
  whether a hero in the town or next to it has it. Before, it paid in full. `reinforce_threatened_town` `0x0047C870` (2.0)
- **What a fight will cost** it reckons with the numbers of quick combat above. In the first release it took 0.85 of its
  own damage and 1.15 of the other's for every fight. `set_combat_effectiveness` `0x00479000` (2.2)
- **A shot that hits an area**, such as that of the gargantuan. The computer now counts the harm to its own creatures twice, so it
  shoots into a melee when the enemy loses more than that. In the first release that harm was multiplied by itself: one friend in
  the area, and the shot was as good as ruled out. `t_combat_ai_ranged_area_action::weigh_action` `0x005E7050` (2.2)
- **A grave on the way.** It takes the creatures out of it. Before, the two were mixed as two armies are, so that some of
  its own could stay in the grave. `t_army::touch_armies` `0x00522560` (Winds of War)
- **Its income** still has the error of the first release: the difficulty counts only if all humans are in the first team.
  `t_adventure_map::process_new_day` `0x004D8910`

## The adventure map

- **Weak enemies no longer step back.** An army that comes into the reach of an enemy, mostly a wild army, is attacked. Up
  to 2.2 the enemy went one square aside instead, if its worth was no more than a fifth of the other's, it stood more than
  one square away, and the square was free. Complete has only an unused rest of this. `check_enemy_attack` `0x004F81E0`,
  `0x004F8740` (Winds of War)
- **Creatures, 67 to 74.** Dark Champion, Evil Sorceress, Gargantuan and Goblin Knight came with The Gathering Storm,
  Megadragon, Catapult and Frenzied Gnasher with Winds of War, and with it the dwellings of all seven. `do_new_month`
  `0x004D8C50`, `t_creature::read_from_map` `0x0063E0F0`, `0x0045F530`
- **Abilities of creatures, 82 to 86.** To ignore magic resistance came with The Gathering Storm; Greek Fire, breath in an
  arc and no penalties at range with Winds of War. Greek Fire spares those at the edge who resist fire, and hurts them
  half as much in the middle. `has_ability` `0x0063DA30`, `get_area_targets` `0x005769B0`, `adjust_attack_damage`
  `0x005EE380`
- **Artifacts, 232 to 248,** all of them with The Gathering Storm: Aiffe's Mandolin, Angelfeather Cloak, Archmage's Hat,
  Cloak of Darkness, Flame of Chaos, Frost Hammer, Harmonic Chainmail, Ice Scales, Necklace of Balance, Necklace of Muses,
  Ring of Flares, Ring of Light, Staff of Disruption, Tiger Armor, Tiger Helm, Wayfaring Boots. `0x004D0750`
- **Places, 102 to 105:** the Coliseum and the Conservatory with The Gathering Storm. With Winds of War came the random
  Conservatory for makers of maps, and the spells that a map requires of a Conservatory or allows to it. `0x00463630`,
  `0x00437560`
- **The treasure of the Oracles** lies where an army can go. In the first release it could come to lie in a cell that two
  or more things cover, where nobody can dig. `t_adv_obelisk::place_artifact` `0x00449C60` (2.2)
- **Old maps stay old.** Artifacts, potions, creatures and dwellings that the game chooses by chance now have the number
  of their add-on. On a map for the first release only the old ones appear. `get_expansion_version` `0x005510D0`,
  `get_random_potion` `0x004D9C30`, `t_random_adv_dwelling::preplacement` `0x0043F5B0` (2.2, the dwellings with Winds of
  War)

## Campaigns

- **The program knows 19 campaigns,** the first release 7, 2.2 has 13. Each add-on has its own window to choose one, and
  since Winds of War its own opening film to see again. `t_campaign_file_ref::read` `0x005AD240`, `0x00773620`
- **Heroes go on into another campaign.** What they carry is kept in a file of its own, and there are messages if it is
  missing or cannot be written (`campaign.carryin_data_not_available`, `campaign.carryout_data_save_failed`). (2.2)
- **"Change owner" in a script of an army** takes the army from whoever has it. In the first release and in 1.1 it did
  nothing to an army that had an owner. `t_script_change_owner::execute` `0x00823D50` (2.2)
- **A choice of the color** in front of a scenario, for campaigns that offer it. `0x005ADC90` (Winds of War)
- **Whether guards may move** is chosen in front of the first scenario of a campaign, and no longer in front of the
  others. (1.3)
- **Cut scenes of the scenarios:** the two lists of them grew from 24 to 52 and 74, and from 38 to 50 and 72 entries.
  `0x00816B70`, `0x00816CD0`
- **Rewards of an event** are shown as pictures in its message. `t_script_display_text` `0x00826A70` (Winds of War)

## The network game

- **All of it is new:** the windows to host, join and set up a game, the search in the local network, by address and
  through GameSpy, the chat, passwords for games and players, a time limit for turns, players who can be thrown out, and
  saved network games. The classes `t_network_manager`, `t_network_setup`, `t_host_game`, `t_chat_window` and their texts
  are in neither old program. Those have a beginning only, a class `t_network_session` with English words in the code:
  "Waiting for a game to start.", "Hosting", "Fix/Localize This!". Whether one could get there was not looked at. (2.0)
- **The turns of others** are sent as events and played back on each screen. `t_adventure_map::send_event` `0x004E31D0`
  (2.0)
- **Combat between two computers** needs the same chance on both sides. So combat has a generator of random numbers of its
  own, where the first release took the one of the C library. `t_combat_creature::process_new_turn` `0x005ED400` (2.0)
- **Surrender asks the opponent**, who may refuse. Then the game proposes to retreat. `ai_check_retreat` `0x005E2060`
  (2.0)

## Windows and options

- **Grid in combat**, with an option and a key. `t_battlefield_window::show_combat_grid` `0x00588B60` (1.3)
- **Shading of the squares** that a creature can reach, also an option. `show_movement_shading` `0x0057BAE0` (1.3)
- **Quicksand** shows on the ground where it will lie while one chooses the place. `0x007F27F0` (Winds of War)
- **Quit from a combat**, with the choice to save first. `t_dialog_combat_options::quit_game_clicked` `0x006A9160` (2.2)
- **Retire** in the menu of the adventure map: one of several human players gives up, and the computer takes over.
  `t_adventure_frame::retire` `0x004A7F80` (2.0)
- **A name in the table of best results** can be typed. In the first release the text stood there and nothing could be
  done with it. `0x006B9B00` (1.3)
- **Another resolution** leaves the map where it was: the middle of the picture stays. `0x004B5630` (Winds of War)
- **Words that stood in the program** can be translated now, for example "Split %s", "Blacksmith" and "Build all
  buildings", the entry in the menu of cheats. (2.2)

The lists of 1.3 and 2.0 name many small corrections more: hotkeys, texts that stood in the wrong place, sounds and
pictures. They are not repeated here, and not all of them were searched in the code.

## Old errors and new ones

The [list of errors](../research/bugs.md) is that of Complete. Each of its functions was compared with the first release,
and nearly all of the errors are there, too: no patch found them. This section has the others.

**Corrected on the way.** Whoever plays an old version still meets these:

| Error of the first release | Corrected |
|---|---|
| the town of Might offers to learn spells | 1.3 |
| nobody can type a name into the table of best results | 1.3 |
| Displacement and Teleport cannot be resisted | 2.0 |
| a hypnotized creature can be sacrificed | 2.0 |
| after Town Gate from a ship the army stands in the town as a ship on land | 2.0 |
| the spells of the guild do not come when one learns the skill at the University | 2.0 |
| a summoned creature that finds no room fails without a word | 2.2 |
| the treasure of the Oracles can lie where nobody can dig | 2.2 |
| once Enter has moved an army, each later release of the key on the map moves the army again, also when Enter only closed a window. `0x004BE660` | 2.2 |
| a double shot with one shot left | Winds of War |
| the illusion of a Phoenix rises | Winds of War |
| a Guardian Angel brings back those whom Disintegrate has destroyed | Winds of War |
| dragons burn through Sanctuary | Winds of War |
| six weapons and armors give 7.5 where the text says 8 | Winds of War |
| the Goblin Knight resists no magic (an error of The Gathering Storm) | Winds of War |
| nothing keeps a dead hero from casting on the map | Winds of War |
| artifacts that an army leaves behind can be laid beyond the edge of the map. `0x00433750` | Winds of War |
| if a town was chosen last, the button for moving and Enter send the army off, and the town stays chosen. `0x004A9D10`, `0x004BE660` | Winds of War |
| the quest log is that of the player whose turn it is, not of the one who looks. `0x007EB8F0` | Winds of War |

**Brought by a correction.** Here the older program shows the right way, and that is the best proof that nobody meant it
so:

- **The arrow down ends the game in a town that has no army beside it.** The first release asks whether there is an army,
  and does nothing. For the network game a question was put in front, whether that army may be moved now, and it is asked
  of an army that does not exist. `0x008B0F80` (2.2)
- **Computer players think that the guards of a bank are much stronger than they are.** When quick combat got its new
  numbers, the estimate got them for dwellings, garrisons and mines. The banks were forgotten and keep the 0.85 and 1.15
  of the first release. `0x0064B7E0` (2.2)
- **Town Gate from a ship leaves no ship behind.** The army no longer stands in the town as a ship, but the ship is not
  put back into the water. `0x005085E0` (2.0)
- **The window with all creatures of a town cuts off the growth** that it tells since then, where the town itself rounds
  it. `0x005C5C00` (2.2)

**Brought by something new.** The errors of the network game came with 2.0; the saved game that is lost in a Coliseum and
heroes who replace those of an earlier victory with The Gathering Storm; the Catapult at half its strength in quick
combat, the Sandwalker Sandals that get lost, and the artifacts of those who stay behind in campaigns with a choice of the
color with Winds of War.

## Files, for those who change the game

- **More archives.** Beside those of the first release the game opens `storm.h4r` and `x2.h4r`, one for each add-on, and
  `storm_updates.h4r`, `storm_override.h4r`, `x2_updates.h4r` and `x2_override.h4r`. Without one of the first two it says
  which is missing. Those of Winds of War begin with `x2`.
- **Maps.** The header has version 29 instead of 27, in 2.2 already. From version 28 on it names the add-on that the map
  needs, and without that add-on the map is refused. `0x0077A420`
- **Saved games.** Many records have a newer version. Complete still knows the older ones. All in this table are the same
  in 2.2 and Complete; only the number of the whole file went from 57 to 58 with Winds of War (`0x006B2890`).

| Record | First release | 2.2 and Complete | Function |
|---|---|---|---|
| head of the file | 1 | 4 | `0x006B2400` |
| player | 9 | 12 | `0x007E2600` |
| creatures of an army | 22 | 23 | `0x00652F90`, `0x00653410` |
| caravan | 2 | 3 | `0x005B7F20` |
| events played back | 9 | 12 | `0x004D5D60` |
| combat | 2 | 6 | `0x00578F20` |
| creature in combat | 1 | 3 | `0x005F97A0` |

- **Campaigns.** With Winds of War the header of a campaign went from version 2 to 3, a hero who goes on from 2 to 3, and
  the file that keeps these heroes from 4 to 5. `0x005A9C30`, `0x005BB570`, `0x005BCF60`
- **A new table** `spell_artifact_costs` has the prices of scrolls and parchments by the level of their spell. (2.2)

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

**The Brimstone Breastplate** gave the spell Fire Shield in 1.0 and 1.1, as the armors against the four kinds of magic give their
wards. Since The Gathering Storm its wearer has the ability of that name instead. The armor of 200 points stayed. `0x00659450` (2.2)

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

**From 2.2 to Complete** little changed. Of 24,672 functions 23,661 are the same in both, or differ only in where a member
lies. 717 have other code, and 294 have no counterpart. All of these were read, or their calls and numbers compared, and
what a player can notice stands on this page. The others grew because there are more creatures, places and campaigns.

**From the first release to 2.2** the way is longer. Of 22,016 functions that we have exactly as in Complete, 18,708 are
the same in the campaign editor or in one of the two old games, or differ only in where a member lies or in a number.
1,816 have other code, 759 have no counterpart there, and 733 are too short to be found. Of these the calls and the
numbers were compared by a tool, and those read that looked like a rule. Most belong to the network game, to the recording
of turns, or to the new windows. So a rule that changed without another call or number can still be missing here. How the
search works stands in [the second target](../matching/second-target.md#all-functions-against-three-programs-with-gr).
