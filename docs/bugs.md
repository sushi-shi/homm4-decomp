# Errors in the original game

[Source guide](README.md) | [Cheats, hidden things and cut features](cut-features.md) | [What changed since the first release](versions.md)

The source keeps the errors of the game and marks each with a comment that starts with `Retail bug:`. This page has those that
one can notice while playing or making maps. To see the rest:

```sh
grep -rn "Retail bug:" src include
```

All of this is read in the source, not played through.

## The short version

- **The difficulty often does nothing for the computer players.** Their income should change with it, from 0.75
  times to twice the plain amount. The game looks at the wrong team, so it works only while all humans are in the first
  team.
- **The computer gets part of its creatures and buildings for nothing.** In a town it pays the bill before the
  price is known. Its heroes also learn at the War Institute without paying.
- **The computer never exchanges an artifact for a better one.** The hero keeps the old one, and the better one lies
  in the backpack, twice.
- **In combat the computer has no surprises.** The random part of its choice is always 0. It also never casts 16
  of the spells that a hero can learn, among them Teleport, Sanctuary and Sacrifice. Both are read in the code, not seen in
  the running game.
- **In quick combat the walls of a town are worth nothing.** The defense that walls, Tactics and some spells give is
  taken from the damage of the creatures that have it, not from that of their enemies.
- **Divine Intervention answers the wrong way round** for a creature that has no wound: with a curse on it the spell
  leaves it out, without a curse it takes it.
- **A flying creature that lands on a tower** first goes to the ground beneath it and stands on top only when it has
  arrived.
- **A teleporter can take you where you did not choose.** Scroll in its list, cancel, and the army goes to an exit
  all the same.
- **A treasure behind a fight in an event is never paid.** Whoever wins, the game goes on as if the army had lost.
  Two Pandora's boxes, one of them in the Chaos campaign, hold gold that nobody gets.
- **Three cheats do nothing at all**, and two others start a new game or save a picture of the map.

## Errors on the adventure map

- **Income of the computer players.** From the easiest to the hardest level a computer player should have 0.75 to 2 times
  its income, unless a human is in its team. A `!` stands on the wrong side of a bracket. With all humans in team 1 it
  works. With all humans in team 2 only the computer players of team 1 get it, and with humans in later teams only,
  nobody does: the game is then harder than it should be on the easiest level, and easier on the hard ones.
- **Teleporters.** If you scroll the list of exits and then cancel, the army goes to the exit in front of the first one
  that is shown.
- **Wrong sounds.** A sign plays the sound of a shipyard, a shipyard or ferry that of a shrine, and a shrine that of a
  sign.
- **Fountains and springs.** Whether the text says that nobody got anything depends on the last hero of the army alone.
  The Fountain of Strength, the Fountain of Vigor and the Pool of Power promise 20% more damage or hit points; their
  spells give 25%.
- **Logbook of the Master Sailor.** The text promises 25% more movement at sea, the hero gets 50%, as with the Sextant.
- **Creature banks.** If a bank would give more artifacts than fit, the surplus is taken away and should come back as
  others. It never does.
- **The announcement of a week** that brings gold can name the wrong thing, such as "1000 wood" for 1000 gold.
- **Stealth.** A hero with the skill gains experience for each army that he or she passes unseen. Armies two squares to
  the south or two to the east are left out.
- **Two ramps at one edge.** If a ramp disappears and another one comes to the same edge, armies can go up and down there
  also where that one is closed.
- **Computer armies turn the wrong way** at the end of their move: one that looks to the southeast is turned to the
  southwest.

## Errors in combat

- **Quick combat.** Walls make the defenders of a town 1.25 to 2 times as strong, in attack and in defense. The game
  divides the damage by the defense of the creature that strikes, where it should take that of its target. So the two
  factors cancel out, and it makes no difference whether the town has a fort, a citadel or a castle. For the same reason
  a hero with the skill Defense lowers the damage of the own army, not that of the enemy. The defense value of the
  creature that is hit does count. The combats between computer players go the same way, and so does what the computer
  expects of a combat.
- **Divine Intervention.** For a creature without a wound the two answers are exchanged: one that is healthy and cursed
  keeps its curse, and if there are no others, the spell cannot be cast.
- **Towers.** A creature that flies or teleports onto one is drawn at the ground until it arrives.
- **Guardian Angel.** When creatures under this spell are killed for good, it brings back at most as many as are left, not
  as many as were lost.
- **Summoned obstacles.** The first kind of the list comes too often and the last one too seldom. On grass each of the
  three should come 5 times in 15; it is 6, 5 and 4.
- **An enemy who surrenders** gets the text for one who runs away: "Your enemy quickly flees from your sight." The right
  one, "The enemy surrenders and pays you %amount gold.", is in the data and is never shown.

## Errors in towns and with heroes

- **The blacksmith** can sell a weapon that the map forbids, because the game asks about another item. If the map forbids
  the wrong ones, the game can even hang at that place.
- **New skills.** When a hero gets a new level, the game draws one of the primary skills and then does not use the draw:
  the skill offered comes from all of them. For Toughness it forgets that it is new, so there can be one
  new skill more among the choices than was meant.
- **The list of heroes in the kingdom overview** shows the damage of a hero of level 1, whatever the level is, and as
  experience 100 for each level and 100 more.
- **Thieves' guild.** The bar for the income divides wood, ore and the others by their value in gold where it should
  multiply. So it shows hardly more than the gold. In the total income a town that can still get a city hall
  counts as a village.
- **Swapping two armies** swaps the creatures and not the formations.
- **Dividing two groups in two windows.** If you move creatures back to the first group, they go to the place with the number
  that the second group has in its own window.
- **Caravans.** If you lose a town while the dialog for a new caravan is open, the places behind it in the list keep the
  answer of the one before them, whether they can be reached. Of the messages about caravans that arrive,
  the one about full garrisons follows the one before without a gap.
- **The mage guild** shows or hides the level texts of its second page as if they were those of level 1 and 2.
- **Buildings that go away** should fade out in the picture of the town. They vanish at once.

## Errors in menus and controls

- **Main menu.** While the options are open the line above them is lit, and while the game asks whether to quit, none is.
- **Number pad.** The minus key counts as a point, the point as a slash, and the slash as no key.
- **Limited turns.** Each time the clock stops, for a dialog for example, the player gets up to half a second for nothing.
- **Players who leave a network game** are named as the map has them, not by the name they gave themselves.

## What the computer does not see

The computer player rates everything in gold, and some of the sums are wrong.

- It pays for creatures and buildings in a town before the price is known, so what it buys there at once is free. What it
  buys in dwellings is paid.
- Its heroes learn at the War Institute without paying.
- Its caravans between towns arrive too early: the days are those of an army on its way.
- It sends an army that has nothing better to do to the nearest place within three steps, not to the most useful one.
- It does not count what Nobility adds to the growth of its creatures.
- A shrine that it has seen has no value for it, though a hero may still learn the spell there. The first
  sphinx of a hero is worth nothing either.
- It walks to every artifact, but it does not put on most shields and light armor. It rates them with a division of whole
  numbers, and all with less than 200 percent come out as nothing: Shield, Dwarven, Steadfast, Lion's and Adamantine Shield,
  Leather, Chain Mail, Plate Mail, Elven Chain Mail, Ring of Protection. They go into a backpack. The same
  happens to what only protects from spells: Mind Shield, Badge of Courage, Crystal of Memory, Helm of Seeing, Ring of
  Permanency. What it takes from a defeated enemy goes another way, and the first hero wears it if there is
  room.
- It never exchanges an artifact for a better one that it finds. The hero keeps the old one, and the better one lies in the
  backpack, twice. If a second hero of the army has room for the old one, both wear it afterwards.
- The Sextant and the Logbook of the Master Sailor help only at sea, but it rates them by how much land the map has.
- In combat it always does what it rates best. A random part of up to 15 percent should make it less predictable, but a
  test for "no value yet" takes every value for none, and the part is always 0. This is read in the code, not
  seen in the running game.
- These spells it never casts in combat, because each has the value 0 or offers it nothing to do. Life: Defender, Martyr,
  Sanctuary. Order: Displacement, Steal Enchantment, Teleport, Town Gate, Pain Mirror, Steal All Enchantments. Death: Life
  Drain, Sacrifice. Chaos: Sparks, Fire Ring, Magic Mirror. Nature: Quicksand, Terrain Walk. The same is true of what it
  can throw or drink: Binding Liquid, Choking Gas, Cloud of Despair, Holy Water, Blinding Smoke, and the potions of Mana,
  Speed, Quickness, Strength, Resistance and Fire Resistance. An army of yours that fights by itself does as the computer
  does. This, too, is read in the code and not seen in the running game. That it is unfinished work, and not meant so, is
  our reading: nothing in the program says it.
- It sees next to no gain in freeing its creatures from an enemy that interferes with them.
- It believes that a frozen or stunned creature strikes back.
- When it chooses whom to strike, it sees next to no gain in killing an enemy that stands beside its creatures and hinders
  them. The sum starts with a number in the millions that does not belong there.
- For Slow on a creature under Haste it takes the speed, which says who acts first, also for the movement.
- For Divine Intervention it does not count the hit points of a dead hero if the spell is stronger than needed.

## Errors that makers of maps should know

- **`combat`**, the attack on an army, always goes on with "If Defeated", also after a victory. What a victory should bring has
  to stand there; a player who loses the fight then gets it, too.
- **`player(...)`** is 0 for every player. To find out who did something, ask with `is_color` and set a variable for each
  color.
- **`disable_vc` and `enable_vc`** switch the usual victory, that of the last player left or of the owner of all towns, for all
  players at once, whichever player the action names.
- **The script of a hero for a lost combat** runs for every hero who fell, also if the side of the hero won.
- **`-x` in a script** is not the negative number: it gives 1 for 0, and 0 for everything else. Write `0 - x`.
- **Division and remainder** do not give their result. `x / y` gives `y`, or 1 if the result is 0, and the remainder is
  the same with its own result. They were to protect against a division by 0; the game still crashes there.
- **Actions that take something away** and are not carried out yet can turn round when the player saves and loads: a loss
  of 1 luck or morale becomes a gain of 255, and a loss of 5 creatures in a dwelling one of 65,531. For the
  attributes of a hero only changes from -128 to 127 survive it.
