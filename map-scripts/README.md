# Scripts of the maps

What the events and quests of the 156 maps of Heroes of Might and Magic IV Complete do: 70 maps of the campaigns, the
tutorial and 85 single maps. Each map has a folder:

| File | Contents |
| --- | --- |
| `map.txt` | size, players and number of events |
| `timed.txt` | events on a day |
| `placed.txt` | events at a place on the map |
| `triggerable.txt` | events that another script calls with `gosub` |
| `continuous.txt` | events that are looked at all the time |
| `quests.txt` | seers' huts, quest guards and quest gates |
| `towns and armies.txt` | what a town, an army, a mine or a garrison does when somebody comes or fights |

[Scripts](../docs/formats/scripts.md) explains the language. `<text, 312 letters>` stands where the game shows a text to the
player: these texts are the game's own and are not here. Such a file is for reading. To get the whole text from your own copy of
the game, and a map back from a text that you changed, use `homm4-oracle`, a tool of the branch `decomp-complete-3.0`:

```sh
homm4-oracle scripts maps/Name.h4c > name.txt
homm4-oracle compile name.txt New.h4c maps/Name.h4c
```

That branch also has the command that writes this folder, `homm4 map-scripts`. The contest maps are not here, because players
made them.

## Heroes IV / Chaos - A Pirate's Daughter

| Map | Events and quests |
| --- | ---: |
| [1 The Pirate's Daughter](campaigns/Heroes%20IV/Chaos%20-%20A%20Pirate's%20Daughter/1%20The%20Pirate's%20Daughter) | 15 |
| [2 Bloody Cove](campaigns/Heroes%20IV/Chaos%20-%20A%20Pirate's%20Daughter/2%20Bloody%20Cove) | 18 |
| [3 The Strait of the Lost](campaigns/Heroes%20IV/Chaos%20-%20A%20Pirate's%20Daughter/3%20The%20Strait%20of%20the%20Lost) | 29 |
| [4 Bay of Maids](campaigns/Heroes%20IV/Chaos%20-%20A%20Pirate's%20Daughter/4%20Bay%20of%20Maids) | 27 |
| [5 Never Look Back](campaigns/Heroes%20IV/Chaos%20-%20A%20Pirate's%20Daughter/5%20Never%20Look%20Back) | 31 |

## Heroes IV / Death - Half-Dead

| Map | Events and quests |
| --- | ---: |
| [1 Eater of Children](campaigns/Heroes%20IV/Death%20-%20Half-Dead/1%20Eater%20of%20Children) | 13 |
| [2 The Fiery Realm](campaigns/Heroes%20IV/Death%20-%20Half-Dead/2%20The%20Fiery%20Realm) | 18 |
| [3 The Points of Power](campaigns/Heroes%20IV/Death%20-%20Half-Dead/3%20The%20Points%20of%20Power) | 17 |
| [4 Life and Death](campaigns/Heroes%20IV/Death%20-%20Half-Dead/4%20Life%20and%20Death) | 17 |
| [5 The Unholy Breath](campaigns/Heroes%20IV/Death%20-%20Half-Dead/5%20The%20Unholy%20Breath) | 26 |

## Heroes IV / Life - The True Blade

| Map | Events and quests |
| --- | ---: |
| [1 The Drawing of the Blade](campaigns/Heroes%20IV/Life%20-%20The%20True%20Blade/1%20The%20Drawing%20of%20the%20Blade) | 16 |
| [2 The Trials](campaigns/Heroes%20IV/Life%20-%20The%20True%20Blade/2%20The%20Trials) | 19 |
| [3 The First Step of Many](campaigns/Heroes%20IV/Life%20-%20The%20True%20Blade/3%20The%20First%20Step%20of%20Many) | 17 |
| [4 Seeking the Steel](campaigns/Heroes%20IV/Life%20-%20The%20True%20Blade/4%20Seeking%20the%20Steel) | 10 |
| [5 The Rightful Heir](campaigns/Heroes%20IV/Life%20-%20The%20True%20Blade/5%20The%20Rightful%20Heir) | 28 |

## Heroes IV / Might - Glory of Days Past

| Map | Events and quests |
| --- | ---: |
| [1 A New Way](campaigns/Heroes%20IV/Might%20-%20Glory%20of%20Days%20Past/1%20A%20New%20Way) | 18 |
| [2 A Necessary War](campaigns/Heroes%20IV/Might%20-%20Glory%20of%20Days%20Past/2%20A%20Necessary%20War) | 19 |
| [3 A King's Choice](campaigns/Heroes%20IV/Might%20-%20Glory%20of%20Days%20Past/3%20A%20King's%20Choice) | 12 |
| [4 One Tribe](campaigns/Heroes%20IV/Might%20-%20Glory%20of%20Days%20Past/4%20One%20Tribe) | 18 |

## Heroes IV / Nature - Elwin and Shaera

| Map | Events and quests |
| --- | ---: |
| [1 The Lovers](campaigns/Heroes%20IV/Nature%20-%20Elwin%20and%20Shaera/1%20The%20Lovers) | 15 |
| [2 Mark of the Tiger](campaigns/Heroes%20IV/Nature%20-%20Elwin%20and%20Shaera/2%20Mark%20of%20the%20Tiger) | 36 |
| [3 True Love](campaigns/Heroes%20IV/Nature%20-%20Elwin%20and%20Shaera/3%20True%20Love) | 17 |
| [4 Reflections](campaigns/Heroes%20IV/Nature%20-%20Elwin%20and%20Shaera/4%20Reflections) | 17 |
| [5 Together](campaigns/Heroes%20IV/Nature%20-%20Elwin%20and%20Shaera/5%20Together) | 19 |

## Heroes IV / Order - The Price of Peace

| Map | Events and quests |
| --- | ---: |
| [1 At the Crossroads](campaigns/Heroes%20IV/Order%20-%20The%20Price%20of%20Peace/1%20At%20the%20Crossroads) | 27 |
| [2 An Enemy's Trust](campaigns/Heroes%20IV/Order%20-%20The%20Price%20of%20Peace/2%20An%20Enemy's%20Trust) | 24 |
| [3 The Servant](campaigns/Heroes%20IV/Order%20-%20The%20Price%20of%20Peace/3%20The%20Servant) | 20 |
| [4 The Rainbow Crystal](campaigns/Heroes%20IV/Order%20-%20The%20Price%20of%20Peace/4%20The%20Rainbow%20Crystal) | 14 |
| [5 An Unusual Betrayal](campaigns/Heroes%20IV/Order%20-%20The%20Price%20of%20Peace/5%20An%20Unusual%20Betrayal) | 19 |
| [6 Slave to Fear](campaigns/Heroes%20IV/Order%20-%20The%20Price%20of%20Peace/6%20Slave%20to%20Fear) | 19 |
| [7 To Slay an Immortal](campaigns/Heroes%20IV/Order%20-%20The%20Price%20of%20Peace/7%20To%20Slay%20an%20Immortal) | 21 |
| [8 The Price of Peace](campaigns/Heroes%20IV/Order%20-%20The%20Price%20of%20Peace/8%20The%20Price%20of%20Peace) | 16 |

## The Gathering Storm / Archmage - Masters of Magic

| Map | Events and quests |
| --- | ---: |
| [1 The Isle of Pyre](campaigns/The%20Gathering%20Storm/Archmage%20-%20Masters%20of%20Magic/1%20The%20Isle%20of%20Pyre) | 2 |
| [2 Slart's Fjord](campaigns/The%20Gathering%20Storm/Archmage%20-%20Masters%20of%20Magic/2%20Slart's%20Fjord) | 9 |
| [3 Lambent Plains](campaigns/The%20Gathering%20Storm/Archmage%20-%20Masters%20of%20Magic/3%20Lambent%20Plains) | 2 |
| [4 Mt. Anon](campaigns/The%20Gathering%20Storm/Archmage%20-%20Masters%20of%20Magic/4%20Mt.%20Anon) | 2 |
| [5 Mire of the Dead](campaigns/The%20Gathering%20Storm/Archmage%20-%20Masters%20of%20Magic/5%20Mire%20of%20the%20Dead) | 2 |

## The Gathering Storm / Bard - Another Bard's Tale

| Map | Events and quests |
| --- | ---: |
| [1 Isle of the Dawn](campaigns/The%20Gathering%20Storm/Bard%20-%20Another%20Bard's%20Tale/1%20Isle%20of%20the%20Dawn) | 20 |
| [2 Thunderflash Mountains](campaigns/The%20Gathering%20Storm/Bard%20-%20Another%20Bard's%20Tale/2%20Thunderflash%20Mountains) | 10 |
| [3 Uludin Foothills](campaigns/The%20Gathering%20Storm/Bard%20-%20Another%20Bard's%20Tale/3%20Uludin%20Foothills) | 14 |

## The Gathering Storm / ChaosOrder - Opposites Attract

| Map | Events and quests |
| --- | ---: |
| [1 Into the Jungles](campaigns/The%20Gathering%20Storm/ChaosOrder%20-%20Opposites%20Attract/1%20Into%20the%20Jungles) | 11 |
| [2 Race to the Flame](campaigns/The%20Gathering%20Storm/ChaosOrder%20-%20Opposites%20Attract/2%20Race%20to%20the%20Flame) | 6 |
| [3 Fire and Ice](campaigns/The%20Gathering%20Storm/ChaosOrder%20-%20Opposites%20Attract/3%20Fire%20and%20Ice) | 11 |
| [4 Shadow of Merlion](campaigns/The%20Gathering%20Storm/ChaosOrder%20-%20Opposites%20Attract/4%20Shadow%20of%20Merlion) | 14 |

## The Gathering Storm / Death-Life - A Matter of Life and Death

| Map | Events and quests |
| --- | ---: |
| [1 First Contact](campaigns/The%20Gathering%20Storm/Death-Life%20-%20A%20Matter%20of%20Life%20and%20Death/1%20First%20Contact) | 12 |
| [2 The Hidden Hand](campaigns/The%20Gathering%20Storm/Death-Life%20-%20A%20Matter%20of%20Life%20and%20Death/2%20The%20Hidden%20Hand) | 12 |
| [3 The Dark Path](campaigns/The%20Gathering%20Storm/Death-Life%20-%20A%20Matter%20of%20Life%20and%20Death/3%20The%20Dark%20Path) | 14 |
| [4 The Rescue](campaigns/The%20Gathering%20Storm/Death-Life%20-%20A%20Matter%20of%20Life%20and%20Death/4%20The%20Rescue) | 15 |

## The Gathering Storm / Dogwoggle - Might Makes Right

| Map | Events and quests |
| --- | ---: |
| [1 The Unexpected Prize](campaigns/The%20Gathering%20Storm/Dogwoggle%20-%20Might%20Makes%20Right/1%20The%20Unexpected%20Prize) | 13 |
| [2 Allies Lost](campaigns/The%20Gathering%20Storm/Dogwoggle%20-%20Might%20Makes%20Right/2%20Allies%20Lost) | 15 |
| [3 The Uncivil War](campaigns/The%20Gathering%20Storm/Dogwoggle%20-%20Might%20Makes%20Right/3%20The%20Uncivil%20War) | 13 |

## The Gathering Storm / GatheringStorm - The Gathering Storm

| Map | Events and quests |
| --- | ---: |
| [1 Storm on the Horizon](campaigns/The%20Gathering%20Storm/GatheringStorm%20-%20The%20Gathering%20Storm/1%20Storm%20on%20the%20Horizon) | 9 |
| [2 Up Against a Wall](campaigns/The%20Gathering%20Storm/GatheringStorm%20-%20The%20Gathering%20Storm/2%20Up%20Against%20a%20Wall) | 9 |
| [3 Final Showdown](campaigns/The%20Gathering%20Storm/GatheringStorm%20-%20The%20Gathering%20Storm/3%20Final%20Showdown) | 6 |

## Winds of War / Erutan_Nature - Enough is Enough

| Map | Events and quests |
| --- | ---: |
| [1 Art of Persuasion](campaigns/Winds%20of%20War/Erutan_Nature%20-%20Enough%20is%20Enough/1%20Art%20of%20Persuasion) | 19 |
| [2 The Sacred Vale](campaigns/Winds%20of%20War/Erutan_Nature%20-%20Enough%20is%20Enough/2%20The%20Sacred%20Vale) | 21 |
| [3 Wrath of Nature](campaigns/Winds%20of%20War/Erutan_Nature%20-%20Enough%20is%20Enough/3%20Wrath%20of%20Nature) | 13 |

## Winds of War / Mongo_Might - Barbarian Hordes

| Map | Events and quests |
| --- | ---: |
| [1 Rivals](campaigns/Winds%20of%20War/Mongo_Might%20-%20Barbarian%20Hordes/1%20Rivals) | 15 |
| [2 The Great Wall](campaigns/Winds%20of%20War/Mongo_Might%20-%20Barbarian%20Hordes/2%20The%20Great%20Wall) | 33 |
| [3 Party Crashers](campaigns/Winds%20of%20War/Mongo_Might%20-%20Barbarian%20Hordes/3%20Party%20Crashers) | 9 |

## Winds of War / Mysterio_Order - The Magnificent One

| Map | Events and quests |
| --- | ---: |
| [1 All Clues Lead to Channon](campaigns/Winds%20of%20War/Mysterio_Order%20-%20The%20Magnificent%20One/1%20All%20Clues%20Lead%20to%20Channon) | 17 |
| [2 Search for the Tower](campaigns/Winds%20of%20War/Mysterio_Order%20-%20The%20Magnificent%20One/2%20Search%20for%20the%20Tower) | 20 |
| [3 Magnificent Revenge](campaigns/Winds%20of%20War/Mysterio_Order%20-%20The%20Magnificent%20One/3%20Magnificent%20Revenge) | 17 |

## Winds of War / Spazz_Chaos - To Rule the World

| Map | Events and quests |
| --- | ---: |
| [1 Anduran Foothills](campaigns/Winds%20of%20War/Spazz_Chaos%20-%20To%20Rule%20the%20World/1%20Anduran%20Foothills) | 5 |
| [2 Rusted Desert](campaigns/Winds%20of%20War/Spazz_Chaos%20-%20To%20Rule%20the%20World/2%20Rusted%20Desert) | 7 |
| [3 Frostrift River Pass](campaigns/Winds%20of%20War/Spazz_Chaos%20-%20To%20Rule%20the%20World/3%20Frostrift%20River%20Pass) | 9 |

## Winds of War / Tarkin_Death - Death March

| Map | Events and quests |
| --- | ---: |
| [1 Prelude to Invasion](campaigns/Winds%20of%20War/Tarkin_Death%20-%20Death%20March/1%20Prelude%20to%20Invasion) | 27 |
| [2 Flies in the Ointment](campaigns/Winds%20of%20War/Tarkin_Death%20-%20Death%20March/2%20Flies%20in%20the%20Ointment) | 16 |
| [3 The Hand of Death](campaigns/Winds%20of%20War/Tarkin_Death%20-%20Death%20March/3%20The%20Hand%20of%20Death) | 23 |

## Winds of War / winds_of_war - The Last Bastion

| Map | Events and quests |
| --- | ---: |
| [1 Last Man Standing](campaigns/Winds%20of%20War/winds_of_war%20-%20The%20Last%20Bastion/1%20Last%20Man%20Standing) | 47 |

## Single maps

| Map | Events and quests |
| --- | ---: |
| [Tutorial](single%20maps/Tutorial) | 33 |
| [A Land without a King](single%20maps/A%20Land%20without%20a%20King) | 0 |
| [A Tale of Two Enemies](single%20maps/A%20Tale%20of%20Two%20Enemies) | 0 |
| [Ancestral Home](single%20maps/Ancestral%20Home) | 0 |
| [Bandits of the Rifen Maze](single%20maps/Bandits%20of%20the%20Rifen%20Maze) | 12 |
| [Barbarians from Below](single%20maps/Barbarians%20from%20Below) | 3 |
| [Beebee and the Three Pigs](single%20maps/Beebee%20and%20the%20Three%20Pigs) | 26 |
| [Beyond the lake](single%20maps/Beyond%20the%20lake) | 1 |
| [Boring's Mountain](single%20maps/Boring's%20Mountain) | 5 |
| [Chasing Reptiles](single%20maps/Chasing%20Reptiles) | 4 |
| [Conquest of Four lakes](single%20maps/Conquest%20of%20Four%20lakes) | 0 |
| [Cross Island](single%20maps/Cross%20Island) | 4 |
| [Danger in the Trees](single%20maps/Danger%20in%20the%20Trees) | 15 |
| [Death from Above](single%20maps/Death%20from%20Above) | 4 |
| [Demonary of Doom](single%20maps/Demonary%20of%20Doom) | 10 |
| [Dog Days](single%20maps/Dog%20Days) | 0 |
| [Dungeon Crawl](single%20maps/Dungeon%20Crawl) | 9 |
| [Escape from Biggun's Playground](single%20maps/Escape%20from%20Biggun's%20Playground) | 22 |
| [Field of Life](single%20maps/Field%20of%20Life) | 0 |
| [Fire and Ice](single%20maps/Fire%20and%20Ice) | 8 |
| [Forest Frenzy](single%20maps/Forest%20Frenzy) | 6 |
| [Gold Rush](single%20maps/Gold%20Rush) | 0 |
| [Gory Days](single%20maps/Gory%20Days) | 7 |
| [Griffin's Gold](single%20maps/Griffin's%20Gold) | 8 |
| [Gulf of Nayr](single%20maps/Gulf%20of%20Nayr) | 5 |
| [Harpy Horde (Allied)](single%20maps/Harpy%20Horde%20%28Allied%29) | 4 |
| [Harpy Horde](single%20maps/Harpy%20Horde) | 4 |
| [Head of the Dragon](single%20maps/Head%20of%20the%20Dragon) | 10 |
| [Hell hath no fury](single%20maps/Hell%20hath%20no%20fury) | 9 |
| [Horseplay](single%20maps/Horseplay) | 8 |
| [Ice Age](single%20maps/Ice%20Age) | 0 |
| [In War with the In-Laws](single%20maps/In%20War%20with%20the%20In-Laws) | 14 |
| [Jester's Revenge](single%20maps/Jester's%20Revenge) | 4 |
| [Jungle Fever](single%20maps/Jungle%20Fever) | 1 |
| [Just Another Mine War](single%20maps/Just%20Another%20Mine%20War) | 22 |
| [Knight Time](single%20maps/Knight%20Time) | 0 |
| [Knight's Gauntlet](single%20maps/Knight's%20Gauntlet) | 1 |
| [Land of our Forefathers](single%20maps/Land%20of%20our%20Forefathers) | 0 |
| [Land of the Lamp](single%20maps/Land%20of%20the%20Lamp) | 4 |
| [Last Man Standing](single%20maps/Last%20Man%20Standing) | 2 |
| [Lucky Charm](single%20maps/Lucky%20Charm) | 4 |
| [Mage Realm](single%20maps/Mage%20Realm) | 4 |
| [Magic Middle (allied)](single%20maps/Magic%20Middle%20%28allied%29) | 2 |
| [Magic Middle](single%20maps/Magic%20Middle) | 2 |
| [Magic Plains](single%20maps/Magic%20Plains) | 2 |
| [Manifestations](single%20maps/Manifestations) | 9 |
| [Maranthea's Isle](single%20maps/Maranthea's%20Isle) | 1 |
| [Marauders of the High Seas](single%20maps/Marauders%20of%20the%20High%20Seas) | 6 |
| [Midnight Mayhem](single%20maps/Midnight%20Mayhem) | 0 |
| [Nature's Revenge](single%20maps/Nature's%20Revenge) | 8 |
| [Nefilis's rescue](single%20maps/Nefilis's%20rescue) | 11 |
| [Neutral Colors](single%20maps/Neutral%20Colors) | 0 |
| [Parental Guidance](single%20maps/Parental%20Guidance) | 15 |
| [Petty Claustrophobia](single%20maps/Petty%20Claustrophobia) | 9 |
| [Return of the Devil](single%20maps/Return%20of%20the%20Devil) | 5 |
| [Revolution](single%20maps/Revolution) | 11 |
| [River Crossing](single%20maps/River%20Crossing) | 11 |
| [Rock and a Hard Place](single%20maps/Rock%20and%20a%20Hard%20Place) | 4 |
| [Run! Cronx is coming!](single%20maps/Run!%20Cronx%20is%20coming!) | 2 |
| [Sandstorm](single%20maps/Sandstorm) | 2 |
| [Sanral's Charge](single%20maps/Sanral's%20Charge) | 9 |
| [Sea Politics](single%20maps/Sea%20Politics) | 6 |
| [Search for the Old Heroes 2](single%20maps/Search%20for%20the%20Old%20Heroes%202) | 21 |
| [Search for the Old Heroes](single%20maps/Search%20for%20the%20Old%20Heroes) | 18 |
| [Siren's Song](single%20maps/Siren's%20Song) | 2 |
| [Sisters of Might and Magic](single%20maps/Sisters%20of%20Might%20and%20Magic) | 9 |
| [Six Lords at War](single%20maps/Six%20Lords%20at%20War) | 7 |
| [Skull and Crossbones](single%20maps/Skull%20and%20Crossbones) | 5 |
| [Straight of Sharks](single%20maps/Straight%20of%20Sharks) | 1 |
| [The Beowulf Tales](single%20maps/The%20Beowulf%20Tales) | 17 |
| [The Dragon's Wrath](single%20maps/The%20Dragon's%20Wrath) | 1 |
| [The Great Wumpus Hunt](single%20maps/The%20Great%20Wumpus%20Hunt) | 11 |
| [The Main Road to Victory](single%20maps/The%20Main%20Road%20to%20Victory) | 2 |
| [The Ultimate Mug of Ale](single%20maps/The%20Ultimate%20Mug%20of%20Ale) | 17 |
| [Three Queens](single%20maps/Three%20Queens) | 7 |
| [Turtle Island](single%20maps/Turtle%20Island) | 8 |
| [Unhappy Times](single%20maps/Unhappy%20Times) | 16 |
| [Uninvited Guest](single%20maps/Uninvited%20Guest) | 6 |
| [Valleys of the Damned (Allied)](single%20maps/Valleys%20of%20the%20Damned%20%28Allied%29) | 7 |
| [Valleys of the Damned](single%20maps/Valleys%20of%20the%20Damned) | 7 |
| [War Chest](single%20maps/War%20Chest) | 0 |
| [Wheel-of-Misfortune (Allied)](single%20maps/Wheel-of-Misfortune%20%28Allied%29) | 1 |
| [Wheel-of-Misfortune](single%20maps/Wheel-of-Misfortune) | 1 |
| [Witch Hunt](single%20maps/Witch%20Hunt) | 6 |
| [Wizard City](single%20maps/Wizard%20City) | 0 |
| [Zanfas's Challenge](single%20maps/Zanfas's%20Challenge) | 19 |
