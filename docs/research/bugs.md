# Errors of Heroes IV Complete that one can meet

What goes wrong in Complete 3.0 (Heroes of Might and Magic IV with The Gathering Storm and Winds of War), in the order in which a
player meets it: combat first, the making of maps last. Each entry says what one sees, when, and how to try it. All of this
is in the original game, and the reconstructed source keeps it.

- **[crash]** stands in front of what ends the game, or makes it hang.
- **(seen)** at the end: somebody has done it in the running original game. **(measured)**: nobody has tried it. It stands in the
  code, and we have asked the data, too: the 176 maps of the game (105 single ones, the tutorial and 70 in 18 campaigns), its texts,
  tables and sounds, or saved games. They show the error itself, or how often it can happen. **(read)**: it stands in the code, and
  nobody has tried it yet. So an entry with "read" can still turn out to be harmless.
- **since 2.0**, or another patch or add-on, beside the mark: it came with that one. Without such a word it was in the first release of
  March 2002 already, and no patch corrected it. That holds for nearly all.
- The number behind it, such as `0x00583A40`, is the function in `heroes4.exe` that does it.

What was cut from the game, what is hidden in it, and the cheats are on [another page](dead-code.md). For some of the errors there are
[small maps of ours](../tooling/error-maps.md) on which they show themselves on the first or second day.

## The short version

- **A game saved during a fight in a coliseum is lost**: the game says that the file is bad.
- **[crash] "Pause" and "Replay" in front of a scenario without a prologue** end the game. Seen in play.
- **Creatures vanish when a group is divided between two armies.** Seen in play.
- **In quick combat the walls of a town are worth nothing**, the skill Defense weakens the own side, nobody casts Mass Bless or Mass
  Slow, and Armageddon, Plague, Holy Shout and Life Drain cost spell points and do nothing.
- **Divine Intervention answers the wrong way round** for a creature that has no wound: with a curse on it the spell leaves it out,
  without a curse it takes it.
- **A One-Way Portal can take you where you did not choose**, and a Sea Sanctuary can swallow a whole army.
- **The difficulty often does nothing for the computer players.** The game looks at the wrong team, so it works only while all
  humans are in the first team. In the whole Chaos campaign it does nothing.
- **Whoever rests in a Sanctuary when a map of a campaign is won is gone** for the rest of it, with all artifacts.
- **Four maps of the game do not always start**: "Bandits of the Rifen Maze", "Dannte", "Internal Conflict" and "The Four
  Horsemen". The game says that the file is bad. It is not; start again.
- **The computer gets part of its creatures and buildings for nothing**, takes every map for one without land, and never exchanges an
  artifact for a better one.
- **In combat the computer has no surprises**, and 16 of the spells that a hero can learn it never casts.
- **A treasure behind a fight in an event is never paid.** Whoever wins, the game goes on as if the army had lost.
- **On a full disk a saved game can be cut off without a word.** Seen in play.
- **Fourteen texts of skills promise a skill too early**, and more than twenty artifacts do not do what their text says.

## Combat

- **A game saved during a fight in a coliseum cannot be loaded.** The game lets you save there, but the saved combat forgets its
  two armies. When you load it you read "File ... is bad.", and nothing brings that game back. Enter a Coliseum of Might or Magic
  with a hero, save in the options of the combat, load. The maps have 173 Coliseums, on 72 of the 176 maps. (measured in the maps,
  since The Gathering Storm, `0x005EA8B0`, `0x0076FFE0`)
- **Crusaders, wolves and berserkers strike a stunned or frozen enemy only once.** The game waits for the answer to the first
  strike, and since the enemy cannot give one, the second strike is dropped. It is the same if the first strike itself stuns, and
  for a hero with Grandmaster Melee. Cast Stun on a big group and attack it with wolves. (read, `0x0056F290`)
- **Berserk does not always end after an attack.** It should last until the creature attacks. If the first strike of a creature
  with First Strike kills or stuns the enemy, the spell stays, and in its next turn the creature attacks the nearest one again. The
  same happens to a shooter whose first shot kills. Cast it on nomads that stand beside a small, weak group.
  (read, `0x0056F290`, `0x00569E80`)
- **A gate in ruins still protects the defenders.** Shots across the place of a destroyed gate go on doing half the damage,
  except those of siege machines. The same holds for places where the game took a tree away before the combat began: nothing
  is to be seen there, and shots across them are halved. (read, `0x00583A40`)
- **A creature that flies or teleports onto a tower goes to the ground beneath it first.** It stands on top only when it has
  arrived. Let a flying defender fly onto a tower of its town. (read, `0x0056BC30`)
- **Advanced Pathfinding is worth no more than Basic in combat.** A step on swamp, snow or sand costs the hero 1.25 with both, and
  one through brush there 1.75, where Advanced should make it 1 and 1.5. On the map it does. (read, `0x006257A0`)
- **The window of a creature in combat always has the neutral pictures for morale and luck.** The numbers beside them are right, but
  the game never tells the two pictures what they are to show. The window of an army on the map does. Right-click a creature in a
  fight that has good or bad morale. (read, `0x006A3490`)
- **Resurrection promises one creature too many.** If the spell is strong enough for all the dead, the line of help counts one more:
  "Resurrect 6" for 5 dead ones, and 5 come back. Hold the mouse over a few dead creatures with the spell of a strong hero.
  (read, `0x00804360`)
- **Sacrifice shows any number for the second creature.** The line of help says how many come back before the game knows it. Choose
  the first creature, then hold the mouse over a second one that has losses. The spell itself then gives the right number.
  (read, `0x008077D0`)
- **Divine Intervention answers the wrong way round for a creature without a wound.** One that is cursed is left out and keeps its
  curse, one without a curse is taken. If there is nobody else, the spell cannot be cast at all. (read, `0x005B42F0`)
- **A Potion of Immortality makes a stronger Guardian Angel weaker.** The game does not see that the creatures have the better
  spell already, and puts the one life of the potion in its place. Cast Guardian Angel on many creatures, then use the potion on
  them. (read, `0x005B5D10`)
- **After loading a game that was saved in combat the bonuses of the heroes come apart.** The game keeps the bonuses that a creature
  has from others and forgets who gives them. So a hero who dies leaves the bonuses of Tactics, Leadership and artifacts with the
  army, and when one of two heroes moves, the army loses what the other one gives until that one has moved, too. A creature that a
  mantis holds can stay held after the mantis has gone. Save with two heroes who have Tactics, load, move one, and look at the
  attack of a creature. (read, `0x005F97A0`, `0x005F12F0`)
- **A charge can weaken the blow a little.** Champions and dark champions do more damage after a way of more than five steps: 2%
  more after six, 13% after ten. But the count begins one percent too low. If the way costs only a little more than five steps,
  the blow does 1% less damage than without a charge. It takes one or two steps over a corner on rough ground, or for champions
  through the bushes of a meadow. (read and computed, `0x005EE380`)
- **A Fire Shield asks the wrong side for its protection from Chaos.** Who strikes a creature with a fire shield takes a quarter of the
  damage back, and an eighth with Chaos Ward. The game looks whether the owner of the shield has the ward, and not the one who
  strikes. Let titans strike efreet hand to hand: they have Chaos Ward and take the full quarter. (read, `0x00553440`)
- **Guardian Angel brings back too few after a loss for good.** When creatures under this spell are killed so that nothing can raise
  them, at most as many come back as are still standing, not as many as were lost. (read, `0x005F3D20`)
- **Steal Enchantment can copy a spell that the enemy keeps.** It may pick a blessing that an artifact gives. Then one of your
  creatures gets it, the text says that it was stolen, and the enemy still has it. The same with Steal All Enchantments. The enemy
  needs the Life Shield (Death Ward for all) and one more blessing, Bless for example. (read, `0x00878040`)
- **Displacement does not push straight away from the mouse.** The arrow and the push lie flatter than the line from the mouse,
  more to the left or right. Cast it and turn the mouse around the creature. (read, `0x0051EED0`)
- **In hand to hand combat the creature does not strike from the side where the mouse is.** The place of the mouse around the
  enemy chooses the side, and the game halves its height over the middle of the enemy, where it should double it. So only straight
  above, below, left and right are right, and in between the side lies too flat: with the mouse at 45 degrees above the right the
  creature goes to a place at 14 degrees. Hold the mouse steeper than the side that you want. The pointer shows the side that the
  game has taken. (read and computed, `0x0056F600`)
- **A line of Quicksand that is drawn quickly has gaps.** One movement of the mouse adds one patch at most, however far it goes.
  Cast it, click, and draw a long line with one fast movement. (read, `0x007F27F0`)
- **Armageddon costs no spell points.** The game forgets to take them, so a hero who has the 12 points once can cast it in every
  turn, and the computer can, too. Look at the spell points before and after. In quick combat it is the other way round, see
  below. (read, `0x00718D60`)
- **Magic Mirror throws the Fireball of your own hero back at the hero.** The spells that hit an area, Fire Ring and Sparks do not
  ask whose creature has the mirror. Let faerie dragons of your own stand at the edge of your own Fireball: a second one, half as
  strong, falls on your hero. (read, `0x00717470`, `0x00714DC0`, `0x008670A0`)
- **Smoke at the edge of the battlefield is paid for and does not come.** The mouse asks for less room than the cloud needs. Near
  the left, the right and the lower edge the potion flies, the points or the Vial of Blinding Smoke are gone, and nothing appears.
  The combat can even stand still after it. Let a hero cast it at the last cells of the other side. (read, `0x0087B120`,
  `0x0087B150`)
- **Who saves after Town Gate loses the army that had escaped.** Cast Town Gate while summoned creatures of yours are on the
  battlefield. They go on fighting. Save, load and let them die: without the loading your army stands in its town, now it has
  lost, and the heroes are prisoners. (read, `0x00578F20`)
- **A wand stays empty after Town Gate.** The end of a combat fills the wands of those who are still there. (read, `0x00572F90`)
- **A shooter who is stunned by the answer shoots a second time all the same.** In hand to hand combat a stunned creature does not
  strike again. (read, `0x00569B10`)
- **Some spells are not kept for the next turn.** The game has the spell that a hero cast last ready again. With Fire Ring,
  Teleport, Martyr, Quicksand and Rock Growth it is the one before, though the table of the spells says otherwise. (read,
  `0x00715820`)
- **The gate of a citadel can sound destroyed and stand.** One blow takes 50 points at most off it, and the sound goes by the
  whole blow. (read, `0x005C0D10`)
- **The sound of Armageddon ends with two clicks**, about half a second apart. The game plays a long sound in pieces of two
  seconds and fills the last one up with zeros. For most sounds that is silence, but this one has 8 bits, and there 0 is the
  lowest value and not the middle. All others of this kind are too short, begin again at their end, or are never played. (measured
  in the sounds, `0x0085C8F0`)
- **Sorrow gives a Crusader the worst morale there is**, though the text of the class says that the Crusader always has the best. The
  Mirth of the class cannot be ended, so both spells stand side by side, and the game asks for Sorrow first. A hero with the Harmonic
  Chainmail has the same. Mirth does not help, the hero "already has that spell". The Bard keeps the best luck under Misfortune.
  (read, `0x005F0020`, `0x005EFF50`)
- **Mirth only covers Despair.** Despair ends Mirth, but Mirth ends nothing except Sorrow. If somebody takes the Mirth away, the 10
  points less are back, and until then another Cloud of Despair does nothing. (read, `0x005F0220`)
- **No log and no tree trunk ever lies in the snow.** The game has 25 of them for battlefields on snow, beside the 50 rocks,
  bushes and trees that one sees there. The table that says what suits which ground calls them "snow logs", the program looks for
  "snow_log", and what it does not find there it never places. Three more names in this table are wrong, those of the lines that
  keep burnt logs, swamp logs and swamp bushes out of other obstacles. So these can grow into trees, rocks and each other. Look at
  a few battlefields in snow and in swamps. (measured in the table of the obstacles, `0x00608DB0`)
- **Rock Growth likes the first rock of its list.** On grass each of the three should come 5 times in 15; it is 6, 5 and 4. The
  obstacles of a new battlefield are drawn in the same way. (read, `0x0087A770`)
- **Cracks and bushes on the ground show only their far corner.** What lies flat on the ground and is longer than wide is drawn in part
  only: of a crack of 107 x 61 pixels a spot of about 10 x 12 is left. It blocks nobody, one can walk over it. Look at a battlefield on
  volcanic ground. (seen, `0x00587E60`)
- **Creatures can lie wrongly in front of or behind a wall or a large obstacle** at 800x600 and 1024x768. The edges at which such
  a picture is cut are a few pixels off; at 1280x1024 they are right. (read, `0x00638B80`)
- **Numbers and texts over the battlefield stand still near its left or upper edge**, where they should drift on along it.
  (read, `0x0088CB70`)
- **The Potion of Immortality shows the flask of another potion** when a hero drinks it in combat: the blue one of the Potion of
  Mana. It turns above the hero's head, then the guardian angel comes. The game has a grey flask for it that is never seen. (seen,
  `0x00550ED0`)
- **An enemy who surrenders gets the text for one who runs away**: "Your enemy quickly flees from your sight." The right one, "The
  enemy surrenders and pays you %amount gold.", is in the data and is never shown. (read, `0x006AC080`)
- **A creature in the open gate of a citadel or a castle fights as if it stood in the moat**: 25% less attack and 20% less defense. The
  game looks at the ground alone, and under the lowered bridge that is the moat. Let a defender stop in the gate, and compare the
  damage that the cursor promises with that one step farther inside. (read, `0x005F1CC0`, `0x005EE170`, `0x005F1ED0`)
- **Quicksand on the bridge of a castle works only after loading.** While the gate stands open the game takes the bridge for grass
  and leaves out the quicksand on it. The saved game does not say so. Let a defender stand in the open gate, cast Quicksand on the
  bridge beside it, save and load: now a step there costs half of a turn. (read, `0x005780A0`, `0x006253E0`)

### Which spell ends which

The texts of the game do not tell all of this. It is read in the code (`0x005F0220`, `0x005F23D0`, `0x005B4A00`, `0x005B5D10`);
the errors are above.

| Spells | What happens |
| --- | --- |
| Bless and Curse, Fortune and Misfortune, Mirth and Sorrow, Berserk and Song of Peace | the later one ends the other |
| Haste or Speed, and Slow or Fatigue | each of one pair ends both of the other pair |
| Hypnotize and Charm | the second one sets the creature free (since 2.0) |
| Anti-Magic | ends all that can be dispelled, and then keeps every spell off, those of friends, too |
| Necromancy Ward | ends raised creatures on whom it is cast, and nobody can be raised under it |
| Healing | ends Poison, Plague and Stun; the text does not name Stun |
| Martyr and Hypnotize | hypnotize the one who protects, and Martyr ends. Hypnotize the one who is protected, and it stays (since 2.0) |
| Song of Peace, then Hypnotize | both stay |
| Binding | keeps Displacement off, and not Teleport. It ends when the one who holds moves or binds somebody else (`0x0056BC30`), and not when he waits or defends; the text says that any action but an attack ends it |
| Bind Flyer | Flight cannot be cast on its victim, who "already has this ability" |

Two spells that do the same can be paid for twice, and the second one is worth nothing: Haste on Speed, Slow on Fatigue. The game also
lets you give First Strike, Regeneration, Magic Mirror and the resistances against fire and cold to creatures that have them by nature.
And take care with Anti-Magic on creatures that you have raised with Animate Dead or Death Call, on vampires that you have raised, and
on illusions: it destroys them. Raised skeletons and ghosts are safe.

## Quick combat

The combats between computer players go the same way, and so does what the computer expects of a combat. All that is different from a
combat by hand, also where it is no error, is on [a page of its own](quick-combat.md).

- **The walls of a town are worth nothing.** They make the defenders 1.25 to 2 times as strong in attack and in defense, but
  the game divides the damage by the defense of the one who strikes, where it should take that of the target. So the two cancel out,
  whether the town has a fort, a citadel or a castle. (read, `0x00845D90`, `0x008484B0`)
- **The skill Defense and the spells that protect harm the own side**, for the same reason. With Grandmaster Defense the own
  creatures do a third less damage, and nobody is protected. Heavenly Shield does the same to the friend who gets it.
  Misfortune, Disrupting Ray and Acid make the enemy strike 1.5, 1.25 and 1.2 times as hard. Let the same two armies fight with
  and without the skill. (read, `0x00845D90`, `0x00846000`)
- **Armageddon, Plague, Holy Shout and Life Drain do nothing.** The hero pays the spell points and loses the turn, and nobody is hurt.
  Yet the game finds these spells good. Send a hero who knows one of them against more and weaker groups. (read, `0x00846F30`)
- **Nobody casts a mass spell that works on one side only**: no Mass Bless, Mass Speed, Mass Slow or Mass Curse, 26 spells in all.
  The game wants the own side to gain more for each hit point than the other. If the spell does not touch the other side, it
  compares 0 with 0 and gives up. Mass Healing and Divine Intervention have a second reason: all that is no blessing counts as
  harm. Give a hero one such spell and look at the spell points after the combat. (read, `0x00847F00`)
- **Poison and Retribution strike three enemies at once.** The table of the spells has a 3 for the turns that they work, and the
  game takes it for the number of creatures, as with Inferno. So Retribution, which should only answer a blow, is a weapon of
  Life, and mages prefer Poison to Magic Fist when three enemies are left. (read, `0x00846CF0`, `0x008477C0`)
- **The Phoenix does not rise, but raises others.** When it dies it stays dead. While it lives it casts Rebirth like a spell on
  any friend who has lost somebody, 55 hit points for each phoenix. (read, `0x00847E10`)
- **The Catapult shoots at half its strength from 40 rows on**, and the armies start 43 rows or more apart. By hand it has
  no penalty at any distance. (read, since Winds of War, `0x005EDCC0`, `0x00650DC0`)
- **The boost of a fountain lasts for ever.** The Fountain of Strength, the Spring of Speed, the Fountain of Vigor and the Pool of
  Power help until the next combat, but only a combat that is played ends it. With quick combat the hero keeps 25% more damage or
  hit points or 3 more speed for the rest of the game. The maps have 1,048 of these four, on 145 of the 176. (measured in the
  maps, `0x00441950`, `0x005EB4A0`)
- **The Potion of Immortality does not work.** A hero who has drunk it on the map dies in quick combat like any other. The text
  says that it can be used before a battle and brings the hero back at once. Twelve lie on "Final Showdown", the end of
  The Gathering Storm. (measured in the maps, `0x005EBED0`, `0x00845410`)
- **Equally fast creatures do not take turns.** All those of one side strike before the first one of the other, and the defender
  begins. In a combat that is played the sides alternate, and the attacker begins. Let two equal armies fight both ways. It
  happens often: 24 of the 74 kinds of creatures have the speed 6, and of all pairs of kinds one in six is equally fast. (measured
  in the table of the creatures, `0x00848A80`)
- **The Sword of Swiftness and the Bow of the Elf King give no further attack.** Quick combat asks only for creatures that strike or
  shoot twice by nature. Fight the same combat both ways. (read, `0x00847410`)
- **Nobody casts Mass Curse or Defender.** Among all blessings and curses only these two lack the mark in the table of the spells
  that says what they are good for, so they count 0. Curse has it. (measured in the table of the spells, `0x00848090`)

## Heroes, spells and artifacts

How heroes grow, with the numbers, is told on [a page of its own](heroes.md).

- **A Witch's Hut can make an Archmage, and the hero does not become one.** Whoever has the class of two schools of magic and two
  levels in other schools learns one more there, and that is enough. The hut does not look for the new class, so it comes only
  with the next skill. The altars and the schools look at once, and so does the hut for the heroes of a computer player. The maps
  have 145 of these huts, on 77 maps. (measured in the maps, `0x00670940`, `0x00737D30`)
- **A dead hero can study.** The Magic University and the War University refuse an army whose heroes are all dead, but with one
  living hero there the window offers the dead ones, too. Choose one, pay, and he or she has the skill. The maps have 257 of these
  universities, on 113 maps. (measured in the maps, `0x007660A0`, `0x0083D7F0`)
- **New levels.** The game draws one of the hero's primary skills for the next choice and then does not use the draw: the skill comes
  from all of them. And when Combat is offered for the first time, the game forgets that it is new, so there can be one new
  skill more among the three than was meant. (read, `0x0072B010`, `0x0072AA10`)
- **Fourteen texts of skills promise a skill too early.** For the level Grandmaster in a school of magic a hero needs both of its first
  two other skills at Grandmaster, and for Master the second one at Expert. The texts speak of Master and Advanced. So a hero
  with Master Life Magic, Master Healing and Master Spirituality is not offered Grandmaster Life Magic. And Grandmaster Scouting takes
  Master Pathfinding, not Expert. In one text it is the other way round: for Grandmaster Melee, Expert Combat is enough, where the
  text asks for Master. The other 109 of these sentences are right. (measured in the texts, `0x00853F00`)
- **Endurance can be cast again and again on the same creatures.** It should help each group once a day. But creatures that you
  divide off have the new movement without the mark of the spell, and when they join the others again, the mark is gone for all.
  Cast it on ten dwarves, take one away with Shift, put it back and cast again: they have twice the gift. The hero gets it only
  once, so the dwarves must go on alone. (read, `0x00506190`, `0x0063D300`)
- **The window of an army counts the skills and artifacts of dead heroes.** In combat they are left out, so the creatures have less
  attack, defense, speed, luck and morale there than the window says. Let a hero with Leadership or Offense die in a battle that you
  win, and compare the numbers with those in the next battle. What the dead go on doing: they lower the morale of an army of
  another kind, also in combat, and their Scouting still finds hidden armies. (read, `0x0063D6E0`, `0x00651800`, `0x00651860`,
  `0x00640310`, `0x00642860`)
- **Many artifacts do not do what their text says.** All 255 texts were compared. Of those in the table 169 lie on the maps, on 82
  of them; others come by chance. (measured in the texts and the maps)

  | Artifact | Text | Game | Where |
  | --- | --- | --- | --- |
  | "All friendly targets": Adamantine, Dwarven and Steadfast Shield, Axe of Legends, Badge of Courage, Cape of Protection, Crusader's Mace, Helm of Command, Ring of Protection, Sword of the Gods, Warlord's Ring, the speed of Mullich's Helm of Leadership | all friends | creatures alone, no hero, not even the one who carries it | `0x005CFF30` |
  | Angel's Blade | all friends do 50% more damage to creatures of Death | nothing; its attack and defense work | `0x00659450` |
  | Ankh of Life | 5% resurrection; Basic Resurrection (20%) for a hero without the skill | 10% for both | `0x00659450` |
  | Arrow of Slaying, David's Sling | 50% more damage to creatures of level 4 | twice the damage | `0x005EE380` |
  | Breeze the Falcon | 2 more scouting | 1 more | `0x00659450` |
  | Dragon Scale Shield | 30% defense for all creatures | 25% | `0x00659450` |
  | Flaming Sword | 30 points of fire damage, 3 more for each level | 40 and 4 | `0x00659450` |
  | Logbook of the Master Sailor | 25% more movement at sea; 20% for a hero with Seamanship | 50%, as with the Sextant; the 20% for all friends, with or without the skill | `0x00661B50` |
  | Mayhem Staff | 50% more for all spells of Chaos that do damage | for all but Fireball | `0x00661920` |
  | Necklace of Charm, Statesman's Medal | Basic Charm (15%), Basic Diplomacy (30%) for a hero without the skill | 5% and 10% | `0x00659450` |
  | Ring of Flares | all spells cost 2 points | they cost 2 points less (since The Gathering Storm) | `0x00663460` |
  | Ring of Speed | 2 more speed for all friends | not for the other heroes | `0x00659450` |
  | True Gryphonheart Blade | only a Gryphonheart can use it in battle | everybody can | `0x00659450` |
  | Wand of Fireballs | begins with 8 points | 6, so the second Fireball comes a round later | `0x00549D20` |
  | Wand of Healing | begins with 2 points | 4 | `0x00549D20` |

- **The fountains promise too little.** The Fountain of Strength, the Fountain of Vigor and the Pool of Power say 20% more damage
  or hit points, and their spells give 25%. The Spring of Speed shows 2 and gives 3. And if the last hero of the army has drunk
  before, the text says that nobody got anything, although the first one did. The maps have 1,048 of these four, on 145 maps.
  (measured in the maps, `0x00441950`)
- **The Buoy gives no luck, and the Idol of Fortune only one of its two gifts.** The help of both promises luck and morale. The
  Buoy gives morale, the idol draws one of the two at each visit. The maps have 231 Buoys and 92 idols, on 99 maps. (measured in
  the maps, `0x0075E650`)
- **Mass Healing on the map can be paid for nothing.** If only a dead hero of the army has wounds, nobody is healed, and the spell
  points are gone. The other healing spells leave the dead out. And Divine Intervention does not bring dead heroes back there, though
  its text says so. (read, `0x00507440`)
- **A magic well says that it helps, and then does not**, if only a dead hero has room for more spell points. The same with the
  other places that give them. Their help says that the points rise *to* 35% of the most that a hero can have, or 50, 65, 80, 100;
  the game adds so much. The maps have 991 places of this kind, on 147 maps. (measured in the maps, `0x00779A00`, `0x00778DC0`)
- **Stealth.** A hero with Advanced Stealth or better gains experience for each army that he or she passes unseen. Armies two
  squares to the south or two to the east are left out. (read, `0x00546300`)
- **A lasting malus can disappear when two groups are joined.** The group that stays keeps its own, and that of the
  other one is forgotten. (read, `0x0063D300`)
- **A hero can win a combat and be out of action.** If less than one percent of the hit points is left, 1 of more than 100 for
  example, and the hero gains a level by this combat, none are left afterwards. He or she is not dead, but takes part in no combat
  until the next day. (read, `0x0072BCA0`)

- **Visions can be cast twice on one day**, and the second time you pay for nothing. Endurance and Pathfinding refuse then and cost
  nothing. (read, `0x00508FD0`)

### Smaller differences between a text and the game

All of it is read in the code; the tables agree with it.

| What | Text | Game | Where |
| --- | --- | --- | --- |
| Class Summoner | 20 more points of experience in creatures each day | 10 more | `0x00664A20`, `0x00732140` |
| Grandmaster Melee | divides the defense of creatures by 4 | by 6. Only the megadragon, with 50, is hard enough to show it | `0x00732060` |
| Quicksand | its size grows with the level of the caster | 20 squares, and more only with the skill in Nature Magic | `0x007F27F0` |
| Displacement | moves the target 2 yards | up to 8 squares, which are 8 feet | `0x00860120` |
| Armageddon | damage to all targets | not to the hero who casts it | `0x005B4A00` |
| Terror, of nightmares and dark champions | one turn | two turns | `0x005F2730` |
| Regeneration | heals all wounds | 50 hit points in a turn. That is enough for a troll with 45, not for a dark champion with 200 | `0x005679F0` |
| Evil eye | Curse, Disrupting Ray, Slow, Sorrow, Weakness, Magic Leech, Misfortune | no Magic Leech, Fatigue for Slow, and Cancellation, Cowardice and Forgetfulness as well | `0x00552CB0` |
| Sulfur Vein, if you cannot pay | 20 wood | 10 wood | `0x0079DCA0` |
| Arsenal of a Stronghold | names all wares but one | it sells a Shield, too. The other five shops have it right | `0x0059ACC0` |

## Towns and buildings

What a town brings, and what it costs, is told on [a page of its own](towns.md).

- **[crash] The arrow down ends the game in a town that has no army beside it.** The button that moves the garrison into the army
  is hidden there, but it still hears its key. It takes a player with eight armies, or a town without a free place around it;
  otherwise the window makes an empty army. Open the town and press the arrow down. The first release asked first whether there is
  an army, and did nothing. The patch for the network game put another question in front. (read, since 2.0, `0x008B0F80`)
- **Creatures vanish when a group is divided between two armies.** Hold Shift, drag creatures onto the same kind in the other army and
  choose fewer than stood there. The difference should go back to the group you came from, but it goes to the slot opposite the
  target. If others stand there, it is lost. Seen in a town with 18 dwarves in the first slot of the garrison and an army that has
  its hero in the first slot and 18 dwarves in another: after 26 to 10 there were 28 dwarves in place of 36. Inside of one army
  such a choice does nothing. (seen, `0x006467F0`)
- **A creature is lost if a key moves the armies while it hangs on the mouse.** Drag creatures away from their place in the window
  of two armies, hold the button and press the space key, so that the armies change places and others stand in the empty slot. If
  you now let go beside the slots, those on the mouse cannot go back and are gone. The same in a town. (read, `0x00537EB0`)
- **Tired creatures get fresh when a rested one joins them.** Put one rested dwarf to ten without movement in the army beside it,
  then drag all eleven to the other army. They need not pay for the way and have more movement than before. (read, `0x00646680`)
- **The arrows between two armies and the space key leave a dead hero behind who has no movement left.** Dragging takes the dead hero
  along. (read, `0x00647280`)
- **The window for buying shows an attack and a defense that are one too low** for many creatures: a bandit has 8 and 8 there, and
  9 and 9 in the window of an army. The game cuts the number off where it should round. It is so for 31 of the 74 creatures.
  (measured in the table of the creatures, `0x007F99C0`)
- **The same creature has 27 movement in the shop and 9 in combat.** The windows that sell creatures count the small cells of the
  battlefield, the window in combat counts three of them as one, and so do the texts of the artifacts. Compare a bandit in both.
  (read, `0x006A5060`)
- **The bars for the income at the thieves' guild show hardly more than the gold.** Wood, ore and the others are divided by their worth
  in gold where they should be multiplied, so 4 wood a day count 0 and not 500. The whole of the map, which the bars are measured by,
  counts a town that can still get a city hall as a village, and an abandoned mine that somebody has taken twice, until the game
  is loaded. (read, `0x0088A0D0`, `0x0089A340`, `0x00426CE0`)
- **Swapping two armies** swaps the creatures and not the formations. (read, `0x00641AB0`)
- **Caravans.** If you lose a town while the dialog for a new caravan is open, the places behind it in the list keep the answer of the
  one before them, whether they can be reached. (read, since 2.0, `0x0068D570`) When several messages about caravans arrive together,
  the one about full garrisons follows the one before without a gap. (read, `0x004B1010`)
- **The window of a mage guild** shows or hides the level texts of its second page as if they were those of level 1 and 2. (read,
  `0x00764670`)
- **Buildings that go away** should fade out in the picture of the town. They vanish at once. (read, `0x008B4F30`)
- **The Great Library opens all levels of spells only in its own town.** The text says that all Institutes of Magic of the player have
  spells as if they were Level 5. Another town of Order gets them only when something is built there, whatever it is. Take two such
  towns and look into the institute of the other one. (read, `0x0089B780`)
- **The window with all creatures of a town says a growth that is one too low.** With a governor or another bonus the growth of a week
  is seldom a whole number. The window of the town rounds it, and this one cuts it off. A town of Life with a governor of Basic
  Nobility gets 9.9 pikemen: "10" in the town, "9" here. It is so for 119 of the 240 pairs of a dwelling and a level of Nobility. The
  creatures that come are right. (read and computed, since 2.0, `0x005C5C00`, `0x008B79F0`)
- **The window for a caravan tells of armies that you cannot see.** It looks for the way around all hostile armies, also those in the
  fog. So "blocked by the enemy" where the map shows nobody, or more days than the way is long, means that somebody stands there. Look
  at a town of yours on the other side of ground that you have seen once and do not see now. (read, `0x0068DEE0`, `0x004FE640`)
- **The Festival of Life helps every town of the player.** The text says 25% more creatures for the other Strongholds, and the game
  gives them to towns of every kind. (read, `0x00898310`)
- **The Undead Transformer makes more than it promises.** Its window speaks of ghosts for creatures of level 3 and 4. Those of
  level 4 become vampires, as the help of the building says, and black and faerie dragons bone dragons. The new creatures have the
  movement of a whole day, so an army that has gone its way and is transformed whole can go on. (read, `0x0084CA70`, `0x006410D0`)
- **After another governor is chosen the town still shows the old growth** of its dwellings when the mouse is over them. A right click
  has the right number. The same after the Grail is built. (read, `0x008BBC60`, `0x008BAEC0`)
- **A governor loses the old town even if the new one refuses.** Let a hero who governs one town visit another whose governor has more
  Nobility, and choose him or her there. The game says that the other one stays, and the first town has no governor any more.
  (read, `0x0069DEE0`)
- **"You know of no route from A to B" names the two towns the wrong way round.** The three texts beside it have it right. Choose a
  caravan from a town on an island. (measured in the texts, `0x0068F1F0`)
- **Your own town opens while a computer player moves**, by a double click on the map or in the list, and you can buy there. The keys
  are locked then, the clicks are not, and only the pointer is hidden. If the computer player is an ally, a ship that you build is paid
  by the ally and belongs to it. (read, `0x00894E00`, `0x004BE7B0`, `0x008B8F10`, `0x0089DD60`)
- **A hero freed from the prison of a town is not seen in the garrison** until something else changes there or the town is opened
  again. (read, `0x008B8680`)

## The map

What each place gives, to whom and how often, is on [a page of its own](places.md).

- **The X in the dialog of a One-Way Portal can send the army through it all the same.** The dialog shows three exits. If you move
  the bar down and then close it with the X or Escape, the army stands at the exit in front of the first one shown. It takes a
  portal with four exits or more. Five maps have one: "Shadows in the Forest", "There's Gold in Them Thar Hills!", "Last Man
  Standing", "The Dragon's Wrath", and "Together", the last map of the Nature campaign. (measured in the maps, `0x006FA300`)
- **Who leaves a Sea Sanctuary with no free water beside it loses the whole army**, heroes and all. The creatures are taken out
  first and a place is sought afterwards. It also happens on a new day when the owner cannot pay the 200 gold. Enter with a ship,
  fill the cells around it with others, and leave. The Sanctuary on land stays closed in this case. The maps have 27 Sea
  Sanctuaries, on 15 maps. (measured in the maps, `0x0080CEA0`)
- **A plundered bank soon has its whole reward again, with almost nobody to guard it.** The game takes the creatures and the
  treasure away and forgets to take away what the reward is worth. After 28 days of rest the first new creature stands in front of
  all of it: at a Hideout one or a few bandits with at least 1,500 gold, where 40 stood at the start; at a Dragon City one black
  dragon with more than 12,000 some weeks later. The maps have 1,925 banks, on 170 of the 176. (measured in the maps,
  `0x00649240`)
- **A new Lair and a new Pyramid give less than they are worth.** The value of the guards is paid in artifacts first, and the rest
  in materials. For these two the table has no materials at the start, so the rest is lost: a Lair worth 4,060 gives artifacts for
  2,500, and no gold. What a bank gains later is paid. The maps have 191 of the two, on 102 maps. (measured in the maps, `0x0064AF80`)
- **A bank with more artifacts than it may give** loses some of them. They should come back as others that are worth as much,
  and never do. (read, `0x00649F20`)
- **After loading nobody remembers which dwellings they have seen.** A right click on one that you have visited tells how many
  creatures wait there: "You can recruit 23 halflings here." Save, load, right click again without a hero near it: "Halflings can be
  recruited from here." Your own dwellings are not forgotten. (seen, `0x0043CD50`)
- **Wrong sounds.** The dialog of a Sign plays the sound of a shipyard, that of a Shipyard or Ferry the one of a shrine, and that
  of a Shrine the one of a sign. The maps have 1,473 of these places, on 162 maps. (measured in the maps, `0x0046DB80`,
  `0x005022A0`)
- **Half of the mines fall silent.** Of the gold mines, for example, those that look to the same side as the first one you come
  near are heard once and never again until you quit the game and start it again. Those that look to the other side are always
  heard. It is the same with the other kinds. Go near a mine, go far away and come back. On 168 of the 176 maps two or more mines
  of one kind look to the same side. (measured in the maps, `0x00502470`)
- **Four objects have a sound that nobody hears**, because its name is spelled in two ways: the Abandoned Gold Mine, the Abandoned
  Alchemist's Lab, the dwelling of the water elementals and the Sapphire of Defense. All others of the 180 sounds for places on the
  map are found. (measured in the names of the sounds, `0x00502620`)
- **A Blacksmith on the map takes gold for nothing after a creature was dismissed there.** Double click a creature in the window
  of the Blacksmith, dismiss it, close, and buy a potion: the creature still stands there and is selected, the gold is gone, and
  nobody has the potion. In a town the window is drawn again. The maps have 158 Blacksmiths, on 91 maps. (measured in the maps,
  `0x006741A0`, `0x00673DC0`)
- **An army that you sent to sleep is awake after loading.** The key H for the next hero stops at it again, and the end of the turn
  warns of its movement. (seen, `0x005232E0`)
- **The lodges show 2 points of movement and give none on that day.** The game writes down first that the army was there, for the
  easier ground, and then takes it for one that has had its points. They come with the next six mornings. It is so at the
  Brimstone Lodge, the Winter Lodge, the Desert Hut, the Barbarian's Camp and the Wet Log Inn; the Stables give theirs at once.
  Look at the movement of the army before and after the visit. The maps have 367 of the five, on 109 maps. (measured in the maps,
  `0x00448EA0`, `0x00641FC0`)
- **The Stables say "no benefit" and do help.** As long as anything is left of the last visit, the map shows that. But a visit on
  a later day begins the seven days anew. Its dialog shows 5 points, and they come from the next morning on. The Rally Flag with
  its 28 days does the same. The maps have 281 Stables and 66 flags. (measured in the maps, `0x00641FC0`, `0x00651E90`)
- **A tavern on the map often has a new hero on the very next morning.** Its week also runs while a hero waits there, and hiring
  does not begin it anew. The text speaks of another seven days, and in a town it is so. Go to a tavern in the second week or
  later, hire, wait for one night and look again. The maps have 50 taverns, on 33 maps. (measured in the maps, `0x00470DF0`,
  `0x004705E0`)
- **A Sea Sanctuary does not say what it costs.** It takes 200 gold a day like the one on land, whose text tells so. Enter with a ship
  and look at your gold. The maps have 27, on 15 maps. (measured in the maps, `0x0080B120`)
- **The Mana Vortex tells the wrong player: "You have already used the Mana Vortex."** It is closed to everybody for a week,
  whoever used it. Two players visit it one after the other. The maps have 86, on 55 maps. (measured in the maps, `0x00445BF0`)
- **At the Cartographer's Tower you read the text of the lookout towers**: your legs feel like rubber after climbing to the top.
  The two texts of its own, with the maps of three decades at sea, are never shown. (read, `0x008425E0`)
- **The Trading Post does not explain how to trade.** Where the marketplace of a town tells it, the window has its own name a second
  time. The maps have 154 of them, on 84 maps. (measured in the maps, `0x00474110`)
- **"Unfortunately, you have no heroes in your army", and it is not your army.** If a computer player wins an abandoned mine and
  all its heroes fall in the fight, you read the message that is meant for it. At a mine and at a town the game asks first whose
  army it is. The maps have 143 abandoned mines, on 47 maps. (measured in the maps, `0x00424380`)
- **A Quest Gate stays in the quest log for ever.** It comes in when it refuses you. Once you have done what it asks, the army
  walks through without a visit, and nothing takes it off the list. A right click goes on telling the task, and the quest does not
  count for the score. The maps of the game have 140 of these gates, on 61 maps. Try it on "Manifestations" with the Spider's Silk
  Arrow. (measured in the maps, `0x007EEE00`, `0x007EE670`, `0x007EE930`)
- **A ship can dig for the Grail.** It makes a hole in the sea, and the movement of the day is gone. (read, `0x004AC160`)
- **Two ramps at one edge.** If a ramp disappears and another one comes to the same edge, armies can go up and down there also where
  that one is closed. (read, `0x004D6C40`)
- **Armies of the computer turn the wrong way** at the end of their move: one that looks to the southeast is turned to the southwest.
  (read, `0x00547230`)
- **Weekly places and windmills draw again after loading.** Whether a Woodcutter's Cottage, an Imp Pit and the like bring their
  material or 500 gold next week is drawn a week ahead and not saved. What a windmill has is saved, but drawn anew all the same.
  The same saved game always draws the same: for another draw load it, save again and load that one. The maps have 1,239 of them,
  on 153 maps. (measured in the maps, `0x008CCD20`, `0x00478720`)
- **An event under an army happens once more after loading.** The army has forgotten that it was there. It takes an event that can
  happen more than once, one that gives gold for example: stand on it, save, load, open the window of the army and close it. It is
  once for each loading, and the same with a Quest Gate. The maps have 26 such events, on 17 maps. Nearly all bring a text or the
  end of the map; in "First Contact" of The Gathering Storm the 150 bandits of the ambush come again, as they do when one steps
  off and on again. (measured in the maps, `0x005265A0`, `0x00523640`, `0x00529E20`)
- **A game saved in a combat that an army of nobody began loses the beginning of the next day.** These armies move when all
  players have ended their turns: with "Mobile Guards" all that stand near one of your armies, and those that wander in any case.
  Save in the combat, load and win: the timed events of the new day never come, caravans are a day late, there is no automatic
  save and no word about the new month, and all these armies move a second time. The maps have 644 armies that wander, on 68 maps.
  (measured in the maps, `0x004E5D80`, `0x004B3710`)
- **Creatures beside a random hero feel the difficulty twice.** Armies without a player are 1.5, 2 or 3 times as big on the three
  upper levels. If the author of the map left the hero in such an army to chance, they become 2.25, 4 or 9 times as big, and on
  the easiest level 0.44 instead of 0.67. It is so in armies, garrisons and towns on about 20 maps, among them "Diaspora", "The
  Pass", "Heart of Winter" and "Zanfas' Challenge", and on some of the campaigns: in "An Unusual Betrayal" 400 bandits become
  3,600. (measured in the maps, `0x0063E240`, `0x00730F00`, `0x00641A60`)

## Computer players

How they think, what they count and what they forget is told on [a page of its own](computer-players.md). Here is what one can meet.

### Money and towns

- **The difficulty often does nothing for their income.** From the easiest to the hardest level a computer player should have 0.75
  to 2 times its income, unless a human is in its team. The game looks at the wrong team. With all humans in team 1 it works. With
  all humans in team 2 only the computer players of team 1 get it, and with humans in later teams only, nobody does: the game is
  then harder than it should be on the easiest level, and easier on the hard ones. For one player alone it works on 50 of the 70
  maps of the campaigns and, whatever the color, on 55 of the 106 others. It never works in the Chaos campaign, nor in "Seeking
  the Steel" (Life), "A King's Choice" (Might), "At the Crossroads", "An Enemy's Trust" and "An Unusual Betrayal" (Order), "The
  Uncivil War" (The Gathering Storm) and "Frostrift River Pass" (Winds of War). (measured in the teams of the maps, `0x004D8910`)
- **Part of what they buy is free.** In a town the computer pays for creatures and buildings before the price is known. What it buys in
  dwellings is paid. (read, `0x00488650`)
- **A computer player that has none of one material to spare builds nothing that day and gathers no new army.** It asks for more
  than the price of every material, also of those that the building does not need, and what it keeps for the next days is taken off
  first. Look at one with much gold and wood and without crystal, sulfur, mercury or gems. (read, `0x00482C90`, `0x0047C170`)
- **Their caravans between towns arrive too early**: the days are those of an army on its way. (read, `0x00483C40`)
- **They do not count what Nobility adds** to the growth of their creatures. (read, `0x007E2EE0`)

### On the map

- **They take every map for one without land.** The game works out how much of the map is land and gets 0. On a map with 84% land
  all 236 saved games that we looked into have this 0. So Seamanship and lighthouses are worth to them what they would be on an open
  sea, and all that helps on land alone is worth nothing: the Boots of Travel, the Equestrian's Gloves, and the spell Summon Ship.
  The Sextant and the Logbook of the Master Sailor count as nothing, too, by a second error. (the 0 is measured in saved games, the
  rest is read, `0x00480B20`, `0x0051C550`)
- **They never exchange an artifact for a better one.** The hero keeps the old one, and the better one lies in the backpack,
  twice. If a second hero of the army has room for the old one, both wear it afterwards. (read, `0x0051DBF0`)
- **They do not put on most shields and light armor.** They rate them with a division of whole numbers, and all with less than 200
  percent come out as nothing: Shield, Dwarven, Steadfast, Lion's and Adamantine Shield, Leather, Chain Mail, Plate Mail, Elven
  Chain Mail, Ring of Protection. The same happens to what only protects from spells: Mind Shield, Badge of Courage, Crystal of
  Memory, Helm of Seeing, Ring of Permanency. What they take from a defeated enemy goes another way, and the first hero wears it if
  there is room. In our saved games the centaurs of a computer player carry a Dwarven Shield about from the second week to the third,
  while the heroes beside them have no shield. (measured in 17 saved games of one map, `0x0051C270`, `0x0051CE80`, `0x007FB560`)
- **An army passes by a School of Magic, a School of War or a Beastmaster's Hut because of one hero.** A hero who finds nothing
  there makes the value for the whole army a division of 0 by 0. The army needs two heroes, one of whom has all the skills of the
  place already. The maps have 383 of the three, on 127 maps. (measured in the maps, `0x0051A6C0`)
- **Their heroes can learn both skills of a School of Magic or a School of War**, and yours only one. The maps have 269 of the
  two, on 116 maps. (measured in the maps, `0x00819560`)
- **An army that has nothing better to do goes to the nearest place within three steps**, not to the most useful one. (read,
  `0x004835A0`)
- **Most places that help a hero are worth nothing to them**, the Temples, the wells, the Tree of Knowledge and the Seer's Huts
  among them. No army sets out for these; [here are all of them](computer-players.md#what-never-gets-a-value). The maps have more
  than 3,500 of them, on 174 of the 176. (measured in the maps, `0x0047E3E0`)
- **A shrine that they have seen has no value for them**, though a hero may still learn the spell there. The maps have 1,121
  shrines, on 144 maps. (measured in the maps, `0x0046CC50`) A hero's first Dream Teacher is worth nothing either. (read,
  `0x0046E4A0`)
- **They rate many skills and artifacts wrongly.** The first level of Offense, Defense, Leadership and Summoning counts for nothing,
  and the next ones of Offense and Defense as a loss. For Advanced Necromancy they take the limit of Basic, and Nobility sees one
  creature for each dwelling, whatever its growth. For Mining they leave out the gems. An artifact that makes a spell stronger by 25
  percent counts ten times as much. This matters where skills are taught and artifacts are chosen. (read, `0x00519D80`,
  `0x00519950`, `0x00519B10`, `0x00519070`)
- **They do not see that a bank has grown** and rate it by the reward of the first day. (read, `0x0064B7E0`)
- **They think that the guards of banks are much stronger than they are.** They reckon with them as with the army of another
  player: their own army does 0.85 of its damage and the guards 1.15. The combat itself takes guards for neutral creatures and
  gives the computer 1 to 1.5, by the difficulty. So on the hardest level the army hits 1.8 times as hard as they expect, and
  banks lie untouched beside strong armies. For dwellings, garrisons and abandoned mines they have it right. The maps have 1,925
  banks, on 170 of the 176. Before that patch the combat gave no such bonus, and they reckoned all fights with 0.85 and 1.15. The
  patch brought the new numbers for the other three and forgot the banks. (measured in the maps, since 2.0, `0x0064B7E0`,
  `0x0064B9B0`, `0x00479000`)
- **The Brimstone Lodge, the Winter Lodge, the Desert Hut, the Barbarian's Camp and the Wet Log Inn** make only the ground easier
  for their armies. Yours also get 2 points of movement on the next six days. The maps have 367 of the five, on 109 maps.
  (measured in the maps, `0x00448EA0`)
- **They take the Witch's Hut for a Beastmaster's Hut.** Until they know which skill a hut teaches, they count what the skills without
  magic would be worth to them. So armies without magic go to a hut that teaches magic, and mages pass it by. The maps have 145 Witch's
  Huts, on 77 maps. (measured in the maps, `0x0058C270`)
- **The Veteran's Guild and the Library are worth nothing to them, and their heroes learn nothing there.** The game asks what the
  Basic level of a skill would be worth, which the hero has already. That is 0 and less than the price, and the value for every
  hero becomes a division of 0 by 0. The maps have 398 of the two, on 133 maps. (measured in the maps, `0x0051A420`)
- **Their heroes do not get their new class when they gain a level.** The game looks for it only if somebody was asked for the
  skill, and nobody asks the computer. So a Knight of theirs with much Life Magic stays a Knight and has nothing of the Crusader,
  until an altar, a school or a script of the map makes up for it. Heroes whom the map places at a high level have the right
  class. (read, `0x0072BCA0`, `0x00730A30`)
- **Their dead heroes learn**, at the universities, the schools and the huts, also when no living one is there.
  (read, `0x007660A0`, `0x00819560`, `0x0058AE80`)

### In combat

An army of yours that fights by itself does as the computer does.

- **They have no surprises.** The computer always does what it rates best. A random part of up to 15 percent should make it less
  predictable, but a test for "no value yet" takes every value for none, and the part is always 0. (read, `0x005DFBC0`)
- **They never cast these spells**, because each has the value 0 or offers them nothing to do. Life: Defender, Martyr, Sanctuary.
  Order: Displacement, Steal Enchantment, Teleport, Town Gate, Pain Mirror, Steal All Enchantments. Death: Life Drain, Sacrifice.
  Chaos: Sparks, Fire Ring, Magic Mirror. Nature: Quicksand, Terrain Walk. The same is true of what they can throw or drink: Binding
  Liquid, Choking Gas, Cloud of Despair, Holy Water, Blinding Smoke, and the potions of Mana, Speed, Quickness, Strength, Resistance
  and Fire Resistance. That it is unfinished work, and not meant so, is our reading: nothing in the program says it. (read)
- **They keep much too far from a friend that stands beside your Hydra or Cerberus.** Brackets are missing, and the computer counts
  with 9 cells for every attack with several heads, where it reaches 4. It is too near beside a Megadragon, whose breath reaches 11.
  From the level Advanced on. (read, `0x0050FA80`)
- **They see only one victim of a Hydra, a Cerberus or a Megadragon.** From the second level of difficulty on they should count
  all whom a blow hits, and for a Black Dragon they do. For these three the others are put on a second list that nobody reads. So
  their Hydra goes to one better enemy rather than between three weaker ones. (read, `0x005EEBF0`)
- **They leave a big group with a Guardian Angel alone.** What the angel can bring back is taken off the losses without an end at 0,
  so a small hit counts as worse than none. Cast Guardian Angel on many creatures and let a weak group of the computer choose.
  (read, `0x005ED1D0`)
- **They believe that a frozen or stunned creature strikes back.** (read, `0x005F2810`)
- **They see next to no gain in killing an enemy that hinders their creatures**, or in freeing them from it. The sum starts with a
  number in the millions that does not belong there. (read, `0x005E13F0`)
- **For Slow on a creature under Haste they take the speed**, which says who acts first, also for the movement. (read, `0x0061A240`)
- **For Divine Intervention they do not count the hit points of a dead hero** if the spell is stronger than needed. (read,
  `0x0078D7A0`)

## Several people at one computer

What the screen keeps from one player to the next is in [a table](turn-change.md). Of the 106 single maps, the
tutorial among them, 55 let two or more people play.

- **After "Please have X take the hotseat" the screen still has the gold, the materials and both lists of the player before.**
  That is the message when a computer player attacks somebody who does not sit there. It lasts until the next turn of a human. Two
  people and a computer player that attacks the one who did not play last: fight the combat and look to the right. (read,
  `0x00479710`)
- **With quick combat the wrong player chooses.** If somebody is attacked who does not sit there, nobody is called. Whoever is there
  shares out the other's booty, sends creatures away if the army is too full, and chooses the skill for a new level. (read,
  `0x0080A080`, `0x0072BCA0`)
- **The loser can be shown as the winner.** If only one player is left, the one whose turn
  it is wins. Two people, no computer players, no towns: attack with the last army and lose. (read, `0x004C4A50`)
- **A player without an army can move the army of the player before.** Red chooses an army that can still walk, then a
  town, and ends the turn. Blue has a town and no army: the arrow keys, Enter and the button move Red's army. With one player, too, the
  arrow keys move the army that was chosen before the town. (read, `0x004B5EB0`, `0x004BE3E0`, `0x004A9D10`)
- **Who takes a town reads the message for the one who lost it**: "The enemy has taken the town of X.", and then "You have captured X."
  The loser learns nothing. (read, `0x00896830`)
- **"Your opponent has taken steps to undermine your victory. A town has been reclaimed!" goes to the wrong one.** The player who
  took the town back reads it, and the one whose victory is gone does not. One player has all towns, "Victory is at hand!", and
  the other takes one back. It is the same in a network game. (read, `0x004C4A50`)

## Network games

All of this is since 2.0, the patch that brought the network game.

- **Who loses the connection during the turn of another player is stuck.** The game says that it goes back to the last known state
  and that the computer takes over. Then it presses "End turn" for a player who has just become a computer player, and there the
  button does nothing. So nobody plays, and the hourglass stays. (read, `0x004C2070`, `0x004B2930`)
- **An army that has to leave a Sanctuary is shown to the opponent.** If its owner cannot pay the 200 gold in the morning, the map of
  the player who ended the last turn jumps to that army, and the window shows its creatures. (read, `0x0080B630`, `0x0080CEA0`)
- **The window for the chat can open outside the screen.** It keeps its place when the screen gets smaller: after 1024x768, 800x600
  hides the line for typing, and after 1280x1024 the whole window. (read, `0x005C9C50`, `0x005CB5B0`)
- **[crash] The kingdom overview can end the game while others move.** It takes more than five armies: choose the first one, scroll
  until it is out of sight, and leave the window open until your armies change in the turn of another player. (read, `0x0075ACC0`)
- **[crash] A new map that cannot be read ends the game of the host**, right behind the message about it. Among them is "Internal
  Conflict", when it is one of the starts that [fail](#what-ends-the-game-or-keeps-it-from-starting). (read, `0x00772A20`)
- **The others wait for ever if the saved game of the host cannot be read.** The host is back in the menu, and the connection stays.
  The others have a message without a button until the host begins something else. (read, `0x00772A20`)
- **Some messages show their name in place of a text**: `multiplayer_creation_failure`, `multiplayer_msg_general_failure` and
  `multiplayer_join_no_connection_selected` are missing in the tables, the only ones of 1,175. Click on "LAN" where its protocol is not
  installed. (measured in the texts, `0x006D0380`)
- **The host cannot begin after the last player who was not ready has gone.** "Begin Game!" stays grey until somebody clicks on "Ready"
  twice. Take the host and two others, one of them ready, and let the third one leave. (read, `0x006E51C0`)
- **"Join" after "Refresh" goes nowhere** if you do not choose a game again. The list is new, and the choice is still that of the
  old one. It can also say that the map needs an add-on. (read, `0x006D0700`)
- **The two sides can fall apart after a summoned creature found no room.** The other computer does not hear that a number was
  skipped, and from then on its chances are drawn differently. Cast a summoning spell with no free place around the caster, then
  another one that works. (read, `0x00633C10`)
- **An army without creatures.** If the army of a player at another computer is full and gets more creatures, that player chooses who
  stays. After the answer a new army is made, also if nobody is left for it. Whether one can see it is not known. (read, `0x006B5DC0`)
- **[crash] The game can end if the opponent leaves while you are asked about retreat or surrender.** The combat is closed behind the
  question, and "yes" then works with one that is gone. That is for the defender. For the attacker the computer goes on in place of the
  one who left; whoever still has a question about that player's surrender open and says yes in his or her own turn surrenders and
  pays. Two computers: one asks for retreat and waits, the other ends the game. (read, `0x00632CF0`, `0x00632E80`, `0x00636610`)
- **After a cancelled "Direct Connect" nobody gets into a game of the local network.** Choose "Browse LAN", wait for the games,
  click on "Direct Connect", cancel, choose a game and "Go". From then on your computer keeps 450 bytes of each piece of a
  message, and the host sends up to 65,536. So the game itself never arrives. (read, `0x006D04D0`, `0x00771F10`, `0x007A83F0`)
- **A double click on a game with a password joins without the password.** Each click empties the field. Only "Go" works.
  (read, `0x006D0EC0`)
- **A new name counts only with the key Enter.** Who types one before a network game and clicks on "Ready" sees it, and all others
  read the old one. (read, `0x006E1540`)
- **Two quick clicks before a network game give one player two colors**, if the connection is slow. The host cannot begin until
  the player has set both to "Ready". (read, `0x006E5D10`)
- **Enter in the empty chat field** before a network game sends an empty line to everybody. (read, `0x006E2F00`)
- **The message that a player has been eliminated** has the name that the map gives the player, not the one that the player chose.
  (read, `0x004C3A50`)
- **The game can stop when a player retires.** The other computer has to receive the map before it shows the message about it. If
  somebody closes that message first, the map is put away and never read, and the turn goes to nobody. Take a big map and be quick.
  (read, `0x004C0920`)
- **[crash] The map is exchanged under an open window.** It takes three people. When one leaves in his or her own turn, the others
  get a whole new map at the end of the next turn, also while they have a town, the kingdom overview or the marketplace open.
  These go on with a town that is gone. Red leaves, blue plays on, and green has a town open while blue ends the turn. (read,
  `0x004C0920`, `0x004A8F10`, `0x008BD3B0`)
- **[crash] A line of chat at the wrong moment ends the game of the host.** It takes a guest who sends one just when the host clicks on
  "Begin Game!". Then it arrives in the running game, which expects one byte more than the window before it sends. It is a matter of
  a moment. (read, `0x005CBC10`)
- **A combat stands still for ever if the opponent leaves at the question about retreat.** The defender fights with automatic
  combat, is about to lose, is asked, and ends the game with the question open. The attacker can only quit, too. (read,
  `0x005DFA90`, `0x00573EF0`)
- **After the opponent has left, you are asked whether the enemy shall retreat or surrender.** "Yes" lets the enemy go. Attack a weaker
  army of somebody who then ends the game, and go on until it is losing. (read, `0x005E2060`)
- **With three people the game can stand still when a second one leaves.** To see who plays on, each computer looks at its first
  player, and that can be a computer player or one who has lost. Red, blue and green: blue leaves, later red leaves in the own
  turn, and green waits for ever. (read, `0x004C23E0`)
- **Combat is offered too often.** It should come back among the three skills at every third level. If your hero wins on the turn
  of a player at another computer, your computer asks with a copy of the hero and does not send back that Combat was offered. So
  it comes again at the next level, in place of another skill. (read, `0x00851590`)
- **Who ends a turn and leaves at once loses it.** The others hear "has left" before they have seen the turn to its end. They go
  back to the map before it, and the computer plays the turn anew. (read, `0x004C1760`)
- **Everything that a saved game forgets is forgotten with each turn.** The map comes to your computer in the form of a saved
  game. So the score counts the battles and quests of the last turn alone, sleeping armies are awake, dwellings that you have
  visited do not tell what they have, and windmills and weekly places draw anew. There is [a
  list](../formats/saved-games.md#what-a-saved-game-forgets). (read, `0x004A8F10`, `0x004A9230`)
- **A governor who shares out booty or gets too many creatures loses the town.** The army goes to the other computer and back, and the
  town does not come along, so the growth from Nobility is gone until you choose the hero again. It takes a hero with Nobility who is
  attacked in the turn of another player and wins. (read, `0x00676A30`, `0x006B6250`, `0x00732AA0`)
- **"Load Game" works in the middle of a network game**, and nobody else is asked. An older state of the same game goes to the
  others at the end of the turn. With any other game none of them ever has a turn again. (read, `0x004A87D0`, `0x006321F0`)
- **A loaded game can stand still at once if somebody is missing.** The computer plays for the one who does not come. If it is
  that player's turn and it attacks somebody at another computer, the answer to the question about quick combat never arrives. It
  takes three people. (read, `0x007748B0`)
- **A human can get the turn of a computer player**, when the last other human leaves in the own turn and a computer player is the
  first one of the game. (read, `0x004A8F10`)
- **The information about the scenario shows the goals of the opponent** while it is the opponent's turn. (read, `0x00817A20`)
- **The Sanctuary and the Undead Transformer can be used in the turn of another player**, and it is all for nothing: the next map
  from the other computer has everything as before. (read, `0x0080B890`, `0x008B8560`)
- **"Raises 0" after a combat.** If the winner has Necromancy and Resurrection and only one of them brought something, the other
  one stands there with 0 creatures and an empty picture. (read, `0x006C8260`)
- **If the end of your turn cannot be sent, the window of it stays, and the mouse pointer is gone.** That is when the connection
  breaks in this moment. Nobody closes the window then. (read, `0x004C2F30`)
- **Limited turns.** Three things give more time than the clock. The windows for the options and for saving hold the turn as long
  as they are open; all others are closed when the time is up. If an enemy attacks just then while the window of an event is open,
  the turn does not end any more until the player ends it. And each time the clock stops, for a dialog for example, the player
  gets up to half a second. (read, `0x004C68E0`, `0x004B26F0`, `0x004B2930`, `0x008C9330`)
- **Small things before the game begins.** Long lines of chat go out of sight at the lower edge. (read, `0x006E2DA0`) Who takes another
  name keeps the old one in the lists for whispering and for sending somebody away. (read, `0x007ABBF0`) If the host cancels the choice
  of a password, the guests are back in the menu without a word. (read, `0x00772A20`) And in a saved game one can choose the
  place of a player who has lost already, and only watch then. (read, `0x006DE060`)

## Windows and controls

- **[crash] Without a sound device the game ends with an error when you quit.** The music that could not begin stands in a list
  all the same, and at the end the game wants to stop it. Everything before it works. Switch off all devices for sound in Windows,
  start the game and quit. (seen, `0x007A4260`, `0x007A4390`)
- **[crash] An empty file of the best results ends the game**, with the button for them in the main menu and at the end of each
  finished game, until somebody deletes the file `high_scores.dat`. A full disk leaves such a file behind, without a message.
  (read, `0x007433A0`, `0x006F51D0`, `0x007436A0`)
- **On the number pad "14" becomes "41".** In a field for text the keys 4 and 6 of the number pad also move the caret. Type a name
  or an address with a 4 there, with Num Lock on. (seen, `0x00885060`)
- **Letters with accents and umlauts cannot be typed**, in no field: names of heroes and saved games, chat. (read, `0x00885230`)
- **A click beside the thumb of many scrollbars does nothing.** It should move the list by one page. So it is in the lists of saved
  games, the quest log, the prison of a town, the marketplace, the trade with another kingdom, the backpack, the heroes for hire,
  the exits of a portal and the kingdom overview. The arrows and dragging work. (seen, `0x0083B0E0`)
- **Pulling the map with the mouse ends as a click.** Choose an army, press the button on the map, move the mouse and let go: the army
  gets a way to the place under the mouse, or goes, if that was its goal already. A spell that waits for its target is cast there, or
  put away if that is no target for it. (read, `0x004F5C80`)
- **A double click on an army in the kingdom overview gives it a new way.** The window closes at the second press, and letting go
  is a click on the map behind it. The way that the army had is lost, and if the game does not show ways, it walks at once. Give
  an army a long way, open the overview and double click on its leader. (read, `0x0075AAE0`, `0x0075AC00`, `0x004F5C80`)
- **The key E can end the day twice.** While wandering armies move in sight at the end of the day, the button is hidden, but its
  key still works. The next player then begins too early, and the day after that begins at once. It takes a human as the last
  player of the map. (read, `0x005A0C00`, `0x004B2930`)
- **The key C opens an empty spell book** for creatures that cannot cast spells. The button is off then, the key is not. (read,
  `0x004BE7B0`, `0x004AC930`)
- **The lists of armies and towns on the map.** Choose a town, or press Escape, and the list of the armies jumps to its top. Page
  Up and Page Down move the frame in the list of towns, and the town that is shown stays. After a change of the resolution no army
  has the frame until you click on one. (read, `0x00542870`, `0x008A5270`, `0x004ACBB0`)
- **The scrollbar of the backpack stays down when you choose another hero**, and the list begins at the top. The lower arrow then does
  nothing until the bar has gone up once. It takes two heroes with more than ten artifacts each in the backpack. (read, `0x00534640`)
- **The arrow key passes over the first creature** if none is selected. (read, `0x00645D10`, `0x00645EB0`)
- **The key D dismisses the selected hero.** The window of an army has a button to dismiss creatures. It is hidden for a hero, but
  still hears its key. The game asks "Are you sure you want to dismiss these creatures?", and after a yes the hero is gone for
  good, and the artifacts lie on the ground. (read, `0x005382E0`)
- **The arrows to the left and right do not follow the mouse** in the window of a town or an army. They go on in the row where the
  arrows were last, also if you have clicked on a creature in the other one. With only one army in the window they go into the
  empty row below it, and the page of the hero goes blank until the next press. (read, `0x008BCA40`, `0x00537EB0`)
- **In the kingdom overview two lists can stand on top of each other.** Scroll a list of six heroes, six armies or four towns
  down, then click on one that is so short that it needs no scrollbar: the first one comes back over it. A second click puts it
  right. (read, `0x0075A400`)
- **The bar of a wand in the spell book gets shorter each time you look.** A wand with half of its points shows a half, then a
  quarter, then an eighth. Click to and fro between two tabs that show the wand. Closing the book puts it right. (read,
  `0x0086E5F0`)
- **After Page Up or Page Down in the spell book the wrong tab is pressed, and it takes no click.** Click on "Combat", press Page
  Down, and click on "Combat" again: nothing happens until you have clicked on another tab. (read, `0x0086AC70`)
- **A long story below a spell cannot be read to its end.** In the window with the details of a spell the description scrolls
  away, but the story below it always begins with its first line. If the story alone has more lines than the window, the arrow
  down stays on and changes nothing, and the arrow up then needs as many clicks before the text moves again. We have not looked
  for a spell whose story is that long. (read, `0x00871890`)
- **The kingdom overview moves the map to your first hero.** Scroll the map away from all heroes, open the overview and close it again.
  (read, `0x00754EE0`)
- **The kingdom overview leaves out what heroes in towns bring in, and the Treasury.** It counts mines, towns, armies and
  garrisons, but not those who stay inside of a town, a caravan or a sanctuary, and of a town only what its hall and its grail
  bring. The gold does come. Take a hero with Estates, look at the gold for each day, move the hero into the town and look again.
  (read, `0x007E10F0`)
- **The kingdom overview.** The frame around the chosen army stays where it is when the list scrolls, and then marks another one.
  (read, `0x00754CD0`) Without heroes the list of heroes keeps the scrollbar of the list before it. (read, `0x007580F0`) For a hero
  it shows the damage of level 1, whatever the level is, and as experience 100 for each level and 100 more. (read, `0x00758310`)
- **A new name in the table of the best results is kept only with the key Enter.** The button at the bottom drops it. And only for
  the best result of all does the cursor stand in the name at once; for others one has to click on the name first. Before that one
  could not type a name there at all. (read, since 1.3, `0x006BB2F0`, `0x006B9B00`)
- **After cheating the last dialog shows 0 points and the creature of the full score.** The table of the best results gets the same
  creature. (read, `0x0081AD30`)
- **The score forgets the battles and quests from before the last loading.** They are not in the saved game, and are worth up to 72 and
  96 points. Complete a quest on a small map, save, load and win: the last window shows 0 quests. (read, `0x007E21E0`, `0x0081AD30`)
- **A game in a window stays there when the desktop becomes too small for it.** It should change to the full screen, but it looks
  at the size that the desktop had before. (read, `0x008D14E0`)
- **The list of saved games takes away the name that you type.** Choose an old game, type another name, and move the list by one line:
  the old name is back, and "Save" asks whether to overwrite that game. (read, `0x006B0CA0`, `0x006EF260`)
- **The window for a new scenario.** The order that you chose is forgotten in each folder, though its button stays pressed.
  (read, `0x007B71A0`) After "Details" and OK lines without a map show the pictures of the folder before. (read, `0x007B1940`) After a
  change of the color the arrows for the alignment still belong to the old color: they are grey where there is a choice, and work where
  there is none. (read, `0x007C0A60`)
- **Seven buttons have no help**, because the program asks for another name than the table has: the two arrows of the window with
  the booty, "Strike and Return" and the one that puts the spell book away in combat, "Exit" of the tavern, and two in the trade with
  another kingdom. The text for Strike and Return is long, and nobody has ever seen it. We compared 405 names with the table.
  (measured, `0x00674E90`, `0x0062EC60`, `0x006BC6A0`)
- **The map stands still after you close the choice of a new campaign.** Water, creatures and buildings do not move until you open a
  town or confirm the options. Open the choice from the menu of a running game and close it again. (read, `0x004A7B80`)
- **On a full disk a saved game can be cut off without a word.** With games of 9 to 23 kilobytes no message came, and the file was
  incomplete. One of 39 kilobytes gave "Could not open %file_name.", just so, without the name. In a folder that cannot be written to
  the message is right. Tried with a file that takes no data, not with a really full disk. (seen, `0x0063A1B0`, `0x004B45C0`)
- **[crash] The automatic save ends the game if the disk is full**, when the game is large enough for that message: here nobody catches
  the error. It comes at the beginning of each turn, and the older of the two automatic saves has just been deleted. (read,
  `0x004B5060`)
- **In the window of a treasure chest the choice shines like a button under the mouse**, and a button under the mouse does not change.
  (read, `0x0084DBA0`)
- **Main menu.** While the options are open the line above them is lit, and while the game asks whether to quit, none is.
  (read, `0x00773DA0`, `0x007743C0`)
- **Small things.** In the list of maps a short description stands a few pixels too high after a long one that was scrolled to its end.
  From the second scenario of a campaign on, the button for the guards shows your choice for new games, not the one of the campaign.
  And after you choose another hero in the tavern while you type the name, Backspace does nothing at first. (read, `0x00885FF0`,
  `0x00679E60`, `0x00885750`)
- **The last two pictures of a film are never shown.** That is a tenth of a second. (read, `0x0058D970`)
- **The wrong music after the end of a turn.** The music from before comes back over that of the new turn, and over that of the
  main menu after a defeat. End the turn in a town while the first army of the list stands on snow. (read, `0x004B2930`)

## Maps and campaigns

### What ends the game, or keeps it from starting

- **[crash] "Pause" and "Replay" in front of a scenario without a prologue.** The two buttons beside the picture use the window of
  the story, and without a story there is none. It takes a campaign made by players whose map has no prologue; all 70 maps of the
  game's campaigns have one. (seen, `0x0067C6E0`, `0x0067C7A0`)
- **Four maps of the game do not always start.** The Nomad Blackbow has no picture for the map, though the picture exists. No map
  has the bow unless its maker allows it, and these four allow it and have random artifacts of its level. If one of them becomes
  the bow, you read "File ... is bad." and are back in the menu, though nothing is wrong with the file. That is about one start in
  12 of "Bandits of the Rifen Maze", one in 16 of "Internal Conflict", one in 20 of "Dannte" and one in 30 of "The Four Horsemen".
  If it happens, start again. The Horned Bow and the 16 relics of The Gathering Storm lack the picture, too, but no map of the
  game has a random relic. (measured in the maps, `0x0042F930`, `0x00411D60`)
- **[crash] A damaged campaign**, or a damaged tutorial. The game says that it cannot be read, and then goes on without it.
  (read, `0x0076F320`, `0x0076EC60`)
- **[crash] A map file that breaks off inside its header** ends the game as soon as the window for a new scenario lists its folder.
  Cut a file in `maps` to about 100 bytes. (read, `0x005AB3E0`)
- **[crash] A folder `maps` that holds only folders.** "Next" stays on, though the first line is a folder. Move all maps into a
  folder inside of `maps`, open the window for a new scenario and press Enter. (read, `0x007B67A0`)
- **[crash] What a map can ask for and the game cannot do.** No map of the game does any of this. We do not know which of it the
  map editor lets one write. (measured in the maps)

  | The map | What happens | Where |
  | --- | --- | --- |
  | needs 0 Oracles of a color | the first player who visits one of them ends the game | `0x007EA5B0` |
  | forbids all heroes of a class and sex | the tavern does it, for the computer players too | `0x00747750`, `0x00746610` |
  | allows a conservatory fewer than two spells of the levels 1 to 4, or none of level 5 | the map does not start: "File ... is bad." (since The Gathering Storm) | `0x00437830` |
  | forbids Axe, Chain Mail, Crossbow and Leather, and allows a weapon that a Blacksmith sells | the start of the map hangs | `0x00436940` |

- **A Blacksmith can sell a weapon that the map forbids.** For its weapon the game asks about another item. So one can get a
  Greatsword in "The Ultimate Mug of Ale", and a Mage's Staff in "A Necessary War" and "One Tribe" of the Might campaign.
  (measured in the maps, `0x00436940`)

### Heroes who go on to the next map

What goes along and what does not is in a table: [From one scenario to the next](../formats/campaigns.md).

- **A hero in a Sanctuary stays behind when the map is won**, with the whole army and all artifacts, and is missing on all later
  maps. The game collects the heroes from armies, graves, towns, prisons, garrisons, mines and caravans, and forgets the Sanctuaries.
  34 maps of the campaigns have one and are followed by a map that takes heroes; on 27 of them the victory does not ask where
  the heroes are. The worst case is "Life and Death" of the Death campaign: let Gauldoth rest and another army defeat Malvich, and
  "The Unholy Breath" begins without a hero, an army or a town. (measured, `0x007E0D50`)
- **"Cancel" in the window of the next map throws the victory away.** The game goes to the main menu without a question and has
  not saved anything. An older saved game helps, but the map has to be won again. (read, `0x00771070`)
- **A campaign won for the second time replaces the heroes of the first**, for The Gathering Storm and The Last Bastion. The game
  does not ask, whichever heroes were the better ones. It knows a campaign by its name alone, so one made by a player with the
  same name counts as won and replaces them, too. (read, since The Gathering Storm, `0x005AA960`, `0x005AA580`)
- **The Sandwalker Sandals get lost in "To Rule the World"** of Winds of War. "Rusted Desert" lets them go along, and "Frostrift River
  Pass", the map after it, does not let them in. (measured, `0x005BE8B0`)
- **The text about what goes along is not complete.** On 18 maps of the campaigns artifacts go along that it does not name, in
  Winds of War above all: Erutan's Emerald Longbow, Mysterio's Hideous Mask, Tarkin's Flaming Sword. They are [in a
  list](../formats/campaigns.md#the-delivered-campaigns). (measured)
- **The artifacts of an enemy who comes along are yours.** Pete Girly stands against you in "Bay of Maids" of the Chaos campaign.
  Whatever of the Giant Slayer, the Steadfast Shield and the Swamp Boots Pete wore on the map before, your best hero has at the
  start. (measured, `0x005BEF90`)
- **Artifacts that go along are lost if you begin without a hero and without a creature.** It takes a campaign
  made by players, or heroes left in a Sanctuary. (read, `0x004CB680`)
- **A hero above the highest level of a map pays for it on the map after that.** He or she keeps level and skills at first, but
  loses the experience above the limit with the next fight, to the other heroes of the army. The map after that works the level
  out anew: lower, with all the skills, and more of them to come. In the campaigns of the game the highest level never falls.
  (read, `0x00641310`, `0x00728DB0`)
- **The booty of the last fight does not go along** if the defeat of a hero wins the map: the game is over before it is shared out. In
  the campaigns of the game no such hero has anything that goes along. (measured, `0x00809C20`)
- **A hero from a tavern who comes along can be in the tavern once more.** The game keeps a list of who was used on a map, and
  forgets those who arrive. It can happen in "The True Blade" and "Glory of Days Past", which take the best heroes that you have.
  (read, `0x005BEF90`, `0x006681E0`)
- **"The most powerful hero" can be a weaker one**, in campaigns made by players that take heroes from two other campaigns or let
  the player choose the color. The two campaigns of the game of this kind name all their heroes. (read, since The Gathering Storm,
  for the choice of the color since Winds of War, `0x005BC000`, `0x005BD290`)
- **The artifacts of heroes who stay behind are lost in campaigns with a choice of the color.** Elsewhere the best hero of the next
  map gets them. (read, since Winds of War, `0x005BC780`)
- **The spells of a Tome or a scroll are missing on the next map.** A hero who comes over with one in hand cannot cast them until he
  or she puts any artifact on or takes one off, or until you save and load. It takes a campaign that lets such an artifact come
  along, and none of the game's does; open the spell book on the first day. (read, `0x00728DB0`)

### Stories and rewards that the maps lose

An event of a map carries a script: texts, gifts, fights, what wins and what loses. Some of them cannot do what they were written
for. This part is measured: we read the scripts of all 176 maps, and the code that runs them. The names in quotes are those that
the makers gave to their events; the player does not see them. How to read the scripts is in [Scripts](../formats/scripts.md).

- **The reward after a fight is never paid.** An event can let creatures attack an army, and has one part for a victory and one for a
  defeat. The game always goes on with the part for the defeat. 27 events on 17 maps have such a fight. (measured, `0x00824330`) So
  nobody ever gets
  - 100,000 gold, 24 ore, 5 crystal and 16 gems from the Pandora's Box in the third map of the Chaos campaign, "The Strait
    of the Lost", after the fight with 24 efreet;
  - 10,000 gold and 8 to 15 of each other material from the Pandora's Box in "The Ultimate Mug of Ale", after two cyclopes
    and an archangel;
  - the 6 morale for a garrison that beats the black dragons in the contest map "Who First".

  In the same map whoever beats the bandits, halflings and centaurs who want 20,000 gold pays like one who has lost.

  The text after the ambush in "Life and Death", the fourth map of the Death campaign, is never shown for the same reason.
  Other makers wrote the two parts the other way round, and there the game does what they wanted: the capture of Mirilass in
  "Reflections" of the Nature campaign, the bandits in "First Contact" of The Gathering Storm, and the treasure in "Three
  Queens". It looks as if they had noticed; that is our reading.
- **Quests for the one who killed a monster take anyone**, as soon as the monster is dead. The game answers the question
  for the number of a player with 0 for all of them. These are the "Medusa Hunter" in the Nature campaign, the
  sea monster in "Unhappy Times", the two dragons in "Danger in the Trees" and the gold golems in "Beebee and the Three
  Pigs". (measured, `0x00826190`)
- **"Who First" has more of these.** Its sleeping dragons never wake: they should on every second day, but the remainder of a
  division is never 0. Where a player whose number is drawn by lot, 1 to 6, should hear "Today
  is your day!" and get 10,000 gold and a level, nobody is ever drawn, because every player has the number 0. Its Pandora's
  Box wins the map for whoever opens it, however the fight ends; that is an error of the map itself. (measured, `0x0081FC00`)
- **An event of a hero comes again although it removes itself.** A map can give a hero events for the beginning, the loss and the
  win of a combat. "Remove this event" does nothing in these three, so gifts and messages come after each further combat. Towns,
  armies and mines do it right. 13 heroes on 11 maps have such an event. Seven of these end the map, and then it does no harm. But
  if Gurt or Joklut Jawbreaker in "At the Crossroads" of the Order campaign loses again, the same page about the victory comes
  again. (measured, `0x00732280`)
- **Desette and Sir Kentaine may fall.** In "Seeking the Steel" and "The Rightful Heir", the last two maps of the Life campaign,
  you are said to lose with Lysander, Proetho or Desette, and then with Sir Kentaine. For most of them the event belongs to the
  hero, but in the first map that of Desette and in the second that of Sir Kentaine belongs to the army in which he or she stands
  on the first day. Put the hero into Lysander's army, and the event is gone: nothing happens when the hero falls. The other way
  round, leave creatures in that first army without the hero: when they are beaten, you read "Without Desette we were unable to
  convince the populace" and have lost, though she is safe. (measured in both versions of the campaign, `0x005239C0`)
- **Pages of the story that nobody sees.** The event has its text, and no place on the map has the name of the event: (measured)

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
  "The Pass". (measured)
- **The staff of "Internal Conflict".** One of the armies was to get a Staff of Enchantment. The event waits for a mark that no
  other event sets. (measured)
- **"Last Man Standing"** in Winds of War has ten texts for the victory and the defeat of its five heroes, Erutan, Mongo,
  Mysterio, Spazz and Tarkin. Nothing calls them. Ten more maps have events that nothing calls: 21 in "Who First", which would
  bring 10,000 gold from each of 21 dwellings, "Pirate mutiny event." in "Search for the Old Heroes 2", "Pathway opens" in "The
  Price of Peace". (measured)

### What makers of maps should know

- **The attack on an army** (`combat`) always goes on with "If Defeated", also after a victory. What a victory should bring has to
  stand there; a player who loses the fight then gets it, too. 27 events on 17 maps have such a fight. (measured in the maps,
  `0x00824330`)
- **Who the owner is** depends on the event: in "Captured" of a town it is the new one, in that of a mine or a garrison the old
  one, and an event of a dwelling, a shipyard or an abandoned mine knows none, though the editor offers it. There is a
  [table of all events](../formats/scripts.md#what-an-event-knows). (read, `0x00896830`, `0x0079CDF0`, `0x0082FF50`)
- **What the map forbids comes back where too little is left.** A Blacksmith needs 5 potions and 3 of Axe, Chain Mail, Crossbow,
  Leather, Plate Mail, Shield and Telescope; a Conservatory 2 spells of its alignment for each of the levels 1 to 4 and one of
  level 5; a Shrine one of its alignment and level. If the map allows fewer, they take forbidden ones. No map of the game goes so
  far: we asked for all their Blacksmiths, Conservatories and shrines. (measured in the maps, `0x00436940`, `0x00437830`,
  `0x0046B310`)
- **An event of an army belongs to the army**, and is gone when its creatures and heroes go elsewhere. What a hero is to
  bring about, above all "Defeated", has to be an event of the hero. (read, `0x005239C0`)
- **What belongs to nobody has no timed events**, though the editor offers "nobody" for them: no town, no other place, no army and
  no hero in it. They run at the beginning of the owner's turn, and nobody has none. Triggerable and continuous events do run. It
  happens on two maps. In "The Hidden Hand" the army of Ebis High Hand was to get an archangel and 40 squires every 14 days and
  never grows. In "Fire and Ice" a town of nobody can go to blue on day 50, but only if somebody has taken it by then. (measured
  in the maps, `0x0089CE10`, `0x007D5750`, `0x00524AC0`, `0x00732410`)
- **A hero in a mine, a garrison or a sanctuary** has no timed, continuous and triggerable events until he or she comes out.
  In a town they go on. (read, `0x007D5750`, `0x007D5A10`, `0x007D5C50`)
- **`player(...)`** is 0 for every player. To find out who did something, ask with `is_color` and set a variable for each color.
  12 scripts on 6 maps use it. (measured in the maps, `0x00826190`)
- **`disable_vc` and `enable_vc`** switch the usual victory, that of the last player left or of the owner of all towns, for all
  players at once, whichever player the action names. (read, `0x00837A70`, `0x00837A80`)
- **The script of a hero for a lost combat** runs for every hero who fell, also if the side of the hero won. (read)
- **"Build" for a building that stands already makes it new.** The creatures that wait in a dwelling are set to half a week's
  growth, whether there were none or a hundred, and the Creature Portal starts again with waspworts. Heroes can use a Sacred
  Grove, an Arena, a Battle Academy or the Wrestling Pits once more. A town of Nature in the east of "Isle of the Dawn" (the first
  map of "Another Bard's Tale") does it with four dwellings at each capture. Let the event remove itself. (measured in the maps,
  `0x00894270`)
- **An event of a dwelling does not know who owns it.** "Give materials to Owner" gives nothing there, "Lose: Owner" does nothing,
  and a condition about the owner is one about nobody. It is the same for windmills, shipyards and lighthouses. Towns, mines and
  armies are right. 24 dwellings on "Who First" and "Black Jack" were to bring their owner 10,000 gold. Nothing calls these
  events, and it would bring nothing if something did. (measured in the maps, `0x0082FF50`)
- **"Change Owner" does nothing in the four standard events of a mine or a garrison**, Attacked, Captured, Victorious and Entered.
  In their other events it works, and in a town it works in all. No map of the game tries it. (measured in the maps, `0x007D5400`)
- **A hero who starts in a random town does not govern it.** The hero goes on governing the mark that the map had in place of the
  town, so Nobility brings no growth and the window shows no governor. Choose the hero as the governor by hand, and it is right.
  In "Ice Age", "Knight's Gauntlet", "Sanral's Charge", "Siren's Song", "Sisters of Might and Magic" and "The Ultimate Mug of Ale"
  players begin so, and the hero is drawn. (measured in the maps, `0x00415630`, `0x00732D70`)
- **A random dwelling that belongs to a player from the start keeps its guards.** They let the owner in and fight everybody else.
  A dwelling of a fixed kind has none then. One map of the game has such a dwelling, "Jester's Revenge". (measured in the maps,
  `0x0043F4F0`, `0x0043C9C0`)
- **`-x` in a script** is not the negative number: it gives 1 for 0, and 0 for everything else. Write `0 - x`. No map of the game
  uses it. (measured in the maps, `0x0081FC20`)
- **Division and remainder** do not give their result. `x / y` gives `y`, or 1 if the result is 0, and the remainder is the same
  with its own result. They were to protect against a division by 0; the game still crashes there. Only "Who First" uses one.
  (measured in the maps, `0x0081FBE0`, `0x0081FC00`)
- **Actions that take something away** and are not carried out yet can turn round when the player saves and loads: a loss
  of 1 luck or morale becomes a gain of 255, and a loss of 5 creatures in a dwelling one of 65,531. (read, `0x0081F680`) For the
  attributes of a hero only changes from -128 to 127 survive it. (read, `0x0081DBA0`)
- **A number of a script above 32,767 is another one after loading**, because the saved game has room for 16 bits. A script that
  counts 100,000 gold goes on with -31,072. No map of the game sets one; three begin with -32,767, which just fits. (measured in
  the maps, `0x004DE900`)
- **The treasure of the Oracles** never lies as far from its marker as the map allows, only half as far. In "Dannte" that is 14
  cells to each side in place of 28. 17 of the 45 markers allow more than one cell, on 12 maps. (measured in the maps,
  `0x00449C60`)
- **"Remove this event" can remove another one.** The game keeps one mark for all events. If the script then goes on with
  something that sets off others, by triggering an event, a combat or a gift to another player, one of those is removed, and the
  one that asked for it stays. At the very end of a script it is safe. No map of the game does it otherwise. (measured in the
  maps, `0x00835F70`)
- **In the editor an obstacle brush whose objects may extend 111 or 200 "squares past edges" places nothing.** The field takes
  numbers up to 255, but the table behind it ends at 102, and above that the editor reads what happens to stand after the table.
  For 28 numbers that is a 0: 111, 112, 149 to 153, 181 to 185, 187 to 191, 193 to 197 and 199 to 204. The layer then stays empty,
  and the editor says "Failed to completely fill all obstacle paintbrush layers." The other numbers still give 11 squares or more,
  which is enough, since no object is larger than 9. (measured in the program and in the objects, since Winds of War, `0x0060B7A0`
  of `campaign_editor.exe`)
- **How important a town, a hero, a player, an artifact or a spell is to the computer** has no effect. The editor lets you choose
  normal, high or vital, the game saves it, and nobody asks. Only that of an army counts: with high or vital, both alike, its
  creatures are not given to other armies. (read, `0x00484DA0`)
- **[crash] An event that takes away the last army of a player**, if it happens when the window of the Blacksmith is closed. It
  takes an army on an event after loading (see "An event under an army"), and a double click on a creature at the Blacksmith. Very
  rare. (read, `0x004B6600`)

### Open questions

What follows may be meant as it is; nothing in the program says so or the contrary.

- **The shops in towns do not ask which artifacts the map allows.** The Blacksmith on the map offers only what the map lets
  through, with the one exception above. The shop of a town, the Order of Paladins or the Arsenal for example, sells from a fixed
  list. So one can buy an artifact there that the maker of the map has switched off: the Potion of Immortality in "Never Look
  Back" (Chaos), the Potion of Mana in "A Necessary War" and "One Tribe" (Might), a Greatsword in "The Ultimate Mug of Ale".
  (measured in the maps, `0x0059ACC0`, `0x00436940`)
- **A random relic can be the Grail**, 1 of 13 where the map changes nothing. No map of the game has a random relic. (measured in
  the maps, `0x004312E0`)
- **Town Gate from a ship leaves no ship behind.** Who goes ashore finds the empty ship again, but after Town Gate it is gone.
  Before that patch the army stood in the town as a ship on land. The repair takes the whole ship away. (read, since 2.0,
  `0x005085E0`)

## Where it comes from

- The errors are the comments with the heading `Retail bug:` in the source; `grep -rn "Retail bug:" src include` lists all, also those
  that no player can notice.
- The scripts of the maps come from a text form of all of them that the tools of this project write; what is missing was found
  by comparing the names of events with those of the places, and those of variables, markers and colors with their uses.
- How old they are comes from the programs of the first release, of 1.1 and of 2.2: we compared the functions. Nearly all of these
  errors are older than the first add-on. What the patches corrected, and what they broke, stands [on the page about the
  versions](../versions/first-release-to-complete.md).
