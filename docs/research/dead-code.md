# Errors, cut features and hidden things in Heroes IV Complete

What the code and the data of Complete 3.0 (Heroes of Might and Magic IV with The Gathering Storm and Winds of War) say
about errors that a player meets, and about features that were planned and never came. The first part says what one sees
in the game; the address behind it, such as `0x004D8910`, is the function in `heroes4.exe` that does it.

All of this is read in the reconstructed source and in the maps, not played through. Tags: **[bug]** wrong behaviour, **[cut]** a feature
that is not in the game any more, **[hidden]** something that works but is never shown, **[debug]** a tool of the
developers.

## The short version

- **[bug] The difficulty often does nothing for the computer players.** Their income should change with it, from 0.75
  times to twice the plain amount. The game looks at the wrong team, so it works only while all humans are in the first
  team.
- **[bug] The computer gets part of its creatures and buildings for nothing.** In a town it pays the bill before the
  price is known.
- **[bug] The computer never uses a War Institute or a library.** The value of the lessons is 0 divided by 0 for every
  hero.
- **[bug] The computer never exchanges an artifact for a better one.** The hero keeps the old one, and the better one lies
  in the backpack, twice.
- **[bug] In combat the computer has no surprises.** The random part of its choice is always 0. It also never casts 16
  of the spells that a hero can learn, among them Teleport, Sanctuary and Sacrifice. Both are read in the code, not seen in
  the running game.
- **[bug] In quick combat the walls of a town are worth nothing.** The defense that walls, Tactics and some spells give is
  taken from the damage of the creatures that have it, not from that of their enemies.
- **[bug] Divine Intervention answers the wrong way round** for a creature that has no wound: with a curse on it the spell
  leaves it out, without a curse it takes it.
- **[bug] A flying creature that lands on a tower** first goes to the ground beneath it and stands on top only when it has
  arrived.
- **[bug] A teleporter can take you where you did not choose.** Scroll in its list, cancel, and the army goes to an exit
  all the same.
- **[bug] A treasure behind a fight in an event is never paid.** Whoever wins, the game goes on as if the army had lost.
  Two Pandora's boxes, one of them in the Chaos campaign, hold gold that nobody gets.
- **[hidden] Nine pages of the stories** of the campaigns are written and cannot be reached: four in the campaign of Order,
  one in that of Nature, four in The Gathering Storm.
- **[bug] Three cheats do nothing at all**, and two others start a new game or save a picture of the map.
- **[cut] Six artifacts of a "divine" level**, each made from pieces: the Holy Crown, the Vampiric Amulet, the Book of
  Enchantment, the Rod of Chaos, the Orb of Summoning and the Shield of Resistance.
- **[cut] Random maps.** The texts of the dialog are all there, with water, monster strength and the number of players.
- **[cut] Caravans that attack.** One that found its town in the hands of an enemy was to storm it.
- **[cut] The stories of 215 artifacts.** Each has a text about its past, and the game never shows one.
- **[hidden] A menu of cheats.** Start the program with `heroes4.exe nwcImAGod`, and the window gets a menu with every
  creature and a good part of the artifacts.

## Errors on the adventure map

- **Income of the computer players.** From the easiest to the hardest level a computer player should have 0.75 to 2 times
  its income, unless a human is in its team. A `!` stands on the wrong side of a bracket. With all humans in team 1 it
  works. With all humans in team 2 only the computer players of team 1 get it, and with humans in later teams only,
  nobody does: the game is then harder than it should be on the easiest level, and easier on the hard ones. `0x004D8910`
- **Teleporters.** If you scroll the list of exits and then cancel, the army goes to the exit in front of the first one
  that is shown. `0x006FA300`
- **Wrong sounds.** A sign plays the sound of a shipyard, a shipyard or ferry that of a shrine, and a shrine that of a
  sign. `0x0046DB80`
- **Fountains and springs.** Whether the text says that nobody got anything depends on the last hero of the army alone.
  The Fountain of Strength, the Fountain of Vigor and the Pool of Power promise 20% more damage or hit points; their
  spells give 25%. `0x00441950`
- **Logbook of the Master Sailor.** The text promises 25% more movement at sea, the hero gets 50%, as with the Sextant.
  `0x00661B50`
- **Creature banks.** If a bank would give more artifacts than fit, the surplus is taken away and should come back as
  others. It never does. `0x00649F20`
- **The announcement of a week** that brings gold can name the wrong thing, such as "1000 wood" for 1000 gold.
  `0x008CC940`
- **Stealth.** A hero with the skill gains experience for each army that he or she passes unseen. Armies two squares to
  the south or two to the east are left out. `0x00546300`
- **Two ramps at one edge.** If a ramp disappears and another one comes to the same edge, armies can go up and down there
  also where that one is closed. `0x004D6C40`
- **Computer armies turn the wrong way** at the end of their move: one that looks to the southeast is turned to the
  southwest. `0x00547230`

## Errors in combat

- **Quick combat.** Walls make the defenders of a town 1.25 to 2 times as strong, in attack and in defense. The game
  divides the damage by the defense of the creature that strikes, where it should take that of its target. So the two
  factors cancel out, and it makes no difference whether the town has a fort, a citadel or a castle. For the same reason
  a hero with the skill Defense lowers the damage of the own army, not that of the enemy. The defense value of the
  creature that is hit does count. The combats between computer players go the same way, and so does what the computer
  expects of a combat. `0x00845D90`, `0x008484B0`
- **Divine Intervention.** For a creature without a wound the two answers are exchanged: one that is healthy and cursed
  keeps its curse, and if there are no others, the spell cannot be cast. `0x005B42F0`
- **Towers.** A creature that flies or teleports onto one is drawn at the ground until it arrives. `0x0056BC30`
- **Guardian Angel.** When creatures under this spell are killed for good, it brings back at most as many as are left, not
  as many as were lost. `0x005F3D20`
- **Summoned obstacles.** The first kind of the list comes too often and the last one too seldom. On grass each of the
  three should come 5 times in 15; it is 6, 5 and 4. `0x0087A770`
- **An enemy who surrenders** gets the text for one who runs away: "Your enemy quickly flees from your sight." The right
  one, "The enemy surrenders and pays you %amount gold.", is in the data and is never shown. `0x006AC080`

## Errors in towns and with heroes

- **The blacksmith** can sell a weapon that the map forbids, because the game asks about another item. If the map forbids
  the wrong ones, the game can even hang at that place. `0x00436940`
- **New skills.** When a hero gets a new level, the game draws one of the primary skills and then does not use the draw:
  the skill offered comes from all of them. `0x0072B010` For Toughness it forgets that it is new, so there can be one
  new skill more among the choices than was meant. `0x0072AA10`
- **The list of heroes in the kingdom overview** shows the damage of a hero of level 1, whatever the level is, and as
  experience 100 for each level and 100 more. `0x00758310`
- **Thieves' guild.** The bar for the income divides wood, ore and the others by their value in gold where it should
  multiply. So it shows hardly more than the gold. `0x00889BB0` In the total income a town that can still get a city hall
  counts as a village. `0x0089A340`
- **Swapping two armies** swaps the creatures and not the formations. `0x00641AB0`
- **Dividing two groups in two windows.** If you move creatures back to the first group, they go to the place with the number
  that the second group has in its own window. `0x006467F0`
- **Caravans.** If you lose a town while the dialog for a new caravan is open, the places behind it in the list keep the
  answer of the one before them, whether they can be reached. `0x0068D570` Of the messages about caravans that arrive,
  the one about full garrisons follows the one before without a gap. `0x004B1010`
- **The mage guild** shows or hides the level texts of its second page as if they were those of level 1 and 2.
  `0x00764670`
- **Buildings that go away** should fade out in the picture of the town. They vanish at once. `0x008B4F30`

## Errors in menus and controls

- **Main menu.** While the options are open the line above them is lit, and while the game asks whether to quit, none is.
  `0x00773DA0`, `0x007743C0`
- **Number pad.** The minus key counts as a point, the point as a slash, and the slash as no key. `0x008D22D0`
- **Limited turns.** Each time the clock stops, for a dialog for example, the player gets up to half a second for nothing.
  `0x008C9330`
- **Players who leave a network game** are named as the map has them, not by the name they gave themselves. `0x004C3A50`

## What the computer does not see

The computer player rates everything in gold, and some of the sums are wrong.

- It pays for creatures and buildings in a town before the price is known, so what it buys there at once is free. What it
  buys in dwellings is paid. `0x00488650`
- It never goes to a War Institute or a library, and its heroes learn nothing there: a skill counts only if the basic
  level of it is worth more than its price, but the value that is asked for the basic level is always 0. `0x0051A420`
- Its caravans between towns arrive too early: the days are those of an army on its way. `0x00483C40`
- It sends an army that has nothing better to do to the nearest place within three steps, not to the most useful one.
  `0x004835A0`
- It does not count what Nobility adds to the growth of its creatures. `0x007E2EE0`
- A shrine that it has seen has no value for it, though a hero may still learn the spell there. `0x0046CC50` The first
  sphinx of a hero is worth nothing either. `0x0046E4A0`
- It walks to every artifact, but it does not put on most shields and light armor. It rates them with a division of whole
  numbers, and all with less than 200 percent come out as nothing: Shield, Dwarven, Steadfast, Lion's and Adamantine Shield,
  Leather, Chain Mail, Plate Mail, Elven Chain Mail, Ring of Protection. They go into a backpack. `0x0051C270` The same
  happens to what only protects from spells: Mind Shield, Badge of Courage, Crystal of Memory, Helm of Seeing, Ring of
  Permanency. `0x0051CE80` What it takes from a defeated enemy goes another way, and the first hero wears it if there is
  room. `0x007FB560`
- It never exchanges an artifact for a better one that it finds. The hero keeps the old one, and the better one lies in the
  backpack, twice. If a second hero of the army has room for the old one, both wear it afterwards. `0x0051DBF0`
- The Sextant and the Logbook of the Master Sailor help only at sea, but it rates them by how much land the map has.
  `0x0051C550`
- In combat it always does what it rates best. A random part of up to 15 percent should make it less predictable, but a
  test for "no value yet" takes every value for none, and the part is always 0. `0x005DFBC0` This is read in the code, not
  seen in the running game.
- These spells it never casts in combat, because each has the value 0 or offers it nothing to do. Life: Defender, Martyr,
  Sanctuary. Order: Displacement, Steal Enchantment, Teleport, Town Gate, Pain Mirror, Steal All Enchantments. Death: Life
  Drain, Sacrifice. Chaos: Sparks, Fire Ring, Magic Mirror. Nature: Quicksand, Terrain Walk. The same is true of what it
  can throw or drink: Binding Liquid, Choking Gas, Cloud of Despair, Holy Water, Blinding Smoke, and the potions of Mana,
  Speed, Quickness, Strength, Resistance and Fire Resistance. An army of yours that fights by itself does as the computer
  does. This, too, is read in the code and not seen in the running game. That it is unfinished work, and not meant so, is
  our reading: nothing in the program says it.
- It sees next to no gain in freeing its creatures from an enemy that interferes with them. `0x005E13F0`
- It believes that a frozen or stunned creature strikes back. `0x005F2810`
- When it chooses whom to strike, it sees next to no gain in killing an enemy that stands beside its creatures and hinders
  them. The sum starts with a number in the millions that does not belong there. `0x005E13F0`
- For Slow on a creature under Haste it takes the speed, which says who acts first, also for the movement. `0x0061A240`
- For Divine Intervention it does not count the hit points of a dead hero if the spell is stronger than needed.
  `0x0078D7A0`

## Stories and rewards that the maps lose

An event of a map carries a script: texts, gifts, fights, what wins and what loses. Some of them cannot do what they were
written for. This part is read in the scripts of the maps and in the code that runs them, and not seen in play. The names in
quotes are those that the makers gave to their events; the player does not see them. How to read the scripts is in
[Scripts](../formats/scripts.md).

- **The reward after a fight.** An event can let creatures attack an army, and has one part for a victory and one for a
  defeat. The game always goes on with the part for the defeat. `0x00824330` So nobody ever gets
  - 100,000 gold, 24 ore, 5 crystal and 16 gems from the Pandora's box in the third map of the Chaos campaign, "The Strait
    of the Lost", after the fight with 24 efreet;
  - 10,000 gold and 8 to 15 of each other material from the Pandora's box in "The Ultimate Mug of Ale", after two cyclopes
    and an archangel;
  - the 6 morale for a garrison that beats the black dragons in the contest map "Who First".

  The text after the ambush in "Life and Death", the fourth map of the Death campaign, is never shown for the same reason.
  Other makers wrote the two parts the other way round, and there the game does what they wanted: the capture of Mirilass in
  "Reflections" of the Nature campaign, the bandits in "First Contact" of The Gathering Storm, and the treasure in "Three
  Queens". It looks as if they had noticed; that is our reading.
- **Quests for the one who killed a monster** take anyone, as soon as the monster is dead. The game answers the question
  for the number of a player with 0 for all of them. `0x00826190` These are the "Medusa Hunter" in the Nature campaign, the
  sea monster in "Unhappy Times", the two dragons in "Danger in the Trees" and the gold golems in "Beebee and the Three
  Pigs".
- **"Who First"** has more of these. Its sleeping dragons never wake: they should on every second day, but the remainder of a
  division is never 0 (see below). `0x0081FC00` And where a player whose number is drawn by lot, 1 to 6, should hear "Today
  is your day!" and get 10,000 gold and a level, nobody is ever drawn, because every player has the number 0. Its Pandora's
  box wins the map for whoever opens it, however the fight ends; that is an error of the map itself.
- **Pages of the story that nobody sees.** The event has its text, and no place on the map has the name of the event:

  | Campaign | Map | Event |
  | --- | --- | --- |
  | Order | "An Unusual Betrayal" | "News from Great Arcan": a messenger tells that the Immortal King marches on the city, and that the armies of the queen join him |
  | Order | "An Unusual Betrayal" | "Witness to Mind Control": a genie who has fled from the troops of Lord Landrew |
  | Order | "To Slay an Immortal" | "Nearing Mazellian": Solmyr and Daeraphena talk before the last fight |
  | Order | "The Price of Peace" | "Titans approach" |
  | Nature | "Together" | "Elwin reaches landing point on shore": he wakes on a ship with red sails |
  | The Gathering Storm, Bard | "Thunderflash Mountains" | "Death's Gate" and "Going to Blightwood", two entries of the journal |
  | The Gathering Storm, last campaign | "Final Showdown" | "Choices", on the Path of Might and the Path of Magic, and "Citadel" |

- **Places that lead to nothing.** The other way round, the map has the place, and the event is missing: "18 centaurs join." in
  the first map of the Might campaign, "half-dead" in the last one of Chaos, "a pirate's daughter" in the tutorial, "join2" in
  "The Pass".
- **The staff of "Internal Conflict".** One of the armies was to get a Staff of Enchantment. The event waits for a mark that no
  other event sets.
- **"Last Man Standing"** in Winds of War has ten texts for the victory and the defeat of its five heroes, Erutan, Mongo,
  Mysterio, Spazz and Tarkin. Nothing calls them.

## Errors that makers of maps should know

- **`combat`**, the attack on an army, always goes on with "If Defeated", also after a victory. What a victory should bring has
  to stand there; a player who loses the fight then gets it, too. `0x00824330`
- **`player(...)`** is 0 for every player. To find out who did something, ask with `is_color` and set a variable for each
  color. `0x00826190`
- **`disable_vc` and `enable_vc`** switch the usual victory, that of the last player left or of the owner of all towns, for all
  players at once, whichever player the action names. `0x00837A70`, `0x00837A80`
- **The script of a hero for a lost combat** runs for every hero who fell, also if the side of the hero won.
- **`-x` in a script** is not the negative number: it gives 1 for 0, and 0 for everything else. Write `0 - x`.
  `0x0081FC20`
- **Division and remainder** do not give their result. `x / y` gives `y`, or 1 if the result is 0, and the remainder is
  the same with its own result. They were to protect against a division by 0; the game still crashes there. `0x0081FBE0`,
  `0x0081FC00`
- **Actions that take something away** and are not carried out yet can turn round when the player saves and loads: a loss
  of 1 luck or morale becomes a gain of 255, and a loss of 5 creatures in a dwelling one of 65,531. `0x0081F680` For the
  attributes of a hero only changes from -128 to 127 survive it. `0x0081DBA0`

## Cheats and hidden menus

The cheats are typed after the Tab key, on the adventure map, in a town or in combat. The player counts as a cheater from
then on.

| Text | What it does |
| --- | --- |
| `nwcSacrificeToTheGods`, `nwcPan`, `nwcSphinx` | Nothing. They were to give the most luck and morale and to show the puzzle map |
| `nwcHephaestus` | On the map it starts a new game. It was to give an Elven Chainmail, and does so in the window of an army |
| `nwcExcalibur` | On the map it writes a picture of the whole map to `entire_map.bmp`. In the window of an army it gives a Sword of the Gods |
| `nwcAphrodite` | In combat: the hero who acts looks like one named Adam and walks as far as he likes. `0x00632900` |
| `nwcOldMan` | The same with one named Jack, who walks slowly and throws boulders that hit an area |

- **[hidden] The menu of cheats.** `heroes4.exe nwcImAGod`, written exactly so, starts the game with a menu bar
  `File` and `Cheat`: creatures of all towns, artifacts, levels, skills, spells, winning and losing. A town then has an
  entry that builds everything. In a network game the menu goes away. `0x0073CE40`
- **[debug] Tools in the same menus.** "Dump Entire Map Image", "Verify External Strings", which looks for missing texts,
  "Dump profile times", stopping the animations, and a small window that shows the use of memory.
- **[hidden] The shroud can stay off.** `nwcPrometheus` or the menu entry "Display Shroud/FOW" is written to the registry
  as `enable_shroud`, so it holds for later games too, except for those in a network. `0x007C8F90`

## Features that were cut

The names of these texts are in `text.h4r`, and the program does not contain them, or it reads them and does nothing with
them.

### Artifacts

- **Six divine artifacts**, one for each magic and one against all magic. Each would forbid all other spells, double its
  own, strengthen the creatures of its side by half and weaken those of the two opposed ones by a third.

  | Artifact | Side | Made from |
  | --- | --- | --- |
  | Holy Crown | Life | Crown, Ruby, Sapphire, Emerald, Pearl |
  | Vampiric Amulet | Death | Chain, Setting, two Onyxes, Dark Ruby |
  | Book of Enchantment | Order | Chapters One to Five |
  | Rod of Chaos | Chaos | Ram's Horn, Crown of Dragonteeth, Infant Dragon Wings, Vial of Sulfur, Fire Snake |
  | Orb of Summoning | Nature | In a box with four keys: Sandalwood, Ebony, Ivory, Mahogany |
  | Shield of Resistance | none | Shield, two Elephant Tusks, Rhino Horn, Rising Sun |

  The game has 40 artifacts in a list of those that never appear (`0x0097C608`). The note of an author is still in the
  text of the Vial of Sulfur: "Need to change this name! It's confusing, sounds like an item that gives you sulfur."
- **The Statue of Legion** and its four parts, known from Heroes III, are in the same list with finished texts, and so are
  the **Boots of Levitation** and the **Victory Banner**. Not even in the list are a **Blowgun**, **Hiking Boots**,
  **Ranger's Moccasins** and a **Padded Helm**.
- **The history of the artifacts.** 215 rows of the table have a text about the past of the artifact. The game loads them
  all and never shows one. An example, of the Potion of Immortality: "A paranoid enchanter named Staad spent several years
  visiting seers and soothsayers before he came up with the ingredients for this potion, only to discover that he couldn't
  use it because it gave him a terrible rash."

### Spells and creatures

- **Precognition**, an adventure spell of Order, level 1: "Casts the Visions spell, and also reveals the details of the
  next 'month of' event." Its message is still loaded: "Next month is the Month of the %Creature." The Potion of
  Immortality has its name in the program: `potion_of_precognition`.
- **Insubstantial** and **Ranged Protection**, two blessings of Life that double the defense.
- **Cave Dweller**, an ability: "The creature cannot be exposed to sunlight. If it ever leaves the underworld, it will
  turn instantly into stone."
- **The Ritual of Summoning.** "After the battle, %hero_name uses the Ritual of Summoning to call %creatures."

### Towns and heroes

- **Dead heroes for money.** The class of a dialog in which a player pays for the return of dead heroes is complete, with
  its text "Which heroes do you want to resurrect?" Nothing opens it, and its picture is not in the data.
- **Caravans that attack** a town of the enemy: "With nowhere to go and nothing to lose, the desperate troops decide to
  ATTACK!" They also took empty towns, "in a daring (and quite unauthorized) display of bravado". Now such a caravan
  hides until the next day.
- **Prisoners** could be moved from one town to another, and an unhappy one had a text about stale bread and warm water.
- **The thieves' guild** compared the best hero, army and creature of each player.

### New games and options

- **Random maps**, in a tab of their own: size, underground, number of human and computer players and teams, no or normal
  water, weak to strong monsters, and a list of the random maps made before.
- **A handicap** for each player, the choice of the **starting hero**, and a **sort by victory and loss condition**.
- **Options** to switch off the subtitles of the films and the keyboard shortcuts, to choose the quality of the films, and to see
  only the result of a combat between computer players.
- **The words beside the numbers** in the window of a creature in combat: "Melee Attack", "Remaining Hit Points" and
  others are loaded and not drawn. `0x006A2940`
- **Sounds** for the start of a combat, for a victory and for a defeat are in the data and are never played.

### In the code only

- **Artifacts for the best army.** The computer has a function that gives the artifacts of two armies that meet to the
  stronger one. It is switched off. `0x00485AE0`
- **A report about a mine** that changes hands. The game still collects the old and the new owner for it, and then
  does nothing. `0x0079CDF0`
- **Frozen rivers** on the battlefield. The function that finds ice is still there, but the game always draws water.
  `0x0062CE80`
- **Date and time of a combat log**, as "3/14/2002 2:05 PM". `0x005FF3F0`

## Where it comes from

- The errors are the comments with the heading `Retail bug:` in the source, 210 of them; `grep -rn "Retail bug:" src
  include` lists all, also those that no player can notice. The code that never runs has the heading `Dead in retail`.
- The texts are in `Data/text.h4r`, the tables `strings.Text` and `table.*`. A text counts as unused here if its name is
  not in `heroes4.exe` as a whole word and the program does not put it together from parts either. The editors use some
  texts of the same file, so a text alone does not say that the game was to have the feature.
- The scripts of the maps come from a text form of all of them that the tools of this project write; what is missing was found
  by comparing the names of events with those of the places, and those of variables, markers and colors with their uses.
- What 2002 had is seen in the [debug map](../matching/naming.md#what-we-call-the-witnesses).
