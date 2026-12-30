# From one scenario to the next

[File formats](README.md) | [Maps and campaigns](maps.md) | [Saved games](saved-games.md) | [Archives](archives.md)

What a campaign takes along when a map is won, what it leaves behind, and where the game does otherwise than the player or the
maker of the campaign would think. Read in the source; the numbers about the delivered campaigns are counted by a program over
their files. How the files look is in [Maps and campaigns](maps.md).

## The way

1. The map is won. `t_adventure_frame::do_end_game_dialogs` 0x004C5850 works out the score of the map and hands it to the map.
2. `read_next_scenario` 0x00771070 shows the scene after the map, if it has a text, and then the window of the next map.
3. `t_adventure_map::store_carry_out_data` 0x004E5470 collects the heroes and artifacts into a **pool**, `t_carryover_data`. The
   pool still has everybody who came into this map and had no place on it.
4. `t_adventure_map::read_from_map` 0x004D12D0 reads the next map with a copy of the pool. Each place for a hero,
   `t_carryover_hero` 0x005BEF90, takes one out.
5. `distribute_artifacts` 0x004CB680 gives the artifacts left in the pool to one hero.
6. After the last map the pool goes into `data/carryover.dat`, 0x005AA960, for campaigns that build on this one.

A saved game holds both pools whole, that of the map and that for the next one. "Restart" gives the map its own pool again.

```text
 pool of the first map: empty, or from data/carryover.dat
   |        |
   |        +--- places of the map take heroes out --> heroes on the map
   |                                                       |
   | who gets no place                                     | the map is won: who goes along, with artifacts
   v                                                       v
 pool of the next map <------------------------------------+
   |        |
   |        +--- places of the map take heroes out --> ...
   v
  ...
 pool after the last map ---> data/carryover.dat ---> pool of a campaign that builds on this one
```

## What goes along

| What | Goes along | Written | Read | Cut |
|---|---|---|---|---|
| heroes in armies, towns, garrisons, mines and caravans | yes, in health | `t_player::build_creature_stack_set` 0x007E0D50 | 0x005BEF90 | the next map has to have a place for them |
| heroes who have fallen | yes, alive | the same: they lie in a grave of the player or stay in an army | the same | |
| heroes in the prison of an enemy | yes, free | 0x004CB4E0 asks all towns for them | the same | |
| heroes in a **Sanctuary** | **no** | nobody looks there | | with all that they carry |
| heroes who were dismissed | no | | | |
| experience | yes, whole | `t_hero::store` 0x007338C0 | `t_hero` 0x00728DB0 | by the highest level of the next map, see below |
| level | worked out from the experience | | 0x00728DB0 | not cut on arrival |
| skills, class, name, portrait, biography | yes | 0x007338C0 | 0x00728DB0 | |
| spells the hero knows | yes | 0x007338C0 | 0x00728DB0 | |
| spells of a book or scroll in hand | only after the next change of artifacts | | | `t_hero` 0x00728DB0 does not work them out |
| lasting gains in attack, defence, speed and so on | yes | 0x007338C0 | 0x00728DB0 | what was for a time is taken off |
| spell points, movement | no: both are full | | 0x005BEF90 | |
| wounds, and what the hero has visited or bought | no | | | |
| the events of a hero | no: the place on the next map has its own | | 0x005BEF90 | |
| artifacts worn and in the backpack | only those that this map lets out and the next lets in | `strip_extra_artifacts` 0x004CB0D0 | `strip_invalid_artifacts` 0x005BE8B0 | twice |
| artifacts in the backpack of creatures | the same, of the first human player only | 0x004E5470 | 0x004CB680 | twice |
| potions | they are artifacts; the lists of the maps decide | | | |
| creatures | never | | | |
| gold and materials | never: each map begins with the sum for its difficulty | | `t_player::initialize` 0x007E1030 | |
| keys, obelisks, quests | never | | | |
| variables of the scripts | never; they belong to the map | | | |
| score and days of each map | yes | `store_map_score` 0x004E6020 | `t_dialog_campaign_score::gather_data` 0x0067E3C0 | after loading a game the map gives fewer points |
| the mark of a cheater | no | | | also gone after loading a game |
| difficulty | yes, chosen before the first map | | 0x00771070 | cannot be changed on the way |
| whether guards may move | yes, as chosen for the first map | | 0x00771070 | |
| time limit for a turn | campaigns have none | | 0x00771070 | |
| who is human, and the names | only if the campaign lets one choose the color | | 0x00771070 | |

The score of a campaign is the average of its maps, times 5.

The order of a backpack is turned round on each map. A hero of a computer player gives up all artifacts on arrival, and those
that the map lets in go to the player.

## Who takes which place

- **A place with a name** takes the hero of that name, large and small letters alike: first from the heroes of the human player,
  then from those of the colors. It must be a hero to whom a map gave the name; one from a tavern does not count. These places are filled
  first (0x005BF3C0).
- **A place without a name** takes the best hero that is left, of the human player or, for a computer player, of the color. The best
  is the one with the largest sum of skills, where Basic counts 1 and Grandmaster 5; the level does not count.
- **When nobody is left, the place stays empty**, without a word. The game does not check that a hero whom the next map needs is
  there.
- **Who gets no place** stays in the pool, for a later map or a later campaign. The artifacts that the map lets in are taken from him or
  her, though, and go to the best hero of the first human player, or to the best creature if there is no hero.
- Each hero stands alone in an army of his or her own, on water in a boat.

## What the maker can set, and whether the game keeps to it

| Option | What the game does |
|---|---|
| takes over heroes from other campaigns | cannot be started until all of them are won. It knows them **by their name only** |
| others can take over its heroes | if not, `carryover.dat` only notes that it was won |
| the artifacts that go out, and those that come in | kept, for each map. What does not come in waits in the pool |
| the same for a hero of a computer player | not kept: nothing comes in with such a hero |
| highest level of the heroes of a player | stops the climb, but does not cut a hero who arrives. See below |
| the text about what can be taken over | only shown. Nothing compares it with the lists |
| color of a place | for the human player it only says who gets the hero, not whose hero it was. For a computer player it says both |
| patrol and events of a place | kept |
| the player chooses the color | heroes and artifacts stay with their colors. The artifacts of those who get no place are lost, 0x005BC780 |
| a hero must not be lost | nothing for it. It takes an event "Defeated" at the hero or at the place |

**The highest level.** A hero who arrives above it keeps level and skills. But with the next experience for the army the game
takes away all that is above the limit, and gives it to the other heroes of the army (`t_creature_array::add_experience` 0x00641310;
`t_hero::check_level` 0x0072BCA0 cuts it elsewhere). The map after that works the level out from the experience. So the hero arrives
there lower, still with all skills, and learns further ones on the way up. It takes a campaign whose limit falls.

**A win by an event "Defeated" of a hero** ends the map before the booty is shared out (`run_result_scripts` 0x00809C20 runs before
`post_process_apply_combat_surrender` 0x007FD530). What the beaten hero carried does not go along. An event of the army, or a continuous one
that asks for the artifact, comes after it.

## What a player loses without a word

- **Whoever is in a Sanctuary when the map is won stays there**, with everything. No event "Defeated" runs, and the hero is missing on all
  maps after it.
- **"Cancel" or Escape in the window of the next map** leads to the main menu, and the victory is gone. Nothing has been saved. Only
  an older saved game brings it back, and the map has to be won again.
- **Artifacts that the lists do not name.** They stay behind at the end of the map, and only the text of the campaign can say so.
- **Artifacts from the pool, if the first human player has neither a hero nor a creature** when the map begins (0x004CB680).
  Those that the map does not let in wait on.
- **The heroes of an earlier victory, when a campaign is won again.** The new ones take their place in `carryover.dat`. A campaign of
  the same name does it, too.
- **Points**, if the map was won from a saved game: it forgets the battles and quests before it.

A hero from a tavern who goes along can stand in the tavern of the next map once more: `t_default_hero_list` counts those whom the map
places or hires, and nobody counts those who arrive.

## `data/carryover.dat`

An [archive](archives.md) with one entry for each campaign with several maps that was won, `cross_campaign_carryover.internal.<name of the
campaign>.h4d`. An entry, `t_cross_campaign_carryover::read` 0x006586D0:

| Type | Meaning |
|---|---|
| `uint16` | version, 0 or 1 |
| `bool` | from 1, else true: whether heroes and artifacts follow; if not, the campaign was only won |
| pool | in blocks, see below, without the scores |

```text
 the archive     cross_campaign_carryover.internal.Masters of Magic.h4d        8,816 bytes, unpacked 29,171
                 cross_campaign_carryover.internal.The Gathering Storm.h4d        23 bytes, unpacked      3

 an entry        version(2)   something follows(1)   [ blocks(4)   size of a block(4)   blocks x ( length(4)  bytes ) ]

 Masters ...     01 00   01   08 00 00 00   00 10 00 00   00 10 00 00  4,096 bytes   00 10 00 00  4,096 bytes ...
 The Gath...     01 00   00
```

The first one has 3 + 8 + 8 x 4 + 29,128 bytes: seven blocks of 4,096 and one of 456. Put together, the blocks are the pool. Reader
and writer are in [cross_campaign_carryover.cpp](../../src/game/cross_campaign_carryover.cpp) and
[carryover_data.cpp](../../src/game/carryover_data.cpp).

The pool, `t_carryover_data`, stands in saved games, too. Version 5:

| Type | Meaning |
|---|---|
| `uint16` | version |
| `uint16` n, n x artifact | the artifacts, each with an `uint8` for the color |
| 6 x (`uint16` n, n x hero) | the heroes of the colors |
| `uint16` n, n x hero | the heroes of the human player |
| `uint16` n, n x 2 `int32` | from 3: score and, from 4, days of the maps |

```text
 version(2)
 n(2)    n x ( from 5: 0(2)  color(1)   artifact )
 n(2)    n x hero       red          \
 n(2)    n x hero       blue          |
  ...                                 +---   six lists, by the color of who had them
 n(2)    n x hero       teal         /
 n(2)    n x hero       the human player, whatever the color
 n(2)    n x ( score(4)   from 4: days(4) )
```

Each list of heroes is a heap: the first one is the strongest. Artifacts look as in [a saved game](saved-games.md#artifacts); an
empty place has 4 bytes, `11 27 FF FF`.

A hero, version 3, `t_hero_carryover_data::write`:

| Type | Meaning |
|---|---|
| `uint16`, `int8` | version, alignment |
| 14 x artifact | what is worn |
| `uint16` n, n x artifact | backpack |
| text, `int16` | biography and its number |
| `uint32` | experience |
| `uint8`, `int8` | class; 1 for a man |
| text, `int8` | name, and whether a map gave it |
| `uint16`, `bool` | portrait; whether shown as one who casts spells |
| 36 x `int8` | skills, -1 for none |
| spell set | the spells the hero knows |
| n x `int32` | the gains, one for each of 16 values |
| `uint8` | color |

The pool above was written by the game of The Gathering Storm, in the version 4 and with heroes in the version 2, which have no color at
their end. It begins with no artifacts and 16 heroes for red. The first of them takes 247 bytes:

```text
   0   04 00   00 00   10 00
   6   02 00   02                       version 2, death
   9   14 x 11 27 FF FF                 nothing worn
  65   00 00                            empty backpack
  67   26 00 "Self-proclaimed Master of Death Magic."   A9 00      biography, number 169
 109   19 B6 0A 00                      experience 701,977
 113   19   01                          dark lord, a man
 115   07 00 "Cadonis"   01             the name comes from a map
 125   32 00   01                       portrait 50, shown as one who casts spells
 128   FF 04 04 04 FF FF 04 ...         36 skills: -1 for none, 4 for grandmaster
 164   02 and 24 bytes                  spells
 189   16 x 4 bytes                     gains: luck, morale, attack ...
 253   the next hero
```

If the file cannot be written, the game asks whether to try again.

## The delivered campaigns

18 campaigns have several maps, 70 in all; the six of the first release count once, in their last form.

- **The heroes.** 101 places, two of them for a computer player: Pete Girly in "Bay of Maids" and Reed in "The Price of Peace". 91 have a
  name, and each of these heroes is on an earlier map or in a campaign that has to be won before. 10 have none: 8 in "The True
  Blade", 2 in "Glory of Days Past". The human player is always the first color that can be human.
- **Who can be missing.** Almost nobody by a defeat: the fallen and the captured go along. In the campaigns of the two add-ons
  no event ends the map when such a hero falls, and none is needed. Only dismissed heroes and those in a Sanctuary are gone.
- **Sanctuaries.** 34 maps have at least one, and a map or campaign that takes heroes comes after them. In six the victory asks for the
  heroes in an army: "Into the Jungles", "First Contact", "The Hidden Hand", "The Unexpected Prize", "The Uncivil War" and "Storm on
  the Horizon"; in "The Trials" quests on the way ask for Lysander. In the other 27 nothing in the victory asks where the heroes
  are. The hardest case is "Life and Death" of the Death campaign, with two of
  them: it is won with the defeat of Malvich, whoever does it, and "The Unholy Breath" after it gives the player Gauldoth and nothing
  else, neither town nor army.
- **Heroes who are not needed for the victory, but later.** Proetho in "The Drawing of the Blade", Cyrca in "The Strait of the Lost" and
  Reed in "An Unusual Betrayal" have to be freed or won over. The scripts of the victory do not ask for them. Whether the way to the
  victory is open without them was not looked at.
- **Levels.** 57 of the 70 maps have a highest level. It never falls from one map to the next.
- **Artifacts.** 37 different ones go out of some map, and no potion, parchment or scroll is among them. Whatever goes out comes in on the
  next map, except the Sandwalker Sandals: "Rusted Desert" lets them out, and "Frostrift River Pass" does not let them in.
- **The text about what goes along** leaves artifacts out in the Chaos and the Order campaign, and in four of the five of Winds of
  War with a story of their own, where it names skills and spells only. So wear or carry these on the last day:

  | Campaign | After map | Goes along, but the text does not say so |
  |---|---|---|
  | Chaos | 2, 3, 4 | Swamp Boots; after 3 also the Steadfast Shield |
  | Order | 7 | Sword of the Gods |
  | Enough is Enough | 1; 2 | Equestrian's Gloves, Poison Arrow; Emerald Longbow |
  | The Magnificent One | 1; 2 | Horseshoe, Tavin's Sling; Hideous Mask |
  | To Rule the World | 1 | Armor of Light, Staff of the Witch King, Sandwalker Sandals |
  | To Rule the World | 2 | Armor of Darkness, Snowshoes, Staff of the Witch King, Supreme Crown of the Magi |
  | Death March | 1; 2 | Dwarven Hammer, Dwarven Shield, Ring of Protection; Flaming Sword |

  "Barbarian Hordes" lets nothing go along. In "Masters of Magic" and "Another Bard's Tale" only the text of the last map names the
  artifacts of the quest, though those of the maps before go along, too.
