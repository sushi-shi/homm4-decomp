# How the computer plays, and what goes wrong

**The plan of the computer players is good, and many of the numbers it works with are wrong.** They look at the whole map, try every
fight in advance, and weigh danger against gain. But several things that decide a game of Heroes IV count for nothing with them: the
magic of a hero, a good part of the places on the map, the quarrels in a mixed army, the walls of a town. This page tells how they
judge a place, an army and a spell, what of it works, and what one sees of it in a game.

All of it is read in the code and the tables of Complete 3.0, and not played, unless it says so. The number at the end is the
function in `heroes4.exe`. The errors with more detail, and how to try them, are on the
[page of errors](bugs.md#computer-players).

## In short

- **A hero's magic never counts** in the worth of an army. A great mage alone looks weak to them.
- **They play combat by calculation, without surprises**, and never cast 16 of the spells. In quick combat others are missing.
- **Their forecast of a fight is often wrong**: for creature banks, for towns with walls, for Mass Curse and some artifacts.
- **For about twenty kinds of places they never set out**, quests and the Tree of Knowledge among them. Some others have a value that
  comes out as 0.
- **The difficulty changes little of their thinking.** It gives them more income (not always) and stronger armies against neutral
  ones. Only in combat do they also look farther ahead from Advanced on.

## A turn on the map

1. They see which of their towns an enemy can reach, and try the fights. A threatened town hires what it can pay until it would hold.
2. They gather new armies in towns with an empty garrison: at most 2, 3 or 4 armies on a small, middle or large map.
3. The armies move, the weakest first. For each place in reach they add up what lies there and near it, divide by the way, and take
   off the danger to the army. The best place wins. The old goal has a small advantage, so that they do not change their mind all
   the time.
4. An army looks first at what it can reach today. Only if nothing there has a value does it look two days farther, up to five
   times. The last army, and one in need, looks at the whole map.
5. At the end they build, hire, and every fifth day send caravans.

**What works:** the search for the way, the threat to towns, and the order of the steps. **What one sees:** armies that clean up near
home for a long time, because a small thing today comes before a big one the day after tomorrow.

The first army of the day that explores counts an unknown cell as 10,000, any other army as next to nothing. So one of them explores,
and the others do not.

## What an army is worth

A creature counts by the experience that one gets for it: a peasant hardly anything, a gargantuan 800, a megadragon 1,500. A hero
counts by attack and defense: the root of the damage times the hit points, each with its bonus. Luck, morale and Tactics raise the
sum a little.

- **Spells do not count.** There is a place for them in the sum, and nothing ever fills it. (`0x007309D0`) So an army led by a
  mage gets the second choice of creatures, and the loss of the mage is no great loss to them.
- **They do not see that a mixed army loses morale.** It counts only for creatures that have a bonus to their morale already.
  For heroes it is right. (`0x00652450`) So one meets armies of creatures that hate each other.
- When two armies meet, the stronger one gets the best seven groups, and at most two heroes stay together.

## What they expect of a fight

They run a quick combat in their head, with copies of both armies. The gain is the enemy's worth, the experience and what Necromancy
raises. Against neutral armies their own losses are taken off. A lost fight counts as minus 500,000. What they are ready to lose is
much: about 95 percent of the army, on the way and at the goal together, if the goal is worth it. When they ask whether a town of
theirs would hold, each side gets 85 to 115 percent of its strength by chance, so that the same threat can count or not.

The combats of computer players with neutral armies go the same way in earnest. There they strike with 1, 1.3, 1.37, 1.44 or 1.5 times
their strength, from Novice to Champion. (`0x00479000`) Against you there is no such bonus.

- **Creature banks look much stronger than they are.** For the forecast the guards get an army of the *attacker*. So it takes the
  fight for one between players, without the bonus, and with an advantage for the defender. (`0x0064B7E0`, `0x0064B9B0`) One sees
  banks that nobody touches, beside armies that take every mine and dwelling.
- **They forget that a bank grows** and count the reward of the first day.
- **Walls, Tactics and spells for the defense are worth nothing** in quick combat, [and more](bugs.md#quick-combat). They attack a
  castle as readily as a village.
- **Some things have no effect in quick combat:** the further attack of the Sword of Swiftness and the Bow of the Elf King
  (`0x00847410`), and Mass Curse and Defender, which lack a mark in the table of the spells (`0x00848090`).

## What a place is worth

In gold, or what is equal to it. To compare: ten gargantuans count as 8,000.

| Place | Counted as | |
| :-- | :-- | :-- |
| Town of an enemy | 1,000,000 | above all else, if the fight can be won |
| Own town in great danger | 1,000,000, divided by the number of towns | |
| Other own town | what the army can hire there; next to nothing if that is less than a quarter of the army | |
| Enemy army | the gain of the fight | |
| Mine | three days of what it gives | little |
| Dwelling that is not theirs | **14 weeks** of what it gives | far too much (`0x0043ED90`) |
| Windmill and the like | 1.2 weeks of what it gives | |
| Material, chests, campfires | what lies there; a chest 1,350 | |
| Artifact | at least 250 | [shields and light armor wrongly](bugs.md#on-the-map) |
| Creature bank | reward less losses | see above |
| Keymaster's tent | 3,000 | |
| Obelisk | a relic, divided by the obelisks seen and one more | the wrong way round (`0x0044A430`) |
| Prison | the hero and 1,500 | |
| Stables and the like | by the movement they give and the army | |
| Schools, universities, huts | by what heroes can learn there | [partly nothing](bugs.md#on-the-map) |
| Lighthouse, Seamanship | by the share of water on the map | too much: they see no land at all |

- **Dwellings come before mines.** The number of creatures is counted in fourteenths of one, and taken for whole ones.
- **The first obelisk is worth the most, and the last, which shows the treasure, the least.** How many are needed is asked and not
  used.
- **Pathfinding is worth nothing after a game was loaded.** How much slow ground the map has is worked out at the beginning of a new
  game only, and not saved. The number is wrong in a new game too, by the same error that finds no land.
  (`0x00480B20`, `0x00480CC0`)

### What never gets a value

These have no worth, so no army sets out for them:

- Taverns, the Tree of Knowledge, temples, the Mana Vortex and all wells and fountains that give spell points
- seers' huts, quest guards and quest gates
- Pandora's Boxes, and artifacts that somebody has dropped
- Trading Posts, Coliseums, Sanctuaries, Shipyards, the Eye of the Magi, outposts, signs and bottles
- the Blacksmith, which has a value, and it is 0

The Veteran's Guild and the Library have one, too, and it [always comes out as nothing](bugs.md#on-the-map). So the computer solves
quests at most by chance, and its heroes go to no well when they are out of spell points.

### Buildings

The Town Hall and the City Hall count by the gold they bring, walls by the worth of the town, dwellings by a week of creatures.
**Everything else counts 0**, the Mage Guild too, and that a building opens the way to another one is worked out and not used. So the
Mage Guild and the Tavern come when nothing else is left. A Treasury counts almost nothing. If one material is short, or just enough,
[nothing is built at all](bugs.md#money-and-towns).

## In combat

For each creature the computer rates all it could do and takes the best: every blow, shot, spell and move. A blow is worth what
the enemy loses, less what one's own side loses by the answer. A dead creature counts by the damage it could have done, or by its
best spell. An enemy who will reach nobody soon counts less.

What it thinks of grows with the difficulty. From Intermediate it counts the answer to a blow, and it can retreat, if its army is
less than half as strong and dying. From Advanced it keeps out of the reach of enemies, lets them come, and takes *your* heroes in
full. Below that it does not count their spells, and on Novice a hero counts half.

**What works:** the choice of the target, the answer to a blow, the reach of the enemy, and that no spell is wasted in a fight without
losses. **What one sees:**

- **It attacks.** It defends or waits only if there is nothing else to do.
- **In a fight that goes badly it suddenly stops to summon and to raise the dead.** What helps its own side counts the more, the
  stronger the enemy is, up to three times. Above that it counts nothing, some blessings and curses included.
- **At the end it raises the dead.** When nobody would die any more, Resurrection counts ten times.
- **It never does anything unexpected**, as the random part is always 0. [This and more](bugs.md#in-combat): 16 spells it never
  casts, Hydras, Guardian Angels, frozen creatures.

## What a spell is worth

Damage counts like a blow. A blessing or curse counts by the damage it adds or saves, if the creature is going to live for two more
turns. Most of that is right. What is not, beside the spells it never casts:

- **It casts Bloodlust and Bloodfrenzy on shooters**, where they do nothing. The gain is taken from blows or shots, whichever is
  better, and the spell helps only blows. (`0x00616410`)
- **It does not know that Cat Reflexes gives a shot, too**, and seldom casts it on shooters. (`0x0061F010`)
- **It lets a Curse stand.** The end of a Curse on its own creature is worth 0, so neither Dispel nor Exorcism is cast for that alone.
  The same goes for a Bless on yours. (`0x00617500`, `0x00616030`)
- **Its gargantuans count one shot, and shoot two.** So they go in to strike more often than they should. (`0x005E7050`)
- **Who knows no better spell than Fire Bolt counts as harmless**, because the table gives Fire Bolt no value for the computer.
  (`0x005EC780`)

## Why it is so

This is our reading; nothing in the program says it. The large parts are finished and fit together. What is missing is the last round:
numbers that somebody meant to fill in (the magic of heroes, places without a worth), and sister functions of which only one was
corrected. In play one hardly sees such errors. A computer player that leaves a bank alone looks careful, and one that never goes to
a seer looks as if it had not found the way.
