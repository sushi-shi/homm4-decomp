# How a hero grows

**Nobody chooses the class of a hero: the game counts it from the skills.** It is the name of the two strongest families of skills,
brings one gift, and decides what is offered first at the next level. How many skills a hero has decides when something new may come.
This page tells where experience comes from, what is offered at a new level and why, what each class gives, and what a hero can lose
again.

All of it is read in the code and the tables of Complete 3.0, and not played, unless it says so. The number in parentheses is the
function in `heroes4.exe`. "Counted" means that a program went through the files of the maps. Errors with more detail, and how to try
them, are on the [page of errors](bugs.md#heroes-spells-and-artifacts); where a text says something else than the game does, on [that
of the texts](texts-and-effects.md).

## In short

- **Only living heroes get experience, and creatures take nothing away from them.** A hero alone learns no faster than one with an
  army.
- **The strong get more.** After a fight a hero of level 20 gets about twice as much as one of level 9 beside him or her.
- **A higher difficulty makes experience dearer**: at Champion a fight brings a third of what it brings at Intermediate.
- **A new family of skills is offered when the hero has six levels of skill for each family that he or she has.** For a hero from the
  tavern that is on the way to level 6, 12, 18 and 24.
- **A second family needs two levels before it makes a new class.** The first one changes nothing.
- **Whoever has a class of two families never goes back to a basic class**, but may change to another pair, and back.
- **Heroes of computer players mostly keep the class they began with**, by an error, and so go without its gift.
- **Death costs no level and no skill.** Heroes are lost for good only by dismissal, or if the winner has no town for prisoners.

## Where experience comes from

| Source | How much | |
| :-- | :-- | :-- |
| A fight won | the worth of the enemy's losses; a hero counts (level + 1) · 100 | `0x007FE8A0`, `0x00730890` |
| Passing a neutral army unseen, with Advanced Stealth or better | a quarter of what the army is worth, for each living hero, once for each army | `0x00546050` |
| Learning Stone, Battle Academy in a town | 1,000, each once for each hero | `0x0041A4F0`, town |
| Dream Teacher | 500 for the first, 1,000 for the second, 1,500 for the third, and so on, counted for each hero | `0x0046E470` |
| Treasure chest | 1,000, 1,500 or 2,000 gold (30 percent each), or as much experience less 500; an artifact in the last 10 percent | `0x00475740`, `0x00475400` |
| Tree of Knowledge | one level for 2,500 gold or 5 gems; which of the two is drawn at the start | `0x00476350` |
| Coliseum of Might, Coliseum of Magic | one level for one hero, who fights alone against black or faerie dragons worth his or her own (level + 1) · 100 | `0x0043B590`, `0x005EA0E0` |
| A script of the map | any number, or whole levels. It can never take some away | `0x0082DAA0`, `0x0082E0B0` |

A quest gives experience only by such a script.

**The difficulty.** For a human player the experience of a fight, and of an army passed unseen, is divided by 0.67, 1, 1.5, 2 or 3,
from Novice to Champion. It is the same number by which neutral armies grow. So a stronger army at Champion brings what the weaker one
brings at Intermediate, and not more. Places and chests are not divided, and so they weigh more at a high difficulty. Computer players
always get the whole. (`0x007F4520`)

**What counts in a fight.** Only the losses of the loser, never one's own. An army that flees or surrenders still brings the creatures
that it has lost, but nothing for its fallen heroes, because these live again. An enemy who gives up before the fight brings nothing.
Resurrection and Necromancy come before the sharing. In a fight for a town the winner's fallen heroes are alive again by then, too, and
get their part; elsewhere the dead go empty.

### How it is shared

- After a fight each living hero has a part of (level + 2). With level 1 and level 10 together that is 3 to 12. (`0x00641310`)
- A chest is shared in equal parts.
- Places, scripts and passing unseen give each hero the whole; nothing is shared.
- What a hero cannot take because of a limit goes to the others. If nobody lives who can take it, it is lost.

### The table of levels

Each step is a fifth longer than the one before, in full hundreds. The numbers are the whole experience that a level needs.
(`0x0072B4E0`)

| Level | Experience | Level | Experience | Level | Experience | Level | Experience |
| --: | --: | --: | --: | --: | --: | --: | --: |
| 2 | 1,000 | 9 | 12,900 | 16 | 51,700 | 23 | 186,900 |
| 3 | 2,000 | 10 | 16,000 | 17 | 62,200 | 24 | 224,300 |
| 4 | 3,200 | 11 | 19,700 | 18 | 74,800 | 25 | 269,100 |
| 5 | 4,600 | 12 | 24,100 | 19 | 89,900 | 28 | 464,400 |
| 6 | 6,200 | 13 | 29,300 | 20 | 108,000 | 30 | 668,100 |
| 7 | 8,100 | 14 | 35,500 | 21 | 129,700 | 40 | 4,124,300 |
| 8 | 10,300 | 15 | 42,900 | 22 | 155,700 | 70 | 977,845,500 |

Level 70 is the last. Nothing happens beyond it.

### Limits

A map can set a highest level for each player. It is a limit for experience, not only for the level: a hero gets just as much as the
level needs, and a message says so once. The rest is gone, or after a fight or from a chest it goes to the others in the army.

- Of the 106 single maps only "Seven Steps To Glory" has one, 99, and that is no limit at all. (counted)
- Of the 70 maps of the campaigns 57 have one, always for the human player and never for the enemies. (counted)

| Campaign | Highest level on its maps, in their order |
| :-- | :-- |
| Chaos | 12, 18, 23, 28, none |
| Death | 12, 18, 24, 30, none |
| Life | 18, 25, 30, 33, none |
| Might | 12, 20, 25, none |
| Nature | 15, 22, 28, 32, none |
| Order | 15, 20, 15, 20, 30, 30, 36, none. The two halves of the story take turns, so it falls for nobody |
| The Gathering Storm, from "The Isle of Pyre" on | 12, 18, 22, 26, 30 |
| from "Isle of the Dawn" on | 18, 25, 30 |
| from "Into the Jungles" on | 15, 25, 30, none |
| from "First Contact" on | 18, 25, 32, none |
| from "The Unexpected Prize" on | 18, 28, none |
| from "Storm on the Horizon" on | none |
| Winds of War, the five that lead to the last | 15, 22, 28 each |
| Winds of War, "Last Man Standing" | none |

What becomes of a hero who arrives above the limit is told in [From one scenario to the
next](../formats/campaigns.md#what-the-maker-can-set-and-whether-the-game-keeps-to-it).

## A new level

A level gives 10 more hit points, a tenth more of the damage of level 1, and one skill out of at most three that the game offers.
(`0x0072AA10`)

There are nine families, each with a primary skill and three others, and five masteries of each skill. A hero can have five of the nine
families at most.

### How the three are chosen

1. **The first two** are the next step of a skill in a family that the hero has. The families of the class come first, and if the class
   has two, each gets one of the two offers. Within that, chance decides evenly. (`0x0072B010`)
2. **Combat comes by itself at every third level**, for every class, the mage as well as the knight: at the step to level 4 for the
   first time, and then three levels after the last time that it was among the offers. It takes the third place.
3. **Otherwise the third place asks for the breadth of the hero.** Add up the levels of all skills, the primary ones too. If they are fewer than six for each
   family, the third offer is one more step of a family that the hero has, now also of one outside the class. If they are six or more
   for each, it is a new family.
4. If two offers stand and no third can be found by this rule, there are only two. It is no error if the window shows two skills.
5. If places are still open, the weights of the class decide over everything that the hero could learn.

So the second family comes when the hero has six levels of skill, the third at 12, the fourth at 18, the fifth at 24. Heroes from the
tavern have two at the start (the Barbarian three): the second family stands among the offers from the step to **level 6** on (the
Barbarian: 5), at each level until it is taken, except where Combat has the third place. If Combat came first and was taken, it is
already the second, and the next comes at 12. A hero who takes a skill at a hut or an altar gets there earlier with the levels, but
needs six more for each new family.

**What makes a new family more likely: only the class.** The town, the alignment and what the enemies have do not count. These are the
weights of the basic classes; a 2 comes twice as often as a 1, and an empty field only if nothing else is left. (table of the classes,
`0x0072A770`)

| Class | Tactics | Combat | Scouting | Nobility | Life | Order | Death | Chaos | Nature |
| :-- | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: | :-: |
| Knight | has it | 2 | 1 | 1 | 2 | 1 | | | 1 |
| Priest | 1 | 1 | 1 | 2 | has it | 2 | | | 2 |
| Lord | 1 | 2 | 1 | has it | 1 | 2 | 1 | | |
| Mage | 1 | 1 | 1 | 1 | 2 | has it | 2 | | |
| Death Knight | has it | 2 | 1 | 1 | | 1 | 2 | 2 | |
| Necromancer | 1 | 1 | 1 | 1 | | 2 | has it | 2 | |
| Thief | 1 | 2 | has it | | | | 1 | 2 | 1 |
| Sorcerer | 1 | 1 | 1 | 1 | | | 2 | has it | 2 |
| Archer | 1 | has it | 2 | 1 | 1 | | | 1 | 2 |
| Druid | 1 | 1 | 2 | 1 | 2 | | | 2 | has it |
| Barbarian | 1 | has it | 2 | | | | | | |

So a Knight does not meet Death or Chaos Magic at a new level, and a Barbarian no magic at all, as long as the class stays. A hut, an
altar or a school brings them all the same.

### What is never offered

- A step whose requirements the hero lacks. The other skills of a family need the primary one: Basic for the first two steps, Advanced
  for the next two, Expert for the last. In magic it is stricter, and Stealth needs as much Scouting as it has itself. The primary
  skill needs the others in turn from Expert on, in magic from Advanced on. Only Combat needs nothing. (`0x00853F00`; where the texts
  say it otherwise: [texts and effects](texts-and-effects.md#skills))
- The first step of a skill that the map forbids. The further steps of a skill that a hero has are never forbidden.
- A sixth family.

### The first spell

The first step in a school of magic gives a spell, unless the hero knows one of these already. (`0x00730A30`, `0x00556D80`)

| School | One of |
| :-- | :-- |
| Life | Bind Wound, Bless, Spiritual Armor |
| Order | Blur, Precision, Magic Fist |
| Death | Curse, Poison, Raise Skeletons, Disrupting Ray |
| Chaos | Bloodlust, Sparks, Fire Aura, Haste, Magic Arrow |
| Nature | Speed, Stoneskin, Summon Leprechaun, Summon Sprite, Summon Wolf |

And whoever has both Nature Magic and Demonology gets the spell for a demon with each mastery that both have reached: Imp, Cerberus,
Ice Demon, Venom Spawn, Devil. It does not matter which of the two came first.

### Computer players

They are offered the same. They take Combat as long as they have less than one step of it for three levels, then Magic Resistance as
long as they have less than one for six, and leave the rest to chance. (`0x0072BCA0`) So they take Combat whenever it comes by itself.
No other plan stands behind it, neither for the class nor for the army. The same choice is made for the levels that a map gives to any
hero, and for a player who does not answer in a network game.

**And their heroes do not get the new class.** The game looks for it only if somebody was asked. A Knight of theirs with much Life
Magic stays a Knight, and has nothing of the Crusader. The class comes only at an altar, a school, a university or a hut, after a
script for the army, or after passing an army unseen. (`0x0072BCA0`, `0x00730A30`) Heroes whom a map places at a high level have the
right one.

## Heroes from the tavern

Always level 1, always a basic class, with these skills at Basic. (`0x00989440`)

| Class | Skills | Town |
| :-- | :-- | :-- |
| Knight | Tactics, Defense | Life |
| Priest | Life Magic, Healing | Life |
| Lord | Nobility, Estates | Order |
| Mage | Order Magic, Enchantment | Order |
| Death Knight | Tactics, Offense | Death |
| Necromancer | Death Magic, Occultism | Death |
| Thief | Scouting, Stealth | Chaos |
| Sorcerer | Chaos Magic, Conjuration | Chaos |
| Archer | Combat, Archery | Nature |
| Druid | Nature Magic, Herbalism | Nature |
| Barbarian | Combat, Melee, Magic Resistance | Might |

- **Prices.** The two of the town cost 1,500, those of the two neighbours 2,000, the opposed ones are not to be had, and the Barbarian
  neither. In a Stronghold the Barbarian costs 1,500, the other fighters 2,500, and no caster comes. A tavern on the map has everybody
  for 2,000. (`0x007373E0`)
- One hero in seven days for each tavern.
- The Barbarian begins with three skills, all others with two. That is a whole level more.
- The faces that were used least come first. When all have had their turn, they come back under other names. (`0x006681E0`)
- A computer player hires only while it has fewer than two heroes in the first week, three in the second, and four later.
  (`0x004880F0`)

## Places that teach

| Place | What | Price | How often | |
| :-- | :-- | --: | :-- | :-- |
| Magic University, War University; Seminary or University in a town of Life or Order | four skills other than the primary ones, drawn at the start. If the hero lacks something for one, the window offers that first, up to the primary skill | 2,000 for each step | until the hero knows all four | `0x0083E470` |
| School of Magic, School of War | one of two primary skills, Basic | 2,000 | one for each hero | `0x00819560` |
| Witch's Hut, Beastmaster's Hut | one primary skill, Basic: magic at the one, no magic at the other | free | each hero | `0x00670940` |
| Altar of a family | its primary skill at Basic, or for a hero who has it a step of the family, by chance | free | one hero, then it is gone | `0x0042D830` |
| Library, Veteran's Guild | a step of a skill that the hero has, by chance: magic at the one, no magic at the other | 2,000 | once for each hero | `0x008C9FD0` |
| A script | a skill with all that it needs, or some steps | | | `0x0082AB90`, `0x0082B530` |

- **The universities are the only place with a real choice.** With gold, a hero gets there step by step what no level would offer.
- What they teach counts among the levels of skill. So a hero who studies much is offered the next family sooner.
- All of them keep to the five families. An altar destroys nothing if nobody can use it, unless you say yes. For a computer player it
  is gone in any case.
- **A scroll or a book teaches nothing.** A hero casts its spells as long as he or she wears it: from a scroll without the skill for
  it, from a book only with it.
- Computer players never learn at the Library and the Veteran's Guild, and may take both skills of a school.
  ([errors](bugs.md#computer-players))

## Classes

The game adds up the levels in the families of each class and takes off one for a class of two, and three for the Archmage. The
heaviest class wins, but only if it is heavier than the one that the hero has. (`0x00737D30`, `0x00737DF0`, `0x0072B670`) From this
follows:

- **One level in a second family is a draw, and nothing changes. The second level brings the class.** This holds at a new level, at the
  altar and in the school.
- The hero changes to another pair when a third family has more levels than the weaker one of the pair. As this can happen again and
  again, a hero can come back to an earlier class.
- Nobody goes back to a basic class.
- **An Archmage needs two schools and three levels in others beside them**; one third school is enough. Then only a pair with a family
  other than magic can weigh more. It takes there at least one level less than all schools but the strongest have together.
- The class decides which families come first at the next level. So a class that has come is likely to stay.

The new class changes the gift and the offers. It does not change the look of the hero, on the map and in combat, nor the alignment,
which counts for the morale of the army: a Knight who becomes a Reaver still belongs to Life.

| Class | Families | What the class gives |
| :-- | :-- | :-- |
| Knight, Priest, Lord, Mage, Death Knight, Necromancer, Thief, Sorcerer, Archer, Druid, Barbarian | one | nothing |
| General | Tactics, Combat | all friends: morale +1 |
| Field Marshal | Tactics, Scouting | all friends: attack +10% |
| Lord Commander | Tactics, Nobility | all friends: morale +2 |
| Crusader | Tactics, Life | highest morale for the hero ¹ |
| Illusionist | Tactics, Order | Create Illusion and Phantom Image +20% |
| Reaver | Tactics, Death | Bloodlust: melee damage +25% |
| Pyromancer | Tactics, Chaos | Fire Shield |
| Warden | Tactics, Nature | all friends: defense +10% |
| Ranger | Combat, Scouting | can shoot; ranged attack +50% |
| Warlord | Combat, Nobility | melee attack +50% |
| Paladin | Combat, Life | Death Ward |
| Battle Mage | Combat, Order | Magic Fist and Ice Bolt +20%, and knows Magic Fist |
| Assassin | Combat, Death | Haste: speed and movement +3 |
| Fireguard | Combat, Chaos | Fire Resistance |
| Beastmaster | Combat, Nature | Summon Wolf +20%, and knows it ² |
| Guildmaster | Scouting, Nobility | melee attack can stun |
| Prophet | Scouting, Life | Spiritual Armor: defense +25% |
| Seer | Scouting, Order | sees 2 squares farther |
| Ninja | Scouting, Death | poisonous attack |
| Fire Diviner | Scouting, Chaos | spells of fire +20% ¹ |
| Bard | Scouting, Nature | highest luck for the hero |
| Cardinal | Nobility, Life | 5 percent more of the dead come back with Resurrection |
| Wizard King | Nobility, Order | attack brings Misfortune ¹ |
| Dark Lord | Nobility, Death | attack brings Sorrow ¹ |
| Witch King | Nobility, Chaos | attack brings fear |
| Beast Lord | Nobility, Nature | Summon Wolf and Summon White Tiger +20%, and knows Summon Wolf ² |
| Monk | Life, Order | Chaos Ward |
| Dark Priest | Life, Death | attack drinks life |
| Heretic | Life, Chaos | no ward helps against him or her |
| Summoner | Life, Nature | summons more each day ¹ |
| Shadow Mage | Order, Death | Blur: ranged defense +50% |
| Wizard | Order, Chaos | each spell costs 2 points less |
| Enchanter | Order, Nature | all summoning +20%, illusions too |
| Lich | Death, Chaos | attack can age |
| Demonologist | Death, Nature | demons +50% |
| Warlock | Chaos, Nature | 10 more spell points, and 1 more each day |
| Archmage | all schools of magic | every spell with a number +20% |

¹ The text says something else: [texts and effects](texts-and-effects.md#classes-of-heroes). ² The spell is not in the text. It is in
the book as long as the class stays.

The gift is built like an artifact that nobody sees (`0x00664A20`, `0x00665F90`). So it adds to worn artifacts, and it is gone at once
with the class.

**An error.** At the Witch's Hut the game does not look for the class. A hero who would be an Archmage by the new school becomes one
only at the next skill. The Beastmaster's Hut has the same gap, but there it never shows, because one level makes no pair.
(`0x00670940`)

## Numbers that grow

| | At level 1 | Grows by | |
| :-- | :-- | :-- | :-- |
| Hit points | 100 | 10 for each level | `0x0072A180` |
| Damage | 16 to 24 | a tenth of that for each level; attack comes on top | `0x0072A040`, `0x0072A0E0` |
| Attack | | Melee and Archery; a point gives 10% in melee and **7% when shooting** | `0x00732090` |
| Defense | | Combat; a point gives 10% | `0x00731FF0` |
| Speed | 6 | gems, camps, artifacts, never by a level | `0x0072A270` |
| Movement in combat | the same for all | artifacts and spells, never by a level | `0x0072A260` |
| Spell points | 10 | 10 for each step of Healing, Enchantment, Occultism, Conjuration and Herbalism | `0x00729FF0` |
| Spell points back each day | 2 | 2 for each of these steps | `0x0072DA20` |

All wounds of a living hero are healed every morning.

**What stays for good:**

| Place | Gain | |
| :-- | :-- | :-- |
| Training Grounds; Thieves Gauntlet and Wrestling Pits in a town | attack +3 | `0x00474760` |
| Arena; Arena of Honor in a town | defense +3 | `0x0042F150` |
| Sacred Fountain; Sacred Grove in a town | spell points +3 | `0x00468AD0` |
| Mercenary Camp | speed +1 | `0x004482D0` |
| Ruby of Offense | attack +6 | `0x006BFFE0` |
| Sapphire of Defense | defense +6 | same |
| Opal of Magic | spell points +6 | same |
| Emerald of Speed | speed +2 | same |
| A script of the map | any of them, up or down, for good or for a time | `0x0081DD80` |

Each place helps each living hero once, and a second place of the same kind helps again. A gem goes to one hero, and it can be a dead
one. **No potion gives anything for good**; that of Immortality waits until it is needed. Luck and morale from places last until the
next fight.

## What a hero can lose

- **By death in a fight won:** nothing but time. The hero lies in the army, gets no experience and lives again in a town, or in a
  Sanctuary. (`0x00803660`, `0x0089A1C0`)
- **By flight or surrender:** nothing; the fallen heroes live again. A hero makes the surrender dearer by 500 and 500 more for each
  level. (`0x00731BE0`)
- **By defeat:** all artifacts, and the freedom. The heroes sit in the nearest town of the winner, healthy, and keep level and skills.
  They come free when somebody of their team takes the town. (`0x007FDE50`, `0x00897790`)
- **For good:** if the winner has no town, or if it is a neutral army and the fight was not for a town. So a defeat by creatures of the
  wild costs more than one by a player. The heroes of a neutral army that loses are gone, too.
- **By dismissal:** the hero is gone, and the artifacts lie on the ground.
- **From map to map in a campaign:** level, skills, spells and lasting gains stay. What was visited is forgotten, so the places of the
  next map help again, and the Dream Teacher begins with 500. Combat comes soon among the offers, because the game does not know when
  it was the last time. What can get lost is in [From one scenario to the
  next](../formats/campaigns.md#what-a-player-loses-without-a-word).

No level and no skill is ever taken away on a map, except by a limit at the next one.

## What follows for a player

1. To get a second family early, take steps, whichever: only their number counts. To get a certain one, look at the table of the
   weights.
2. Two levels in the second family are enough for the class. Whoever only wants the gift can stop there.
3. Whoever does not want Combat still sees it every third level. It takes the place of a new family at that level.
4. One hero who fights alone gets all the experience. A second one of the same level halves it; a weak one beside a strong one takes
   little, and learns little.
5. Leave the places that give a level (Tree of Knowledge, Coliseum) for later. They give a level, whatever it costs by then: at level 5
   that is 1,600, at level 20 it is 21,700. Learning Stones are worth most in the first days.
