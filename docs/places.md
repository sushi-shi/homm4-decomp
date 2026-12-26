# What the places on the map give, to whom, and how often

[Source guide](README.md)

**A place that gives something for ever gives it to each hero, not to the army or the player.** An Arena, a Learning Stone or a Library
counts every hero who ever comes, so four heroes who go there together get its gift four times, and a new hero gets it again. Creatures
alone get nothing there. This page says for each kind of place what it gives, who gets it, how often, and what happens without a hero, and
at the end where one place does something else than its sisters.

All of it is read in the code and the tables of Complete 3.0, and not played, unless it says so. "Maps" is counted in the files of the 176
delivered maps: how many of them have the place, and how many places there are. Those that the game draws at the start (a random shrine,
altar, temple or dwelling) are not in it. Errors with more detail, and how to try
them, are on the [page of errors](bugs.md#the-map), and what the computer thinks of each place on [its own
page](computer-players.md#what-a-place-is-worth).

## In short

- **Take all heroes along** to places that give something for ever. Only the Magic Gems, the altars, the Coliseum and the Mana Vortex
  choose one.
- **A dead hero gets nothing**, and may come back alive. Three things are exceptions: a Magic Gem can be given to a dead hero, the
  [universities teach the dead](bugs.md#heroes-spells-and-artifacts), and a Sanctuary raises them for nothing.
- **What is owned needs a living hero**: mines, dwellings, weekly places, lighthouses, shipyards. A garrison and a vein do not.
- **Creatures alone can do more than one thinks**: plunder a bank, open a chest, ask an Oracle, fetch a password, free a prisoner, buy at
  a Blacksmith, use every portal.
- **Luck and morale from different places add up, from two places of one kind they do not.** All of it is gone after the next battle.
- **The wells share one account a day** for each hero: what one of them gave counts at the next, and only a stronger one still adds
  something.
- **Allies share what is seen** (Cartographer, towers, Windows of the Magi) and the lighthouses, **but no knowledge**: Oracles, passwords
  and quests are for each player.

## Once for each hero, for ever

All of these are one kind of place in the code: every living hero of the army who has not been there gets the gift, for
nothing. The mark is with the hero. It is saved, and it stays behind when he or she goes [to the next map](formats/campaigns.md), so
there it all begins again. A hero at the highest level gets nothing from experience and is marked all the same.

| Place | Maps | Gives each hero |
| --- | --- | --- |
| Learning Stone | 146 / 602 | 1,000 experience |
| Dream Teacher | 99 / 427 | 500 experience for the first one, 1,000 for the second, 1,500 for the third and so on; each hero has a count |
| Arena | 109 / 201 | 3 defense |
| Training Grounds | 108 / 212 | 3 attack |
| Mercenary Camp | 117 / 245 | 1 speed |
| Sacred Fountain | 103 / 205 | 3 spell points more at most, and up to 3 at once |

These are asked for something, or choose:

| Place | Maps | Gives | To whom, how often | Price and limits |
| --- | --- | --- | --- | --- |
| Tree of Knowledge | 152 / 556 | one level | the heroes whom the player chooses, once each | for each hero 2,500 gold or 5 gems; which of the two is drawn at the start |
| Coliseum of Might, of Magic | 72 / 173 | one level | one living hero, once; who loses may try again if somebody raises the hero | a fight, alone, against black or faerie dragons for as much experience as the hero is worth, at least one; × 0.67, 1, 1.5, 2 or 3 by the difficulty |
| Library, Veteran's Guild | 133 / 398 | one level more in a skill of magic, or of might, that the hero has; drawn | the heroes whom the player chooses, once each | 2,000 gold each |
| School of Magic, School of War | 116 / 269 | the first level of one of two primary skills, drawn at the start | each hero once | 2,000 gold; not with five primary skills |
| Magic University, War University | 113 / 257 | four secondary skills, drawn at the start | any number to any hero, at any time | 2,000 gold each |
| Witch's Hut, Beastmaster's Hut | 103 / 259 | the first level of one primary skill, drawn at the start | every living hero who lacks it, at any time | nothing; not with five primary skills |
| Shrine | 114 / 829 | its spell, drawn at the start | every living hero with enough skill, at any time | nothing |

### Once, and then gone

| Place | Maps | Gives | To whom | Without a hero |
| --- | --- | --- | --- | --- |
| Altar (nine kinds) | 109 / 579 | one skill of its family, drawn | one living hero | one may destroy it |
| Opal of Magic | 108 / 313 | 6 spell points at most | one hero, also a dead one | one may destroy it |
| Sapphire of Defense | 109 / 302 | 6 defense | the same | the same |
| Ruby of Offense | 117 / 410 | 6 attack | the same | the same |
| Emerald of Speed | 115 / 353 | 2 speed | the same | the same |

A computer player destroys an altar also when none of its heroes learns there.

## For a while

### Spell points

Every living hero gets a share of his or her maximum, added to what is left. The help of these places says [something
else](texts-and-effects.md#places-on-the-map).

| Place | Maps | Share | How often |
| --- | --- | --- | --- |
| Magic Well | 125 / 384 | 35% | each hero, up to this share in a day, all five kinds together |
| Fountain of Magic | 74 / 135 | 50% | the same |
| Magician's Pool | 72 / 110 | 65% | the same |
| Lake of the Scarlet Swan | 65 / 96 | 80% | the same |
| Magic Spring | 97 / 180 | 100% | the same |
| Mana Vortex | 55 / 86 | twice the maximum, for one hero whom the player chooses | then closed to everybody for 7 days |

The hero remembers what share he or she got today. After 35% at a Magic Well a Fountain of Magic adds 15%, and another Magic Well nothing;
so the strongest one is enough. The mark is saved and goes the next morning. The Mana Vortex counts for itself: its days are with the
place, and saved.

### Luck and morale

The whole army gets it, heroes and creatures, and keeps it until after its next battle. No hero is needed. A second place of the same kind
gives nothing as long as the first one lasts.

| Place | Maps | Gives |
| --- | --- | --- |
| Clover Field, Faerie Ring, Oyster, Fountain of Fortune | 78 / 136, 86 / 137, 40 / 112, 77 / 117 | 1 luck |
| Rainbow, Dolphin School | 60 / 110, 58 / 155 | 2 luck |
| Buoy, Fountain of Youth | 64 / 231, 46 / 67 | 1 morale; the Buoy [promises luck, too](bugs.md#heroes-spells-and-artifacts) |
| Blessing Stone | 102 / 188 | 1 luck and 1 morale |
| Idol of Fortune | 57 / 92 | 1 luck or 1 morale, drawn at the visit |
| Temple | 92 / 213 | 2 morale to creatures and heroes of its own alignment, 1 to those of the two beside it; never to undead and machines |

### Spells for the next battle

| Place | Maps | Gives every living hero |
| --- | --- | --- |
| Fountain of Strength | 125 / 314 | Strength |
| Fountain of Vigor | 118 / 226 | Health Boost |
| Pool of Power | 112 / 284 | both |
| Spring of Speed | 96 / 224 | Speed |

The spell ends after a battle that is *played*. After a quick combat the hero still has it, while luck and morale from the other places
are gone.

### Movement

The whole army gets it, with or without a hero.

| Place | Maps | Gives | For |
| --- | --- | --- | --- |
| Trough | 143 / 1019 | 7.5 points; the dialog says 7 | today |
| Oasis | 37 / 69 | 10 points | today |
| Stables | 108 / 281 | 5 points a day | 7 days, today among them |
| Rally Flag | 38 / 66 | 1 point a day | 28 days |
| Barbarian's Camp (rough ground), Brimstone Lodge (volcanic), Winter Lodge (snow), Desert Hut (sand), Wet Log Inn (swamp) | 109 / 367 | such ground costs no more than good ground, and 2 points a day | 7 days, the points from tomorrow on |

- **Coming back early is worth it.** The days begin again with each visit. Today's points are not given twice, though the dialog shows
  them once more, and the balloon over the place says "(no benefit)".
- **The lodges show 2 points and give none today.** They come with the next six mornings. The Stables pay at once. The lodge writes down
  its gift for the ground first, and the function for the points then takes the army for one that has been there today.

## Buy, sell, hire, rest

| Place | Maps | What for | Price | Who, how often |
| --- | --- | --- | --- | --- |
| Blacksmith | 91 / 158 | potions and arms, a fixed choice drawn at the start | that of the artifacts | any army, also creatures alone; it never runs out |
| Conservatory | 61 / 153 | parchments of its magic, also drawn | the same | the same |
| Tavern | 33 / 50 | a new hero of any class | 2,000 gold, whatever the class | an army with a free place, one hero for all players; the next one comes [after a week, or the next morning](#where-a-place-differs-from-its-sisters) |
| Trading Post | 84 / 154 | materials | twice the worth, and three times in a town | any army, at any time |
| Dwelling | 156 / 2221 | creatures | that of the creatures, less for some artifacts | see [below](#places-that-one-owns) |
| Shipyard | 60 / 128 | a ship of the kind of the army's leader | 1,000 gold and 10 wood | see [below](#places-that-one-owns) |
| Sanctuary | 109 / 249 | raises and heals all heroes; an army inside is off the map, and an enemy finds the place taken | the raising is free, also if the place is taken; to stay costs 200 gold, when one enters and each morning | one army at a time; who cannot pay is put out |
| Sea Sanctuary | 15 / 27 | the same for a ship | the same, but it does not say so | the same; [the army can be lost](bugs.md#the-map) |

Whoever is in a Sanctuary when a map of a campaign ends [stays there for ever](formats/campaigns.md).

## Finds

Taken once and gone, by any army, with or without a hero. What is in them is drawn at the start of the map and saved.

| Place | Maps | What is in it |
| --- | --- | --- |
| Treasure Chest | 175 / 8551 | 1,000, 1,500 or 2,000 gold, each 30%, or experience: 500 less than the gold, shared by the living heroes. 10% a treasure |
| Sea Chest | 78 / 614 | the same chances, but gold only |
| Flotsam | 90 / 1446 | 5 to 10 wood, and 1,000 gold less 100 for each wood |
| Campfire | 169 / 2022 | 300 to 500 gold, and 3 to 5 of one material, twice as much if it is wood or ore |
| Piles of material | 165 / 10798 | 400 to 800 gold, 4 to 8 wood or ore, 2 to 4 of the others, if the map says nothing else |
| Mage's Chest | 146 / 694 | a minor artifact |
| Backpack | 141 / 725 | an item |
| Skeleton, Shipwreck Survivor | 141 / 812, 70 / 242 | a treasure |
| Medicine Wagon | 116 / 559 | two or three potions; the text says "a potion or two" |
| Artifact, heap of artifacts | 159 / 1785 | what lies there |

- An army without a hero who can still learn is not asked at the chest and gets the gold.
- A computer player takes gold or experience by its own worth, and a human is asked each time.

## Places that one owns

"Hero" says whether a living hero must be there to take the place. An ally cannot take it.

| Place | Maps | Brings its owner | Hero | Guards, change of owner, new week |
| --- | --- | --- | --- | --- |
| Mine | 173 / 3785 | each day 1,000 gold, or 2 wood or ore, or 1 of the others | yes | those of the map, or what the owner leaves inside. Creatures alone can win the fight and do not get the mine |
| Abandoned Mine | 47 / 143 | becomes a mine | yes | one of several kinds of guards, drawn. Creatures alone make it a mine that belongs to nobody |
| Dwelling | 156 / 2221 | the right to buy; each day a seventh of the growth, without a limit | yes | none for level 1, then creatures worth 166, 750 and 2,000 experience, which grow as armies do. Only an owned one fills further: without an owner there is the stock of one week |
| Water Wheel | 88 / 189 | each week 1,000 gold | yes | no guards. The first owner is paid at once, later ones when the week is over: the taking does not begin a new one |
| Woodcutter's Cottage, Miners' Guild | 54 / 76, 67 / 96 | each week 10 wood or 10 ore, or 500 gold instead, one chance in two | yes | the same |
| Crystal Garden, Imp Pit, Apprentice's Lab, Leprechaun | 71 / 98, 66 / 109, 74 / 122, 87 / 143 | each week 5 crystal, sulfur, mercury or gems, or 500 gold instead | yes | the same |
| Windmill | 137 / 406 | each week 4 to 6 crystal, sulfur, mercury or gems | yes | the same |
| Lighthouse | 35 / 68 | 10 points of movement for the ships of the whole team; a second one adds nothing | yes | none |
| Shipyard | 60 / 128 | the right to build in the own turn from anywhere, with a double click | yes, to take it; an ally may build there, too, in both ways | none |
| Garrison | 59 / 210 | a closed way: only the own team passes | **no** | what is put inside |

- **What is drawn for the next week is [not saved](bugs.md#the-map).**
- **Which dwellings one has seen** [is not saved either](bugs.md#the-map).

**Veins** (45 / 206) belong to nobody. Whoever pays opens a mine there and owns it at once, and here creatures alone are
enough:

| Vein | Price | Vein | Price |
| --- | --- | --- | --- |
| Gold | 15,000 gold, 20 wood, 20 ore | Wood, Ore | 2,500 gold |
| Crystal, Sulfur, Gems | 4,000 gold, 10 wood | Mercury | 5,000 gold |

## Creature banks

170 maps have 1,925 of them. Any army may fight; creatures alone are enough. The guards at the start are those of the table
and 0 to 35 days of growth, and they go on growing each day, × 0.67, 1, 1.5, 2 or 3 by the difficulty. The reward is worth 1,000 gold and
three times the experience of the guards, so it grows with them. The materials go to the player
and the artifacts to the army. Then the bank is empty for 28 days.

"First" and "later" say what the value of the first guards and that of the grown ones is paid in, in percent.

| Bank | Maps | Guards, and more each day | First | Later | Artifacts at most |
| --- | --- | --- | --- | --- | --- |
| Hideout | 102 / 147 | 40 bandits, 1 | gold | 50 gold, 50 artifacts | 3 treasures, 2 minor |
| Mausoleum | 43 / 52 | 50 skeletons, 1.25; 10 ghosts, 0.25; vampires, 0.1 | gold | 15 gold, 85 artifacts | 2 minor |
| Derelict Ship | 57 / 105 | 20 water elementals, 0.5 | 66 gold, 34 artifacts | 50, 50 | 2 treasures, 1 minor |
| Dragon City | 33 / 55 | 3 black dragons, 0.08 | 50 gold, 50 artifacts | the same | 4 minor, 4 major |
| Red Dwarf Mines | 74 / 110 | 40 dwarves, 1 | 16 gold, 84 ore | 34, 66 | none |
| Mystical Garden | 41 / 57 | 40 leprechauns, 1; 40 sprites, 1 | 34 gold, 66 crystal | the same | none |
| Forest Glenn | 85 / 130 | 10 white tigers, 0.25; 40 wolves, 1 | 50 gold, 50 wood | the same | none |
| Graveyard | 44 / 54 | 50 zombies, 1.25 | 66 gold, 34 artifacts | the same | 2 treasures, 1 minor |
| Griffin Nest | 76 / 112 | 10 griffins, 0.25 | 16 gold, 84 wood | 50, 50 | none |
| Keep | 75 / 104 | 10 pikemen, 0.25; 20 crossbowmen, 0.5 | 50 gold, 50 artifacts | the same | 8 items |
| Harpy Nest | 79 / 112 | 20 harpies, 0.5 | 50 gold, 50 mercury | the same | none |
| Imp Cache | 53 / 92 | 40 imps, 1 | 34 gold, 66 sulfur | the same | none |
| Ivory Tower | 78 / 119 | 20 mages, 0.5 | 34 gold, 66 artifacts | the same | 4 parchments, 4 scrolls |
| Lair | 82 / 111 | 20 beholders, 0.5 | artifacts | gold | 2 items, 1 treasure |
| Maze | 55 / 73 | 20 minotaurs, 0.5 | 50 gems, 50 artifacts | 66, 34 | 3 treasures, 3 minor |
| Pyramid | 57 / 80 | 40 mummies, 1 | artifacts | 50 gold, 50 artifacts | 2 items, 2 treasures, 2 minor |
| Ruins | 62 / 80 | 45 orcs, 1.13 | gold | gold | none |
| Shipwreck | 65 / 198 | 25 ghosts, 0.63 | gold | 50 gold, 50 artifacts | 2 treasures, 1 minor |
| Sacred Temple | 40 / 52 | 10 monks, 0.25 | 50 gold, 50 artifacts | the same | 1 parchment, 1 scroll, 6 potions |
| Pirate Islands | 44 / 82 | 50 pirates, 1.25 | gold | 66 gold, 34 gems | none |

What goes wrong with them (the reward that is there again at once, the Lair and the Pyramid that pay too little, artifacts that are lost,
computers that stay away) is on the [page of errors](bugs.md#the-map).

## Knowledge, passwords and quests

| Place | Maps | What it does | For whom | How often |
| --- | --- | --- | --- | --- |
| Oracle | 34 / 212 | brings one nearer to a treasure of its color | the player, not the allies; no hero needed | once for each player |
| Keymaster's Tent | 72 / 206 | gives the password of its color | the player, not the allies; no hero needed | for ever |
| Border Gate | 68 / 158 | lets through who has the password | that player | stays |
| Border Guard | 23 / 51 | goes away, with its chains | then everybody | once |
| Seer's Hut | 73 / 179 | a task and what the author gives for it | each player, each ally too | once for each |
| Quest Guard | 39 / 68 | lets through who has done the task | then everybody: it is gone | once |
| Quest Gate | 61 / 140 | the same | each player; [never counts as done](bugs.md#the-map) | stays |
| Prison | 29 / 53 | frees a hero, who joins the army, or stands beside the prison if it is full | who comes first; no hero needed | once |
| Cartographer | 24 / 62 | shows the land in 24 cells around and the water in 36 | the team | once |
| Tower, Redwood Tree, Ice Spire | 105 / 372 | shows all in 24 cells | the team | once |
| Window of the Magi | 97 / 220 | shows 9 cells around each Eye of its color | the team | at any time |
| Eye of the Magi | 97 / 343 | nothing by itself |  |  |
| Sign | 43 / 134 | a text |  | at any time |
| Ocean Bottle | 16 / 30 | a text | who comes first | once |
| Pandora's Box | 12 / 58 | the event of the author, and nothing of its own | as the event says | until the event takes it away |

An event that belongs to a place [does not always know the owner](formats/scripts.md#what-an-event-knows).

## Ways

No army needs a hero, and none pays. The army comes out on a free cell beside the other end; only if there is none, it matters who stands
there.

| Way | Maps | Where it leads | If all cells there are taken |
| --- | --- | --- | --- |
| Two-Way Portal | 124 / 676 | to one of its color, which one chooses | an enemy: a fight; an own army: they meet |
| Ferry | 41 / 90 | to one on the same water | the same |
| Subterranean Gate | 62 / 284 | to the nearest one on the other level; the pairs are made at the start | the same |
| One-Way Portal | 70 / 190 | to an exit of its color; one chooses, [and the X chooses, too](bugs.md#the-map) | an enemy: a fight; an own army: no passage |
| Whirlpool | 45 / 144 | to any other, by chance | the same |

- **A whirlpool takes a tenth of each kind of creature, rounded up**, and a tenth of the hit points of each living hero. So a single
  dragon is always lost, unless it is the last of an army without a hero. Put single creatures ashore first.
- **Some lead nowhere.** "Split Personalities" has one whirlpool only, "The Dragon's Wrath" a One-Way Portal without an exit, "A New Way"
  and "Parental Guidance" an exit without an entrance, and "Cross Island" a blue Window without an Eye and a purple Eye without a Window.
  On "The Eye of the Beholder" ten Border Guards in four colors have no tent; an event may open them, which we have not looked into.
  (counted in the maps)

## Where a place differs from its sisters

These differences have no reason in a text. The first five and the lodges are on the [page of errors](bugs.md#the-map).

| Place | What it does | What its sisters do |
| --- | --- | --- |
| Tavern on the map | the week begins when a new hero comes, whether or not somebody hires him or her. If it has stood for a week, the next one is there the morning after the first | in a town it begins with the hiring; the text of this one says that it "generally takes another seven days" |
| Cartographer | shows the text of a tower: "Your legs feel like rubber after climbing all the way to the top of this Cartographer" | each has its own; the Cartographer has one, too, and nobody asks for it |
| Sea Sanctuary | takes 200 gold a day and does not say it | the one on land says it |
| Trading Post | shows its name where the explanation should stand | the marketplace explains how to trade |
| Witch's Hut | the computer takes it for a Beastmaster's Hut until it knows the skill, and counts what skills of might are worth | the School of War has a function of its own beside the School of Magic |
| Garrison, vein | need no living hero | all others that one can own need one |
| Lodges | the dialog shows 2 points of movement, and today nothing comes | the Stables give at once what they show |
| Fountains with a spell | last until a battle that is played | luck and morale go after a quick combat, too |
| Mana Vortex | "You have already used the Mana Vortex", also to a player who comes for the first time and finds it closed by another | the wells are closed for the hero, not for all |
| Library, Veteran's Guild | teach a hero of the computer nothing | [the other schools do](bugs.md#on-the-map) |
| School of Magic, School of War | "Empty" to an army without a hero, as if they knew it all | the huts and the altars have a text for it |

What the texts promise beside this is in the table [texts and effects](texts-and-effects.md#places-on-the-map).

## What nobody ever reads

These texts stand in the tables of the game, and nothing shows them:

- **Prison:** "Denied", for an army that is full. The hero stands beside the prison instead.
- **Cartographer:** both of its texts.
- **Ferry:** a price that one cannot pay. The ferry is free.
- **Pandora's Box:** the question whether to open it, the creatures that leap out and the reward inside. Only the event of the author is
  left.
- **Border Gate:** the greeting for who has the password. **Redwood Tree, Eye of the Magi, Magic Gems:** their first texts.

And these places have a picture or a name, and no function: the Abbey, the Altar of Knowledge, the Outpost, Stagecoaches, Toll Gates, the
Victory Flag (one map has four of them), Kelp Beds, and exhausted mines. The Magic Lamp is a bank with ten genies in the table and a
picture, and stands on no delivered map.
