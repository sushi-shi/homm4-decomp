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

## Armies and computer players

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |

## Battles

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |
| Coliseum | Save during a fight in a [coliseum](../src/game/combat_context_coliseum.cpp) and load that game. | The two sides are missing, and loading breaks off. | Sets them as at the start of the fight. |

## The map

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |
| No obelisks needed | Let a map ask for 0 obelisks of a color and visit one ([puzzle window](../src/game/puzzle_window.cpp)). | Divides by zero. | Shows the whole map. |
| Scripts that remove objects | Let the script of one object remove the object that comes next in the map's list ([process_timed_events](../src/game/adventure_map.cpp) and the two loops below it). | Goes on with an object that is gone. | Goes on behind the object whose script ran. If that one is gone too, the other objects wait for the next time. |
| Events that remove armies | Close an army window when an event of one army takes an army of the player off the map ([check_for_event_triggers](../src/game/adventure_frame.cpp)). | Leaves the next army out, or runs past the end of the list. | Asks every army that is still there. |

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

## Network

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |
| Host's map | Host a new game with a map that cannot be read ([net_host](../src/game/main_menu.cpp)). | Goes on without a map and crashes. | Closes the session after the message. |

## Files

| Fix | Trigger | Off | On |
| --- | --- | --- | --- |
| Automatic save | End a turn with a full disk ([autosave_game](../src/game/adventure_frame.cpp)). | Nothing catches the failed write, and the game ends. | Says that the automatic save failed. |
| Name of the file | Save by hand to a disk that fills up ([write_saved_game](../src/game/adventure_frame.cpp)). | The message shows the word `%file_name`. | Shows the name. |
| High scores | Start with an empty or cut `high_scores` file ([read_high_scores_file](../src/game/high_scores.cpp)). | Nothing catches the failed read, and the game ends. | Begins with the list of a new game. |
| Cut map | Put a map that ends inside its header into the folder ([read_directory](../src/game/new_map_dialog.cpp)). | Nothing catches the failed read, and the game ends when the list opens. | Leaves that file out of the list. |
| Unknown script action | Load a map with an action that the game does not know ([abstract_script_action.cpp](../src/game/abstract_script_action.cpp)). | Reads through a null pointer and crashes. | Refuses the map like any other that cannot be read. |
| Damaged campaign | Start a campaign or the tutorial from a file that cannot be read ([main_menu.cpp](../src/game/main_menu.cpp)). | Says so and then opens the adventure window without a map, which crashes. | Returns to the menu after the message. |
