# Optional engine fixes

[Source guide](README.md) | [Errors in the original game](bugs.md)

[`HOMM4_FIX_BUGS`](../CMakeLists.txt) enables the fixes below together. Its default is `OFF`, and then the game does what the
original does.

In `nix develop` or with the [toolchain configured](../README.md#build-without-nix), use two build directories to compare the same
trigger with fixes off and on.

```sh
cmake -S . -B build/original -G Ninja
cmake -S . -B build/fixed -G Ninja -DHOMM4_FIX_BUGS=ON
cmake --build build/original
cmake --build build/fixed
```

Use separate copies of the same saved game for a comparison. All players of a network game should use the same setting, because
fixes can change the state of the game and what the computer players decide.

Nobody has played these fixes yet. Each one was read against the callers of its function and compiled with both settings.

## Towns and heroes

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |
| Blacksmith's weapon | Start a map that forbids some weapons and visit a [blacksmith](../src/game/adv_blacksmith.cpp). | Asks whether the item of that number is allowed, not the weapon. A forbidden weapon can be on sale, and the game can hang when the map starts. | Asks for the weapon. The number of random draws at the start of the map can differ. |
| Conservatory | Give a [conservatory](../src/game/adv_blacksmith.cpp) fewer spells of a level than it has places. | Divides by zero when the map starts. | Fills the places that are left with the other spells of that level and school. |
| No hero left | Forbid every hero of one class and sex, then let a town hire, or place a random hero of that class ([get_unused](../src/game/default_heroes.cpp)). | Chooses from an empty list and divides by zero. | Takes the heroes of that class and sex as if none were forbidden. |
| Dead heroes at school | Visit a [Magic University](../src/game/magic_university.cpp), a [Witch's Hut](../src/game/beastmaster_hut.cpp) or a town's [seminary](../src/game/seminary_window.cpp) with a dead hero in the army. | The dead hero is offered a skill beside the living ones, and a dead hero of the computer learns. | Only the living learn. |
| Healing on the map | Cast Heal or a spell like it on the [adventure map](../src/game/adventure_spell.cpp) when only a dead hero has wounds. | Takes the spell points and heals nobody. | Says that there is nobody to heal. |
| Visions twice | Cast [Visions](../src/game/adventure_spell.cpp) a second time on the same day. | Takes the spell points for nothing. | Refuses, as Pathfinding does. |
| Spells of worn artifacts | Take a hero who wears a spell book or a scroll into the next map of a campaign ([t_hero](../src/game/hero.cpp)). | The spells are missing until the hero puts something on or takes something off. | They are there from the start. |
| Level with a last breath | Let a hero gain a level after a fight that left less than one percent of the hit points ([check_level](../src/game/hero.cpp)). | The hero has no health left: not dead, but in no fight until the next day. | Keeps one hit point. |
| Class of a hero who is not asked | Let a hero of the computer gain levels until the skills fit an advanced class ([check_level](../src/game/hero.cpp)). | The hero keeps the first class and goes without what the new one gives, until a school or an altar is visited. | Gets the class with the skill. The computer's heroes get a little stronger by it. |
| Hero's event that removes itself | Give a hero an event with the action that removes the event, and fight twice ([execute_script](../src/game/hero.cpp)). | Only a copy of the pointer is replaced, so the event runs again. | The hero's own event is replaced. |
| Heroes in a sanctuary | Win a map of a campaign while a hero waits in a [sanctuary](../src/game/player.cpp). | The hero does not go along to the next map. | Goes along like those in towns and garrisons. |
| Building twice | Let a script [build](../src/game/script_build_building.cpp) a building that the town has. | The waiting creatures of a dwelling are replaced by half a week's growth, and an academy, grove, arena or training grounds can be used again. | Nothing happens. |

## Armies and computer players

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |
| Dead heroes in an army | Look at the attack, defense and speed of creatures in an army whose hero with Tactics or a fitting artifact is dead ([creature.cpp](../src/game/creature.cpp)). | The window still counts the bonus, which the fight will not give. | Counts living heroes only. |
| Dead hero's alignment | Keep a dead hero of another alignment in an army ([get_morale](../src/game/creature_array.cpp)). | The dead hero still lowers the morale of the others, in combat too. | Does not count. Morale in combat can differ, the number of random draws does not. |
| Dead hero's eyes | Hide an army from one whose only hero with Scouting is dead ([get_anti_stealth_level](../src/game/creature_array.cpp)). | The dead hero still sees it. | Does not. |
| Lodges and camps | Let an army of the computer visit a Winter Lodge or another [place that teaches a ground](../src/game/adv_move_booster.cpp). | Only the dialog of a human adds the 200 points of movement. | The computer's army gets them, too. |
| Luck as a mastery of the ground | Move a hero with a bonus to luck over one of the last three kinds of ground ([get_stat_type](../src/game/creature_stack.cpp)). | Two tables have each other's size. For these grounds the game reads behind one of them, finds the number of luck, and takes the hero for a master of the ground. | Each table has its own size, and these grounds have no mastery. |
| Difficulty, twice | Start a map on which a hero without a portrait stands in an army without an owner ([t_creature::preplacement](../src/game/creature.cpp)). | The army waits for its hero and is asked again, so the creatures beside the hero are multiplied by the difficulty twice: nine times as many for a champion, 44 percent for a novice. | Once. |
| Movement after joining | Move creatures that have movement left onto creatures of the same kind without any, which stand in the other army, and move the joined ones back ([add](../src/game/creature_array_window.cpp)). | The ones without movement get the price of the step back though they never paid it, because the movement of a whole day is taken for what they have left. | They get back what was paid. |
| Dead hero and the buttons for a whole army | Use a button that moves or swaps whole armies where a dead hero lies ([merge, swap](../src/game/creature_array_window.cpp)). | The dead hero has no movement and stays behind, though dragging moves the dead for nothing. | The dead go for nothing here, too. |

## Battles

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |
| Coliseum | Save during a fight in a [coliseum](../src/game/combat_context_coliseum.cpp) and load that game. | The two sides are missing, and loading breaks off. | Sets them as at the start of the fight. |
| Armageddon | Cast [Armageddon](../src/game/fireball.cpp). | Costs no spell points, and a scroll or potion of it is not used up. | Costs what the book says. |
| Magic Mirror | Cast Fireball, Ring of Fire, Sparks or another area spell so that it touches a friend with [Magic Mirror](../src/game/fireball.cpp). | The friend throws the spell back at its own caster. | Only an enemy's mirror throws it back. |
| Fire shield | Strike an Efreet with a creature that is protected from Chaos ([t_attack::resolve](../src/game/attack.cpp)). | Halves the fire damage if the Efreet is protected, not if the attacker is. | Asks the attacker, who takes the damage. |
| Second shot when stunned | Let a shooter with two shots be stunned by the answer to its first ([end_ranged_attack](../src/game/battlefield.cpp)). | Shoots again. | Does not, as in hand to hand combat. |
| Berserk after a kill | Kill the target with the first shot of a creature under Berserk ([begin_ranged_retaliation](../src/game/battlefield.cpp)). | Berserk stays, although the creature has attacked. | Berserk ends. |
| Two strikes at a stunned enemy | Attack a stunned or frozen enemy, or kill it with the first strike, with a creature that strikes twice or strikes and returns ([begin_melee_retaliation](../src/game/battlefield.cpp)). | The attack ends after the first strike: no second one, no return, and Berserk stays. | Goes on as a shooter's attack does. |
| Wands after Town Gate | Use a wand, leave the fight by Town Gate and fight again ([end_combat](../src/game/battlefield.cpp)). | The wand begins the next fight with what was left. | Fills it like the wands of those who stayed. |
| Cover that is gone | Shoot across the cells of a destroyed gate ([update_obstacles](../src/game/battlefield_cell.cpp)). | The cells go on halving the damage. | They stop when nothing stands there. |
| Divine Intervention | Aim [Divine Intervention](../src/game/can_cast.cpp) at a creature without a wound. | Allowed if the creature has no curse, refused if it has one. | The other way round: there must be a curse to take away. |
| Immortality over Guardian Angel | Cast Immortality on a creature with a stronger Guardian Angel ([check_existing](../src/game/can_cast.cpp)). | Compares with the power under the wrong number, finds 0 and replaces the stronger spell. | Compares with the spell that is there. |
| Guardian Angel | Lose part of a group under [Guardian Angel](../src/game/combat_creature.cpp). | Brings back as many as are left standing, not as many as fell. If all fell and older dead lie there, an empty group stands up. | Brings back those who fell, up to the spell's power. |
| Resurrection's forecast | Point Resurrection at a group where it raises a whole number of creatures ([resurrection_spell.cpp](../src/game/resurrection_spell.cpp)). | The line of help names one creature too many. | Names the number that will rise. |
| Summoned creatures | Summon with a caster that looks northeast and has no room there ([place_summoned_creature](../src/game/summoning_spell.cpp)). | Takes north for the direction farthest away, so the creature comes to the east. It also looks the wrong way. | Counts the directions round. Which cell the same draw chooses can differ. |
| Potion of Immortality | Drink a [Potion of Immortality](../src/game/artifact_properties.cpp) in a fight. | Shows the blue flask of the Potion of Mana. | Shows its own grey one. |

## The map

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |
| No obelisks needed | Let a map ask for 0 obelisks of a color and visit one ([puzzle window](../src/game/puzzle_window.cpp)). | Divides by zero. | Shows the whole map. |
| Scripts that remove objects | Let the script of one object remove the object that comes next in the map's list ([process_timed_events](../src/game/adventure_map.cpp) and the two loops below it). | Goes on with an object that is gone. | Goes on behind the object whose script ran. If that one is gone too, the other objects wait for the next time. |
| Events that remove armies | Close an army window when an event of one army takes an army of the player off the map ([check_for_event_triggers](../src/game/adventure_frame.cpp)). | Leaves the next army out, or runs past the end of the list. | Asks every army that is still there. |
| Boats at the edge | Summon or build a boat at a cell on the [edge of the map](../src/game/adventure_map.cpp). | Asks for the ground of cells outside the map. | Counts them as blocked and asks no further. |
| Enemy marker | Let an army attack one that stands still ([adventure_enemy_marker.cpp](../src/game/adventure_enemy_marker.cpp)). | The direction of the enemy's own cell is never set, and the mover reads a table with it. | Sets it. |
| Teleporter | Scroll the list of exits of a [teleporter](../src/game/dialog_teleporter_entrance.cpp), a ferry or a gateway and cancel. | Sends the army to the exit above the first one shown. | Sends it nowhere. |
| Scripts: division | Use `/`, `%` or a negative sign in a [script](../src/game/script_arithmetic_expression.cpp). | `7 / 2` is 2 and `1 / 2` is 1, `x % 2` is 2 or 1, `-x` is 1 or 0, and a division by 0 ends the game. | Divides, with 1 in place of a divisor 0, and negates. Maps whose scripts were tried out with the old results behave differently. |
| Scripts: combat | Give a combat [script](../src/game/script_combat.cpp) an action for victory and one for defeat. | Runs the action for defeat whoever wins. | Runs the one that fits. A map that put its reward under defeat on purpose gives it only after a defeat. |
| Sea chest | Find an artifact in a [sea chest](../src/game/adv_sea_chest.cpp). | "You find Ring of Speed inside": the name comes without its article. | With the article, as in the other chests. |
| Abandoned mine | Let an army of the computer without a hero clear an [abandoned mine](../src/game/adv_abandoned_mine.cpp). | The human at the computer reads that the army has no hero. | Only the army's own player reads it. |
| Tree of Knowledge | Visit a [Tree of Knowledge](../src/game/adv_tree_of_knowledge.cpp) without a hero. | Says that dead heroes are ineligible. | Shows the text for an army without heroes, which the game has. |
| Signs, shipyards and shrines | Visit a sign, a shipyard, a ferry or a shrine ([adventure_sounds.h](../include/game/adventure_sounds.h)). | Each plays the sound of another. | Each plays its own. |
| Mines to the left and right | Listen to mines of one kind that look to different sides ([adventure_sounds.cpp](../src/game/adventure_sounds.cpp)). | The side that is asked for first is heard once and then stays silent. | Both are heard. |
| Sea sanctuary | Fail to pay for a full [sea sanctuary](../src/game/sanctuary.cpp) with no free water beside it. | The guests are lost. | They stay inside, as in the sanctuary on land. |
| Mine events that end the game | Give a guarded [mine](../src/game/mine.cpp) an event for an attack that ends the game. | The fight still opens. | Stops, as a garrison does. |
| Income of the map | Buy a vein or clear an abandoned mine and open the thieves' guild ([mine.cpp](../src/game/mine.cpp), [adv_abandoned_mine.cpp](../src/game/adv_abandoned_mine.cpp)). | The new mine is counted on top of the place that it replaces, so all income bars get shorter until the game is loaded. | Counted once. |
| Events after loading | Load a game and close the window of an army that stands on a place with an event ([t_army](../src/game/army.cpp)). | The army sets the event off once more. | The army remembers that it stands there. |
| Enemy's last look | Watch an enemy army end its move looking southeast ([t_enemy_army_mover::on_end](../src/game/army_mover.cpp)). | It is turned to the southwest. | It looks to the nearer of the two sides. |
| Ramps | Remove a ramp and put another one at the same edge ([unstamp_object](../src/game/adventure_map.cpp)). | The open ends on the far sides are counted up once more when the ramp goes, so the edge stays open for ever, and armies pass where the new ramp is closed. | They are counted down. |
| Fountains and springs | Visit a [Fountain of Strength](../src/game/adv_fountain.cpp) or a place like it with two heroes, the second of whom has its gift already. | Only the last hero decides the text: it says that nobody got anything. | It says so only if nobody did. |
| Owner in the events of a dwelling | Give a dwelling, a windmill, a shipyard or a lighthouse an event whose script gives materials to "owner", or asks what the owner has ([t_script_material_action](../src/game/script_material_action.cpp), [t_script_player_action](../src/game/script_player_action.cpp), [t_script_material_quantity](../src/game/script_material_quantity.cpp), [t_script_player_boolean_expression](../src/game/script_player_boolean_expression.cpp), [t_script_has_artifact](../src/game/script_has_artifact.cpp)). | The owner is nobody: nobody gets the materials, and the conditions are false or 0. An event of a town or a mine knows its owner. | The owner is the player who owns the place. A map that relied on the script doing nothing plays differently. |
| Number of a player in a script | Compare `player(...)` with a variable or a number in a script ([t_script_player_number](../src/game/script_player_number.cpp)). In "Medusa Hunter" of the Nature campaign the quest is for the player who killed the medusas. | The number is 0 for every player, so the quest is done for everybody once somebody has killed them. | The number is that of the color, from 0 for the first, and -1 for nobody. A saved game of the original keeps the 0 in its variables, which now means the first color. |
| "Change owner" in a mine or a garrison | Put "change owner" into one of the four standard events of a mine or a garrison ([execute_script](../src/game/ownable_garrisonable_adv_object.cpp)). | Nothing happens, because the script does not get the place. In a town, and in the other events of a mine, it works. | The place changes its owner. |
| Events of a hero in a mine or a garrison | Give a hero a timed, continuous or triggerable event and put him or her into a mine or a garrison ([process_timed_events](../src/game/ownable_garrisonable_adv_object.cpp)). | The events do not happen while the hero stands there. An army and a town ask their heroes. | They happen as in a town. |

## Interface

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |
| End of turn, twice | Press the key for the end of the turn again while the hourglass runs and the armies without an owner move ([end_turn_click](../src/game/adventure_frame.cpp)). | The hidden button hears the key: the next player begins, and then the day ends a second time. | Ignores the key while the button is hidden. |
| Dismiss with a hero selected | Select a hero in an [army window](../src/game/army_dialog_base.cpp) and press the key of the button that dismisses creatures. | The hidden button hears the key and dismisses the hero. | Ignores it. |
| Arrow down in a town | Open a [town](../src/game/town_window.cpp) with no army beside it and press the arrow down. | Asks an army that is not there, and the program ends. | Does nothing. |
| Time is up during an attack | Let the time of a turn run out while an enemy army is on its way to attack ([force_end_turn](../src/game/adventure_frame.cpp)). | The turn does not end and has no limit any more. | Tries again when the attack is over. |
| Campaign choice closed | Choose a new campaign from the adventure window's menu and cancel ([new_expansion_campaign](../src/game/adventure_frame.cpp)). | The map stands still until a town is opened or a fight ends. | The map moves again. |
| Kingdom overview | Leave the [overview](../src/game/kingdom_overview_window.cpp) open on the armies or heroes while their number falls, or while the selected army is not one of the five shown. | Selects by the old number: reads behind the list, or finds no row and crashes. | Takes the last one of a shorter list, and the first army shown if the selected one is not in sight. |
| Campaign without a text | Press Pause or Replay in the window of a scenario that has no text ([dialog_campaign.cpp](../src/game/dialog_campaign.cpp)). | Asks a text window that was never made, and the program ends. | Pauses and replays the voice alone. |
| Folder without maps | Open the list of maps on a folder that holds only folders and press the button to go on ([new_map_dialog.cpp](../src/game/new_map_dialog.cpp)). | Takes the folder for a map and crashes. | Does nothing. |
| Teams of the options window | Open the options of a new map ([new_map_options_dialog.cpp](../src/game/new_map_options_dialog.cpp)). | Two loops also look at the gray of no player, behind the arrays of the map's header. | They stop at the last color. |
| Movement after digging | Dig with an army and look at the [list of armies](../src/game/adventure_frame.cpp). | The list still shows the movement from before. | Shows that none is left. |
| Spell book key | Press the key of the spell book with a creature selected that casts nothing ([spellbook_click](../src/game/adventure_frame.cpp)). | Opens an empty book. | Does nothing, like the button. |
| Split dialog, back | Drag creatures onto the same kind in another army and move the slider so that some go back ([creature_array_window.cpp](../src/game/creature_array_window.cpp)). | They go to the place of that number in the other army. If other creatures stand there, they are lost. | They go back to the stack that they came from. |
| Blacksmith after a dismissal | Open the army from a [blacksmith](../src/game/dialog_blacksmith.cpp), dismiss the selected stack and buy. | The stack still stands in the blacksmith's row, and the gold is spent for nothing. | The row is drawn anew. |
| Scrollbars of short lists | Click beside the thumb in the list of saved games, the quest log, the backpack or another list that began empty ([set_limits](../src/game/scrollbar.cpp)). | A page is 0 lines, and the click does nothing. | A page is a fifth of the list, at least one line. |
| Letters with accents | Type a letter above 127 into a [text field](../src/game/text_edit_window.cpp). | It counts as less than a space and is dropped. | It is typed. |
| Caret behind the text | Type a name in the tavern and choose another hero ([on_text_change](../src/game/text_edit_window.cpp)). | The caret stands behind the shorter text, and backspace does nothing at first. | The caret goes to the end of the text. |
| Main menu | Open the options or the question about quitting from the [main menu](../src/game/main_menu.cpp). | The options highlight the line above them, and quitting highlights none. | Each highlights its own line. |
| Growth in the castle window | Compare the weekly growth in the [castle window](../src/game/castle_window.cpp) with the town window under a governor. | The castle window cuts off, the town window rounds: 9 against 10. | Both round. |
| Attack and defense when hiring | Compare the attack of a bandit in the window for [hiring](../src/game/recruit_dialog.cpp) with the castle window. | The tenths are cut off, so 31 creatures show one less: 8 and 8. | Rounded: 9 and 9. |
| Income bars | Open the [thieves' guild](../src/game/thieves_guild_window.cpp) with players who own mines. | A material is divided by its price in gold, so the bar shows hardly more than the gold. | Multiplied. |
| Clock of a turn | Open and close windows during a turn with a time limit ([t_turn_duration_timer](../src/game/turn_duration_timer.cpp)). | Each stop of the clock takes the time since the last count away, up to half a second. | Adds it. |
| Army of the player before | End a hot seat turn with a town selected, and let the next player have a town but no army ([select_army](../src/game/adventure_frame.cpp)). | The army that the first player had selected before is still remembered, and the next player can move it with the button and the arrow keys. | It is forgotten. |
| Text windows | Give a [text window](../src/game/text_window.cpp) made without a scrollbar a text that is too high for it. | Reads a flag that two of its constructors never set. | The flag says that the text does not scroll by itself. |
| Obelisk colors | Ask the [puzzle window](../src/game/puzzle_window.cpp) for the color behind the last one. | The test lets it pass. No caller does that. | Refused. |
| Keys of hidden buttons | Press the key of a button that is not shown ([t_button::key_down](../src/game/button.cpp)). The adventure window, the army window, the town window, the combat window, the caravan window and the spell book hide buttons that have keys. | The hidden button acts. Where two buttons share a key, the first one made gets it: while a spell is aimed in combat, the key opens the book again and does not cancel. | A hidden button leaves the key to the others. In combat the key cancels the spell. In a town without a hero of Nobility the key for the governor is silent, where it said that there is none. |
| Building that goes | Watch a building vanish in the [town window](../src/game/town_window.cpp). | It is gone after the first step, because the test is the wrong way round. | It fades. |
| Freed hero | Free a hero from a town's prison ([prison](../src/game/town_window.cpp)). | The hero is in the garrison but is not drawn there until something else changes. | The rows are drawn anew. |
| Growth after a new governor | Choose a governor and point at a dwelling ([choose_lord](../src/game/town_window.cpp)). | The balloon keeps the old growth. | Shows the new one. |
| Enemy who surrenders | Win a fight by the enemy's surrender ([dialog_combat_results.cpp](../src/game/dialog_combat_results.cpp)). | The text is the one for a retreat. | The text for a surrender, which the game has. |
| High score by the button | Type a name into the high scores and close with the button ([dialog_high_score.cpp](../src/game/dialog_high_score.cpp)). | The name is dropped; only the Enter key keeps it. | The button keeps it, too. |
| Hero in the kingdom overview | Select a hero in the [kingdom overview](../src/game/kingdom_overview_window.cpp). | The damage is that of a hero of level 0 or 1, and the experience shown is what the hero is worth to an enemy. | The damage and the experience that the other windows show. |
| Army that is not in the list | Select a town, or an army that the list of armies does not hold ([select_army](../src/game/army_list_window.cpp)). | The list jumps to its top. | The list stays where it is. |
| Page keys in the list of towns | Press Page Up or Page Down in the [list of towns](../src/game/town_list_window.cpp). | Only the frame moves, and the town under it is not chosen. | The town is chosen. |
| Text after a scrolled one | Give a [text window](../src/game/text_window.cpp) a long text, scroll down, and then a text that fits. | The new text stands too high by as many pixels as the old one was scrolled by rows. | It begins at its beginning. |
| Texts that drift one way | Watch a text over the battlefield that is to move only up or only across ([t_timed_window](../src/game/timed_window.cpp)). | It stays where it is. | It moves. |
| Lists of the kingdom overview | Scroll one list of the [kingdom overview](../src/game/kingdom_overview_window.cpp) down and change to a list that needs no scrollbar. | The scrollbar still belongs to the list before, which is shown again over the new one. | The scrollbar belongs to the list that is shown. |
| Page keys in the spell book | Press Page Up or Page Down in the spell book ([cycle_spell_tabs](../src/game/spellbook_window.cpp)). | The page changes, but the tab that was clicked last stays pressed and takes no click: the way back to its page is over another tab. With a single tab the page is built again. | The tab of the page that is shown is pressed. With a single tab nothing happens. |
| Bar of a wand | Look at a wand in the spell book and turn pages forth and back ([scroll_spells](../src/game/spellbook_window.cpp)). | The bar is measured with the width that it had before: a half-full wand shows a half, then a quarter, then an eighth. | The bar shows the share of the points that are left. |
| Spell of an artifact and the same of the hero | In the spell book choose a spell that the hero knows and then the same spell of a wand, a scroll or a potion ([set_spell](../src/game/spellbook_window.cpp)). | The page stays as it was, with the cost and the button of the entry before. | The page is that of the entry chosen. |
| Long flavor text of a spell | Open the page of a spell whose flavor text alone has more lines than the page ([set_text_windows](../src/game/spellbook_window.cpp)). | The flavor text always starts at its first line. The button down stays on, each click only counts, and the way up needs as many clicks. | The flavor text scrolls once the description is gone, and the button down stops at its last line. |
| Scrollbar of the backpack | In the army window scroll the backpack of a hero to its end and select another hero with a long backpack ([select](../src/game/army_dialog_base.cpp)). | The backpack is shown from its beginning, but the scrollbar stays at the end and leads no further down. | The scrollbar goes back to the top with the backpack. |
| Arrow keys between two rows of creatures | In the army window or in a town click a creature of the other row and press the arrow to the left or right; or press it at the last creature when the other row is empty ([t_army_dialog_base::key_down](../src/game/army_dialog_base.cpp), [t_town_window::key_down](../src/game/town_window.cpp), [select_next](../src/game/creature_array_window.cpp)). | The key goes on in the row that the keys used last, and behind its first creature. An empty row is entered: nothing is selected, and in the army window the page goes blank. | The key goes on from the creature that is selected, and an empty row is passed over. |
| Keys while a creature is carried | In the army window or in a town pick a creature up and press the space key or the key of a button that moves creatures ([t_army_dialog_base::key_down](../src/game/army_dialog_base.cpp), [t_town_window::key_down](../src/game/town_window.cpp)). | The key acts. If it fills the place that the creature came from, the creature is lost when it is dropped where it cannot stay. | The two windows take no key until the creature is dropped. |
| Ring of a carried creature | Pick a creature up and drop it where it cannot stay ([mouse_leaving](../src/game/creature_array_window.cpp)). | It is back and still selected, but its ring stays dark. | The ring of the selection stays lit. |
| Pictures of empty lines in the list of maps | Open a folder with many maps, then one with few, and change the columns ([t_new_map_item::set_columns](../src/game/new_map_dialog.cpp)). | The empty lines show the difficulty and the type of the maps that stood there. | Empty lines stay empty. |
| Order of the list of maps | Sort the list of maps by a column and open another folder ([sort_maps](../src/game/new_map_dialog.cpp)). | The new folder is sorted by the type of the map again, while the button of the column stays pressed. | The new folder is sorted by the column chosen. |
| Maps by name, backwards | Click the head of the name column twice ([t_new_map_dialog](../src/game/new_map_dialog.cpp)). | The button stays pressed and takes no second click, unlike those of the other columns. | The second click turns the order round. |
| Arrows of the alignment after a change of color | In the options of a new game give a player the color of another one, where one of the two colors has a single alignment ([change_color](../src/game/new_map_options_dialog.cpp)). | The arrows stay with the line: gray where the color now has a choice, and working where it has none. | The arrows go with the color. |

## Network

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |
| Host's map | Host a new game with a map that cannot be read ([net_host](../src/game/main_menu.cpp)). | Goes on without a map and crashes. | Closes the session after the message. |
| Unreadable game | Join a game whose map cannot be read ([net_start_receive_game](../src/game/main_menu.cpp)). | The message that something went wrong comes twice. | Once. |
| Colors of the setup | Look for the next color in the [setup of a network game](../src/game/dialog_network_setup.cpp). | The search goes on to the gray of no player and reads the byte behind the array. The callers stop before that. | Stops at the last color. |
| Direct connection cancelled | Open the dialog for an address, cancel it and join a game of the local network ([dialog_network_join.cpp](../src/game/dialog_network_join.cpp)). | The dialog keeps the mark for TCP/IP, and long messages such as the game itself never become complete. One computer decides this alone. | The mark goes back. |
| Game chosen before a new search | Choose a game, search again and press Go ([enumerate_servers](../src/game/dialog_network_join.cpp)). | The old number finds no game, and the join goes on without an address. | Says that no game is chosen. |
| Chat from the setup | Receive a chat line of the setup when the game has just begun ([chat_window.cpp](../src/game/chat_window.cpp)). | The line has no flag for a whisper, the read throws, and nothing catches it. | Taken as said to all. |
| Compression buffer | Send a message in one piece that does not get smaller ([t_network_peer::send](../src/game/network_peer.cpp)). | The packer is told the size of the whole buffer, five bytes more than it has. | Told what is left. The message is the same. |
| Prisoner message | Receive a cut message about prisoners ([report_combat_results.cpp](../src/game/report_combat_results.cpp)). | The dialog opens with what has arrived. | No dialog. |
| Retreat after the other left | Answer the question about a retreat or a surrender after the other player has left and the window has closed ([combat_window.cpp](../src/game/combat_window.cpp)). | Uses a battlefield that is gone. | Does nothing. |
| Retreat asked of one who left | Let the computer suggest a retreat to a player who leaves before answering ([combat_ai.cpp](../src/game/combat_ai.cpp)). | Counts as the end of the fight, but the window lets the computer play on, and the fight stands still. | Counts as no, and the computer goes on. |
| Begin after a player left | Host a game where the only player who is not ready leaves ([remove_player](../src/game/dialog_network_setup.cpp)). | The button to begin stays off until somebody clicks on Ready again. | It is looked at again. |
| Game that has started | Search for games while one of them starts ([add_host](../src/game/network_peer.cpp)). | Its answer takes the first game off the list, not itself. | Takes itself off before it is listed anew as started. |
| Goals during another's turn | Open the scenario information during the turn of a player elsewhere ([scenario_info_window.cpp](../src/game/scenario_info_window.cpp)). | Shows how the opponent wins and loses. | Shows the goals of the player at this computer. |
| Places that need a turn | Leave a sanctuary, or open the skeleton transformer of a town, during the turn of a player elsewhere ([sanctuary.cpp](../src/game/sanctuary.cpp), [town_window.cpp](../src/game/town_window.cpp)). | It seems to work, and the next map from that player undoes it. | Says that it is not this player's turn, as the other buttons do. |
| Full army | Let an army of a player elsewhere get more creatures than it has room for ([dialog_full_army.cpp](../src/game/dialog_full_army.cpp)). | A condition lacks its `!`: after the other player's answer a new army is made even with nothing left for it, and after a failure only if something is left. One computer decides this. | The answer is taken as an answer. |

## Files

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |
| Automatic save | End a turn with a full disk ([autosave_game](../src/game/adventure_frame.cpp)). | Nothing catches the failed write, and the game ends. | Says that the automatic save failed. |
| Name of the file | Save by hand to a disk that fills up ([write_saved_game](../src/game/adventure_frame.cpp)). | The message shows the word `%file_name`. | Shows the name. |
| High scores | Start with an empty or cut `high_scores` file ([read_high_scores_file](../src/game/high_scores.cpp)). | Nothing catches the failed read, and the game ends. | Begins with the list of a new game. |
| Cut map | Put a map that ends inside its header into the folder ([read_directory](../src/game/new_map_dialog.cpp)). | Nothing catches the failed read, and the game ends when the list opens. | Leaves that file out of the list. |
| Unknown script action | Load a map with an action that the game does not know ([abstract_script_action.cpp](../src/game/abstract_script_action.cpp)). | Reads through a null pointer and crashes. | Refuses the map like any other that cannot be read. |
| Damaged campaign | Start a campaign or the tutorial from a file that cannot be read ([main_menu.cpp](../src/game/main_menu.cpp)). | Says so and then opens the adventure window without a map, which crashes. | Returns to the menu after the message. |
| Patch files | Compare two buffers that are equal up to their end ([count_equal](../src/game/diff.cpp)). | Reads the byte behind the end before it looks at the size. | Looks at the size first. |
| Folder searches | Open the lists of maps and of saved games many times ([dialog_file.cpp](../src/game/dialog_file.cpp), [new_map_dialog.cpp](../src/game/new_map_dialog.cpp), [resource_dir.cpp](../src/game/resource_dir.cpp)). | No search of a folder is closed, so each one leaves a handle open. | Closed. |
| Font read twice | Read a [font](../src/game/font.cpp) into an object that has one. | Frees the array of characters as one object. The game never does that. | Frees it as an array. |
| Reading past a buffer | Read on behind the end of a [memory buffer](../src/game/memory_buffer.cpp). | The list of blocks is a ring, so the first block comes again. | The end stays the end. |
| File mode | Open a file with a mode that has neither `r` nor `w` ([t_os_file::open](../src/game/os_file.cpp)). | The access is whatever the variable happens to hold. No caller does that. | None. |

## What stays

The source marks 515 places with `Retail bug:`. The tables above fix 137 of them. The others stay as the original has them, also
with the option on. The numbers are rounded.

| Kind | Places | Why it stays |
| --- | --- | --- |
| How the computer values things and what it buys | 114 | Skills, artifacts, spells and places that it rates too low or not at all ([ai_value.cpp](../src/game/ai_value.cpp), [adventure_ai.cpp](../src/game/adventure_ai.cpp), the weights of the combat spells). Each correction makes it play differently, and the game was balanced with these values. Three of them a player can notice. What the computer buys at once in a town costs it nothing: it pays before the price is known. The share of its income that the difficulty adds or takes goes to the computer players of team 0 or 1, by where the humans are, and not to all who have no human in their team. And none of its heroes learns at a War Institute or a library, because the value of every skill there comes out as no number. In four places it buys or builds only if it has more than the price of every material, also of those that cost nothing, so with no gems at all it buys nothing. |
| A text and a number that disagree | 25 | The artifacts of [default_artifacts.cpp](../src/game/default_artifacts.cpp), the texts of skills and of some places. Either could be the mistake, and a new text needs the files of the game. |
| Saved games and messages | 15 | Things that are not saved (a sleeping army, the cheater's mark, who visited a dwelling) or are saved too narrow (script numbers, adjustments). A fix changes the file or the message. |
| Quick combat | 12 | What it leaves out against a fight that is played. [Quick combat](quick-combat.md) lists it. |
| Nothing to see, or open to argument | 93 | Functions that nobody calls, cut artifacts and spells, values that are computed and not used, and rules that could be meant either way, such as Sorrow over the Crusader's Mirth. |
| Network play | 32 | Most need both computers to do the same, and a game between two of them to try it. |
| Not written yet | 87 | Plain mistakes whose fix needs more than a few lines or a look at the running game. Some of them: the days left to a team with all towns, the Great Library in the player's other towns, a fight at the end of a day that skips the next player's start, a creature bank that fills up for one guard, a ship that digs (it needs a text), the cloud potion at the edge of the battlefield, the models of ten artifacts that a random draw can ask for, the keys of the number pad. |
