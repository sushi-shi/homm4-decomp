# Cut features, hidden things and cheats in Heroes IV Complete

What the code and the data of Complete 3.0 (Heroes of Might and Magic IV with The Gathering Storm and Winds of War) say
about features that were planned and never came, and about what works but is never shown. The address behind an entry, such as
`0x0073CE40`, is the function in `heroes4.exe` that does it. What goes wrong in the game is on [another page](bugs.md).

All of this is read in the reconstructed source and in the data, not played through. Tags: **[cut]** a feature
that is not in the game any more, **[hidden]** something that works but is never shown, **[debug]** a tool of the
developers.

## The short version

- **[hidden] Nine pages of the stories** of the campaigns are written and cannot be reached: four in the campaign of Order,
  one in that of Nature, four in The Gathering Storm. They are [in the list](bugs.md#stories-and-rewards-that-the-maps-lose).
- **[hidden] A menu of cheats.** Start the program with `heroes4.exe nwcImAGod`, and the window gets a menu with every
  creature and a good part of the artifacts.
- **[hidden] Three cheats do nothing at all**, and two others start a new game or save a picture of the map.
- **[cut] Six artifacts of a "divine" level**, each made from pieces: the Holy Crown, the Vampiric Amulet, the Book of
  Enchantment, the Rod of Chaos, the Orb of Summoning and the Shield of Resistance.
- **[cut] Random maps.** The texts of the dialog are all there, with water, monster strength and the number of players.
- **[cut] Caravans that attack.** One that found its town in the hands of an enemy was to storm it.
- **[cut] The stories of 215 artifacts.** Each has a text about its past, and the game never shows one.

## Cheats and hidden menus

The cheats are typed after the Tab key, on the adventure map, in a town or in combat. The player counts as a cheater from
then on, until a game is loaded or the next map of a campaign begins: that is not saved.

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

  A map that has the Orb of Summoning all the same gets an orb of Order, where the text says Nature.

  The game has 40 artifacts in a list of those that never appear (`0x0097C608`). The note of an author is still in the
  text of the Vial of Sulfur: "Need to change this name! It's confusing, sounds like an item that gives you sulfur."
- **The Statue of Legion** and its four parts, known from Heroes III, are in the same list with finished texts, and so are
  the **Boots of Levitation** and the **Victory Banner**. Nothing in the game joins the four parts, as their texts promise
  (`0x0065F680`). Not even in the list are a **Blowgun**, **Hiking Boots**, **Ranger's Moccasins** and a **Padded Helm**.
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

- The code that never runs has the heading `Dead in retail` in the source; `grep -rn "Dead in retail" src include` lists it.
- The texts are in `Data/text.h4r`, the tables `strings.Text` and `table.*`. A text counts as unused here if its name is
  not in `heroes4.exe` as a whole word and the program does not put it together from parts either. The editors use some
  texts of the same file, so a text alone does not say that the game was to have the feature.
- What 2002 had is seen in the [debug map](../matching/naming.md#what-we-call-the-witnesses).
