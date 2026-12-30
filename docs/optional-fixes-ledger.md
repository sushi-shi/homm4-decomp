# Ledger of the places marked `Retail bug:`

[Optional engine fixes](optional-fixes.md) | [Errors in the original game](bugs.md)

Each of the 522 places that the source marks, by the file it stands in and the beginning of its comment. A fixed one is in a row of [the tables](optional-fixes.md) that names its file; the others are in the groups of ["What stays"](optional-fixes.md#what-stays).

## Fixed with `HOMM4_FIX_BUGS`

201 places.

| File | The comment begins |
| --- | --- |
| [abstract_script_action.cpp](../src/game/abstract_script_action.cpp) | An unknown keyword gives a null pointer, and the call of read_from_map crashes. |
| [adv_abandoned_mine.cpp](../src/game/adv_abandoned_mine.cpp) | The message that the army has no hero appears for a computer player, too. A mine and a town ask ... |
| [adv_abandoned_mine.cpp](../src/game/adv_abandoned_mine.cpp) | Nothing takes this away when somebody takes the mine, and the new mine adds itself again. So the bars for the ... |
| [adv_blacksmith.cpp](../src/game/adv_blacksmith.cpp) | This looks up the item of that number, not the weapon. So a weapon that the map forbids can be on sale, and ... |
| [adv_blacksmith.cpp](../src/game/adv_blacksmith.cpp) | If the map allows fewer spells of a level than there are places, remaining is 0 and random(0) divides by 0. |
| [adv_dwelling.cpp](../src/game/adv_dwelling.cpp) | In front of a guarded dwelling the sound of recruiting is played twice.  Where this function returns without ... |
| [adv_fountain.cpp](../src/game/adv_fountain.cpp) | Only the last hero decides whether the text says that nobody got anything. |
| [adv_move_booster.cpp](../src/game/adv_move_booster.cpp) | Show_dialog adds the 200 points of movement, so an army of the computer does not get them. |
| [adv_sea_chest.cpp](../src/game/adv_sea_chest.cpp) | The name comes without its article, unlike in the other chests: "you find Ring of Speed inside". |
| [adv_sign.cpp](../src/game/adv_sign.cpp) | The sound that is heard is that of the shipyard, see t_dialog_sound_type. |
| [adv_tree_of_knowledge.cpp](../src/game/adv_tree_of_knowledge.cpp) | An army without a hero reads that dead heroes are ineligible, for are_dead is true for it too. The table has ... |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | Update() only draws anew what the windows hold. The gold, the materials and the lists of towns and armies ... |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | If the map allows no hero of this class and sex, the list is empty and the choice divides by zero. |
| [adventure_enemy_marker.cpp](../src/game/adventure_enemy_marker.cpp) | The direction of this first point is never set, and set_point copies it for the cell of the enemy itself. ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | Who closes the choice of the campaign goes on with a map that stands still, until a town is opened, a combat ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | Only bridges are forbidden. A ship can dig, too, and loses the movement of the day. |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | The list of the armies is not drawn anew and shows the old movement. |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | The key comes here also while the button is off, and nothing asks can_cast_spells(). So a creature without ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | The new list of armies is made only below, so it shows no army as selected. |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | No separator stands before the text about the caravans whose creatures had to stay outside a full garrison. |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | If an enemy attacks just then, end_turn_click() returns without ending the turn, and nobody calls this again. ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | The button reacts to its key also while it is hidden. While the armies without an owner move at the end of ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | The days are counted down after the last player of a day. Who plays before the player with all towns has 3, 2 ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | The text has the keyword %file_name, so the player reads that word and not the name. |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | A failed write throws, and nothing catches it here, as write_saved_game() does. A full disk ends the game. |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | Another resolution makes a new window for the army, in which creatures can be dragged also during the turn of ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | With a town selected it still asks for the army that was selected before. Without one the spell button stays ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | With a town selected get_selected_army() is 0, so select_army(0) does nothing and the army that was selected ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | An event that takes an army away moves the following ones up. The next one is then left out, and behind the ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | The name that the player has in the network is looked up, but the text gets the one of the map. |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | With several humans at one computer the player whose turn it is may be the one who has just lost the last ... |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | The counts of the open ends of a ramp on the far sides are raised once more here instead of taken back. The ... |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | The number of the next object is taken before the script of an object runs. If the script removes just that ... |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | An "else" is missing behind the test of the edge. For a cell at the edge of the map the game asks for the ... |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | If an army without an owner began the saved combat, the next day begins here, but nobody does for the next ... |
| [adventure_sounds.cpp](../src/game/adventure_sounds.cpp) | The first call for a major subtype does not set minor_sound, so the minor subtype keeps a name that has no ... |
| [adventure_sounds.h](../include/game/adventure_sounds.h) | The table has the sounds in the order of their names, shipyard, shrine, sign, but the numbers are given as ... |
| [adventure_spell.cpp](../src/game/adventure_spell.cpp) | Dead heroes have wounds too and are not left out in front of the question whether anybody is wounded. So with ... |
| [adventure_spell.cpp](../src/game/adventure_spell.cpp) | Whether the spell is active already is not asked, as it is for the other spells. Who casts it again on the ... |
| [army.cpp](../src/game/army.cpp) | M_position is set only by place(), after this. So m_trigger_location is no place of the map, and after ... |
| [army_dialog_base.cpp](../src/game/army_dialog_base.cpp) | The backpack of another hero is shown from its beginning, but the scrollbar stays where it was. If that was ... |
| [army_dialog_base.cpp](../src/game/army_dialog_base.cpp) | Only the arrow keys set m_army_is_active. After a click in the other row, or if the dialog opened with a ... |
| [army_dialog_base.cpp](../src/game/army_dialog_base.cpp) | A row without creatures is not passed over. A single army has an empty one below it, so at its last creature ... |
| [army_dialog_base.cpp](../src/game/army_dialog_base.cpp) | The keys work while a creature hangs on the mouse. If the space key, or the key of a button that moves the ... |
| [army_dialog_base.cpp](../src/game/army_dialog_base.cpp) | The button is hidden while a hero is selected, but a hidden button still hears its key. So the key dismisses ... |
| [army_list_window.cpp](../src/game/army_list_window.cpp) | For an army that is not in the list, and for 0, the list jumps to its top, because i is -1 then. ... |
| [army_mover.cpp](../src/game/army_mover.cpp) | Beyond half a turn the number is 4 - n where 8 - n is meant. It is negative, so an army that looks to the ... |
| [artifact_properties.cpp](../src/game/artifact_properties.cpp) | The Potion of Immortality is missing in the list. So a hero who drinks it in combat shows the blue flask of ... |
| [attack.cpp](../src/game/attack.cpp) | The damage of a fire shield is halved when the owner of the shield is protected from Chaos, not when the ... |
| [battlefield.cpp](../src/game/battlefield.cpp) | Nobody asks here whether the creature is awake, as end_melee_attack does. A shooter who is stunned by the ... |
| [battlefield.cpp](../src/game/battlefield.cpp) | If the first shot has killed the target, the spell Berserk stays on the attacker, although it has attacked. |
| [battlefield.cpp](../src/game/battlefield.cpp) | The attack ends here if the target cannot strike back, because the first strike has killed or stunned it or ... |
| [battlefield.cpp](../src/game/battlefield.cpp) | The wands of those who have left by Town Gate, in m_removed_creatures, are not filled. A wand that was used ... |
| [battlefield_cell.cpp](../src/game/battlefield_cell.cpp) | Is_obscured is never taken back. The cells of a gate that has been destroyed, and those of a tree that was ... |
| [beastmaster_hut.cpp](../src/game/beastmaster_hut.cpp) | A dead hero learns, too. The heroes of a person must be alive. |
| [button.cpp](../src/game/button.cpp) | A button that is hidden still hears its key, unless a window around it is hidden, too. See ... |
| [can_cast.cpp](../src/game/can_cast.cpp) | The answers for a creature without a wound are the wrong way round, a curse forbids the spell. |
| [can_cast.cpp](../src/game/can_cast.cpp) | The power of the old spell is looked up under the number of the new one, not of its effect. Immortality has ... |
| [carryover_hero.cpp](../src/game/carryover_hero.cpp) | Nobody calls record_hero_usage() for the hero, as initialize() does for those of a map. So a hero from a ... |
| [castle_window.cpp](../src/game/castle_window.cpp) | The growth of a week is cut off here, while the window of the town rounds it. With a governor of 10 percent ... |
| [chat_window.cpp](../src/game/chat_window.cpp) | The place from the configuration is not compared with the screen. After a change to a smaller resolution the ... |
| [chat_window.cpp](../src/game/chat_window.cpp) | A line from the setup has no flag. If one arrives when the game of the host has just begun, the read throws ... |
| [combat_ai.cpp](../src/game/combat_ai.cpp) | A player who leaves counts as the end of the combat. But the window lets the computer play on for that side. ... |
| [combat_context_coliseum.cpp](../src/game/combat_context_coliseum.cpp) | M_attacker and m_defender stay 0. t_saved_combat::read gives them to the constructor of the battlefield ... |
| [combat_creature.cpp](../src/game/combat_creature.cpp) | Under the lowered bridge of an open gate lies the moat. Who stands there counts as standing in the water ... |
| [combat_creature.cpp](../src/game/combat_creature.cpp) | This is what remains, not what was lost; the guardian angel brings back up to that many. If nobody remains ... |
| [combat_creature.cpp](../src/game/combat_creature.cpp) | A saved game has the bonuses from others, but not who gives them, and nobody asks again: set_influences() ... |
| [combat_window.cpp](../src/game/combat_window.cpp) | Nobody calls set_influences here, as place_combatants does for a new combat. What goes wrong until the ... |
| [combat_window.cpp](../src/game/combat_window.cpp) | Options_click asks after its dialog whether the window is still open, this function and surrender_click do ... |
| [creature.cpp](../src/game/creature.cpp) | A malus is meant to stay. That of this stack does, that of the other stack is lost. |
| [creature.cpp](../src/game/creature.cpp) | A dead hero counts, too, here and in the defense, the speed, the luck and the morale of an army. The windows ... |
| [creature.cpp](../src/game/creature.cpp) | This does not ask for the pass. A hero without a portrait makes his army wait for the second pass ... |
| [creature_array.cpp](../src/game/creature_array.cpp) | A dead hero counts for the mixture, too, also in combat. |
| [creature_array.cpp](../src/game/creature_array.cpp) | A dead hero still sees hidden armies. get_stealth_level() and the scouting range leave the dead out. |
| [creature_array_window.cpp](../src/game/creature_array_window.cpp) | It darkens the ring that the dragged creature came from, too. If the creature goes back there, it is still ... |
| [creature_array_window.cpp](../src/game/creature_array_window.cpp) | Without a selection the search begins behind the first place, so a creature that stands there is passed over. ... |
| [creature_array_window.cpp](../src/game/creature_array_window.cpp) | This is the movement of a whole day; what dest has left is meant. So creatures without movement that a rested ... |
| [creature_array_window.cpp](../src/game/creature_array_window.cpp) | This is the slot in this window, not the one in the window that they go back to (source_slot). In the other ... |
| [creature_array_window.cpp](../src/game/creature_array_window.cpp) | A dead hero without movement stays behind. accept_creature_drag() lets the dead go for nothing. swap() has ... |
| [creature_bank.cpp](../src/game/creature_bank.cpp) | M_value stays. So the first creature that comes to the empty bank stands in front of the whole old reward ... |
| [creature_stack.cpp](../src/game/creature_stack.cpp) | The table has a place for each terrain, not for each statistic. |
| [creature_stack.cpp](../src/game/creature_stack.cpp) | The table has a place for each statistic, not for each terrain. For the last three terrains the game reads ... |
| [default_heroes.cpp](../src/game/default_heroes.cpp) | A map can forbid all heroes of a class and sex. Then the list is empty, and the callers choose one of it at ... |
| [dialog_beastmaster.cpp](../src/game/dialog_beastmaster.cpp) | This learn_skill does not look for a class, as the one of the altar does. It shows only at a Witch's Hut. One ... |
| [dialog_blacksmith.cpp](../src/game/dialog_blacksmith.cpp) | Nothing calls m_creature_window->update() after the dialog of the army, as the town and the garrison do. A ... |
| [dialog_campaign.cpp](../src/game/dialog_campaign.cpp) | From the second scenario on the button for the guards cannot be pressed, but it shows the preference for new ... |
| [dialog_campaign.cpp](../src/game/dialog_campaign.cpp) | Set_music_volume writes the quieter music into the configuration too. If the game ends while this window is ... |
| [dialog_campaign.cpp](../src/game/dialog_campaign.cpp) | A scenario without a text has no window for it, so this button and the one that replays end the game there. |
| [dialog_caravan_creation.cpp](../src/game/dialog_caravan_creation.cpp) | The flag in m_unreachable_origins stays, so that the places behind it get the answer of the one before them. |
| [dialog_combat_results.cpp](../src/game/dialog_combat_results.cpp) | The text for an enemy who surrenders is that for one who retreats, and nothing reads k_enemy_surrenders. |
| [dialog_file.cpp](../src/game/dialog_file.cpp) | While the selected file is in sight, each step of the scrollbar releases its button and presses it again, and ... |
| [dialog_file.cpp](../src/game/dialog_file.cpp) | Nothing closes the search of the folder (_findclose). |
| [dialog_full_army.cpp](../src/game/dialog_full_army.cpp) | The last condition lacks its `!`. After the answer of the other player a new army is made even if no creature ... |
| [dialog_high_score.cpp](../src/game/dialog_high_score.cpp) | With a new result that is not the best of all this moves the bar, and scrollbar_move() ends the editing of ... |
| [dialog_high_score.cpp](../src/game/dialog_high_score.cpp) | A new name gets into the file only with the key Enter. This button drops it. |
| [dialog_necromancy.cpp](../src/game/dialog_necromancy.cpp) | If only one of the two skills had a result, the hero with the other one is sent, too. post_combat_victor() ... |
| [dialog_network_join.cpp](../src/game/dialog_network_join.cpp) | M_is_tcp_ip stays set when the player cancels the dialog. Who then joins a game of the local network reads ... |
| [dialog_network_join.cpp](../src/game/dialog_network_join.cpp) | The number of the selected game stays, although every game gets a new one when it is found again. "Go" ... |
| [dialog_network_join.cpp](../src/game/dialog_network_join.cpp) | Show_password empties the field also if the game was selected before. The first click of a double click does ... |
| [dialog_network_setup.cpp](../src/game/dialog_network_setup.cpp) | It goes up to k_player_gray, for which is_present has no place, and reads the byte behind the array. The ... |
| [dialog_network_setup.cpp](../src/game/dialog_network_setup.cpp) | This is called only at the enter key. A name that is typed without it is never sent, and the game begins with ... |
| [dialog_network_setup.cpp](../src/game/dialog_network_setup.cpp) | It counts messages and not rows. Long ones take several rows, and the newest can stand below the edge of the ... |
| [dialog_network_setup.cpp](../src/game/dialog_network_setup.cpp) | Nothing calls update_begin_button() here. If the only player who was not ready leaves or is kicked, the host ... |
| [dialog_network_setup.cpp](../src/game/dialog_network_setup.cpp) | Nobody asks whether the sender has a line already. Who clicks on a second one before the answer for the first ... |
| [dialog_teleporter_entrance.cpp](../src/game/dialog_teleporter_entrance.cpp) | After a cancel this is -1 only while the first exits are shown. Otherwise it is the exit before the first one ... |
| [diff.cpp](../src/game/diff.cpp) | It reads the byte behind the end before it looks at the size. |
| [fire_ring.cpp](../src/game/fire_ring.cpp) | A creature with Magic Mirror throws the spell of its own hero back at the hero, as in t_area_spell::execute. |
| [fire_ring.cpp](../src/game/fire_ring.cpp) | The caster does not keep the spell as its default spell, though the table allows it. Fireball and most spells ... |
| [fireball.cpp](../src/game/fireball.cpp) | Nothing asks whose creature it is. So one with Magic Mirror throws the spell of its own hero back at the ... |
| [fireball.cpp](../src/game/fireball.cpp) | Pay_cost() is missing, which every other spell calls here. So Armageddon costs no spell points. |
| [font.cpp](../src/game/font.cpp) | This frees an array as if it were one object. The game reads each font once, so that it never gets here. |
| [hero.cpp](../src/game/hero.cpp) | Unlike equip(), remove() and the two that read a hero, it does not call update_artifact_spells(). So the ... |
| [hero.cpp](../src/game/hero.cpp) | The health is kept in whole percent. A hero who comes out of a combat with less than one percent of the hit ... |
| [hero.cpp](../src/game/hero.cpp) | Only a player who is asked gets the new class here. A hero of the computer keeps the class it began with ... |
| [hero.cpp](../src/game/hero.cpp) | If the map forbids all heroes of the class and sex, random(0) divides by 0. |
| [hero.cpp](../src/game/hero.cpp) | An event that removes itself is replaced only in the copy of the pointer. The hero keeps it, and it runs ... |
| [high_scores.cpp](../src/game/high_scores.cpp) | An empty or cut file makes get() throw, and nobody catches it: the game ends. A full disk leaves such a file ... |
| [kingdom_overview_window.cpp](../src/game/kingdom_overview_window.cpp) | The frame around the selected army stays where it is when the list moves. |
| [kingdom_overview_window.cpp](../src/game/kingdom_overview_window.cpp) | The click on the first hero at the end also moves the map to that hero. So the map stands elsewhere after the ... |
| [kingdom_overview_window.cpp](../src/game/kingdom_overview_window.cpp) | A player without heroes keeps the scrollbar of the list that was open before, and it still moves that list. |
| [kingdom_overview_window.cpp](../src/game/kingdom_overview_window.cpp) | The damage is that of a hero of level 0 or 1, for a flag is taken for the level. |
| [kingdom_overview_window.cpp](../src/game/kingdom_overview_window.cpp) | Shows what the hero is worth to an enemy, 100 for each level and 100 more, where the other windows show the ... |
| [kingdom_overview_window.cpp](../src/game/kingdom_overview_window.cpp) | A list that needs no scrollbar leaves the handler of the list before in it. If that one was scrolled down ... |
| [kingdom_overview_window.cpp](../src/game/kingdom_overview_window.cpp) | The selected army and the selected hero are taken by their old numbers, although the lists can be shorter ... |
| [kingdom_overview_window.cpp](../src/game/kingdom_overview_window.cpp) | Takes the selected hero by its old number too. |
| [mage_guild_window.cpp](../src/game/mage_guild_window.cpp) | The second page begins with the texts of level 3, but they are counted from 0 here too. |
| [magic_university.cpp](../src/game/magic_university.cpp) | The dead heroes of the computer learn too. |
| [magic_university.cpp](../src/game/magic_university.cpp) | It gets the living heroes, but the window shows all heroes of the army. So a dead hero can learn if a living ... |
| [main_menu.cpp](../src/game/main_menu.cpp) | As in start_new_campaign, nobody asks whether the map could be read. |
| [main_menu.cpp](../src/game/main_menu.cpp) | If the file of the campaign is damaged, this returns true and no map. The player reads that the file cannot ... |
| [main_menu.cpp](../src/game/main_menu.cpp) | A new map that cannot be read crashes the game of the host, which asks for the map only when it loads a saved ... |
| [main_menu.cpp](../src/game/main_menu.cpp) | The line for the options is the fourth, and this highlights the third. |
| [main_menu.cpp](../src/game/main_menu.cpp) | The line for this is the fifth, but the number says the sixth, so that none is highlighted. |
| [main_menu.cpp](../src/game/main_menu.cpp) | Read_network_game has shown this message already, so it comes twice. |
| [memory_buffer.cpp](../src/game/memory_buffer.cpp) | Whoever reads on after the end begins with the first block again, since the list is a ring. |
| [mine.cpp](../src/game/mine.cpp) | Nobody asks behind the events whether the game is over, as t_adv_garrison does. If the event of an attack ... |
| [mine.cpp](../src/game/mine.cpp) | The vein has added its income to the total of the map, and the new mine adds it once more. So the bars of the ... |
| [network_peer.cpp](../src/game/network_peer.cpp) | Compress2 may fill the whole buffer behind the five bytes in front of the message. |
| [network_peer.cpp](../src/game/network_peer.cpp) | An answer from a game that has started removes the first game of the list, not that game. |
| [new_map_dialog.cpp](../src/game/new_map_dialog.cpp) | This shows the pictures of the empty lines as well. After a folder with more maps they are those of the maps ... |
| [new_map_dialog.cpp](../src/game/new_map_dialog.cpp) | Nothing else writes it. So each folder is sorted by the type of the map again, while the button that the ... |
| [new_map_dialog.cpp](../src/game/new_map_dialog.cpp) | This button stays pressed, unlike those of the other columns, so a second click does not turn the order round. |
| [new_map_dialog.cpp](../src/game/new_map_dialog.cpp) | A map that breaks off inside its header throws a t_streambuf_read_failure here, and nothing catches it. |
| [new_map_dialog.cpp](../src/game/new_map_dialog.cpp) | Read_directory selects the first line before it presses it, and this finds no change. If "maps" holds only ... |
| [new_map_options_dialog.cpp](../src/game/new_map_options_dialog.cpp) | The arrows for the alignment do not go along. set_controls() makes them gray in the line of a color that has ... |
| [new_map_options_dialog.cpp](../src/game/new_map_options_dialog.cpp) | These loops look at the gray of no player too, and so behind the arrays. |
| [os_file.cpp](../src/game/os_file.cpp) | A mode without "r" and "w" opens the file with whatever `access` happens to hold. |
| [ownable_garrisonable_adv_object.cpp](../src/game/ownable_garrisonable_adv_object.cpp) | The script does not get the object, which those of the other events get. So "change owner" does nothing in ... |
| [ownable_garrisonable_adv_object.cpp](../src/game/ownable_garrisonable_adv_object.cpp) | Here and in the next two the heroes of the garrison are forgotten. An army and a town ask each of their ... |
| [player.cpp](../src/game/player.cpp) | The sanctuaries are missing. So a hero who is in one when a map is won does not go along to the next. |
| [puzzle_window.cpp](../src/game/puzzle_window.cpp) | A map can ask for 0 obelisks of a color (t_obelisk_data). The first who visits one of them gets here, and the ... |
| [puzzle_window.cpp](../src/game/puzzle_window.cpp) | The test lets k_obelisk_color_count pass, one too many, and so does display_artifact_location. No caller ... |
| [recruit_dialog.cpp](../src/game/recruit_dialog.cpp) | Attack and defense are cut off, and most tenths are a little too small as a float. So 31 of the 74 creatures ... |
| [report_combat_results.cpp](../src/game/report_combat_results.cpp) | A message that ends too early throws, and the dialog then opens with what has arrived. |
| [resurrection_spell.cpp](../src/game/resurrection_spell.cpp) | One too many if the hit points come out even, and they do whenever the spell can raise all the dead. ... |
| [sanctuary.cpp](../src/game/sanctuary.cpp) | T_player::build_creature_stack_set() does not look into the sanctuaries. So whoever is in one when a map of a ... |
| [sanctuary.cpp](../src/game/sanctuary.cpp) | On a new day this also selects the army of another human player who cannot pay. In a network game the ... |
| [sanctuary.cpp](../src/game/sanctuary.cpp) | It does not ask can_act(). In the turn of another player of a network game it seems to work, and with the ... |
| [sanctuary.cpp](../src/game/sanctuary.cpp) | The creatures are in the new army before a place for it is sought. If no cell beside the sanctuary is free ... |
| [saved_combat.cpp](../src/game/saved_combat.cpp) | A combat of an army without a player, at the end of the day, is followed by the new day alone ... |
| [scenario_info_window.cpp](../src/game/scenario_info_window.cpp) | The goals are those of the player whose turn it is. In a network game the window opens during the turns of ... |
| [script_arithmetic_expression.cpp](../src/game/script_arithmetic_expression.cpp) | Meant to divide by 1 in place of 0, this returns the divisor, or 1 if the quotient is 0. It still divides by ... |
| [script_arithmetic_expression.cpp](../src/game/script_arithmetic_expression.cpp) | The same as with the division. In the contest map "Who First" a script wakes the dragons if `dow % 2 == 0` ... |
| [script_arithmetic_expression.cpp](../src/game/script_arithmetic_expression.cpp) | This is 1 for 0 and 0 for all other numbers, not the negative number. No map uses it. |
| [script_build_building.cpp](../src/game/script_build_building.cpp) | Nobody asks whether the building stands already. If it does, the creatures that wait in a dwelling are ... |
| [script_combat.cpp](../src/game/script_combat.cpp) | The base is not copied, so the copy has neither of the two actions that follow the combat. |
| [script_combat.cpp](../src/game/script_combat.cpp) | The result of the combat is not asked, and the answer is always false. So the second action follows, which ... |
| [script_material_action.cpp](../src/game/script_material_action.cpp) | The object is not handed on, so in an event of a dwelling, a windmill, a shipyard or a lighthouse the owner ... |
| [script_player_action.cpp](../src/game/script_player_action.cpp) | The owner of the object is nobody here, as in t_script_material_action. |
| [script_player_number.cpp](../src/game/script_player_number.cpp) | This is 0 for every player, although the campaign editor calls it "Player ID". "Medusa Hunter" in the Nature ... |
| [scrollbar.cpp](../src/game/scrollbar.cpp) | The size of a page stays what init() made of the first limits, a fifth of them. A window that begins with 0 ... |
| [seminary_window.cpp](../src/game/seminary_window.cpp) | Nothing asks whether a hero is alive, neither here nor before the hero learns. So a dead one can learn too. |
| [skeleton_transformer_window.cpp](../src/game/skeleton_transformer_window.cpp) | The list gets a copy, and nothing deletes this one. |
| [skeleton_transformer_window.cpp](../src/game/skeleton_transformer_window.cpp) | The new name goes to the balloon of the button, and so does the reason why too few creatures stay as they ... |
| [skill_button.cpp](../src/game/skill_button.cpp) | The image for a highlighted button takes the place of the one for a pressed button. So the choice in the ... |
| [spell_sparks.cpp](../src/game/spell_sparks.cpp) | A creature with Magic Mirror throws the spell of its own hero back at the hero, as in t_area_spell::execute. |
| [spellbook_window.cpp](../src/game/spellbook_window.cpp) | Neither test for k_tab_count is ever true, because the loops leave tab below it; i was probably meant. If no ... |
| [spellbook_window.cpp](../src/game/spellbook_window.cpp) | The buttons of the tabs do not change. The one that was clicked last stays pressed, and a pressed one takes ... |
| [spellbook_window.cpp](../src/game/spellbook_window.cpp) | The bar of a wand is measured with the width that it had before, and nothing gives it its full width again. ... |
| [spellbook_window.cpp](../src/game/spellbook_window.cpp) | The same spell of an artifact counts as the same. So the page and its button can stay with the hero's own ... |
| [spellbook_window.cpp](../src/game/spellbook_window.cpp) | The flavor text always starts with its own first line. If it has more lines than the whole window holds, its ... |
| [summoning_spell.cpp](../src/game/summoning_spell.cpp) | North and northeast are neighbors, but their numbers differ by 7. So if a caster that looks northeast has no ... |
| [summoning_spell.cpp](../src/game/summoning_spell.cpp) | The center is in parts of a cell, the other point in cells. |
| [text_edit_window.cpp](../src/game/text_edit_window.cpp) | The keys 4 and 6 of the number pad move the caret, and Windows sends their digit after that. So "14" typed ... |
| [text_edit_window.cpp](../src/game/text_edit_window.cpp) | A char has a sign, so the letters above 127, those with accents and umlauts, are less than a space and cannot ... |
| [text_edit_window.cpp](../src/game/text_edit_window.cpp) | The caret keeps its place in the text. If the program sets a shorter text while the player types, as the ... |
| [text_window.cpp](../src/game/text_window.cpp) | Here and in the next constructor m_scrolls_by_itself gets no value. Only a later text that is too high for a ... |
| [text_window.cpp](../src/game/text_window.cpp) | A text that fits does not go back to its beginning. The rows that the text before it was scrolled by stay in ... |
| [thieves_guild_window.cpp](../src/game/thieves_guild_window.cpp) | A material is divided by its worth in gold instead of multiplied, so the bar shows hardly more than the gold. |
| [timed_window.cpp](../src/game/timed_window.cpp) | A window that is to move only across or only up stays where it is. A text over the battlefield that would ... |
| [town.cpp](../src/game/town.cpp) | Nobody asks whether the building stands already. An event that builds it once more sets the creatures that ... |
| [town.cpp](../src/game/town.cpp) | The Great Library, the grail building of Order, opens all levels in every town of Order that the player has ... |
| [town.cpp](../src/game/town.cpp) | It does so for an army without a hero, too, which cannot take a town. A shipyard asks for the hero ... |
| [town_list_window.cpp](../src/game/town_list_window.cpp) | Page Up and Page Down move only the frame in the list. The town itself is not chosen, for nothing calls the ... |
| [town_window.cpp](../src/game/town_window.cpp) | Without an army beside the town the button is hidden, but a hidden button still hears its key. So the arrow ... |
| [town_window.cpp](../src/game/town_window.cpp) | The building is gone after the first step, because the test is the wrong way round. |
| [town_window.cpp](../src/game/town_window.cpp) | Unlike the other buttons of the town it does not ask can_act(). In the turn of another player of a network ... |
| [town_window.cpp](../src/game/town_window.cpp) | A freed hero goes into the garrison, and nothing draws the garrison anew. The hero is seen there only after ... |
| [town_window.cpp](../src/game/town_window.cpp) | The growth of the creatures can be another one now, but the balloons of the dwellings keep the old number ... |
| [town_window.cpp](../src/game/town_window.cpp) | The arrows to the left and right do not know which row the mouse has chosen. After a click on a creature of ... |
| [turn_duration_timer.cpp](../src/game/turn_duration_timer.cpp) | The time since the last count is taken away instead of added, so each stop gives a player this time twice, up ... |

## How the computer players value things and plan

87 places.

| File | The comment begins |
| --- | --- |
| [adv_dwelling.cpp](../src/game/adv_dwelling.cpp) | A week brings half of the growth in creatures, but `count` is that in the units of the population, 14 for a ... |
| [adv_shrine.cpp](../src/game/adv_shrine.cpp) | This sum is lost, so a computer player sees no value in a shrine that it has visited, even if a hero could ... |
| [adv_sphinx.cpp](../src/game/adv_sphinx.cpp) | The count does not have this sphinx in it yet, so a hero's first sphinx is worth nothing to the computer, and ... |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | The last condition is never true, because it compares the kind of the patrol and not its radius. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | This destination can get into the list twice. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | The step is -1 here, so the path grows by whatever stands before it. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | Point.on_bridge is not set. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | How much of the map is slow ground (m_rough_coverage) is neither saved nor worked out again. After loading it ... |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | The greatest count stays 0 if the first direction has it. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | This leaves out only what the town cannot have and yet allows, that is, nothing. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | The 1 should be taken from the power. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | The new values are not used. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | The value is not set. The caller finds the 600 of its limit for the movement in that place, as a float a tiny ... |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | The days are those of the army's way to its next town and not those of the caravan's way, which is at least ... |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | This asks for the place in the other army. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | These are the ones with the least value. |
| [adventure_ai.h](../include/game/adventure_ai.h) | This is the order of the two objects, not that of the armies, so a pair is never found again. |
| [adventure_path_finder.cpp](../src/game/adventure_path_finder.cpp) | An enemy at the place adds to the danger, but unlike check_danger() this does not make the way longer and ... |
| [ai_combat_data_cache.cpp](../src/game/ai_combat_data_cache.cpp) | Breath does not hurt a creature with fire resistance, but the smallest radius stays as it is, so the creature ... |
| [ai_combat_data_cache.cpp](../src/game/ai_combat_data_cache.cpp) | The range lacks parentheses around the choice between breath and heads, so that the sum decides. The attack ... |
| [ai_combat_data_cache.h](../include/game/ai_combat_data_cache.h) | Two attackers of the same target are each smaller than the other. |
| [ai_value.cpp](../src/game/ai_value.cpp) | Advanced has the number of Basic. The game raises undead for 80 there, see k_necromancy_limits. |
| [ai_value.cpp](../src/game/ai_value.cpp) | The artifacts give percent and the skills levels, and both are divided by 10. So an artifact that makes a ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | A grandmaster of Tactics reads past the table, in this function and the next, and gets the 0.3 of ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | A leader counts only with a mastery above the best defense, not above the best leadership so far, and the ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | This is always 0. The skills that a skill needs are compared with the skill itself, and none needs itself. ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | In front of the first number of k_tactics_values stands not 0, but the 0.25 of k_value_of_luck. So the first ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | Only the defense is divided. |
| [ai_value.cpp](../src/game/ai_value.cpp) | The growth is looked up and not used, so of each dwelling only one creature counts. |
| [ai_value.cpp](../src/game/ai_value.cpp) | The morale is that of the mastery which the hero has already, so the first level of Leadership is worth ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | The wood and the ore are multiplied from the second mastery on, and crystal counts twice, the gems not at all. |
| [ai_value.cpp](../src/game/ai_value.cpp) | The table is read with the skill instead of the mastery. The numbers of both skills lie behind the table ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | The first mastery is 0, so the first level of Summoning is worth nothing. |
| [ai_value.cpp](../src/game/ai_value.cpp) | Here and below the value is asked for the basic mastery, which the hero has already. It is 0, less than the ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | A hero who wants none of the skills, or none at its price, divides 0 by 0. Then the value for the whole army ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | The losses of the stacks are not added up. |
| [ai_value.cpp](../src/game/ai_value.cpp) | A spell that does more damage than the enemy has hit points gets nothing for the enemy. |
| [ai_value.cpp](../src/game/ai_value.cpp) | A stack counts as healed by the whole amount, also where it has fewer hit points. The smaller of the two is ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | Where a spell has a creature of its own, its power is the number of creatures that come, not what they are ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | The boat is worth the more, the less water the map has. |
| [ai_value.cpp](../src/game/ai_value.cpp) | Here and below the whole product is the condition, so the value is always 0.5 or 1. |
| [ai_value.cpp](../src/game/ai_value.cpp) | The division by 200 leaves whole numbers only. Every shield and every armor below 200, up to the plate mail ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | The amount of a weapon is a percentage, and is taken for points of damage. |
| [ai_value.cpp](../src/game/ai_value.cpp) | The bonus is a percentage, and the division drops the fraction. The legs, torso, arms and head of Legion give ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | This counts what the player has, not what the artifact brings in. |
| [ai_value.cpp](../src/game/ai_value.cpp) | The share is not multiplied by what the army is worth, as it is for Pathfinding. So the Boots of Speed count ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | Nothing sets at_sea if the artifact helps at sea only, as the compass and the logbook do. It is false then ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | `+ 1` leads past the tables for a grandmaster of Life, Nature or Death. The first two get the 1.045 of ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | These are the values of Resurrection and not k_charm_values. |
| [ai_value.cpp](../src/game/ai_value.cpp) | The share of the spells that an artifact protects against is a division of whole numbers. No artifact ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | The best value is not added. |
| [ai_value.cpp](../src/game/ai_value.cpp) | What the hero wears on the head, neck, torso, shoulders and feet, in one hand or as a bow is not looked at. ... |
| [ai_value.cpp](../src/game/ai_value.cpp) | The exchange of an artifact for a better one does not work. The function that should take the old one off is ... |
| [area_effect_point.h](../include/game/area_effect_point.h) | Different range factors were meant to decide first, but the left point is compared with itself. So points ... |
| [beastmaster_hut.cpp](../src/game/beastmaster_hut.cpp) | The hut of the witch has no function of its own for this, as the School of War has beside the School of ... |
| [combat_ai.cpp](../src/game/combat_ai.cpp) | The random part is always 0. The test should find a weight that is not a number, but for such a comparison ... |
| [combat_ai.cpp](../src/game/combat_ai.cpp) | Nothing sets `remaining` to 0 before it adds up the hit points. It starts as the address of the target, a ... |
| [combat_ai_melee_action.cpp](../src/game/combat_ai_melee_action.cpp) | The angle from a cell to itself is 0, wherever the target stands. The weight of the attack is computed as if ... |
| [combat_ai_melee_action.cpp](../src/game/combat_ai_melee_action.cpp) | It asks for the creatures that hinder the target, but then it looks into the empty list. |
| [combat_ai_ranged_area_action.cpp](../src/game/combat_ai_ranged_area_action.cpp) | It counts one shot, also for a creature that shoots twice (the gargantuan), where project_ranged_damage ... |
| [combat_creature.cpp](../src/game/combat_creature.cpp) | This is the value of the other attack |
| [combat_creature.cpp](../src/game/combat_creature.cpp) | Fire Bolt has no value for the computer in the table of the spells. A caster who knows nothing better counts ... |
| [combat_creature.cpp](../src/game/combat_creature.cpp) | The losses can fall below 0. Then a small hit is worth less than none, down to a quarter of the hit points ... |
| [combat_creature.cpp](../src/game/combat_creature.cpp) | This list hides the one above, so the computer player does not count the other targets. |
| [combat_creature.cpp](../src/game/combat_creature.cpp) | The turns that are left stand in the duration, and the power of these two is always 0. So the computer player ... |
| [combat_creature.h](../include/game/combat_creature.h) | Get_edge_distance has divided by 16 already, so the distance is much too small and never reaches the 20 or 40 ... |
| [combat_spell_single_target.cpp](../src/game/combat_spell_single_target.cpp) | The spells that end are in the list `spells`, but the value of all active ones is taken. |
| [combat_spell_single_target.cpp](../src/game/combat_spell_single_target.cpp) | The creature is under the bless already, so that its average is the high damage itself and nothing is left of ... |
| [combat_spell_single_target.cpp](../src/game/combat_spell_single_target.cpp) | The damage of shots counts too, though the spell helps only in hand to hand combat. So the computer casts it ... |
| [combat_spell_single_target.cpp](../src/game/combat_spell_single_target.cpp) | The creature is under the curse already, so that its average is the low damage itself and nothing is left of ... |
| [combat_spell_single_target.cpp](../src/game/combat_spell_single_target.cpp) | The wrong way round, copied from Bless: for a curse the end is good on a friend. It shows only if a spell ... |
| [combat_spell_single_target.cpp](../src/game/combat_spell_single_target.cpp) | The enemy is meant, for First Strike is lost on one that negates it. So the computer player casts it for a ... |
| [combat_spell_single_target.cpp](../src/game/combat_spell_single_target.cpp) | The value asked for is what the loss of that much damage would cost. Mirth brings more damage, so ... |
| [combat_spell_single_target.cpp](../src/game/combat_spell_single_target.cpp) | This is the speed, not the movement. |
| [combat_spell_single_target.cpp](../src/game/combat_spell_single_target.cpp) | Only the blows count, though the spell gives a further shot too (get_attacks). For most shooters the value is ... |
| [combat_spell_single_target.cpp](../src/game/combat_spell_single_target.cpp) | The other value is not above that of the ward here, so that its half is always below it and the last line ... |
| [creature_bank.cpp](../src/game/creature_bank.cpp) | This is the reward of the start and not m_value, so the computer player does not see that a bank has grown. |
| [creature_bank.cpp](../src/game/creature_bank.cpp) | The guards get the owner of the army and not no owner. So the estimate takes them for the army of another ... |
| [creature_bank.cpp](../src/game/creature_bank.cpp) | The same wrong owner as in ai_value(). |
| [creature_stack.cpp](../src/game/creature_stack.cpp) | The mixture of alignments in the army counts only if the creature has a bonus to its morale already. So the ... |
| [hero.cpp](../src/game/hero.cpp) | Nothing works out the number for the spells, see m_ai_spell_offense. So a hero counts for the computer ... |
| [mass_spell.cpp](../src/game/mass_spell.cpp) | With more power than needed only the wounds count. So the hit points of a dead hero count nothing, and what ... |
| [mass_spell.cpp](../src/game/mass_spell.cpp) | The second one should be the defense against melee attacks. It is the function for the damage, for which 0.25 ... |
| [player.cpp](../src/game/player.cpp) | The bonus is at most 50 percent, so the division gives 0 and the computer does not count a noble. |
| [player.cpp](../src/game/player.cpp) | The least value comes first, so these are the three least worth buying. Creatures that are sold out have the ... |
| [school_of_magic.cpp](../src/game/school_of_magic.cpp) | Has_visited is not asked, neither here nor in sum_available_skill_values, so a hero of the computer can come ... |
| [town.cpp](../src/game/town.cpp) | The loop ends one hall behind the best one. So a town that can come to a city hall counts as a village, one ... |

## What the computer players buy and get

8 places.

| File | The comment begins |
| --- | --- |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | No army is made if there is just as much as the cost of one material, even if both are zero. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | This leaves out the town if there is just as much as the cost of one material, even if both are zero. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | Nothing is built if there is just as much as the cost of one material, even if both are zero. |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | Apply_charges pays before save_cost knows the cost. So what the computer buys at once in a town is free: for ... |
| [adventure_ai.cpp](../src/game/adventure_ai.cpp) | Nothing is bought if there is just as much as that of one material, even if both are zero. |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | The "!" stands inside the brackets: team 0 looks at team 1, and every other team looks at team 0. Each day a ... |
| [player.cpp](../src/game/player.cpp) | This leaves out what the heroes and peasants in towns, caravans and sanctuaries bring in, and the interest of ... |
| [war_institute.cpp](../src/game/war_institute.cpp) | No hero of a computer player learns here or at a library. ai_value_to_hero() is no number for all of them ... |

## A text and a number that disagree

33 places.

| File | The comment begins |
| --- | --- |
| [adv_fountain.cpp](../src/game/adv_fountain.cpp) | Here, below and in the dialog the two spells count as 20 percent more. They give 25, see ... |
| [adv_fountain.cpp](../src/game/adv_fountain.cpp) | 1 and 0 were meant as "shooter" and "not", but get_damage_low takes the level. So every hero counts with the ... |
| [adv_fountain.cpp](../src/game/adv_fountain.cpp) | The dialog shows 20 percent more damage or hit points and 2 points of speed. The spells give 25 percent and 3 ... |
| [attack.cpp](../src/game/attack.cpp) | The text of the evil eye names Magic Leech, which is not here. That of the ability says Chaos or Death, but ... |
| [battlefield.cpp](../src/game/battlefield.cpp) | The text of the ability says that all hit points come back. For the Troll with its 45 the 50 do that, for the ... |
| [combat_obstacle_placer.cpp](../src/game/combat_obstacle_placer.cpp) | The table spells some kinds otherwise than the list of keywords does, and a column or a row with an ... |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says that the four pieces can be joined to the Statue of Legion. Nothing in the game asks for ... |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says that all friendly targets are immune to Fear. The heroes are not, not even the one who wears ... |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says all Chaos spells that do direct damage. Fireball is missing. |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says 25 percent more movement at sea, and the skills of a hero with Seamanship 20 percent higher. ... |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says 5 percent, and 20 for a hero without the skill. Here and with the Necklace of Charm (15) and ... |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The 50 percent more damage against the creatures of Death never come. No combat asks for this effect, only ... |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says 30 percent. |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says 30 points of damage and 3 more for each level of the hero. |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | A hero without Charm gets 5 percent instead of 15, see the Ankh of Life. |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says Nature, against Order and Death. The game never places it by itself. |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | A hero without Diplomacy gets 10 percent instead of 30, see the Ankh of Life. |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says 8 spell points at the beginning of a combat. They are 6: Fireball costs 5, rounded up to what ... |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says 2 spell points at the beginning of a combat. They are 4. |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says 2. |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The text says 20 experience points more each day. One level gives 10. |
| [hero.cpp](../src/game/hero.cpp) | The text of Grandmaster Melee says 4. Only the Megadragon has a defense that shows it. |
| [luck_object.cpp](../src/game/luck_object.cpp) | The texts of the Buoy and of the Idol of Fortune promise luck and morale. The Buoy gives morale alone, and ... |
| [mana_source.cpp](../src/game/mana_source.cpp) | The help says that the spell points rise to this share of the maximum. They rise by it: a hero with half of ... |
| [mine.cpp](../src/game/mine.cpp) | The text for a Sulfur Vein that is too dear says 20 wood. It costs 10, as the other texts say. |
| [quicksand.cpp](../src/game/quicksand.cpp) | The text says that the size goes by the level of the caster. It is 20 cells at every level; only more Nature ... |
| [sanctuary.cpp](../src/game/sanctuary.cpp) | The text of the sea sanctuary does not say that it costs 200 gold a day. Only the one on land tells it. |
| [script_victory.cpp](../src/game/script_victory.cpp) | The campaign editor says "Disable Standard Victory Condition for %player", but there is one switch for the ... |
| [script_victory.cpp](../src/game/script_victory.cpp) | This, too, is for all players, whoever the script names. |
| [skeleton_transformer_window.cpp](../src/game/skeleton_transformer_window.cpp) | The text of the window says that creatures of level 4 become ghosts, too. They become vampires, and the black ... |
| [skill_properties.cpp](../src/game/skill_properties.cpp) | Nine skill texts say that Master is enough for a Grandmaster of the school, and four that Advanced of the ... |
| [spell_displacement.cpp](../src/game/spell_displacement.cpp) | The text says 2 yards, that is 6 cells. This goes up to 8. |
| [town.cpp](../src/game/town.cpp) | The grail building of Might promises more growth for the player's other Strongholds. It gives it to the ... |

## Needs a text, a name, a picture or a field that the game does not have

17 places.

| File | The comment begins |
| --- | --- |
| [adv_artifact.cpp](../src/game/adv_artifact.cpp) | The Nomad Blackbow, the Horned Bow and the relics of The Gathering Storm are missing, though there are models ... |
| [adv_trading_post.cpp](../src/game/adv_trading_post.cpp) | Where the marketplace explains how to trade, this window has its own name once more, because the text ... |
| [adv_tree_of_knowledge.cpp](../src/game/adv_tree_of_knowledge.cpp) | The table has no text "help.rejected" (it has "help_visited" and "help.empty"), so the help of a hero who ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | The text is for the team that had all towns ("Your opponent has taken steps to undermine your victory"). Here ... |
| [adventure_map_window.cpp](../src/game/adventure_map_window.cpp) | The end of a drag counts as a click, too. The army gets a way to that cell, or a spell that waits for its ... |
| [adventure_map_window.cpp](../src/game/adventure_map_window.cpp) | It does not ask whether the button was pressed here. The release after a double click in the overview of the ... |
| [combat_window.cpp](../src/game/combat_window.cpp) | Two of the buttons have no help. The table has no row "cancel_spell" for this window, and its row for the ... |
| [dialog_booty.cpp](../src/game/dialog_booty.cpp) | Neither button has a help text. The table calls them "left" and "right", and the name for the right button is ... |
| [dialog_caravan_view.cpp](../src/game/dialog_caravan_view.cpp) | The title gets the help of the button. |
| [dialog_kingdom_trade.cpp](../src/game/dialog_kingdom_trade.cpp) | The table has no help for "give" and "maximum" (it has "trade"). |
| [dialog_network_join.cpp](../src/game/dialog_network_join.cpp) | The game has no text of this name, so the player reads the name. |
| [dialog_network_setup_player_panel.cpp](../src/game/dialog_network_setup_player_panel.cpp) | The frame of the team after the last one has no name. |
| [hire_hero_dialog.cpp](../src/game/hire_hero_dialog.cpp) | The table has only a row "ok", so the button has no help |
| [main_menu.cpp](../src/game/main_menu.cpp) | The game has no text of this name, so the player reads the name. |
| [main_menu.cpp](../src/game/main_menu.cpp) | The game has no text of this name, so the player reads the name. |
| [main_menu.cpp](../src/game/main_menu.cpp) | The game has no text of this name, so the player reads the name. |
| [town.cpp](../src/game/town.cpp) | In a hot seat game the one who takes the town reads the message for the loser, too. |

## Not saved, or saved too narrow

16 places.

| File | The comment begins |
| --- | --- |
| [abstract_combat_creature.cpp](../src/game/abstract_combat_creature.cpp) | The immunities of the creature itself are written twice, also where `read` expects those of the artifacts of ... |
| [adv_dwelling.cpp](../src/game/adv_dwelling.cpp) | Who has visited the dwelling is not saved, as it is for the blacksmith, the mine and the creature bank. So ... |
| [adv_windmill.cpp](../src/game/adv_windmill.cpp) | This runs after loading, too, and draws the production anew that read() has just read. |
| [adventure_events_mover.cpp](../src/game/adventure_events_mover.cpp) | The casts make copies, so an event of an old file knows neither of the two places. |
| [adventure_events_teleport.cpp](../src/game/adventure_events_teleport.cpp) | The cast makes a copy, so an event of an old file does not know where the army came from. |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | M_is_cheater is not saved. After loading, the player has the full points and a name again. |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | Where an object has another type now than in the saved game, a new object of that type is placed, but the one ... |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | The numbers of the scripts lose their upper 16 bits: 100,000 is -31,072 after the game is loaded. |
| [army.cpp](../src/game/army.cpp) | That the army sleeps is not saved, so it is awake after a game is loaded. |
| [battlefield.cpp](../src/game/battlefield.cpp) | M_used_town_gate and m_removed_creatures are not saved. If a combat is saved while the summoned creatures of ... |
| [battlefield.cpp](../src/game/battlefield.cpp) | Nobody calls mark_gate here. If somebody stands in the open gate of a castle, its cells have lost their ... |
| [player.cpp](../src/game/player.cpp) | The points for battles, the number of battles won and that of quests completed are not saved. So the score at ... |
| [script_adjust_hero_attribute.cpp](../src/game/script_adjust_hero_attribute.cpp) | A saved game has the adjustment a second time, as one byte, and that one counts. So what is more than 127 or ... |
| [script_adjust_population.cpp](../src/game/script_adjust_population.cpp) | A decrease loses its sign in a saved game. After loading, -5 is 65531. |
| [script_simple_adjustment.h](../include/game/script_simple_adjustment.h) | The types of the numbers have no sign, so a decrease of luck or morale loses it in a saved game. After ... |
| [weekly_generator.cpp](../src/game/weekly_generator.cpp) | What the place gives next is not saved. A loaded game draws it again. |

## A broken file or a failed write that nobody notices

12 places.

| File | The comment begins |
| --- | --- |
| [abstract_town.cpp](../src/game/abstract_town.cpp) | Whether a timed event could be read is noted but not looked at, so a broken one is taken over as it is; the ... |
| [animation.cpp](../src/game/animation.cpp) | The delay of such a file is lost, it becomes 0. |
| [artifact_effect.cpp](../src/game/artifact_effect.cpp) | A file that ends inside of the bonus is not noticed, here and in t_income. The two functions that write do ... |
| [hero.cpp](../src/game/hero.cpp) | Whether a timed event could be read is noted but not looked at, so a broken one is taken over as it is; the ... |
| [high_scores.cpp](../src/game/high_scores.cpp) | The file is emptied first, and the failure on a full disk happens in the destructor of the packed stream ... |
| [memory_buffer.cpp](../src/game/memory_buffer.cpp) | A put buffer that is not compacted is written as a whole, in front of the blocks that were filled before it. |
| [resource_dir.cpp](../src/game/resource_dir.cpp) | A file that is no archive gets the size of the one before it. |
| [script_delete_adv_objects.cpp](../src/game/script_delete_adv_objects.cpp) | A failure to write the name is not reported. |
| [script_set_player_message.cpp](../src/game/script_set_player_message.cpp) | Nobody learns that the text could not be written. |
| [script_set_variable.h](../include/game/script_set_variable.h) | A failure to write the expression is not reported. |
| [shared_file.cpp](../src/game/shared_file.cpp) | From the current position the offset is ignored, and any other direction than the three leaves the position ... |
| [transition_mask.cpp](../src/game/transition_mask.cpp) | Nothing checks that the file still has the pixels. |

## Quick combat

14 places.

| File | The comment begins |
| --- | --- |
| [adv_fountain.cpp](../src/game/adv_fountain.cpp) | The spell is meant to last until the next combat, but only a combat that is played ends it ... |
| [run_combat.cpp](../src/game/run_combat.cpp) | Only a combat that is played asks for the defending player with request_player(). After a quick combat of a ... |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | T_combat_creature::transfer_spells takes over the spells that work on the stack and ends them there; here ... |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | The range of the Catapult has a penalty here. It has k_ability_no_ranged_penalties, and only ... |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | The loop over the spells does nothing. The base class has copied the effects with everything else, so each ... |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | An artifact that gives a further attack does nothing here, and in do_ranged_attack neither (the Sword of ... |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | The defense factor of walls, the skill Defense and spells is taken from the creature that strikes, and that ... |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | For Poison and Retribution the value means turns, and here they strike three enemies. Nobody casts Fire Aura ... |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | A damage spell that hits all creatures costs its spell points and does nothing. It goes the way of the ... |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | Rebirth is cast like Resurrection, on any friend who has lost somebody. In a combat that is played ... |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | Only creatures that the spell can affect are counted. If it works on one side alone, both products below are ... |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | All that is no blessing counts as harm, the healing of all friends too. |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | Mass Curse and Defender have neither the mark "Offense" nor "Defense" in the table of the spells, so they are ... |
| [simulated_combat.cpp](../src/game/simulated_combat.cpp) | Of two equally fast creatures it takes the one of the side that moved last. In a combat that is played it is ... |

## Network play

21 places.

| File | The comment begins |
| --- | --- |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | Nobody asks here whether the game is one in the network. The others get this map at the end of the turn, also ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | Net_map_delta asks whether the player whose turn it is belongs to the computer, this does not. The human who ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | The number that is found here should name the list below, but nobody uses it. If a player retires and the ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | That a player has left comes before what the same player sent earlier. Who ends the turn and leaves while the ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | In the turn of another player the game stands still after this. end_turn_click does nothing for a computer ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | Get_local_player_number gives the first player of this computer, and that can be one of the computer's or one ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | If the message cannot be sent, the window stays open and the cursor hidden. The same in net_send_full_update ... |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | A changed map goes twice. |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | The windows of the options and for saving are neither listeners nor plain dialogs. They stay open, and the ... |
| [combat_ai.cpp](../src/game/combat_ai.cpp) | Once the other player has left the game, is_local() is true for that side too. The one who stayed is asked ... |
| [combat_window.cpp](../src/game/combat_window.cpp) | In a network game the others get the loaded map in place of theirs. Nobody asks them, or whether it is a game ... |
| [combat_window.cpp](../src/game/combat_window.cpp) | K_message_skip_creature_id is not among the messages, so process_action_messages never sees one. If a ... |
| [combat_window.cpp](../src/game/combat_window.cpp) | The other player may leave the game while the question stands here. For the defender the window is closed ... |
| [dialog_network_setup.cpp](../src/game/dialog_network_setup.cpp) | Nobody asks whether the player has been eliminated in the saved game. Who takes that line can only watch. |
| [main_menu.cpp](../src/game/main_menu.cpp) | Only here the connection stays open. The other players wait at a message without a button until the host ... |
| [main_menu.cpp](../src/game/main_menu.cpp) | This runs inside the handling of a message, and until it returns no other one is handled. If the game begins ... |
| [network_address.cpp](../src/game/network_address.cpp) | M_is_owner stays as it was. So the reference that is added to a found host's address is never given back, and ... |
| [network_combat.cpp](../src/game/network_combat.cpp) | If the saved combat cannot be read below, this stays set until the next combat on this computer. Until then ... |
| [network_message.cpp](../src/game/network_message.cpp) | The number of the sender is not set. t_adventure_frame puts "disconnected" into the list of whatever sender ... |
| [network_peer.cpp](../src/game/network_peer.cpp) | Each answer adds two references to the address of its sender, one in t_network_address::set and one here, and ... |
| [network_peer.cpp](../src/game/network_peer.cpp) | The name is that of the moment of joining. Nobody handles DPN_MSGID_PEER_INFO, so who takes another name in ... |

## The governor of a town

4 places.

| File | The comment begins |
| --- | --- |
| [abstract_town.cpp](../src/game/abstract_town.cpp) | A hero whom the map puts into a random town already governs that town, and one who governs a town and is the ... |
| [dialog_booty.cpp](../src/game/dialog_booty.cpp) | A hero who governs a town by Nobility is no longer its governor after this. The number of the town is read ... |
| [dialog_choose_lord.cpp](../src/game/dialog_choose_lord.cpp) | The hero gets the town before it is known who governs it. If another there has more Nobility, the hero is ... |
| [dialog_full_army.cpp](../src/game/dialog_full_army.cpp) | A hero who governs a town by Nobility loses it here, as in receive_booty(). |

## A rule where one can argue what was meant

32 places.

| File | The comment begins |
| --- | --- |
| [adv_abandoned_mine.cpp](../src/game/adv_abandoned_mine.cpp) | An abandoned mine has no owner, so no day of a player is its day, and the timed events for "no player" that a ... |
| [adv_dwelling.cpp](../src/game/adv_dwelling.cpp) | A dwelling that belongs to a player from the start has no guards, but a random one keeps them. They let the ... |
| [adv_obelisk.cpp](../src/game/adv_obelisk.cpp) | This is half the radius. So the treasure never lies as far from a marker as the map maker allowed, and the ... |
| [adv_obelisk.cpp](../src/game/adv_obelisk.cpp) | It divides by the obelisks that the player has seen, and not by those that are still missing. So each one is ... |
| [adv_tavern.cpp](../src/game/adv_tavern.cpp) | The week counts from the day on which the last hero came, not from the day on which a player hired that hero. ... |
| [adv_temple.cpp](../src/game/adv_temple.cpp) | Undead and mechanical creatures of a fitting alignment get nothing and are not refused either, so an army of ... |
| [army_mover.cpp](../src/game/army_mover.cpp) | The squares two rows below and two columns to the right of the army are left out. |
| [carryover_data.cpp](../src/game/carryover_data.cpp) | The heroes of a second campaign are put behind those of the first, and the two heaps together are no heap. ... |
| [carryover_data.cpp](../src/game/carryover_data.cpp) | Where the player chooses the color, distribute_human_heroes has moved the heroes to those of their color ... |
| [carryover_data.cpp](../src/game/carryover_data.cpp) | They go to the end of the heap of their color and are not sorted into it, as in append. |
| [castle_gate.cpp](../src/game/castle_gate.cpp) | Apply_damage takes at most 50 off the gate, but nobody has told add_damage. So a blow of 100 or more against ... |
| [cheat_commands.h](../include/game/cheat_commands.h) | The cheats for the elven chainmail and the sword of the gods are not in the menu, and their numbers are those ... |
| [combat_creature.cpp](../src/game/combat_creature.cpp) | Sorrow is asked first, while get_luck asks for Fortune first. A Crusader, or a hero with the Harmonic ... |
| [combat_creature.cpp](../src/game/combat_creature.cpp) | Despair ends Mirth, but Mirth does not end Despair, it only covers it. Until Mirth is gone nobody sees it ... |
| [combat_obstacle_placer.cpp](../src/game/combat_obstacle_placer.cpp) | The roll begins at 0, and an obstacle is taken at 0 too. So the first of the list comes one time in `total` ... |
| [combat_terrain_map.cpp](../src/game/combat_terrain_map.cpp) | The second case is never reached, so that advanced pathfinding is worth no more than basic. |
| [creature_bank.cpp](../src/game/creature_bank.cpp) | The comparison with the maximum is the wrong way round. No kind has more than its maximum, so nothing is ... |
| [creature_bank.cpp](../src/game/creature_bank.cpp) | A lair and a pyramid have no materials at the start, only artifacts. What the artifacts leave of the value of ... |
| [dialog_caravan_creation.cpp](../src/game/dialog_caravan_creation.cpp) | The path finder looks at all armies on the map, also at those that the player cannot see. So the window says ... |
| [hero.cpp](../src/game/hero.cpp) | A primary skill is drawn, but then its number is not used, and the skill comes from all of them. |
| [hero.cpp](../src/game/hero.cpp) | The type stands where the mastery is meant, so toughness never counts as a new skill here. |
| [mana_source.cpp](../src/game/mana_source.cpp) | A dead hero counts here, though it gets nothing. |
| [ownable_garrisonable_adv_object.cpp](../src/game/ownable_garrisonable_adv_object.cpp) | The day also has to be that of the owner. So the timed events for "no player" of a place that belongs to ... |
| [quest_site.cpp](../src/game/quest_site.cpp) | A gate never becomes completed. Whoever fulfils its condition passes without a visit, so on_complete is not ... |
| [score_computer.cpp](../src/game/score_computer.cpp) | The rank stays, so a cheater has no points and the creature of the score without them. |
| [script_simple_action.cpp](../src/game/script_simple_action.cpp) | The flag is one for the whole game. If the script goes on with an action that runs other events (a combat, a ... |
| [skill_choice_dialog.cpp](../src/game/skill_choice_dialog.cpp) | The window works with a copy of the hero, and only the choice goes back. That Combat was among the skills is ... |
| [steal_enchantment.cpp](../src/game/steal_enchantment.cpp) | Check_steal_enchantment asks for a blessing that can be removed, but here any one is chosen. If an artifact ... |
| [summon_obstacle.cpp](../src/game/summon_obstacle.cpp) | The roll begins at 0, and an obstacle is taken at 0 too. So the first one of the list comes one time in ... |
| [town.cpp](../src/game/town.cpp) | The owner must be the player whose day begins, so the events for "no player" of a town that nobody owns never ... |
| [town.cpp](../src/game/town.cpp) | The player whose turn it is gets the ship, which can be an ally of the owner. |
| [town_window.cpp](../src/game/town_window.cpp) | The player whose turn it is pays and gets the ship, which can be an ally of the owner. |

## A fix that could not be made sure of by reading

18 places.

| File | The comment begins |
| --- | --- |
| [adv_temple.cpp](../src/game/adv_temple.cpp) | For an army of the computer it is never deleted |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | An object on a bridge does not block the ground when it is stamped, but the count of the ground is taken back ... |
| [battlefield.cpp](../src/game/battlefield.cpp) | `end` counts sixteenths of a cell here, but get_tower takes a cell. So it finds no tower: a creature that ... |
| [combat_path_finder_base.cpp](../src/game/combat_path_finder_base.cpp) | Is_blocked is not set in the three blockages, so that every obstacle gets what the stack holds. If that is ... |
| [configuration.cpp](../src/game/configuration.cpp) | The size counts the zero at the end of the text, so the string gets it as a last character of its own. |
| [configuration.cpp](../src/game/configuration.cpp) | Nobody asks whether that worked. If it did not, m_key has no value, and the functions above go on with it. |
| [creature_array.cpp](../src/game/creature_array.cpp) | The formations are not exchanged. |
| [default_artifacts.cpp](../src/game/default_artifacts.cpp) | The number of the artifacts and that of the spells pass the test too. |
| [object_registration.cpp](../src/game/object_registration.cpp) | The operands of the difference stand the wrong way round. That is right for the next free minor subtype ... |
| [quicksand.cpp](../src/game/quicksand.cpp) | This gives the same cell in each step, the sum is not used. |
| [resurrection_spell.cpp](../src/game/resurrection_spell.cpp) | The result is not returned. |
| [resurrection_spell.cpp](../src/game/resurrection_spell.cpp) | The number is set only when the spell is cast. The line of help for the second creature asks for it before ... |
| [sequence_loader.cpp](../src/game/sequence_loader.cpp) | Nobody stops the thread before. Only the destructor of t_thread does, when the queue, the locks and the ... |
| [thread.cpp](../src/game/thread.cpp) | Returns whether the exit code could be read, not the code. |
| [town.cpp](../src/game/town.cpp) | The row has been counted up once more when a trigger was found. |
| [town.cpp](../src/game/town.cpp) | The army is lost, and with it the memory, when there is no place for it. |
| [windows_game.cpp](../src/game/windows_game.cpp) | The codes from 32 to 127 are taken for those of characters before the table is asked. So on the number pad ... |
| [windows_game.cpp](../src/game/windows_game.cpp) | The new size and colors of the desktop are noted only after set_resolution has looked at the old ones, so a ... |

## Drawing, sound and film

26 places.

| File | The comment begins |
| --- | --- |
| [adventure_frame.cpp](../src/game/adventure_frame.cpp) | The music from before the turn comes back in any case, also when do_end_turn() has begun that of the next ... |
| [angle.cpp](../src/game/angle.cpp) | The height has to be doubled for that and not halved. From (0, 0) to (100, 50) the screen shows a row of ... |
| [battlefield.cpp](../src/game/battlefield.cpp) | The direction that the creature turns to is lost here. |
| [battlefield.cpp](../src/game/battlefield.cpp) | The height is halved here as in get_map_angle, where it has to be doubled, so the angle of the mouse round ... |
| [battlefield_window.cpp](../src/game/battlefield_window.cpp) | Only the first part of an object is drawn into the picture of the ground, and remove_object takes all parts ... |
| [bink_wrapper.cpp](../src/game/bink_wrapper.cpp) | A film that is played once ends two pictures early. Bink counts from 1, and FrameNum is the picture that ... |
| [castle_window.cpp](../src/game/castle_window.cpp) | The color was meant for the text window, the text has no place for it. |
| [cloud_animation.cpp](../src/game/cloud_animation.cpp) | This asks for the walk, which every cloud has, and not for the postwalk that it loads. |
| [combat_actor.cpp](../src/game/combat_actor.cpp) | This is the rectangle of the actor itself, not that of the shadow. |
| [combat_area_shader_map.cpp](../src/game/combat_area_shader_map.cpp) | The rectangle gets the opposite corner in place of its size and grows with the distance of the cell from the ... |
| [combat_sounds.cpp](../src/game/combat_sounds.cpp) | The actions without a case here give no action of combat. What the game then plays depends on the compiler ... |
| [compound_object_model.cpp](../src/game/compound_object_model.cpp) | A side goes two pixels to the left or right with each line, whatever the scale is, but here it is less than ... |
| [draw_adventure_tile.cpp](../src/game/draw_adventure_tile.cpp) | The rows count from the top of what is drawn, not from the position of the tile as in the right half. The ... |
| [hue_pixel.cpp](../src/game/hue_pixel.cpp) | The two ways are the same. So the color never changes over the end of the circle, also where that is the ... |
| [hue_pixel.cpp](../src/game/hue_pixel.cpp) | A gray gets the bits of its color of 16 bits as if they were the 24. |
| [image_sequence.cpp](../src/game/image_sequence.cpp) | The rectangles hold the scaled frames only, without the base frame and the base shadow. |
| [overlay_adv_object_image.cpp](../src/game/overlay_adv_object_image.cpp) | The opacity is lost, the object is always drawn as if it were 15. |
| [popup_window.cpp](../src/game/popup_window.cpp) | The window gets the event with the point as it lies in this window. |
| [scroll_menu.cpp](../src/game/scroll_menu.cpp) | An item gets the event with the point in the menu. The point in the item is computed for nothing. |
| [sorted_clip_list.cpp](../src/game/sorted_clip_list.cpp) | The right and the bottom edge of a rectangle lie outside, so the areas do not touch, and a rectangle that ... |
| [sorted_clip_list.cpp](../src/game/sorted_clip_list.cpp) | Rectangles that lie outside only in part are clipped if the tree is used, and stay as they are if not. |
| [sound.cpp](../src/game/sound.cpp) | The silence is always 0. In samples of 8 bits that is the lowest value, and the middle is 128. So the end ... |
| [spell_displacement.cpp](../src/game/spell_displacement.cpp) | M_cursor_direction is never set, so each move of the mouse makes a new cursor. |
| [text_edit_window.cpp](../src/game/text_edit_window.cpp) | The color is not converted to one of 16 bits. The player sees it only where the text is not black, in the ... |
| [town_window.cpp](../src/game/town_window.cpp) | The window gets the size of the animation alone, not that of both. |
| [underlay_adv_object_image.cpp](../src/game/underlay_adv_object_image.cpp) | The opacity is lost, the ground is always drawn as if it were 15. |

## Nothing comes of it

29 places.

| File | The comment begins |
| --- | --- |
| [adv_obelisk.cpp](../src/game/adv_obelisk.cpp) | The direction is not used, so every cell that fits is entered eight times. |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | The wrong way round. A new map has this victory while no team owns all towns. No released game that we have ... |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | It gives the next object, not the one before. Nobody calls it, so no player sees it. |
| [adventure_map.cpp](../src/game/adventure_map.cpp) | These are the armies of this map, not those of the copy. Nothing comes of it: an army of the copy that an ... |
| [adventure_path_finder.cpp](../src/game/adventure_path_finder.cpp) | The answer is meant to be kept, but m_boat_checked never becomes true, so it is worked out every time. |
| [adventure_sounds.cpp](../src/game/adventure_sounds.cpp) | The name of the sound of a magi has a space at the end. Nothing asks for it. |
| [battlefield.cpp](../src/game/battlefield.cpp) | The line begins at 99 percent, so that a way that costs 501 to 524 takes damage ... |
| [bitmap_layer.cpp](../src/game/bitmap_layer.cpp) | An opaque layer that is cut to an uneven shape becomes one with a transparent color, so its pixels of color 0 ... |
| [building_traits.cpp](../src/game/building_traits.cpp) | The second loop counts towns instead of buildings. Nothing has a name yet, so it does no harm. |
| [button.cpp](../src/game/button.cpp) | Calls key_down where key_press is meant. The children of a button are images and texts, and none of them ... |
| [combat_actor_model_definition.cpp](../src/game/combat_actor_model_definition.cpp) | For older files a missile starts at half of the footprint in cells, where 16ths of a cell are counted, so ... |
| [combat_area_shader.cpp](../src/game/combat_area_shader.cpp) | The last row and the last column of pixels of the window never get a color. The right and the bottom edge of ... |
| [combat_non_blocking_message_displayer.cpp](../src/game/combat_non_blocking_message_displayer.cpp) | A message of higher priority than the shown one is refused, not one of lower priority. The two messages that ... |
| [creature_array_window.cpp](../src/game/creature_array_window.cpp) | 7 is no slot, but it gets through. Nobody asks for it. |
| [creature_array_window.cpp](../src/game/creature_array_window.cpp) | The last argument should be the charge. It does no harm: add looks at it only when the cost is 0, and then it ... |
| [dialog_file.cpp](../src/game/dialog_file.cpp) | This takes the lowest 8 bits of the number as a letter. The text is replaced below in any case. |
| [fire_ring.cpp](../src/game/fire_ring.cpp) | This is a position in parts of a cell. Nothing uses it, because there is a creature. |
| [help_balloon.cpp](../src/game/help_balloon.cpp) | The second test compares the y with the right edge, and not the x. A balloon that is wider than the paint ... |
| [hero.cpp](../src/game/hero.cpp) | It answers with the possessive form, and k_accusative_her is never used. In English both are "her". |
| [memory_buffer.cpp](../src/game/memory_buffer.cpp) | Asks for the writing mode. The callers pass both. |
| [player.cpp](../src/game/player.cpp) | The level counts from 1 here, and from 0 where the value is asked for. That of level 4 goes behind the array ... |
| [progress_bar.cpp](../src/game/progress_bar.cpp) | The point is not used. The bar stands where the image has it. |
| [rect_list_cache.h](../include/game/rect_list_cache.h) | While no rectangle is free the new one goes to the end of the list and not to its front. |
| [script_context.h](../include/game/script_context.h) | The location is not copied, so an expression for a hero has the cell 0, 0, 0. No expression asks for it. |
| [skill_set.cpp](../src/game/skill_set.cpp) | This is not static, so the sets are made again with each call. |
| [summon_obstacle.cpp](../src/game/summon_obstacle.cpp) | `cell` is the middle of the rock, but can_place takes it for the corner at the back. So this looks one cell ... |
| [summon_obstacle.cpp](../src/game/summon_obstacle.cpp) | The wider square is cut at the end of the rows and of the map, but not where they begin. There it counts ... |
| [threat_footprint.cpp](../src/game/threat_footprint.cpp) | With an arc of 360 degrees the directions of the threatened cells never get a value. It does no harm, because ... |
| [weekly_generator.cpp](../src/game/weekly_generator.cpp) | Get_production() and get_material() do not belong together in a week that brings gold instead: the amount is ... |

## Left alone on purpose

4 places.

| File | The comment begins |
| --- | --- |
| [sound_cache.cpp](../src/game/sound_cache.cpp) | The limit for the stream is the size of the expanded samples, not that of the compressed data, which nothing ... |
| [summon_obstacle.cpp](../src/game/summon_obstacle.cpp) | `cell` is the middle of the cloud, but off_map takes it for the corner at the back, and impact asks for more ... |
| [summon_obstacle.cpp](../src/game/summon_obstacle.cpp) | If the cloud has no room, nobody calls update_state. If the throw has lasted longer than the rest of the ... |
| [windows_game.cpp](../src/game/windows_game.cpp) | The break is missing, so each released key also counts as a double click of the left button. The place that ... |
