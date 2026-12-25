# Maps that show errors of the game

None of these maps has been played yet: what is said here comes from reading the code. Twenty-three small maps in which errors
from [the list for players](../research/bugs.md) show themselves on the first or second day. `homm4-oracle` writes them all;
`tools/homm4-oracle/src/test_map/errors.rs` has everything that is in them, with the scripts in [our text
form](../formats/scripts.md). They are ours and hold nothing of the game's data but the names of pictures.

```sh
cd tools
target/release/homm4-oracle test-map --errors MAPS
```

MAPS is the folder `Maps` of an installed game. The maps are called `A A 01 Life Magic` and so on, so they stand on top of the
list of a new game. You are red. Your first army is selected and stands in the middle of the picture. Places are given in pixels
from it, x to the right and y down, for a view of the map without zoom; one cell to the lower right is 32, 16.

What to look at is on the screen. Whoever wants to be sure can save before and after and compare the files:

```sh
target/release/homm4-oracle compare BEFORE.h4s AFTER.h4s
target/release/homm4-oracle show AFTER.h4s
```

The names under "Saved" are those of these two commands; `...` stands for the army or the object. Each map has been read again by
our own reader. Which of the errors have been seen in play is in [the list](../research/bugs.md), not here.

## Heroes and spells

**01 Life Magic.** Two heroes with Master Life Magic; the first has the other two skills at Master, the second at Grandmaster.
- Go with the first army into the box at 64, 32, with the second one (at -192, 32) into that at -128, 64. Each hero gains a level.
- Wrong: the first hero can choose Grandmaster Healing and Grandmaster Spirituality, and nothing else. Right, by the text of the
  skill: Grandmaster Life Magic, too. The second hero is offered it.
- Saved: `map.players[0].funds`. The first box gives 500 sulfur if the game refuses the skill, and 500 crystal if it allows it;
  the second one 500 gems or 500 mercury.

**02 Endurance.** A hero with Endurance and Visions and 10 dwarves; 10 dwarves at -192, 32; one dwarf at -256, 64.
- Cast Endurance. Take one dwarf away with Shift, put it back, cast again. Wrong: the second spell works on the dwarves, too.
  Saved: `....stacks.stacks[1].shared.movement` grows by 300 twice.
- Cast Visions twice. Wrong: the second one costs points as well. Saved: `....spell_points`.
- Walk the second army about until it has no movement left, the last step to the single dwarf. Open the window of both, drag the
  one to the ten, then all eleven to the other army. Wrong: they can walk again. Saved: `....shared.movement`, which should be 0.
- Last: open the window of the first army, choose the hero, press D, say yes. Wrong: the hero is gone. Right: nothing happens, as
  the button is hidden for a hero.

**11 Combat Spells.** A hero who knows three spells, with 200 squires, 100 pikemen and 40 crusaders; 400 zombies at 96, 48. Fight
the combat yourself.
- Cast Armageddon. Wrong: the spell points stay as they were. Saved, in the combat: `spell_points` of the hero.
- In the next turn choose Resurrection, which is strong enough for all the dead, and hold the mouse over the squires. Wrong: the
  line of help counts one more than have died.
- Choose Sacrifice, click on the squires, and hold the mouse over the pikemen. Wrong: the number in the line of help has nothing
  to do with what comes back.

**13 Quick Spells.** Four heroes with 200 squires each. They know Mass Bless (0, 0), Bless (-128, 64), Plague (-256, 128), and
nothing (-384, 192). Squires of nobody's stand 96, 48 from each: one group of 120 for the first two, five groups of 24 for the
others.
- Switch quick combat on and let all four attack.
- Wrong: the first hero has all spell points afterwards. The second one has fewer, which shows that the combat was long enough.
- Wrong: the third hero has paid for Plague, and the losses are no lower than those of the fourth, who has no spell.
- Saved: `....spell_points` of the heroes, `....number` of the squires. Quick combat has no random numbers.

**21 Fountain.** A hero with 40 crusaders, a Fountain of Strength at 96, 16, and 10 peasants each at -32, 80 and 128, 160.
- Switch quick combat on. Look at the damage in the window of the hero, visit the fountain, beat both groups, and look again.
- Wrong: the damage is still 25% higher after both combats. Right: the fountain helps in one combat. To compare: load, and fight
  the first group yourself; then the gift is gone.
- Saved: `....shared.active_spells[strength]` of the hero.

**22 Retribution.** A hero alone, with 60 spell points and no other spell than Retribution, against three groups of 100 peasants
at 96, 48.
- Switch quick combat on and attack.
- Wrong: all three groups lose the same with each spell, though the spell should only answer blows. Right: only the group that
  strikes the hero loses more than the hero's own blows take.
- Saved, if the hero falls: `....number` of the three groups. If the hero wins, the spell points: 3 for each spell.

**23 Immortality.** A hero with a Potion of Immortality and a squire, against 100 crusaders at 96, 48.
- Switch quick combat on, open the window of the hero, drink the potion, and attack.
- Wrong: the hero is dead or a prisoner. To compare: load, and fight yourself; the hero comes back once in the combat.
- Saved, before the combat: `....shared.active_spells[guardian angel]` of the hero, for the potion gives that spell on the map.

## Towns

**09 Transformer.** 40 squires, 20 crusaders, 10 champions and 2 black dragons; a town with an Undead Transformer, entered at -64,
-64.
- Walk about until the army has no movement left, the last step into the town. Transform all four groups.
- Wrong: the window speaks of ghosts for the champions, and they become vampires. All four groups can walk again.
- Saved: `....shared.movement` of the groups.

**10 Governor.** The hero Little has Basic Nobility, the hero Great (at -224, 80) Grandmaster Nobility. Red Town is entered at
-64, -64, Second Town at -288, 48.
- Little goes into Red Town and becomes its governor, Great into Second Town and becomes its governor. Then Little goes to Second
  Town and is chosen there. The game says that Great stays.
- Wrong: Red Town has no governor any more. Right: Little is still the governor there.
- Saved: `....stacks.stacks["Little"].town`, the number of the town.

**12 Walls.** 100 crusaders before a castle, entered at 64, -64, and 100 at 384, 64 before a village, entered at 480, 16. Both
have 300 bandits.
- Switch quick combat on and attack both.
- Wrong: both armies lose the same number of crusaders. Right: far more before the castle.
- Saved: `....number` of the crusaders.

**20 Open Gate.** For two people at one computer. Red has a castle with pikemen, squires and crusaders, blue 60 orcs and 60
bandits in the middle of the picture.
- Red ends the turn. Blue attacks the castle; fight it yourselves. Red moves a group into the open gate and lets it end its move
  there.
- Wrong: hold the mouse over it as blue, and over it again when it stands one step farther inside. In the gate the damage is
  higher, as if it stood in the moat, and it strikes with less itself. Nothing of it is in the saved game.

## The map

**04 Quest Log.** 10 peasants, and a hero at -128, 64. The gate at 64, 32 and the guard at -64, 96 both want to see a hero.
- Go to both with the peasants, who are refused. Look at the quest log: two quests. Then go to both with the hero.
- Wrong: the gate is still in the log. The guard is not, which is right.
- Saved: `completed` of the objects `quest_gate` and `quest_guard`.

**05 Victory.** 50 crusaders, and a box at 64, 32 with five peasants to fight against.
- Go into the box and win.
- Wrong: you get 500 ore, which the map gives for a defeat. Right: 500 wood.
- Saved: `map.players[0].funds[wood]`, `[ore]`.

**06 Sea Sanctuary.** Three ships one behind the other in a narrow canal, the first beside a Sea Sanctuary.
- Go into the Sanctuary (-32, -48) with the first ship and pay. Move the second ship as far as it goes, to -32, -16, and the third
  one behind it, to 0, 0. Double click on the Sanctuary and say yes.
- Wrong: the army with the hero Jonah is gone. Right: it stays inside until there is room.
- To compare: load, leave the third ship where it is, and the army comes out at 0, 0.
- Saved: Jonah is not in the file any more.

**07 Portal.** 10 squires and a One-Way Portal at 96, 16 with five exits.
- Go in, move the bar beside the three pictures down by one, and close the dialog with the X.
- Wrong: the army stands at one of the exits. Right: it stays before the portal. If you do not move the bar, it does.
- Saved: `....place.row` and `column` of the army, 34 and 36 before the portal.

**17 Windmill.** Five windmills around the army.
- Save, load that game, save again under another name.
- Wrong: the windmills have other materials in the second file, though no time has passed. Load both and visit them: they give
  what the game drew while loading, so each file always gives the same.
- Saved: `material` and `amount` of the objects `windmill`.

**18 Event Again.** An event two cells to the lower right, at 64, 32, which cannot be seen. It gives 100 crystal each time.
- Walk there. Save, load, open the window of the army and close it.
- Wrong: 100 more crystal, once for each loading. Without loading the window brings nothing.
- Saved: `map.players[0].funds[crystal]`.

**19 Next Day.** 40 crusaders. 25 crusaders of nobody's stand at 128, 64 and go about. On day 2 the map gives 500 crystal.
- End the turn. The others attack. Save in the combat, load that game, win.
- Wrong: day 2 begins without the message and without the crystal. Without saving and loading both come.
- Saved: `map.day`, `map.players[0].funds[crystal]`.
- If they do not attack, end the turn again from the saved game of day 1 at another time: they choose their way at random.

## Computer players

**14 Bank.** Choose the highest difficulty. Blue has two equal armies of 50 bandits and a hero. One stands before a Bandit Camp
with 40 bandits in it, the other before 40 bandits on the open map, and between them is a Magic Spring.
- End three turns and save.
- Wrong: the bandits on the map are beaten and those in the camp are not, though they are just as many and have a treasure. No
  hero of blue has been at the spring.
- Saved: `....guards` of the `creature_bank`, and whether the army of 40 bandits is still there; `well_level` of blue's heroes.

**15 Income Wrong, 16 Income Right.** Choose the highest difficulty, where computer players should have twice their income. Blue
and green have one gold mine each and no town. The maps are the same, but in 15 red is in the third team and in 16 in the first.
- End one turn. Save before and after.
- Wrong, in 15: blue and green get 1000 gold. Right, in 16: 2000.
- Saved: `map.players[1].funds[gold]`, `map.players[2].funds[gold]`.

## Several people at one computer

**03 Hot Seat.** Red has an army and a town, whose middle is at -192, -112. Blue has only a town far away.
- Red clicks on the town and ends the turn. Blue presses an arrow key.
- Wrong: the army of red moves in the turn of blue.
- Saved: `....place` of the army, 34 and 34 at the beginning.

## The end of a game

**08 Score.** 10 squires, a guard at -32, 48 whose quest is always done, and a box at 96, 48 that wins the map.
- Go to the guard. Save, load. Go into the box.
- Wrong: the last window shows 0 quests. Right, and without loading: 1.

## Without a map of their own

- **The arrow down in a town without an army beside it** ends the game. `homm4-oracle test-map --eight-armies FILE` writes
  [a map](test-map.md) in which red has eight armies, the most there can be. Open Red One, at -192, -112 from the first army, and
  press the arrow down. To compare: go before the town with the first army; then the garrison moves into it.
- **A file of the best results without anything in it** ends the game: copy the installation, put an empty file in the place of
  `Data/high_scores.dat`, and press the button for the best results in the main menu. Map 08 leads there in another way, because
  the game reads the file when a map is over, too.
