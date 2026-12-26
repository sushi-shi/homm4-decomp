# What the texts promise and what the game does

[Source guide](README.md)

The texts of Heroes IV Complete 3.0 against its code. Every text of a skill, a class of heroes, an artifact, a spell, a creature, an
ability, a building or a place on the map that promises a number or an effect was compared with the function that gives it. Here stand
only those that differ. All of it is read in the reconstructed source and in the tables of `text.h4r`, not played. What matters to a player is on [the page of the errors](bugs.md), too.

| Kind | Compared | Differ |
| --- | ---: | ---: |
| Skills, 36 with five masteries each | 180 texts | 2 |
| What a mastery is required for | 124 sentences | 15 |
| Classes of heroes | 48 | 7 |
| Artifacts with an effect | 215 | 35 |
| Artifacts without one | 40 | all, but none can be found |
| Spells and what potions do | 192 | 7 |
| Creatures and abilities | 78 and 78 | 9 |
| Buildings of the six towns | 124 | 4 |
| Places on the map | 78 kinds | 26 |
| Help lines of the windows | 14 with a promise | 0 |

Of the schools, the portals, the quests and the Mana Vortex on the map only the numbers were compared. A text that is only vague ("some",
"a chance") is left out if the code does something of that kind.

**Older versions as witnesses.** None of these descriptions was changed between 2.2.2 and Complete. The text of 1.1 promised 5% for the
Statesman's Medal and 10 wood for the Sulfur Vein. So the authors found the first error and corrected the text, but not the same one of
the Ankh of Life; and the message of the Sulfur Vein became wrong by a correction. Six artifacts were corrected in the program instead:
[the tables and texts](versions.md#the-tables-and-texts).

One point of attack or defense in a text is a tenth in the code. A yard of the battlefield is three cells, so a cell is a foot. A point of
movement is 100 on the map and 300 in combat.

## Skills

| Skill | The text | The game |
| --- | --- | --- |
| Grandmaster Melee | divides the natural defense of creatures by 4, as Master does | by 6. The defense never falls below 10, so only a defense above 40 shows it: the Megadragon has 50, and 10 are left, not 12.5 |
| Advanced Pathfinding | half a point less for each step on bad ground | right on the map; in combat it helps no more than Basic |

Fifteen sentences "It is required to learn ..." name a mastery that is not the one the game asks for:

| The text of | says it is required for | what the game asks for |
| --- | --- | --- |
| Master Combat | Grandmaster Melee | Expert Combat is enough |
| Expert Pathfinding | Grandmaster Scouting | Master Pathfinding |
| Master Healing, Master Spirituality | Grandmaster Life Magic | Grandmaster in both |
| Master Enchantment, Master Wizardry | Grandmaster Order Magic | Grandmaster in both |
| Master Occultism, Master Demonology | Grandmaster Death Magic | Grandmaster in both |
| Master Conjuration, Master Pyromancy | Grandmaster Chaos Magic | Grandmaster in both |
| Master Herbalism | Grandmaster Nature Magic | Grandmaster Herbalism |
| Advanced Spirituality | Master Life Magic | Expert Spirituality |
| Advanced Wizardry | Master Order Magic | Expert Wizardry |
| Advanced Demonology | Master Death Magic | Expert Demonology |
| Advanced Pyromancy | Master Chaos Magic | Expert Pyromancy |

## Classes of heroes

| Class | The text | The game |
| --- | --- | --- |
| Summoner | creatures worth 20 more points of experience each day | 10 more |
| Crusader | always has maximum morale | under Sorrow the worst morale |
| Wizard King, Dark Lord | the melee attack brings Misfortune, or Sorrow | shooting does it, too |
| Beastmaster, Beast Lord | 20% more for Summon Wolf, and for the Beast Lord also for Summon White Tiger | they know Summon Wolf, too, without having learned it |
| Fire Diviner | all spells of fire are 20% stronger | not Fire Aura: the table of the spells does not mark it as fire |

The skills that a class is "most likely" to be offered agree with the table of weights for all 48.

## Artifacts

| Artifact | The text | The game |
| --- | --- | --- |
| Angel's Blade | all friends do 50% more damage to creatures of Death | nothing; its attack and defense work |
| Ankh of Life | 5% more resurrection; without the skill as Basic Resurrection (20%) | 10% in both cases |
| Necklace of Charm | without the skill as Basic Charm (15%) | 5% |
| Statesman's Medal | without the skill as Basic Diplomacy (30%) | 10% |
| Breeze the Falcon | 2 more scouting | 1 more |
| Dragon Scale Shield | 30% more defense for all creatures | 25% |
| Flaming Sword | 30 points of fire damage, 3 more for each level | 40 and 4 |
| Logbook of the Master Sailor | 25% more movement at sea, and 20% for a hero with Seamanship | 50%; the 20% go to all friendly creatures, with or without the skill |
| Staff of the Witch King | all damaging spells of Chaos do 50% more | not Fireball, the only one that its list leaves out |
| David's Sling | friendly creatures do 50% more ranged damage to level 4 | twice the damage |
| Arrow of Slaying | gives "the Slayer ability", which as a spell is 50% more | twice the damage |
| Ring of Flares | all spells cost 2 spell points | they cost 2 points less |
| Wand of Fireballs | begins each combat with 8 spell points | with 6 |
| Wand of Healing | begins each combat with 2 spell points | with 4 (Heal costs 3) |
| True Gryphonheart Blade | only a Gryphonheart can use it in battle | everybody can |
| Victory Banner (never appears) | morale for friendly creatures within 3 yards | for the whole army |
| The four parts of the Statue of Legion (never appear) | can be joined | nothing asks for it |
| Orb of Summoning (never appears) | for Nature, against Order and Death | for Order, against Chaos and Nature |
| Orb of Summoning, Vampiric Amulet (never appear) | forbid all other spells; the opposed creatures lose 1 point of speed | forbid nothing; they lose 2 |

**"All friendly targets".** In these texts it means the creatures alone. No hero gets anything, not even the one who carries it: Cape of
Protection, Helm of Command, Mullich's Helm of Leadership (the speed; the morale is for all), Badge of Courage, Axe of Legends, Crusader's
Mace, Sword of the Gods, Warlord's Ring, Ring of Protection, Steadfast Shield, Adamantine Shield, Dwarven Shield. The Ring of Speed works
for the creatures and its bearer, but not for the other heroes. Morale, luck and the immunities against Blind, Forgetfulness, spells of the
mind and Dispel do reach all heroes.

**Texts without any effect.** The Holy Crown, the Book of Enchantment, the Rod of Chaos, the Shield of Resistance, the parts of all divine
artifacts, the Blowgun, the Hiking Boots, the Ranger's Moccasins and the Padded Helm. The game never places one of them; see
[what was cut](cut-features.md#artifacts).

## Spells

| Spell | The text | The game |
| --- | --- | --- |
| Displacement | moves the target 2 yards | up to 8 feet, that is 2 yards and 2 feet |
| Quicksand | the size goes by the level of the caster | 20 cells whatever the level; only Nature Magic adds to it |
| Armageddon | all targets on the battlefield | not the one who casts it |
| Divine Intervention, cast on the map | brings dead heroes back | leaves them out; only in combat it can |
| Strength (the potion and the fountains give it) | 25% more melee damage | ranged damage, too |
| Binding | any action but an attack frees the target | only a move does; who holds it may wait or defend |
| Heal | cures Poison and Plague | Stun as well |

Demon Fire, "same as the Fireball spell", is exactly that: its own row in the table, with less power, is never used.

## Creatures and abilities

| Creature or ability | The text | The game |
| --- | --- | --- |
| Regeneration | heals all wounds | 50 points of damage in each turn. That is enough for the troll (45 hit points), not for the Dark Champion (200), whose wounds "rapidly fade away" |
| Evil eye | Curse, Disrupting Ray, Slow, Sorrow, Weakness, Magic Leech or Misfortune | never Magic Leech; Fatigue and not Slow; also Cancellation, Cowardice and Forgetfulness |
| Random Harmful Spells | a spell of Chaos or Death | Cowardice and Forgetfulness are spells of Order |
| Terror; nightmare | the enemy loses one turn | two turns, as the text of the spell says |
| Aging | has a chance to age the enemy | always, unless the enemy resists |
| Bone dragon | the short text says Terror | Fear, as the long text says |
| Cave Dweller | turns into stone in the light of the sun | the game has no such ability |

## Buildings

| Building | The text | The game |
| --- | --- | --- |
| Great Library | all Institutes of Magic of the player have spells of level 5 | the others get them only when something is built there |
| Festival of Life | 25% more creatures in the other Strongholds | in towns of every kind |
| Undead Transformer | creatures of level 4 become vampires | Faerie Dragons and Black Dragons become Bone Dragons |
| Arsenal | names what it sells | leaves out the Shield |

## Places on the map

What each place gives, to whom and how often is on [a page of its own](places.md).

| Place | The text | The game |
| --- | --- | --- |
| Fountain of Strength, Fountain of Vigor, Pool of Power | the dialog shows 20% | 25% |
| Spring of Speed | the dialog shows 2 points | 3 points |
| Magic Well, Fountain of Magic, Magician's Pool, Scarlet Swan Lake | bring the spell points up to 35, 50, 65 or 80% of the maximum | add so much to those that the hero has |
| Buoy | luck and morale | morale |
| Idol of Fortune | luck and morale | one of the two, by chance |
| Sulfur Vein | "It requires 4000 gold and 20 wood", when the player has too little | 10 wood, as its other texts say |
| Medicine Wagon | a potion or two | two or three |
| Cartographer | the text of a tower that one climbs | its own text is never shown |
| Tavern on the map | "It generally takes another seven days" | one night, if the tavern has stood for a week |
| Trough | the dialog shows 7 points of movement | 7.5 |
| Brimstone Lodge and the four like it | the dialog shows 2 points of movement | nothing today, 2 on each of the next six days |
| Sea Sanctuary | says nothing about a price | 200 gold a day, as on land |
| Mana Vortex | "You have already used" it | somebody has, perhaps another player |
| Temple | can be desecrated, which changes the morale | cannot |
| Stagecoach, Toll Gate, Victory Flag | a fast ride, a toll, morale | the game has no such places |
