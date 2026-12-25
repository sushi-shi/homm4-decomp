# Quick combat, and what it leaves out

[Source guide](README.md)

**Quick combat is another game with the same creatures.** It knows attack, defense, damage, hit points, speed and shots. It does
not know luck and morale, walls, most of the abilities, or half of what a hero carries. This page puts the two side by side, rule
by rule, and says who gains by the difference.

It concerns more than the players who switch it on. Every combat without a human is a quick one, and the computer players try each
fight in this way before they march ([how they play](computer-players.md)). So what counts for nothing here counts for nothing in
their plans.

All of it is read in the code and the tables of Complete 3.0, and not played, unless it says so. How to try the errors is on the [page of errors](bugs.md#quick-combat).

## In short

- **Play by hand** when your strength lies in walls, luck and morale, area attacks, strong abilities, mass spells, potions, wands
  or artifacts that help the whole army.
- **Quick combat does you no harm** when the army is a plain one: many creatures with good attack, defense and hit points, and
  shooters above all. Nothing stands in their line of fire, and few enemies cross the 43 rows in one turn.
- **It is good against** walls, stone gaze, freezing, poison, dragons that breathe on two at once, and an enemy who would flee.
- **The skill Defense harms your own army** in quick combat, and so does each spell that protects. Offense works.
- **Nobody flees.** The loser loses everything.

## When a combat is quick

- Always when no human takes part.
- Else when the option is on. If two humans at two computers meet, both have to want it; if the other does not answer or is gone,
  it is quick, too.
- In the head of a computer player, for each fight that it thinks of. Against another player the attacker counts with 85 percent
  of the strength there and the defender with 115.
- In a combat that is played, when the computer asks how long it will last and who will fall.

## How it goes

There is no field, only a line. The creatures stand in the rows of the loose formation, 43 to 61 rows apart, also in towns, at
bridges and when the army has chosen the tight one. The fastest one moves. It goes for the nearest enemy; of two
equally near ones it takes the one that cannot strike back. It casts a spell if that takes more hit points than its blow, else it
shoots, else it walks its movement and strikes if it arrives in the same row. So it goes on until one side has
nobody left.

## Blows and shots

| Rule | By hand | In quick combat | Same? | Who gains |
| --- | --- | --- | --- | --- |
| Damage | drawn for each creature, from ten on for tenths of the group | always the average, at least 1 | in the long run | nobody |
| Attack against defense | the ratio, 0.05 to 20 times | the same function | yes |  |
| Bonus to the defense | protects the one who has it | lowers the damage that its owner does: an [error](bugs.md#quick-combat) | no | who has none |
| Luck | each hit: 2/3 of the damage with good luck of the target, 1.5 times with bad | once for each side, 85 to 115 percent, whatever the luck is | no | armies with bad luck |
| Morale | good: first in the turn and 25% more attack; bad: last and 20% less. It falls with the losses | does not exist | no | mixed armies |
| Computer against neutral | no bonus | the computer strikes with 1, 1.3, 1.37, 1.44 or 1.5 times its strength, by difficulty | no | computer players |
| Turn order | speed; at equal speed the sides alternate, the attacker first | speed; at equal speed one side after the other, the defender first: an [error](bugs.md#quick-combat) | no | the defender |
| Waiting, defending | 25% more defense for who defends | do not exist | no | hard to say |
| First strike | of the attacker always; of the target only if the attacker has walked | of both, always; both together cancel | nearly | nomads, white tigers, mantises that are attacked |
| First shot | the target's own only takes the advantage from the attacker | the target with it shoots first | no | elves that are attacked |
| Two strikes, two shots | yes | yes | yes |  |
| Further strikes by artifact, Quickness, Cat Reflexes | yes | no | no | who has none |
| Striking back | once a turn; not when stunned, blinded, afraid or frozen | once a turn | yes |  |
| Shooting back | costs a shot | costs none | no | shooters with few shots |
| Half attack of shooters hand to hand | yes | yes | yes |  |

## Place, distance and ground

| Rule | By hand | In quick combat | Same? | Who gains |
| --- | --- | --- | --- | --- |
| Range | half from 40 cells on; for short range half from 20 and a quarter from 40 | the same, in rows. At the start all are 43 or more apart, so the first shots are weak | yes |  |
| Range of the Catapult | no penalty at any distance | half from 40 rows on: an [error](bugs.md#quick-combat) | no | its enemies |
| Obstacles in the line of fire | half the damage, or no shot | none | no | shooters |
| An enemy beside the shooter | no shot | no shot at one in the same row | yes |  |
| A shooter who meets a better one | may choose | does not shoot, but walks up | no | nobody |
| Ways, blocking, flying, teleport | all matter | everybody walks the line, nobody stands in the way | no | slow walkers; who has shooters to guard loses |
| Walls | 1.25, 1.5 or 2 times for a blow over the wall; towers 2 times; a gate to break | nothing: an [error](bugs.md#quick-combat) | no | the attacker of a town |
| Brush of the native ground | 25% more defense | nothing | no | strangers |
| Moat, water, quicksand | 25% less attack, 20% less defense | nothing | no | the attacker of a town |
| At sea | skills of Seamanship; pirates 1.5 times in attack and defense | only the skills | partly | enemies of pirates |
| Area attacks, breath, many heads | all in reach, friends too | one target | no | enemies of cyclopes, dragons, hydras |

## Abilities of the creatures

**These count:** Ranged, Normal Melee, Short Range, No Range Penalty (Crossbowman, Ballista), First Strike and Negate First
Strike, Ranged First Strike, Two Attacks, Shoots Twice, No Retaliation, Unlimited Retaliation, Long Weapon, Insubstantial,
Skeletal, Magic Resistance and Immunity, Undead, Mechanical and Elemental for what a spell can do to them, the wards against the
spells of a school, and the spells of those who cast.

**These do not exist in quick combat**, and their owners fight as if they had none:

| Ability | By hand | Who loses it |
| --- | --- | --- |
| Area, multiple and breath attack | several targets | Cyclops, Gargantuan, Catapult, Cerberus, Hydra, Black and Mega Dragon, Phoenix |
| Regeneration | 50 hit points a turn | Troll, Dark Champion |
| Life Draining | half of the damage comes back | Vampire |
| Stone Gaze, Stun, Blinding, Freezing, Binding, Hypnotize | the target loses turns or is lost | Medusa, Squire, Unicorn, Ice Demon, Mantis, Mermaid |
| Aging, Curse, Weakness, Poison, Random Harmful Spells | with the blow | Ghost, Mummy, Waspwort, Venom Spawn, Evil Eye |
| Lightning, Fire Shield, Mana Leech, Devouring | further harm | Thunderbird, Efreet, Imp, Sea Monster |
| Charge | nearly 3% for each step from the sixth on | Champion, Dark Champion |
| Giantslayer | double damage against the fourth level | Halfling |
| Block, Stone Skin, Magic Mirror | protect | Minotaur, Gargoyle, Goblin Knight, Faerie Dragon, Evil Sorceress |
| Ward against a town | a third less damage from its creatures | Crusader, Monk, Devil, Titan |
| Fire and Cold Attack and Resistance | half damage | Efreet, Fire and Water Elemental, Ice Demon |
| Strike and Return, Flying, Teleport | place | Harpy, all fliers, Devil, Evil Sorceress |
| Panic, Berserk | no striking back; attacks whoever is near | Bone Dragon, Berserker, Frenzied Gnasher |
| Rebirth | the Phoenix rises once by itself | Phoenix; see below |

So of the fourth level the dragons, the Hydra, the Phoenix and the Catapult lose much, and the Titan hardly anything.

## Heroes, and what they carry

| Rule | By hand | In quick combat | Same? | Who gains |
| --- | --- | --- | --- | --- |
| Offense | 10 to 50 percent for all creatures | the same | yes |  |
| Defense | 10 to 50 percent for all creatures | takes 9 to 33 percent of the own damage: an [error](bugs.md#quick-combat) | no | the enemy |
| Tactics | 1 to 5 speed, 1 to 3 movement for all | nothing | no | the enemy |
| Leadership | 1 to 5 luck and morale for all | nothing | no | the enemy |
| Melee, Archery, Combat, Magic Resistance | all | the same | yes |  |
| Own artifacts: attack, defense, hit points, speed, spell points, abilities | yes | the same | yes |  |
| Artifacts for the army or against the enemy | yes | nothing | no | who has none |
| Artifacts that do something with a blow, or cast at the start | yes | nothing | no | who has none |
| Immunities by artifact, Robe of the Guardian | yes | nothing | no | casters |
| Wands | yes, with new points each turn | nothing | no | who has none |
| Potions | yes | nobody drinks one | no | who has none |
| Potion of Immortality, drunk on the map | the hero comes back once | nothing: an [error](bugs.md#quick-combat) | no | the enemy |
| Boost of a fountain or a spring | for the next combat | for all, until one is played: an [error](bugs.md#quick-combat) | no | who was there |
| Magic Dampener | 10% magic resistance for heroes | the same | yes |  |

## Spells

A caster has one measure for all spells: hit points. A blessing or a curse is worth half of what it changes. Before each blow the
caster takes the best spell, if it is worth more than the blow. A blow at an enemy who is 40 rows away counts half,
so casters cast most in the first turns.

| Kind | By hand | In quick combat | Same? |
| --- | --- | --- | --- |
| Damage, one target | less by magic resistance | the same | yes |
| Damage, an area | all in it, friends too | two or three enemies (Fireball 2, Inferno 3), no friends | no |
| Damage, everybody: Armageddon, Holy Shout, Plague, Life Drain | yes | cast, and nothing happens: an [error](bugs.md#quick-combat) | no |
| Poison, Retribution | a little each turn; back at the one who strikes | hit three enemies at once: an [error](bugs.md#quick-combat) | no |
| Blessing or curse, attack side | what the spell does | a number from the table: Bless 20, Haste 25, Slow 20 percent | roughly |
| Blessing or curse, defense against blows | what the spell does | works the wrong way: an [error](bugs.md#quick-combat) | no |
| Defense against magic: Anti-Magic, Magic Mirror, Magic Resistance | what the spell does | that much less harm by spells | roughly |
| Mass spells for one side: Mass Bless, Mass Slow, Mass Healing and 23 more | yes | nobody casts them: an [error](bugs.md#quick-combat) | no |
| Spells on both sides: Prayer, Unholy Song, Mass Dispel | yes | if the own side gains more | roughly |
| A curse on somebody with magic resistance | works fully or not at all | works by what is left | no |
| Healing | takes off poison, plague and stun too | wounds only | partly |
| Resurrection | also a group that is quite dead | only one that still has somebody alive | partly |
| Summoning | near the caster; acts still in this turn; a second cast adds to the group | in the row of the caster; acts from the next turn on; each cast is a new group | partly |
| Animate Dead, Create Illusion, Phantom Image | the creatures that they name | pikemen with as many hit points | roughly |
| Sacrifice | twice the hit points of the victim | the same | yes |
| Dispel, Cancellation, stealing spells | take spells away | change a number and take nothing away | no |
| Town Gate, Quicksand, Rock Growth, Fire Shield and what else has no worth in the table | yes | never cast | no |
| How long a spell lasts | some a few turns | all to the end | no |

The spell points are paid, and what is left stays with the hero, as by hand.

**What the wrong way means.** Heavenly Shield on a friend takes a third of that friend's own damage, Guardian Angel half of it.
Acid, Disrupting Ray and Misfortune make an enemy strike 1.2, 1.25 and 1.5 times as hard. Dragon Strength and Giant Strength raise
both sides and change nothing. And the casters like these spells, for the choice counts them as a gain.

## The end

| Rule | By hand | In quick combat | Same? | Who gains |
| --- | --- | --- | --- | --- |
| Fleeing, surrender, Town Gate | possible | not possible | no | the winner |
| Both sides dead | both lose | both lose | yes |  |
| Wounds | heroes keep them, creatures do not | the same | yes |  |
| Fallen heroes of the winner | stay dead until they are revived | without a human they stand up again with one hit point | no | computer players |
| Experience, Resurrection, Necromancy | from the losses | the same functions | yes |  |
| Prisoners, artifacts of the loser | to the winner | the same functions | yes |  |
| Bonus of a temple until the next combat | ends | ends | yes |  |

## What is an error, and what was meant so

Quick combat is a simplification, and most of the rows with "no" are part of it: one line instead of a field, the average instead
of the draw, no luck, no abilities that need a place. Nothing in the program says that this was meant otherwise. We call something
an error only where another part of the game shows what was wanted:

- **The defense that works the wrong way.** For spells it is the defense of the target that counts; for blows, a few functions
  away, it is that of the one who strikes. The walls have a table of their own that then changes nothing.
- **Four damage spells that do nothing**: the choice of the spell counts their damage.
- **One-sided mass spells**: the code that would cast them is there, and the choice always turns them down.
- **Poison and Retribution**: the 3 in the table of the spells means turns for them and creatures for Inferno. Plague, which
  strikes everybody each turn, has a 3 as well; Armageddon, which strikes once, has a 1. Quick combat reads it as creatures each
  time. Fire Aura has a 3, too, and nobody casts it: the game looks for its target among the enemies, and it works on friends
  only. Regeneration has one as well, and heals once.
- **The Phoenix**: by hand Rebirth always works on the one who casts it. In quick combat a living Phoenix casts it as a spell on
  any friend who has lost somebody, and does not rise itself when it dies.
- **The Catapult**: only the combat by hand knows that its ability includes "No Range Penalty".
- **Fountains**: the bonus of the temples is taken away after a quick combat, that of the fountains is not.
- **The Potion of Immortality**: its text promises it for every combat.
- **Equal speed**: the two kinds of combat ask the same question and answer it the other way round.

**How old it is.** All these errors are in the first release of March 2002, and nobody touched them in the patches and add-ons.
Only the Catapult's is new: it came with Winds of War, and so did its ability.

## Why it is so

This is our reading; nothing in the program says it. Quick combat looks like a tool of the computer players that was later given
to the players. It counts what is easy to count for a whole army and leaves out what needs a field. The creatures and artifacts of
the two add-ons got their new abilities in the combat by hand, and nobody added them here. And an error in it is hard to see:
one gets a result, and a result always looks possible.
