# What a town brings, and what it costs

**A town cannot pay for its own creatures.** With all four dwellings it offers creatures for about 13,600 gold a week, a town of Might for
about 9,200, and a City Hall brings 7,000. So the second town, the mines and what lies on the map decide how much of the growth one can
use. This page tells how towns, dwellings, money and caravans work, and where the game does something else than one expects.

All of it is read in the code and the tables of Complete 3.0, and not played, unless it says so. "Measured" means counted over the 1,119
towns of the delivered maps; 173 of the 176 maps have towns. The number at the end is the function in `heroes4.exe`. The errors with more
detail, and how to try them, are on the [page of errors](bugs.md#towns-and-buildings).

## In short

- **Creatures come every day, not every week**, and nothing limits how many wait. A Citadel and a Castle do not raise the growth.
- **Waiting creatures belong to the town.** Who takes it gets all of them, and no town is ever burned or razed.
- **A town without an owner stands still.** On the hundredth day it offers no more than on the first.
- **One building a day in each town**, and from the usual start it is four to six days to a dwelling of level 4.
- **The market is always open and always the same bad one**: a price of three times the worth, however many towns one has.
- **Caravans are free, fast and safe.** Only the last step is dangerous: one that waits before a full garrison dies with the town.

## Growth

A dwelling gets a seventh of its weekly growth each morning, fractions are kept, and there is no upper limit. (`0x00899960`) The day of
the week does not matter, and the new month brings nothing to towns: it only brings armies without an owner back to the map.
(`0x004D8C50`)

| What raises the growth | By | Where |
| --- | --- | --- |
| Governor with Nobility, Basic to Grandmaster | 10, 20, 30, 40, 50% | the town the hero governs |
| Breeding Pens (Might) | 50% | this town |
| Festival of Life (grail of Might) | 100% | this town |
| the same in another town of the player | 25% | [all other towns, of every kind](bugs.md#towns-and-buildings) |

The percentages are added up, not multiplied: Grandmaster, Pens and Festival together are three times the growth. (`0x00898310`)

- **A new dwelling** comes with half a week's growth and half a creature more. (`0x00894270`) One that stands at the start of the map has
  a whole week's. (`0x0089A680`)
- **The Creature Portal** counts experience in place of creatures: 350 when it is built, 100 more each day. Nothing raises that, neither
  Nobility nor a grail. (`0x00899D50`) A week brings 100 leprechauns, 18 satyrs, 9 or 10 elementals, 6 or 7 waspworts, or 1 mantis. One
  can change the choice at any time, and what one leaves is kept for later. All are worth 700 experience a week, and cost from 2,400 gold
  (leprechauns) to 4,560 gold and 2 gems (mantis).
- **The windows do not agree about the growth.** With bonuses it is seldom a whole number: the window of the town rounds it, the one with
  all creatures cuts it off. A Basic governor makes 9.9 of 9 pikemen: "10" here, "9" there. (`0x005C5C00`, `0x008B79F0`)
- **"Buy all"** begins with the highest level and goes down until the gold is gone, the portal last. (`0x005C6D00`)

### Towns without an owner

357 of the 1,119 towns have none at the start (measured). In such a town

- **the dwellings do not fill.** There is the first week's growth and nothing more, however late one comes. (`0x00899960`)
- **the waiting creatures go into the garrison**, until there are twice as many inside as still wait. Most of that happens in the first
  night. (`0x00899A50`) After that the garrison does not grow, while the armies on the map grow by a tenth each week.
- **only a Creature Portal goes on**, and every tenth day it takes another creature by chance.

So a neutral town gets easier the later one comes, beside an army that grows, but each week without an owner is a week's growth that
nobody will ever get.

### What the taker gets

| Stays | Goes |
| --- | --- |
| all waiting creatures, the experience in the portal | the governors: they govern nothing now (`0x004187F0`) |
| all buildings, the spells of the guild | caravans of the enemy that wait there ([see below](#what-becomes-of-them)) |
| the days until the next hero, the next Mana Vortex, the next building | the prisoners of one's own team: they are free |

One needs a living hero to take a town. An army without one stands before an empty town and gets a message. (`0x00896830`) If the owner
has built there on the same day, the taker cannot build until tomorrow.

### Dwellings on the map

They give their owner a seventh of the growth each day as well, without any bonus: Nobility and the grail do not reach them.
(`0x0043CDB0`) Without an owner the stock stays at one week and the *guards* grow by a tenth each week. The first guards are worth 0, 166,
750 or 2,000 experience for level 1 to 4. A dwelling that a player owns from the start has none, but [a random one
does](bugs.md#what-makers-of-maps-should-know).

**What works:** the growth, to the fraction, and its three bonuses. **What one sees:** the right moment for a town is as early as
possible. Creatures that one cannot pay are not lost, they wait, but for the enemy too.

## Money

| Town | A day | A week |
| --- | --- | --- |
| Village Hall | 500 | 3,500 |
| Town Hall | 750 | 5,250 |
| City Hall | 1,000 | 7,000 |
| Grail | 3,000 more | 21,000 more |

(`0x0089A2B0`) The Town Hall and the City Hall cost 2,500 gold each and bring 250 more a day. So each has paid for its gold after ten
days, and no dwelling needs them but the Golden Pavilion of Order, by way of the Treasury.

- **The Treasury** of an Order town pays interest: 1.37% of the gold that one has in the morning, before the income of the day. That makes
  10% in a week, if one spends nothing. Two Treasuries pay twice. (`0x00899960`) At 20,000 gold it is 274 a day, more than a City Hall
  adds. Fractions are kept.
- **Heroes**: Estates gives 100 to 500 gold a day, times the level and 9 divided by 10, so half as much again at level 6 and twice at
  level 11. (`0x0072D6F0`) A peasant pays 1 gold.
- **The overview of the kingdom shows less than one gets**, as it [leaves out heroes in towns and the interest of the
  Treasury](bugs.md#windows-and-controls). It never shows more: what it says about halls and mines is right. (`0x007E10F0`)
- **The difficulty** changes the income of the computer players only (0.75, 1, 1.25, 1.5 and 2 times), and [often not even
  that](bugs.md#money-and-towns). For a human it is the purse at the start:

| | Novice | Intermediate | Advanced | Expert | Champion |
| --- | --- | --- | --- | --- | --- |
| Human: gold | 20,000 | 15,000 | 10,000 | 5,000 | 0 |
| Human: wood and ore, others | 20, 10 | 15, 7 | 10, 5 | 10, 5 | 10, 5 |
| Computer: gold | 0 | 5,000 | 10,000 | 15,000 | 20,000 |
| Computer: wood and ore, others | 10, 5 | 10, 5 | 10, 5 | 15, 7 | 20, 10 |

(`0x007E1030`)

### Trading

There is no building for it. The market is in the menu of the map, open on each day of one's own, and its prices never change. A Trading
Post on the map is better, and an army has to go there. (`0x006C6280`, `0x004BFF30`, `0x00474110`)

| | Market | Trading Post |
| --- | --- | --- |
| 1 wood or ore costs | 375 gold | 250 gold |
| 1 crystal, sulfur, mercury or gem costs | 750 gold | 500 gold |
| 1 wood or ore brings | 41 gold | 62 gold |
| 1 crystal, sulfur, mercury or gem brings | 83 gold | 125 gold |
| for 1 of the same worth (ore for wood) | 3 | 2 |
| for 1 crystal and the like, in wood or ore | 6 | 4 |
| for 2 wood or ore, in crystal and the like | 3 | 2 |

What one buys with gold and sells again is worth a ninth, at the Trading Post a quarter. An ally gets gifts without a loss, in the other
window of the menu. (`0x006BEAE0`)

### What else costs money

| | Price | Rule |
| --- | --- | --- |
| Creature | the table below | only gold gets cheaper by the Purse of Penny Pinching, for a hero in the garrison or beside the town; rounded for each creature (`0x0043DEE0`) |
| Hero in a town of magic | 1,500 for the own alignment, 2,000 for the two next to it | no heroes of the two others, none of Might (`0x007373E0`) |
| Hero in a town of Might | 1,500 for a Barbarian, 2,500 for the other fighters | no casters |
| Hero in a tavern on the map | 2,000 | all classes |
| Skill in a Seminary or University | 2,000 | |
| Ship | 1,000 gold, 10 wood | paid by [whoever's turn it is](turn-change.md#the-table) |
| Caravan | nothing | |

One hero a week for each tavern; the seven days belong to the town and stay when it changes hands. (`0x008B57A0`)

**What works:** all of the sums, to the last coin. **What one sees:** gold is short and materials are not, but selling them brings next to
nothing. It is better to build what uses them up.

## Buildings

Each town may build once a day, and only for its owner. (`0x008A1200`) What the map forbids is shown as not available, and with it all
that would need it. (`0x00894B10`) For events of a map and for the grail nothing of this counts: they build without a price, on the same
day, and also what is forbidden. (`0x00823A40`)

| Building | Costs | Needs | What it does | |
| --- | --- | --- | --- | --- |
| Village Hall | | | 500 gold; is always there | |
| Town Hall, City Hall | 2,500, 10 wood, 10 ore; the City Hall 5 crystal and 5 gems, too | the one before | 750 and 1,000 gold | `0x0089A2B0` |
| Fort | 5,000, 20 wood, 20 ore | Village Hall | wall, gate with 50 points | |
| Citadel | 7,500, 10 wood, 10 ore | Fort | better wall, moat, gate with 100 | |
| Castle | 7,500, 10 wood, 10 ore | Citadel | best wall, gate with 150 | |
| Tavern | 500, 2 wood | Village Hall | one hero in seven days | `0x008B57A0` |
| Caravan | 4,000, 10 wood | Fort | [see below](#caravans) | `0x00688220` |
| Shipyard | 2,000, 20 wood | Fort, and water for a ship within three cells | ships; caravans over the sea | `0x0089AD30` |
| Blacksmith | 3,000 to 5,000 and materials | Village Hall | sells its [fixed list](bugs.md#what-makers-of-maps-should-know) | |
| Guild 1 to 5 | 1,000 and a few materials each | the one before; the first the Village Hall | 3, 3, 2, 2 and 1 spells of the own magic | `0x0089B010` |
| Two libraries | 2,500 and a few materials each | guild 1 | 2, 2, 2, 1 and 1 spells of the two magics next to it, as far as the guild goes | `0x0089B010` |
| Prison | | | is always there; keeps the heroes of a lost fight | |

The walls count in a combat by hand only: [how much](quick-combat.md), and [why not in a quick one](bugs.md#quick-combat).

**The guild** also gives back spell points. A visit fills up 35, 50, 65, 80 or 100% of the maximum, by the level of the guild.
(`0x008963B0`) A night in the town, or as an army at its gate, brings all of them from level 1 on, heals heroes, and brings dead ones back
to life; that last thing needs no building at all. (`0x00899D50`, `0x0089A1C0`)

**One must open the window.** The places that help each hero once, and the first blessing of the others, do nothing for the heroes of a
human player until the town is opened on the screen. So a hero who comes by caravan has to be shown the Arena. (`0x00894EF0`,
`0x00895970`)

### The way to level 4

The town of a player that starts with a fort has both dwellings of level 1, a tavern and guild 1, all for nothing, unless the maker of the
map has chosen the buildings. (`0x0089A4B0`) From there, with one building a day:

| Town | Days | Gold | The way |
| --- | --- | --- | --- |
| Death | 4 | 24,250 | Kennels, Mansion, Necromancy Amplifier, Dragon Graveyard |
| Chaos | 5 | 28,750 | Statuary Garden, Rogue's Guild, Volcanic Vent, a library, Hydra Pond or Dragon Cave |
| Life | 5 | 29,000 | Ballista Works, Order of Paladins, Barracks, Stables, Knight's Chapter |
| Nature | 6 | 28,500 | Sacred Grove, Tiger Den, Rainbow, Unicorn Glade, Conservatory of Chaos, Magic Forest |
| Might | 5 | 38,250 | Citadel, Harpy Peak, Ogre Fort, Castle, Cliff Nest |
| Order | 6 | 34,250 | Mage Tower, Clerical Library, Altar of Wishes, Alchemist's Shop, University, Dragon Factory |

(computed from the table of the buildings)

**One of two.** At levels 2, 3 and 4 a dwelling shuts out the other one of its level for ever. Only an event of a map can put both into
one town, and no delivered map does (measured).

### The six towns

"Costs" begins with the gold. All dwellings need the fort. The growth is that of a week, without bonuses.

**Life**

| | Dwelling | Costs | Needs | Creatures a week | Each |
| --- | --- | --- | --- | --- | --- |
| 1 | Squire's Guild | 1,500 | Fort | 21 squires | 26 |
| 1 | Archery Range | 1,500 | Fort | 16 crossbowmen | 32 |
| 2 | Guardhouse | 3,000, 3 wood, 3 ore | Tavern, one of level 1 | 9 pikemen | 150 |
| 2 | Ballista Works | 3,000, 6 wood | Archery Range | 7 ballistae | 190 |
| 3 | Barracks | 6,250, 12 wood, 12 ore | Order of Paladins, one of level 2 | 5 crusaders | 650 |
| 3 | Monastery | 6,250, 4 wood, 4 ore, 8 crystal | Abbey, one of level 2 | 6 monks | 550 |
| 4 | Knight's Chapter | 14,000, 40 wood, 32 ore | Stables, Order of Paladins, one of level 3 | 4 champions | 2,000, 2 wood, 2 ore |
| 4 | Altar of Light | 14,000, 12 wood, 10 ore, 15 crystal, 12 gems | Seminary, one of level 3 | 2 angels | 4,000, 2 crystal |

| Building | Costs | Needs | What it does | |
| --- | --- | --- | --- | --- |
| Abbey | 1,000, 4 wood, 4 ore | Fort | +2 morale until the next combat | `0x00895970` |
| Stables | 2,750, 10 wood | Village Hall | 5 more movement a day, for 7 days | `0x00895970` |
| Seminary | 5,750, 5 wood, 5 ore, 2 crystal, 2 gems | Abbey | four skills to learn, 2,000 gold each: Tactics, Combat, Life, Order and Nature Magic | `0x008A99D0` |

**Order**

| | Dwelling | Costs | Needs | Creatures a week | Each |
| --- | --- | --- | --- | --- | --- |
| 1 | Dwarven Mines | 1,500 | Fort | 18 dwarves | 28 |
| 1 | Halfling Burrow | 1,500 | Fort | 23 halflings | 22 |
| 2 | Golem Factory | 3,000, 6 ore | guild 1, one of level 1 | 6 gold golems | 240 |
| 2 | Mage Tower | 2,750, 1 crystal, 1 sulfur, 1 mercury, 1 gem | guild 1, one of level 1 | 8 magi | 160 |
| 3 | Golden Pavilion | 6,250, 8 wood, 8 ore, 4 crystal | Treasury, one of level 2 | 4 nagas | 850 |
| 3 | Altar of Wishes | 6,250, 12 gems | Clerical Library, one of level 2 | 6 genies | 550 |
| 4 | Dragon Factory | 14,000, 12 wood, 30 ore, 4 crystal, 4 sulfur, 4 mercury, 4 gems | Alchemist's Shop, University, one of level 3 | 2 dragon golems | 4,000, 4 ore |
| 4 | Cloud Castle | 14,000, 16 wood, 16 ore, 20 gems | Castle, one of level 3 | 2 titans | 4,000, 2 gems |

| Building | Costs | Needs | What it does | |
| --- | --- | --- | --- | --- |
| University | 5,750, 5 wood, 5 ore, 2 sulfur, 2 gems | Fort | four skills to learn, 2,000 gold each: Nobility, Scouting, Life, Order and Death Magic | `0x008A99D0` |
| Treasury | 6,000, 5 wood, 10 ore | Town Hall, Fort | interest, [see above](#money) | `0x00899960` |

**Death**

| | Dwelling | Costs | Needs | Creatures a week | Each |
| --- | --- | --- | --- | --- | --- |
| 1 | Cemetery | 1,500 | Fort | 25 skeletons | 22 |
| 1 | Torture Chamber | 1,500 | Fort | 28 imps | 18 |
| 2 | Barrow Mound | 3,250, 3 crystal | Undead Transformer, one of level 1 | 9 ghosts | 140 |
| 2 | Kennels | 3,000, 4 wood, 1 sulfur | Torture Chamber | 7 cerberi | 190 |
| 3 | Mansion | 6,250, 8 wood, 8 crystal | Tavern, one of level 2 | 3 vampires | 1,100 |
| 3 | Spawning Pit | 6,250, 8 ore, 8 mercury | guild 1, one of level 2 | 3 venom spawn | 1,100 |
| 4 | Dragon Graveyard | 14,000, 12 wood, 14 ore, 6 crystal, 6 sulfur, 6 mercury, 6 gems | Necromancy Amplifier, one of level 3 | 2 bone dragons | 4,000, 2 crystal |
| 4 | Temple of the Damned | 14,000, 6 wood, 8 ore, 20 sulfur, 10 gems | Chaos Annex, one of level 3 | 2 devils | 4,000, 2 sulfur |

| Building | Costs | Needs | What it does | |
| --- | --- | --- | --- | --- |
| Undead Transformer | 2,500, 10 ore, 5 mercury | Cemetery | makes undead of living creatures ([which ones](texts-and-effects.md#buildings)) | `0x0084CA70` |
| Necromancy Amplifier | 1,000, 6 ore, 3 sulfur, 3 mercury | Fort, guild 1 | Necromancy raises 10% more for all heroes of the player, for each Amplifier | `0x007E2D80` |

**Chaos**

| | Dwelling | Costs | Needs | Creatures a week | Each |
| --- | --- | --- | --- | --- | --- |
| 1 | Den of Thieves | 1,500 | Fort | 26 bandits | 20 |
| 1 | Orc Towers | 1,500 | Fort | 16 orcs | 34 |
| 2 | Statuary Garden | 3,000, 6 ore | guild 1, one of level 1 | 6 medusas | 220 |
| 2 | Labyrinth | 3,000, 3 gems | Thieves Gauntlet, one of level 1 | 6 minotaurs | 230 |
| 3 | Black Wood | 6,250, 14 wood, 5 mercury | Caravan, one of level 2 | 4 nightmares | 800 |
| 3 | Volcanic Vent | 6,250, 14 ore, 5 sulfur | Rogue's Guild, one of level 2 | 4 efreeti | 850 |
| 4 | Hydra Pond | 14,000, 16 wood, 4 crystal, 6 sulfur, 20 mercury | Witch Hall, one of level 3 | 2 hydras | 4,000, 2 mercury |
| 4 | Dragon Cave | 14,000, 6 wood, 6 ore, 30 sulfur | Hall of the Dead, one of level 3 | 1 black dragon | 8,000, 4 sulfur |

| Building | Costs | Needs | What it does | |
| --- | --- | --- | --- | --- |
| Battle Academy | 2,000, 5 wood, 5 ore | Fort | 1,000 experience, once for each hero | `0x00894EF0` |
| Thieves Gauntlet | 1,000, 6 ore | Fort | 3 melee attack and 2 ranged for good, once for each hero | `0x00894EF0` |
| Mana Vortex | 1,000, 1 crystal, 1 sulfur, 1 mercury, 1 gem | guild 2 | twice the spell points, for all heroes in the town, once in 7 days, only for the owner | `0x008B9F40` |

**Nature**

| | Dwelling | Costs | Needs | Creatures a week | Each |
| --- | --- | --- | --- | --- | --- |
| 1 | Wolf Den | 1,500 | Fort | 15 wolves | 36 |
| 1 | Fae Trees | 1,500 | Fort | 23 sprites | 22 |
| 2 | Tiger Den | 3,000, 6 ore | Sacred Grove, one of level 1 | 6 white tigers | 220 |
| 2 | Treetop Lodge | 3,000, 6 wood | Ranger's Guild, one of level 1 | 7 elves | 190 |
| 3 | Griffin Cliffs | 6,500, 6 wood, 10 ore, 4 crystal | Citadel, one of level 2 | 4 griffins | 800 |
| 3 | Unicorn Glade | 6,500, 12 wood, 6 gems | Rainbow, one of level 2 | 5 unicorns | 650 |
| 4 | Pyre | 14,000, 16 wood, 10 sulfur, 20 mercury | Creature Portal, one of level 3 | 2 phoenixes | 4,000, 2 mercury |
| 4 | Magic Forest | 14,000, 14 wood, 6 ore, 7 crystal, 7 sulfur, 7 mercury, 7 gems | Conservatory of Chaos, one of level 3 | 2 faerie dragons | 4,000, 2 gems |

| Building | Costs | Needs | What it does | |
| --- | --- | --- | --- | --- |
| Sacred Grove | 1,000, 4 wood, 1 crystal | Village Hall | 3 spell points for good, once for each hero | `0x00894EF0` |
| Rainbow | 1,500, 1 crystal, 1 gem | Village Hall | +2 luck until the next combat | `0x00895970` |
| Creature Portal | 6,500, 10 ore, 5 gems | guild 1, one of level 3 | [see above](#growth) | `0x00899D50` |

**Might**, without a guild

| | Dwelling | Costs | Needs | Creatures a week | Each |
| --- | --- | --- | --- | --- | --- |
| 1 | Longhouse | 1,500 | Fort | 19 berserkers | 20 |
| 1 | Centaur Stables | 1,500 | Fort | 9 centaurs | 40 |
| 2 | Nomad Tents | 3,000, 6 wood | Caravan, one of level 1 | 6 nomads | 150 |
| 2 | Harpy Peak | 3,000, 4 wood, 1 mercury | Citadel, one of level 1 | 8 harpies | 110 |
| 3 | Ogre Fort | 6,250, 8 wood, 8 ore, 1 crystal, 1 sulfur, 1 mercury, 1 gem | Tavern, one of level 2 | 6 ogre magi | 350 |
| 3 | Cyclops Cave | 6,500, 4 ore, 10 crystal | Wrestling Pits, one of level 2 | 3 cyclopes | 750 |
| 4 | Cliff Nest | 14,000, 20 wood, 6 crystal, 6 sulfur, 16 mercury | Castle, one of level 3 | 3 thunderbirds | 1,800, 2 mercury |
| 4 | Behemoth Crag | 14,000, 6 wood, 20 ore, 24 crystal | Arena of Honor, Arsenal, one of level 3 | 2 behemoths | 2,750, 2 crystal |

| Building | Costs | Needs | What it does | |
| --- | --- | --- | --- | --- |
| Breeding Pens | 15,000, 10 wood, 30 ore | one of level 3 | 50% more growth in this town | `0x00898310` |
| Magic Dampener | 2,000, 10 ore | Fort | 10% more magic resistance for all heroes of the player; the next ones give a tenth of what is left: 10, 19, 27, 34 | `0x007E2D30` |
| Arena of Honor | 1,000, 6 ore | Fort | 3 defense for good, once for each hero | `0x00894EF0` |
| Wrestling Pits | 1,000, 6 ore | Village Hall | 3 melee attack and 2 ranged for good, once for each hero | `0x00894EF0` |

What the grails do is in the texts, and [two of them](texts-and-effects.md#buildings) keep their word only in part.

**What works:** the rules for what needs what, the same for the computer. **What one sees:** all dwellings of a level bring the same
experience in a week, about 150, 310, 620 and 1,240, and at a price that is nearly the same too. So neither choice is the better bargain:
what counts is the ability, the number of shots and the building that the choice asks for. Only Might gets the same for two thirds of the
gold; its towns have no magic for that.

### What maps forbid

Measured in the 766 towns of a known kind whose buildings the maker of the map has chosen:

- **In 202 no creature of level 4 can ever be built.**
- In 101, on 52 maps, a building falls away that the map allows, because it needs one that is forbidden. The Phoenix is the first victim:
  20 towns of Nature allow the Pyre and forbid the Creature Portal. The next are the Ogre Fort and the Mansion without a Tavern.
- The shipyard is forbidden in 505 of all 1,119 towns, one of the two dwellings of level 4 in about 250 each, the Tavern in 95, the Castle
  in 58, the Breeding Pens in 17. In 21 the grail stands from the start.

**An event that builds what stands already makes it new.** The waiting creatures are then those of a new dwelling, whether there were none
or a hundred. One delivered map does it at each capture of a town. [More](bugs.md#what-makers-of-maps-should-know). (`0x00894270`)

## Caravans

**From where to where.** Between two towns of one's own that both have the building, for creatures and heroes, from the garrison and from
the army beside the town. And from each dwelling on the map that one owns: there one buys in the same window and pays the full price,
without the discount of a hero. From a town of an ally only one's own army beside it can go, to a town of one's own. (`0x00688220`)

**How long.** The way costs what it would cost an army without heroes and natives, and a caravan has 30 points a day. The days are rounded
up, and one day is the least. (`0x0068DEE0`, `0x0068E0D0`)

| Ground | Points for a cell |
| --- | --- |
| good road, bridge | 0.75 |
| grass, dirt road, water | 1 |
| rough and volcanic ground | 1.25 |
| sand, ice, river | 1.5 |
| snow | 1.75 |
| swamp | 2 |
| over a corner of the cell | half as much again |
| on board, and ashore | the rest of the day |

(`0x00651260`, `0x004FF180`) So it makes 40 cells of road in a day. Portals, gates into the underground and ferries are used and cost
nothing. The sea is open where the team has a shipyard, in a town or on the map; no ship is needed. (`0x0046A9D0`)

**What stops it.** Only the look at the map when it is sent. The way must be known, and not lead through the garrison of an enemy or
within two cells of a hostile army, neutral ones too. If there is a longer way around, it takes that. (`0x004FE640`) This counts armies
that one cannot see as well, so [the window tells of them](bugs.md#towns-and-buildings). Once the caravan is on its way it is on no map:
nobody can see it, meet it or cut it off, and roads that close behind it do not matter.

### What becomes of them

They arrive on the day that was promised, when the turn of their owner begins. (`0x005B7EA0`, `0x004B1010`) The end of a week changes
nothing.

| The town is | What happens |
| --- | --- |
| one's own, with room | they go into the garrison |
| one's own, and full | they become an army beside the town. If one has eight armies already, or there is no free ground, they wait inside, where one can take them by hand, and try again each day |
| lost, to an enemy or an ally | they come out as an army before the gate, also as a ninth one. Without free ground they wait, too |

- **Who waits in a full town dies with it.** If it is taken, the creatures are gone and the heroes sit in its prison. (`0x0089E810`) Those
  who are still on the way when it falls are safe: they come out before the gate and can take it back.
- The new owner learns after the capture how many are coming, and when. (`0x008A0200`)
- Heroes on the way go on earning and healing. A player who has nothing but a caravan has not lost yet. (`0x007E2C40`)
- Storming the town at once, as old texts tell, [was cut](dead-code.md).

**What works:** the days, the ways, the armies before a lost town. **What one sees:** creatures come to the front without an army that
fetches them, and the slowest among them does not matter. Two errors are small: the [dialog](bugs.md#towns-and-buildings) can keep an old
answer when a town is lost, and two messages stick together. The computer sends its own every fifth day, and they [arrive too
early](bugs.md#money-and-towns).

### Governors

Each hero governs at most one town, the last that one chose or that took him or her, and need not stay there. Of all who govern a town the
one with the best Nobility counts; the others add nothing. (`0x00416260`) A hero without a town gets the first own town that he or she
enters. One who is second somewhere else moves on by visiting a town whose governor is weaker. (`0x00732D70`) The dead and the captured do
not count.

A governor adds growth and nothing else: no gold, no defense. In a full town Basic Nobility brings creatures worth about 250 experience a
week. They must be paid all the same, with about 1,360 gold, so it helps only where gold is left.
