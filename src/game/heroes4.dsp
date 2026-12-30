# Microsoft Developer Studio Project File - Name="heroes4" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# Written by `homm4 projects --write` from the tables of the build; no original file survives.
# docs/reference/vc6-projects.md says what is evidence here.

# TARGTYPE "Win32 (x86) Application" 0x0101

CFG=heroes4 - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "heroes4.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "heroes4.mak" CFG="heroes4 - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "heroes4 - Win32 Release" (based on "Win32 (x86) Application")
!MESSAGE "heroes4 - Win32 Debug" (based on "Win32 (x86) Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe
LINK32=link.exe

!IF  "$(CFG)" == "heroes4 - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /GR /GX /O2 /Ob2 /I "..\..\include\game" /I "..\..\include" /I "..\..\vendor\zlib-1.1.3" /I "..\..\vendor\bink-1.0j\include" /I "..\..\vendor\miles-6.1c\include" /D "NDEBUG" /Yu"precompiled.h" /c
# ADD CPP /nologo /MT /GR /GX /O2 /Ob2 /I "..\..\include\game" /I "..\..\include" /I "..\..\vendor\zlib-1.1.3" /I "..\..\vendor\bink-1.0j\include" /I "..\..\vendor\miles-6.1c\include" /D "NDEBUG" /Yu"precompiled.h" /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
# ADD BASE LINK32 wsock32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib zlib.lib ddraw.lib winmm.lib dsound.lib dxguid.lib binkw32.lib mss32.lib version.lib haw32m.lib /nologo /subsystem:windows /machine:I386 /opt:ref /libpath:"..\..\build\link"
# ADD LINK32 wsock32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib zlib.lib ddraw.lib winmm.lib dsound.lib dxguid.lib binkw32.lib mss32.lib version.lib haw32m.lib /nologo /subsystem:windows /machine:I386 /opt:ref /libpath:"..\..\build\link"

!ELSEIF  "$(CFG)" == "heroes4 - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /GR /GX /Od /I "..\..\include\game" /I "..\..\include" /I "..\..\vendor\zlib-1.1.3" /I "..\..\vendor\bink-1.0j\include" /I "..\..\vendor\miles-6.1c\include" /D "_DEBUG" /GZ /c
# ADD CPP /nologo /MTd /GR /GX /Od /I "..\..\include\game" /I "..\..\include" /I "..\..\vendor\zlib-1.1.3" /I "..\..\vendor\bink-1.0j\include" /I "..\..\vendor\miles-6.1c\include" /D "_DEBUG" /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
# ADD BASE LINK32 zlib.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib ddraw.lib winmm.lib dsound.lib dxguid.lib binkw32.lib mss32.lib version.lib wsock32.lib haw32m.lib /nologo /subsystem:windows /incremental:no /map /debug /machine:I386 /mapinfo:fixups /out:"Debug/heroes4_debug.exe" /libpath:"..\..\build\link"
# ADD LINK32 zlib.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib ddraw.lib winmm.lib dsound.lib dxguid.lib binkw32.lib mss32.lib version.lib wsock32.lib haw32m.lib /nologo /subsystem:windows /incremental:no /map /debug /machine:I386 /mapinfo:fixups /out:"Debug/heroes4_debug.exe" /libpath:"..\..\build\link"

!ENDIF 

# Begin Target

# Name "heroes4 - Win32 Release"
# Name "heroes4 - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\abbreviate_number.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_adv_actor.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_adv_object.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_adventure_map.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_bitmap.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_combat_ai_spell_action.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_combat_creature.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_combat_object.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_file.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_grail_data_source.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_resource_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_script_action.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_script_expression.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_stationary_adv_object.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_tile.cpp
# End Source File
# Begin Source File

SOURCE=.\abstract_town.cpp
# End Source File
# Begin Source File

SOURCE=.\academy.cpp
# End Source File
# Begin Source File

SOURCE=.\actor.cpp
# End Source File
# Begin Source File

SOURCE=.\actor_sequence.cpp
# End Source File
# Begin Source File

SOURCE=.\actor_sequence_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\adjusted_animation_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\adjusted_bitmap_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_abandoned_mine.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_actor_action.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_actor_model.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_actor_model_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_actor_model_definition.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_altar.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_arena.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_artifact.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_artifact_pile.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_blacksmith.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_border_gate.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_border_guard.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_chain_link.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_coliseum.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_dwelling.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_ferry.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_fountain.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_garrison.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_keymaster_tent.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_mages_chest.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_magi_eye.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_magic_gem.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_mana_vortex.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_medicine_wagon.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_mercenary_camp.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_move_booster.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_obelisk.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_object_deletion_marker.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_object_flag.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_object_icon_type.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_object_list_image.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_object_map_info.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_object_model.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_object_model_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_object_strings.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_object_type.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_ocean_bottle.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_prison.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_sacred_fountain.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_sea_chest.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_shipyard.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_shrine.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_sign.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_sphinx.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_subterranean_gate.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_tavern.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_teleporter_entrance.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_teleporter_exit.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_temple.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_trading_post.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_training_grounds.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_treasure_chest.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_tree_of_knowledge.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_whirlpool.cpp
# End Source File
# Begin Source File

SOURCE=.\adv_windmill.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_ai.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_enemy_marker.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_event_playback_base.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_base.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_create_caravan.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_destroy_caravan.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_look_trigger.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_mover.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_place.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_playback.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_remove.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_set_action.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_set_owner.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_spells_effect.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_teleport.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_update.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_update_caravan.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_events_visiblity.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_frame.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_frame_listener.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_map.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_map_window.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_map_window_base.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_object.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_object_global_id.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_object_memory_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_path_finder.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_sounds.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_spell.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_spell_effect.cpp
# End Source File
# Begin Source File

SOURCE=.\adventure_treasure_map.cpp
# End Source File
# Begin Source File

SOURCE=.\ai_combat_data_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\ai_town_data_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\ai_value.cpp
# End Source File
# Begin Source File

SOURCE=.\alignment_relationship.cpp
# End Source File
# Begin Source File

SOURCE=.\angle.cpp
# End Source File
# Begin Source File

SOURCE=.\animated_window.cpp
# End Source File
# Begin Source File

SOURCE=.\animation.cpp
# End Source File
# Begin Source File

SOURCE=.\army.cpp
# End Source File
# Begin Source File

SOURCE=.\army_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\army_dialog_base.cpp
# End Source File
# Begin Source File

SOURCE=.\army_dialog_garrison.cpp
# End Source File
# Begin Source File

SOURCE=.\army_info_window.cpp
# End Source File
# Begin Source File

SOURCE=.\army_list.cpp
# End Source File
# Begin Source File

SOURCE=.\army_list_window.cpp
# End Source File
# Begin Source File

SOURCE=.\army_mover.cpp
# End Source File
# Begin Source File

SOURCE=.\artifact.cpp
# End Source File
# Begin Source File

SOURCE=.\artifact_ai_importance_map.cpp
# End Source File
# Begin Source File

SOURCE=.\artifact_cost.cpp
# End Source File
# Begin Source File

SOURCE=.\artifact_effect.cpp
# End Source File
# Begin Source File

SOURCE=.\artifact_effect_visitor.cpp
# End Source File
# Begin Source File

SOURCE=.\artifact_icon.cpp
# End Source File
# Begin Source File

SOURCE=.\artifact_keyword.cpp
# End Source File
# Begin Source File

SOURCE=.\artifact_prop_ability.cpp
# End Source File
# Begin Source File

SOURCE=.\artifact_properties.cpp
# End Source File
# Begin Source File

SOURCE=.\artifact_set.cpp
# End Source File
# Begin Source File

SOURCE=.\artifact_spell_icon.cpp
# End Source File
# Begin Source File

SOURCE=.\attack.cpp
# End Source File
# Begin Source File

SOURCE=.\attackable_object.cpp
# End Source File
# Begin Source File

SOURCE=.\attackable_obstacle.cpp
# End Source File
# Begin Source File

SOURCE=.\automatic_spells.cpp
# End Source File
# Begin Source File

SOURCE=.\basic_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\battlefield.cpp
# End Source File
# Begin Source File

SOURCE=.\battlefield_cell.cpp
# End Source File
# Begin Source File

SOURCE=.\battlefield_metrics.cpp
# End Source File
# Begin Source File

SOURCE=.\battlefield_passablity_map.cpp
# End Source File
# Begin Source File

SOURCE=.\battlefield_preset_map.cpp
# End Source File
# Begin Source File

SOURCE=.\battlefield_preset_map_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\battlefield_preset_map_in_game.cpp
# End Source File
# Begin Source File

SOURCE=.\battlefield_terrain_map.cpp
# End Source File
# Begin Source File

SOURCE=.\battlefield_window.cpp
# End Source File
# Begin Source File

SOURCE=.\beastmaster_hut.cpp
# End Source File
# Begin Source File

SOURCE=.\bink_window.cpp
# End Source File
# Begin Source File

SOURCE=.\bink_wrapper.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_cursor.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_group.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_group_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_group_window.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_layer.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_layer_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_layer_cache_window.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_layer_window.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_pool.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_raw.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_raw_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\bitmap_raw_window.cpp
# End Source File
# Begin Source File

SOURCE=.\blacksmith_window.cpp
# End Source File
# Begin Source File

SOURCE=.\blend_window.cpp
# End Source File
# Begin Source File

SOURCE=.\blended_bitmap_window.cpp
# End Source File
# Begin Source File

SOURCE=.\bool_array.cpp
# End Source File
# Begin Source File

SOURCE=.\buffer_window.cpp
# End Source File
# Begin Source File

SOURCE=.\building_traits.cpp
# End Source File
# Begin Source File

SOURCE=.\button.cpp
# End Source File
# Begin Source File

SOURCE=.\button_bitmaps.cpp
# End Source File
# Begin Source File

SOURCE=.\button_group.cpp
# End Source File
# Begin Source File

SOURCE=.\buy_building_detail.cpp
# End Source File
# Begin Source File

SOURCE=.\buy_building_window.cpp
# End Source File
# Begin Source File

SOURCE=.\cache_base.cpp
# End Source File
# Begin Source File

SOURCE=.\cached_grail_data_source.cpp
# End Source File
# Begin Source File

SOURCE=.\campaign_file.cpp
# End Source File
# Begin Source File

SOURCE=.\campaign_file_header.cpp
# End Source File
# Begin Source File

SOURCE=.\campaign_file_ref.cpp
# End Source File
# Begin Source File

SOURCE=.\campaign_position_choice.cpp
# End Source File
# Begin Source File

SOURCE=.\campaign_position_choice_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\campfire.cpp
# End Source File
# Begin Source File

SOURCE=.\can_cast.cpp
# End Source File
# Begin Source File

SOURCE=.\caravan.cpp
# End Source File
# Begin Source File

SOURCE=.\caravan_memory_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\caravan_set.cpp
# End Source File
# Begin Source File

SOURCE=.\carryover_data.cpp
# End Source File
# Begin Source File

SOURCE=.\carryover_hero.cpp
# End Source File
# Begin Source File

SOURCE=.\castle_gate.cpp
# End Source File
# Begin Source File

SOURCE=.\castle_window.cpp
# End Source File
# Begin Source File

SOURCE=.\chain_lightning.cpp
# End Source File
# Begin Source File

SOURCE=.\chat_window.cpp
# End Source File
# Begin Source File

SOURCE=.\cheats.cpp
# End Source File
# Begin Source File

SOURCE=.\check_artifact_influence.cpp
# End Source File
# Begin Source File

SOURCE=.\circle_calculator.cpp
# End Source File
# Begin Source File

SOURCE=.\clip_list.cpp
# End Source File
# Begin Source File

SOURCE=.\cloud_animation.cpp
# End Source File
# Begin Source File

SOURCE=.\color_count.cpp
# End Source File
# Begin Source File

SOURCE=.\color_cube.cpp
# End Source File
# Begin Source File

SOURCE=.\color_sum.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_action_message.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_action_message_displayer.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_actor.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_actor_action.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_actor_model.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_actor_model_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_actor_model_definition.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_ai.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_ai_defend_action.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_ai_melee_action.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_ai_move_action.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_ai_ranged_area_action.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_ai_ranged_single_action.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_ai_spell_single_action.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_ai_wait_action.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_area_shader.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_area_shader_map.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_castle.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_context_army.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_context_coliseum.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_creature.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_creature_icon.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_flinch.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_footprint.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_grid_colors.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_header_table.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_label.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_random_number_generator.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_model_window.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_non_blocking_message_displayer.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_object_fader.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_object_model.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_object_model_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_object_registration.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_object_visitor.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_obstacle_placer.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_obstruction_finder.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_path_finder.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_path_finder_base.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_reader.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_results_listener.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_sounds.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_spell.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_spell_cell_target.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_spell_registration.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_spell_single_target.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_start_position.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_target.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_terrain_map.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_user_action.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_window.cpp
# End Source File
# Begin Source File

SOURCE=.\compound_object.cpp
# End Source File
# Begin Source File

SOURCE=.\compound_object_model.cpp
# End Source File
# Begin Source File

SOURCE=.\compressed_filter.cpp
# End Source File
# Begin Source File

SOURCE=.\configuration.cpp
# End Source File
# Begin Source File

SOURCE=.\conservatory_spell_counts.cpp
# End Source File
# Begin Source File

SOURCE=.\continuous_event.cpp
# End Source File
# Begin Source File

SOURCE=.\convert_16_bit.cpp
# End Source File
# Begin Source File

SOURCE=.\counted_animation.cpp
# End Source File
# Begin Source File

SOURCE=.\create_creature_button.cpp
# End Source File
# Begin Source File

SOURCE=.\creature.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_ability_properties.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_array.cpp

!IF  "$(CFG)" == "heroes4 - Win32 Release"

# ADD CPP /Ob1

!ELSEIF  "$(CFG)" == "heroes4 - Win32 Debug"


!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\creature_array_window.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_array_wrapper.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_bank.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_bank_type.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_detail_display.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_icon_window.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_info_window.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_select_window.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_stack.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_traits.cpp
# End Source File
# Begin Source File

SOURCE=.\creature_type.cpp
# End Source File
# Begin Source File

SOURCE=.\cross_campaign_carryover.cpp
# End Source File
# Begin Source File

SOURCE=.\data_lock.cpp
# End Source File
# Begin Source File

SOURCE=.\day_scroll_window.cpp
# End Source File
# Begin Source File

SOURCE=.\debug_message.cpp
# End Source File
# Begin Source File

SOURCE=.\default_artifacts.cpp
# End Source File
# Begin Source File

SOURCE=.\default_heroes.cpp
# End Source File
# Begin Source File

SOURCE=.\default_obelisk_rewards.cpp
# End Source File
# Begin Source File

SOURCE=.\delay_effect.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_adv_spell_target.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_altar.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_beastmaster.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_blacksmith.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_booty.cpp

!IF  "$(CFG)" == "heroes4 - Win32 Release"

# SUBTRACT CPP /YX /Yc /Yu

!ELSEIF  "$(CFG)" == "heroes4 - Win32 Debug"


!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\dialog_box.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_box_bitmaps.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_campaign.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_campaign_score.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_campaign_selection.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_caravan_arrivals.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_caravan_creation.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_caravan_initial.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_caravan_view.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_charm.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_choose_lord.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_cinematic.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_coliseum.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_combat_creature.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_combat_options.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_combat_results.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_creature_portal.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_enemy_runs.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_file.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_full_army.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_garrison.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_high_score.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_kingdom_trade.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_learned_spells.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_load_game.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_magic_gem.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_magic_university.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_mana_vortex.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_marketplace.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_necromancy.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_network_direct_connect.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_network_host_game.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_network_join.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_network_setup.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_network_setup_player_panel.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_options_base.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_password.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_resurrect.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_save_game.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_school_of_magic.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_score.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_teleporter_entrance.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_tree_of_knowledge.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_view_world.cpp
# End Source File
# Begin Source File

SOURCE=.\dialog_war_institute.cpp
# End Source File
# Begin Source File

SOURCE=.\dib_section.cpp
# End Source File
# Begin Source File

SOURCE=.\diff.cpp
# End Source File
# Begin Source File

SOURCE=.\direct_paint_surface.cpp
# End Source File
# Begin Source File

SOURCE=.\direct_surface_16.cpp
# End Source File
# Begin Source File

SOURCE=.\direction.cpp
# End Source File
# Begin Source File

SOURCE=.\discrete_event.cpp
# End Source File
# Begin Source File

SOURCE=.\drag_artifact.cpp
# End Source File
# Begin Source File

SOURCE=.\drag_creature.cpp
# End Source File
# Begin Source File

SOURCE=.\drag_object.cpp
# End Source File
# Begin Source File

SOURCE=.\draw_adventure_tile.cpp
# End Source File
# Begin Source File

SOURCE=.\draw_terrain.cpp
# End Source File
# Begin Source File

SOURCE=.\dump_entire_map_image.cpp
# End Source File
# Begin Source File

SOURCE=.\enemy_charm_result.cpp
# End Source File
# Begin Source File

SOURCE=.\enum_map.cpp
# End Source File
# Begin Source File

SOURCE=.\estimate_outcome.cpp
# End Source File
# Begin Source File

SOURCE=.\external_resource.cpp
# End Source File
# Begin Source File

SOURCE=.\external_string.cpp
# End Source File
# Begin Source File

SOURCE=.\fire_ring.cpp
# End Source File
# Begin Source File

SOURCE=.\fireball.cpp
# End Source File
# Begin Source File

SOURCE=.\flotsam.cpp
# End Source File
# Begin Source File

SOURCE=.\font.cpp
# End Source File
# Begin Source File

SOURCE=.\footprint.cpp
# End Source File
# Begin Source File

SOURCE=.\foreign_creature_array_window_controls.cpp
# End Source File
# Begin Source File

SOURCE=.\format_string.cpp
# End Source File
# Begin Source File

SOURCE=.\game_application.cpp
# End Source File
# Begin Source File

SOURCE=.\game_time.cpp
# End Source File
# Begin Source File

SOURCE=.\game_window.cpp
# End Source File
# Begin Source File

SOURCE=.\gateway.cpp
# End Source File
# Begin Source File

SOURCE=.\gateway_base.cpp
# End Source File
# Begin Source File

SOURCE=.\get_artifact_damage_modifier.cpp
# End Source File
# Begin Source File

SOURCE=.\global_event.cpp
# End Source File
# Begin Source File

SOURCE=.\get_application_guid.cpp
# End Source File
# Begin Source File

SOURCE=.\help_balloon.cpp
# End Source File
# Begin Source File

SOURCE=.\hero.cpp
# End Source File
# Begin Source File

SOURCE=.\hero_class_properties.cpp
# End Source File
# Begin Source File

SOURCE=.\hero_events.cpp
# End Source File
# Begin Source File

SOURCE=.\hero_keyword_replacer.cpp
# End Source File
# Begin Source File

SOURCE=.\hero_portrait.cpp
# End Source File
# Begin Source File

SOURCE=.\heroes4.cpp
# End Source File
# Begin Source File

SOURCE=.\high_scores.cpp
# End Source File
# Begin Source File

SOURCE=.\hire_hero_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\hue_pixel.cpp
# End Source File
# Begin Source File

SOURCE=.\idle_processor.cpp
# End Source File
# Begin Source File

SOURCE=.\image_sequence.cpp
# End Source File
# Begin Source File

SOURCE=.\interface_help.cpp
# End Source File
# Begin Source File

SOURCE=.\isometric_map.cpp
# End Source File
# Begin Source File

SOURCE=.\keyword_replacer.cpp
# End Source File
# Begin Source File

SOURCE=.\kingdom_overview_window.cpp
# End Source File
# Begin Source File

SOURCE=.\library.cpp
# End Source File
# Begin Source File

SOURCE=.\lighthouse.cpp
# End Source File
# Begin Source File

SOURCE=.\link_type.cpp
# End Source File
# Begin Source File

SOURCE=.\linkage_data.cpp
# End Source File
# Begin Source File

SOURCE=.\unit_35cec0.cpp
# End Source File
# Begin Source File

SOURCE=.\luck_icon_window.cpp
# End Source File
# Begin Source File

SOURCE=.\luck_object.cpp
# End Source File
# Begin Source File

SOURCE=.\mage_guild_window.cpp
# End Source File
# Begin Source File

SOURCE=.\magic_mirror.cpp
# End Source File
# Begin Source File

SOURCE=.\magic_university.cpp
# End Source File
# Begin Source File

SOURCE=.\main_menu.cpp

!IF  "$(CFG)" == "heroes4 - Win32 Release"

# SUBTRACT CPP /YX /Yc /Yu

!ELSEIF  "$(CFG)" == "heroes4 - Win32 Debug"


!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\mana_leech.cpp
# End Source File
# Begin Source File

SOURCE=.\mana_source.cpp
# End Source File
# Begin Source File

SOURCE=.\map_header.cpp
# End Source File
# Begin Source File

SOURCE=.\map_renderer.cpp
# End Source File
# Begin Source File

SOURCE=.\martyr.cpp
# End Source File
# Begin Source File

SOURCE=.\mass_spell.cpp
# End Source File
# Begin Source File

SOURCE=.\material_display.cpp
# End Source File
# Begin Source File

SOURCE=.\material_icons.cpp
# End Source File
# Begin Source File

SOURCE=.\material_names.cpp
# End Source File
# Begin Source File

SOURCE=.\material_pile.cpp
# End Source File
# Begin Source File

SOURCE=.\material_values.cpp
# End Source File
# Begin Source File

SOURCE=.\unit_392110.cpp
# End Source File
# Begin Source File

SOURCE=.\memory_buffer.cpp
# End Source File
# Begin Source File

SOURCE=.\memory_manager.cpp
# End Source File
# Begin Source File

SOURCE=.\memory_window.cpp
# End Source File
# Begin Source File

SOURCE=.\metatile_map.cpp
# End Source File
# Begin Source File

SOURCE=.\metatile_texture.cpp
# End Source File
# Begin Source File

SOURCE=.\metatile_texture_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\micro_map_window.cpp
# End Source File
# Begin Source File

SOURCE=.\mine.cpp
# End Source File
# Begin Source File

SOURCE=.\mini_map_renderer.cpp
# End Source File
# Begin Source File

SOURCE=.\mini_map_window.cpp
# End Source File
# Begin Source File

SOURCE=.\missile_type.cpp
# End Source File
# Begin Source File

SOURCE=.\morale_icon_window.cpp
# End Source File
# Begin Source File

SOURCE=.\mouse_window.cpp
# End Source File
# Begin Source File

SOURCE=.\move_missile.cpp
# End Source File
# Begin Source File

SOURCE=.\mp3_stream.cpp
# End Source File
# Begin Source File

SOURCE=.\music.cpp
# End Source File
# Begin Source File

SOURCE=.\network.cpp
# End Source File
# Begin Source File

SOURCE=.\network_address.cpp
# End Source File
# Begin Source File

SOURCE=.\network_application_description.cpp
# End Source File
# Begin Source File

SOURCE=.\network_combat.cpp
# End Source File
# Begin Source File

SOURCE=.\network_event_playback.cpp
# End Source File
# Begin Source File

SOURCE=.\network_lobby.cpp
# End Source File
# Begin Source File

SOURCE=.\network_manager.cpp
# End Source File
# Begin Source File

SOURCE=.\network_message.cpp
# End Source File
# Begin Source File

SOURCE=.\network_peer.cpp
# End Source File
# Begin Source File

SOURCE=.\new_class_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\new_game_details.cpp
# End Source File
# Begin Source File

SOURCE=.\new_map_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\new_map_options_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\null_grail_data_source.cpp
# End Source File
# Begin Source File

SOURCE=.\obelisk_data.cpp
# End Source File
# Begin Source File

SOURCE=.\obelisk_marker.cpp
# End Source File
# Begin Source File

SOURCE=.\obelisk_reward.cpp
# End Source File
# Begin Source File

SOURCE=.\obelisk_reward_type.cpp
# End Source File
# Begin Source File

SOURCE=.\object_registration.cpp
# End Source File
# Begin Source File

SOURCE=.\obstacle_brush_layer_colors.cpp
# End Source File
# Begin Source File

SOURCE=.\obstacle_brush_layer_map.cpp
# End Source File
# Begin Source File

SOURCE=.\obstacle_type.cpp
# End Source File
# Begin Source File

SOURCE=.\open_gate_animation.cpp
# End Source File
# Begin Source File

SOURCE=.\options.cpp
# End Source File
# Begin Source File

SOURCE=.\options_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\os_file.cpp
# End Source File
# Begin Source File

SOURCE=.\overlay_adv_object_image.cpp
# End Source File
# Begin Source File

SOURCE=.\override_input_handler.cpp
# End Source File
# Begin Source File

SOURCE=.\ownable_event.cpp
# End Source File
# Begin Source File

SOURCE=.\ownable_garrisonable_adv_object.cpp
# End Source File
# Begin Source File

SOURCE=.\owned_adv_object.cpp
# End Source File
# Begin Source File

SOURCE=.\owned_scriptable_adv_object.cpp
# End Source File
# Begin Source File

SOURCE=.\paint_surface.cpp
# End Source File
# Begin Source File

SOURCE=.\palette_creator.cpp
# End Source File
# Begin Source File

SOURCE=.\panic.cpp
# End Source File
# Begin Source File

SOURCE=.\password_challenge_listener.cpp
# End Source File
# Begin Source File

SOURCE=.\password_entry_listener.cpp
# End Source File
# Begin Source File

SOURCE=.\network_player_map.cpp
# End Source File
# Begin Source File

SOURCE=.\path_arrow.cpp
# End Source File
# Begin Source File

SOURCE=.\persistant_grail_data_source.cpp
# End Source File
# Begin Source File

SOURCE=.\pixel_format.cpp
# End Source File
# Begin Source File

SOURCE=.\placed_event_trigger.cpp
# End Source File
# Begin Source File

SOURCE=.\play_combat_animation.cpp
# End Source File
# Begin Source File

SOURCE=.\play_combat_flight.cpp
# End Source File
# Begin Source File

SOURCE=.\play_combat_walk.cpp
# End Source File
# Begin Source File

SOURCE=.\player.cpp
# End Source File
# Begin Source File

SOURCE=.\player_color.cpp
# End Source File
# Begin Source File

SOURCE=.\player_scroll_window.cpp
# End Source File
# Begin Source File

SOURCE=.\popup_window.cpp
# End Source File
# Begin Source File

SOURCE=.\combat_escape_data.cpp
# End Source File
# Begin Source File

SOURCE=.\precompiled.cpp

!IF  "$(CFG)" == "heroes4 - Win32 Release"

# ADD CPP /Yc"precompiled.h"

!ELSEIF  "$(CFG)" == "heroes4 - Win32 Debug"


!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\profile.cpp
# End Source File
# Begin Source File

SOURCE=.\progress_bar.cpp
# End Source File
# Begin Source File

SOURCE=.\progress_bar_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\progress_handler.cpp
# End Source File
# Begin Source File

SOURCE=.\puzzle_window.cpp
# End Source File
# Begin Source File

SOURCE=.\quest_log_window.cpp
# End Source File
# Begin Source File

SOURCE=.\quest_site.cpp
# End Source File
# Begin Source File

SOURCE=.\quicksand.cpp
# End Source File
# Begin Source File

SOURCE=.\random.cpp
# End Source File
# Begin Source File

SOURCE=.\random_monster.cpp
# End Source File
# Begin Source File

SOURCE=.\random_monster_experience.cpp
# End Source File
# Begin Source File

SOURCE=.\random_names.cpp
# End Source File
# Begin Source File

SOURCE=.\random_town.cpp
# End Source File
# Begin Source File

SOURCE=.\recruit_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\replay_mover.cpp
# End Source File
# Begin Source File

SOURCE=.\report_combat_results.cpp
# End Source File
# Begin Source File

SOURCE=.\resource_dir.cpp
# End Source File
# Begin Source File

SOURCE=.\resource_file.cpp
# End Source File
# Begin Source File

SOURCE=.\resource_file_dir.cpp
# End Source File
# Begin Source File

SOURCE=.\respawn_point.cpp
# End Source File
# Begin Source File

SOURCE=.\resurrect_heroes.cpp
# End Source File
# Begin Source File

SOURCE=.\resurrection_spell.cpp
# End Source File
# Begin Source File

SOURCE=.\run_combat.cpp
# End Source File
# Begin Source File

SOURCE=.\sanctuary.cpp
# End Source File
# Begin Source File

SOURCE=.\saved_combat.cpp
# End Source File
# Begin Source File

SOURCE=.\scale_bitmap.cpp
# End Source File
# Begin Source File

SOURCE=.\scaled_adventure_map_drawer.cpp
# End Source File
# Begin Source File

SOURCE=.\scaled_animation_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\scenario_cut_scene_id.cpp
# End Source File
# Begin Source File

SOURCE=.\scenario_cut_scene_info.cpp
# End Source File
# Begin Source File

SOURCE=.\scenario_info_window.cpp
# End Source File
# Begin Source File

SOURCE=.\school_of_magic.cpp
# End Source File
# Begin Source File

SOURCE=.\score_computer.cpp
# End Source File
# Begin Source File

SOURCE=.\script_action_type.cpp
# End Source File
# Begin Source File

SOURCE=.\script_adjust_cur_spell_points.cpp
# End Source File
# Begin Source File

SOURCE=.\script_adjust_hero_attribute.cpp
# End Source File
# Begin Source File

SOURCE=.\script_adjust_luck_or_morale.cpp
# End Source File
# Begin Source File

SOURCE=.\script_adjust_population.cpp
# End Source File
# Begin Source File

SOURCE=.\script_arithmetic_expression.cpp
# End Source File
# Begin Source File

SOURCE=.\script_army_boolean_expression.cpp
# End Source File
# Begin Source File

SOURCE=.\script_artifact_action.cpp
# End Source File
# Begin Source File

SOURCE=.\script_branch_action.cpp
# End Source File
# Begin Source File

SOURCE=.\script_build_building.cpp
# End Source File
# Begin Source File

SOURCE=.\script_change_owner.cpp
# End Source File
# Begin Source File

SOURCE=.\script_combat.cpp
# End Source File
# Begin Source File

SOURCE=.\script_conditional_action.cpp
# End Source File
# Begin Source File

SOURCE=.\script_creature_action.cpp
# End Source File
# Begin Source File

SOURCE=.\script_creatures_in_army.cpp
# End Source File
# Begin Source File

SOURCE=.\script_delete_adv_objects.cpp
# End Source File
# Begin Source File

SOURCE=.\script_display_text.cpp
# End Source File
# Begin Source File

SOURCE=.\script_event.cpp
# End Source File
# Begin Source File

SOURCE=.\script_expression_type.cpp
# End Source File
# Begin Source File

SOURCE=.\script_give_skill.cpp
# End Source File
# Begin Source File

SOURCE=.\script_give_spell.cpp
# End Source File
# Begin Source File

SOURCE=.\script_has_artifact.cpp
# End Source File
# Begin Source File

SOURCE=.\script_hero_numeric_expression.cpp
# End Source File
# Begin Source File

SOURCE=.\script_increase_cur_movement.cpp
# End Source File
# Begin Source File

SOURCE=.\script_increase_experience.cpp
# End Source File
# Begin Source File

SOURCE=.\script_logical_expression.cpp
# End Source File
# Begin Source File

SOURCE=.\script_material_action.cpp
# End Source File
# Begin Source File

SOURCE=.\script_material_quantity.cpp
# End Source File
# Begin Source File

SOURCE=.\script_numeric_literal.cpp
# End Source File
# Begin Source File

SOURCE=.\script_player_action.cpp
# End Source File
# Begin Source File

SOURCE=.\script_player_boolean_expression.cpp
# End Source File
# Begin Source File

SOURCE=.\script_player_number.cpp
# End Source File
# Begin Source File

SOURCE=.\script_question.cpp
# End Source File
# Begin Source File

SOURCE=.\script_random_number.cpp
# End Source File
# Begin Source File

SOURCE=.\script_relational_expression.cpp
# End Source File
# Begin Source File

SOURCE=.\script_sequence.cpp
# End Source File
# Begin Source File

SOURCE=.\script_set_player_message.cpp
# End Source File
# Begin Source File

SOURCE=.\script_set_variable.cpp
# End Source File
# Begin Source File

SOURCE=.\script_simple_action.cpp
# End Source File
# Begin Source File

SOURCE=.\script_simple_expression.cpp
# End Source File
# Begin Source File

SOURCE=.\script_specific_hero_boolean_expression.cpp
# End Source File
# Begin Source File

SOURCE=.\script_target_type.cpp
# End Source File
# Begin Source File

SOURCE=.\script_targeting.cpp
# End Source File
# Begin Source File

SOURCE=.\script_trigger_event.cpp
# End Source File
# Begin Source File

SOURCE=.\script_variable_expression.cpp
# End Source File
# Begin Source File

SOURCE=.\script_victory.cpp
# End Source File
# Begin Source File

SOURCE=.\scroll_menu.cpp
# End Source File
# Begin Source File

SOURCE=.\scroll_window.cpp
# End Source File
# Begin Source File

SOURCE=.\scrollbar.cpp
# End Source File
# Begin Source File

SOURCE=.\scrollbar_bitmaps.cpp
# End Source File
# Begin Source File

SOURCE=.\select_skill_from_set.cpp
# End Source File
# Begin Source File

SOURCE=.\selection_marker.cpp
# End Source File
# Begin Source File

SOURCE=.\seminary_window.cpp
# End Source File
# Begin Source File

SOURCE=.\sequence_loader.cpp
# End Source File
# Begin Source File

SOURCE=.\shared_file.cpp
# End Source File
# Begin Source File

SOURCE=.\shroud_removers.cpp
# End Source File
# Begin Source File

SOURCE=.\signal.cpp
# End Source File
# Begin Source File

SOURCE=.\simple_adv_object_image.cpp
# End Source File
# Begin Source File

SOURCE=.\simple_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\simulated_combat.cpp
# End Source File
# Begin Source File

SOURCE=.\single_use_object.cpp
# End Source File
# Begin Source File

SOURCE=.\skeleton_transformer_window.cpp
# End Source File
# Begin Source File

SOURCE=.\skill.cpp
# End Source File
# Begin Source File

SOURCE=.\skill_button.cpp
# End Source File
# Begin Source File

SOURCE=.\skill_choice_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\skill_icon.cpp
# End Source File
# Begin Source File

SOURCE=.\skill_properties.cpp
# End Source File
# Begin Source File

SOURCE=.\skill_set.cpp
# End Source File
# Begin Source File

SOURCE=.\sorted_clip_list.cpp
# End Source File
# Begin Source File

SOURCE=.\sound.cpp
# End Source File
# Begin Source File

SOURCE=.\sound_cache.cpp
# End Source File
# Begin Source File

SOURCE=.\sound_configurations.cpp
# End Source File
# Begin Source File

SOURCE=.\spell_actor_animation.cpp
# End Source File
# Begin Source File

SOURCE=.\spell_ai_importance_map.cpp
# End Source File
# Begin Source File

SOURCE=.\spell_artifact_cost.cpp
# End Source File
# Begin Source File

SOURCE=.\spell_displacement.cpp
# End Source File
# Begin Source File

SOURCE=.\spell_effect_window.cpp
# End Source File
# Begin Source File

SOURCE=.\spell_icon.cpp
# End Source File
# Begin Source File

SOURCE=.\spell_icon_window.cpp
# End Source File
# Begin Source File

SOURCE=.\spell_properties.cpp
# End Source File
# Begin Source File

SOURCE=.\spell_set.cpp
# End Source File
# Begin Source File

SOURCE=.\spell_sparks.cpp
# End Source File
# Begin Source File

SOURCE=.\spellbook_window.cpp
# End Source File
# Begin Source File

SOURCE=.\split_creatures_dialog.cpp
# End Source File
# Begin Source File

SOURCE=.\standard_c_file.cpp
# End Source File
# Begin Source File

SOURCE=.\standard_campaign_id.cpp
# End Source File
# Begin Source File

SOURCE=.\standard_fonts.cpp
# End Source File
# Begin Source File

SOURCE=.\stationary_adventure_object.cpp
# End Source File
# Begin Source File

SOURCE=.\stationary_combat_object.cpp
# End Source File
# Begin Source File

SOURCE=.\steal_enchantment.cpp
# End Source File
# Begin Source File

SOURCE=.\stoning_animation.cpp
# End Source File
# Begin Source File

SOURCE=.\streambuf_operators.cpp
# End Source File
# Begin Source File

SOURCE=.\string_insensitive_compare.cpp
# End Source File
# Begin Source File

SOURCE=.\string_table.cpp
# End Source File
# Begin Source File

SOURCE=.\string_vector.cpp
# End Source File
# Begin Source File

SOURCE=.\strip_resource_name.cpp
# End Source File
# Begin Source File

SOURCE=.\summon_obstacle.cpp
# End Source File
# Begin Source File

SOURCE=.\summoning_spell.cpp
# End Source File
# Begin Source File

SOURCE=.\surface_description.cpp
# End Source File
# Begin Source File

SOURCE=.\table.cpp
# End Source File
# Begin Source File

SOURCE=.\teleport_ability.cpp
# End Source File
# Begin Source File

SOURCE=.\teleport_spell.cpp
# End Source File
# Begin Source File

SOURCE=.\terrain.cpp
# End Source File
# Begin Source File

SOURCE=.\text_edit_window.cpp
# End Source File
# Begin Source File

SOURCE=.\text_window.cpp
# End Source File
# Begin Source File

SOURCE=.\thieves_guild_window.cpp
# End Source File
# Begin Source File

SOURCE=.\thread.cpp
# End Source File
# Begin Source File

SOURCE=.\threat_footprint.cpp
# End Source File
# Begin Source File

SOURCE=.\timed_callback.cpp
# End Source File
# Begin Source File

SOURCE=.\timed_event.cpp
# End Source File
# Begin Source File

SOURCE=.\timed_window.cpp
# End Source File
# Begin Source File

SOURCE=.\toggle_button.cpp
# End Source File
# Begin Source File

SOURCE=.\town.cpp
# End Source File
# Begin Source File

SOURCE=.\town_drawing.cpp
# End Source File
# Begin Source File

SOURCE=.\town_list_window.cpp
# End Source File
# Begin Source File

SOURCE=.\town_prison_window.cpp
# End Source File
# Begin Source File

SOURCE=.\town_properties.cpp
# End Source File
# Begin Source File

SOURCE=.\town_school_skills.cpp
# End Source File
# Begin Source File

SOURCE=.\town_type.cpp
# End Source File
# Begin Source File

SOURCE=.\town_type_set.cpp
# End Source File
# Begin Source File

SOURCE=.\town_window.cpp
# End Source File
# Begin Source File

SOURCE=.\transition_calculator.cpp
# End Source File
# Begin Source File

SOURCE=.\transition_coordinates.cpp
# End Source File
# Begin Source File

SOURCE=.\transition_mask.cpp
# End Source File
# Begin Source File

SOURCE=.\transitions.cpp
# End Source File
# Begin Source File

SOURCE=.\translation_animation.cpp
# End Source File
# Begin Source File

SOURCE=.\treasure_chest_window.cpp
# End Source File
# Begin Source File

SOURCE=.\triggerable_event.cpp
# End Source File
# Begin Source File

SOURCE=.\turn_duration_timer.cpp
# End Source File
# Begin Source File

SOURCE=.\underlay_adv_object_image.cpp
# End Source File
# Begin Source File

SOURCE=.\version.cpp
# End Source File
# Begin Source File

SOURCE=.\war_institute.cpp
# End Source File
# Begin Source File

SOURCE=.\wave_stream.cpp
# End Source File
# Begin Source File

SOURCE=.\weekly_generator.cpp
# End Source File
# Begin Source File

SOURCE=.\window_background.cpp
# End Source File
# Begin Source File

SOURCE=.\window_clip_list.cpp
# End Source File
# Begin Source File

SOURCE=.\window_paint_surface.cpp
# End Source File
# Begin Source File

SOURCE=.\windows_game.cpp
# End Source File
# Begin Source File

SOURCE=.\unit_4d3e30.cpp
# End Source File
# Begin Source File

SOURCE=.\unit_4d3e50.cpp
# End Source File
# Begin Source File

SOURCE=.\heroes4.rc
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=..\..\include\game\abbreviate_number.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_adv_actor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_adv_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_adv_object_visitor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_adventure_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_bitmap.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_combat_ai_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_combat_ai_spell_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_combat_creature.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_combat_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_creature.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_file.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_grail_data_source.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_resource_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_resource_file.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_script_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_script_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_sound.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_stationary_adv_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_target.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_tile.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\abstract_town.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\academy.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\actor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\actor_model.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\actor_model_definition.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\actor_model_impl.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\actor_sequence.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\actor_sequence_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adjusted_animation_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adjusted_bitmap_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_abandoned_mine.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_actor_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_actor_model.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_actor_model_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_actor_model_definition.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_altar.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_arena.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_artifact.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_artifact_pile.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_blacksmith.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_border_gate.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_border_guard.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_chain_link.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_coliseum.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_dwelling.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_ferry.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_fountain.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_garrison.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_keymaster_tent.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_mages_chest.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_magi_eye.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_magic_gem.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_mana_vortex.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_map_point.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_medicine_wagon.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_mercenary_camp.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_move_booster.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_obelisk.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_obelisk_marker.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_deletion_marker.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_flag.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_icon_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_image.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_image_visitor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_list_image.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_map_info.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_model.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_model_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_strings.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_object_type_properties.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_ocean_bottle.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_prison.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_sacred_fountain.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_sea_chest.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_shipyard.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_shrine.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_sign.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_sphinx.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_subterranean_gate.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_tavern.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_teleporter_entrance.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_teleporter_exit.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_temple.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_trading_post.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_training_grounds.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_treasure_chest.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_tree_of_knowledge.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_whirlpool.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adv_windmill.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_ai.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_enemy_marker.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_event_functions.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_event_playback_base.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_base.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_create_caravan.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_destroy_caravan.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_look_trigger.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_mover.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_place.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_playback.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_remove.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_set_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_set_owner.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_spells_effect.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_teleport.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_update.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_update_caravan.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_events_visiblity.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_frame.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_frame_listener.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_map_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_object_global_id.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_object_memory_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_path.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_path_finder.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_sounds.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_spell_effect.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_spell_targeter.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_tile.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\adventure_treasure_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\ai_army_data_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\ai_combat_data_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\ai_importance.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\ai_town_data_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\ai_value.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\alignment_relationship.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\angle.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\animated_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\animation.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\animation_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\area_effect_point.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\army.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\army_array.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\army_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\army_dialog_base.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\army_dialog_garrison.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\army_info_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\army_list_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\army_mover.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\army_scriptable_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_ai_importance_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_combination.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_cost.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_effect.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_effect_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_effect_visitor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_icon.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_keyword.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_prop_ability.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_properties.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_props.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_set.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_spell_icon.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_spell_immunity.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\artifact_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\attack.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\attack_angle.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\attackable_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\attackable_obstacle.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\automatic_spells.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\banners.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\basic_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\battlefield.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\battlefield_cell.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\battlefield_metrics.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\battlefield_passablity_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\battlefield_preset_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\battlefield_preset_map_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\battlefield_preset_map_in_game.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\battlefield_size.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\battlefield_terrain_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\battlefield_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\beastmaster_hut.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bink_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bink_wrapper.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_cursor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_group.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_group_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_group_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_layer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_layer_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_layer_cache_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_layer_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_pool.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_raw.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_raw_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bitmap_raw_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\blacksmith_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\blend_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\blended_bitmap_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\bool_array.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\buffer_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\building_traits.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\button.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\button_bitmaps.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\button_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\button_group.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\buy_building_detail.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\buy_building_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\cache_base.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\cached_grail_data_source.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\cached_ptr.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\calendar.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\campaign_file.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\campaign_file_header.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\campaign_file_ref.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\campaign_position_choice.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\campaign_position_choice_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\campfire.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\can_cast.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\caravan.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\caravan_memory_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\caravan_set.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\carryover_data.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\carryover_hero.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\castle_gate.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\castle_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\center_map_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\chain_lightning.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\chat_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\cheat_commands.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\check_artifact_influence.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\circle_calculator.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\clickable_text.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\clip_list.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\cloud_animation.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\color_count.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\color_cube.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\color_sum.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_action_message.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_action_message_displayer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_actor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_actor_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_actor_model.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_actor_model_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_actor_model_definition.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_ai.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_ai_defend_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_ai_melee_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_ai_move_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_ai_ranged_area_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_ai_ranged_single_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_ai_spell_single_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_ai_wait_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_area_shader.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_area_shader_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_castle.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_context.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_context_adv_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_context_army.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_context_coliseum.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_creature.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_creature_icon.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_creature_list.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_creature_set.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_cursor_mode.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_escape_data.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_flinch.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_footprint.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_grid_colors.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_header_obstacle_data.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_header_table.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_label.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_model_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_non_blocking_message_displayer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_object_fader.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_object_list.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_object_model.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_object_model_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_object_registration.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_object_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_object_visitor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_obstacle_placer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_obstruction_finder.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_path.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_path_finder.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_path_finder_base.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_random_number_generator.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_reader.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_result.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_results_listener.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_saveable_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_side.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_sounds.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_spell.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_spell_cell_target.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_spell_registration.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_spell_single_target.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_start_position.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_target.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_termination_listener.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_terrain_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_user_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\combat_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\compound_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\compound_object_model.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\compressed_buffer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\compressed_filter.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\compression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\configuration.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\conservatory_spell_counts.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\constructor_failure.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\continuous_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\convert_16_bit.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\copy_on_write_ptr.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\counted_animation.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\counted_idle_processor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\counted_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\counted_ptr.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\create_creature_button.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_ability.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_ability_properties.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_array.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_array_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_array_wrapper.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_bank.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_bank_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_detail_display.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_icon_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_info_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_rings.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_select_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_stack.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_traits.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\creature_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\cross_campaign_carryover.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\damage_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\danger_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\data_lock.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\day_scroll_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\debug_message.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\default_artifacts.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\default_heroes.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\default_obelisk_rewards.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\delay_effect.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\device_context.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_adv_spell_target.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_altar.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_beastmaster.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_blacksmith.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_booty.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_box.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_box_bitmaps.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_box_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_campaign.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_campaign_score.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_campaign_selection.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_caravan_arrivals.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_caravan_creation.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_caravan_initial.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_caravan_view.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_charm.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_cheat.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_choose_lord.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_cinematic.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_coliseum.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_combat_creature.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_combat_options.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_combat_results.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_creature_portal.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_enemy_runs.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_file.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_full_army.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_garrison.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_high_score.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_kingdom_trade.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_load_game.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_magic_gem.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_magic_university.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_mana_vortex.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_marketplace.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_necromancy.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_network_join.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_options_base.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_password.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_resurrect.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_save_game.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_school_of_magic.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_score.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_teleporter_entrance.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_tree_of_knowledge.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_view_world.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dialog_war_institute.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dib_section.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\diff.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\difficulty.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\direct_device_context.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\direct_paint_surface.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\direct_sound_wrapper.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\direct_surface_16.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\direction.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\directory_changer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\discrete_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\drag_artifact.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\drag_creature.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\drag_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\draw_adventure_tile.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\draw_terrain.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\dump_entire_map_image.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\elements_of.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\enemy_charm_result.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\enum_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\enum_operators.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\estimate_outcome.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\event_player_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\expansion_version.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\external_resource.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\external_string.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\fire_ring.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\fireball.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\flag_guard.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\float_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\flotsam.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\font.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\footprint.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\foreign_creature_array_window_controls.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\format_string.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\full_terrain_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\function_handler.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\game_application.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\game_time.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\garrison_scriptable_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\gateway.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\gateway_base.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\get_application_guid.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\get_artifact_damage_modifier.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\global_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\greatest_common_divisor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\handler.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\help_balloon.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\hero.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\hero_class.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\hero_class_properties.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\hero_events.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\hero_ids.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\hero_keyword_replacer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\hero_messages.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\hero_portrait.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\hero_scriptable_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\high_scores.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\hire_hero_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\host_game.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\hue_pixel.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\idle_processor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\image_sequence.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\implicit_cast.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\installed_expansion.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\int_array.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\interface_help.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\isometric_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\key_code.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\key_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\keyword_replacer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\kingdom_overview_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\level_map_point_2d_list.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\library.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\lighthouse.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\link_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\linkage_data.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\list_viewer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\luck_icon_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\luck_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\mage_guild_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\magic_mirror.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\magic_university.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\main_menu.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\main_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\mana_leech.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\mana_source.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\map_header.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\map_level.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\map_point_2d.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\map_point_2d_list.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\map_point_3d.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\map_rect_2d.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\map_renderer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\map_segment_overlay.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\map_size.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\map_version.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\martyr.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\mass_spell.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\material.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\material_amount.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\material_array.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\material_display.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\material_icons.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\material_keywords.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\material_names.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\material_pile.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\material_values.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\memory_buffer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\memory_manager.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\memory_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\menu_commands.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\metatile_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\metatile_texture.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\metatile_texture_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\micro_map_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\mine.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\mini_map_marker_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\mini_map_renderer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\mini_map_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\minimum_maximum.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\missile_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\morale_icon_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\mouse_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\mouse_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\move_missile.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\mp3_stream.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\music.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_address.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_application_description.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_combat.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_direct_connect.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_event_playback.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_game_info.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_host_info.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_lobby.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_manager.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_message.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_message_processor.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_peer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_player_info.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_player_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\network_setup.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\new_game_details.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\new_map_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\new_map_options_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\null_grail_data_source.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\obelisk_color.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\obelisk_data.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\obelisk_marker.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\obelisk_reward.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\obelisk_reward_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\object_registration.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\obstacle_brush_layer_colors.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\obstacle_brush_layer_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\obstacle_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\offense_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\open_gate_animation.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\operating_system_interface.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\options.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\options_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\os_file.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\overlay_adv_object_image.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\override_input_handler.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\ownable_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\ownable_garrisonable_adv_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\owned_adv_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\owned_ptr.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\owned_scriptable_adv_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\paint_surface.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\palette_creator.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\password_challenge_listener.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\password_entry_listener.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\path_arrow.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\path_search_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\patrol_radius.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\persistant_grail_data_source.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\pixel_24.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\pixel_32.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\pixel_format.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\placed_event_trigger.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\play_combat_animation.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\play_combat_flight.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\play_combat_walk.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\player.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\player_color.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\player_info_hider.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\player_name_value.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\player_scroll_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\player_setup.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\point_2d.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\pointer_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\popup_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\portrait_size.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\precompiled.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\production_option.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\profile.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\progress_bar.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\progress_bar_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\progress_handler.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\puzzle_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\quad.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\quest_log_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\quest_origin_site.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\quest_site.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\quicksand.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\random.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\random_monster.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\random_monster_experience.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\random_names.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\random_number_generator.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\random_town.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\rational.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\recruit_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\rect_list_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\replace_keywords.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\replay_mover.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\report_combat_results.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\resource_directory.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\resource_file.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\resource_file_dir.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\resource_traits.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\respawn_point.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\resurrect_heroes.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\resurrection_spell.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\run_combat.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\sanctuary.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\saved_combat.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\saved_game_header.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\saved_game_version.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\scale_bitmap.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\scaled_adventure_map_drawer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\scaled_animation_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\scenario_cut_scene_id.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\scenario_cut_scene_info.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\scenario_info_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\school_of_magic.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\school_subtype.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\score_computer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\screen_point.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\screen_rect.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\screen_resolution.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_action_execution_context.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_action_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_adjust_cur_spell_points.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_adjust_hero_attribute.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_adjust_luck_or_morale.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_adjust_population.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_arithmetic_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_army_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_army_adjustment_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_army_boolean_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_artifact_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_branch_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_build_building.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_change_owner.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_combat.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_compound_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_conditional_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_context.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_context_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_creature_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_creatures_in_army.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_delete_adv_objects.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_display_text.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_expression_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_expression_type_type_traits.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_give_skill.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_give_spell.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_has_artifact.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_hero_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_hero_adjustment_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_hero_numeric_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_increase_cur_movement.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_increase_experience.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_logical_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_material_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_material_quantity.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_numeric_literal.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_player_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_player_boolean_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_player_number.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_question.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_random_number.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_relational_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_sequence.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_set_player_message.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_set_variable.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_simple_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_simple_adjustment.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_simple_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_specific_hero_boolean_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_stack_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_stack_adjustment_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_target_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_targeted_action.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_targeted_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_targeting.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_trigger_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_variable_expression.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\script_victory.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\scroll_menu.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\scroll_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\scrollbar.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\scrollbar_bitmaps.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\select_skill_from_set.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\selection_marker.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\seminary_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\sequence_loader.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\shared_array.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\shared_file.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\shared_ptr.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\shroud_removers.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\shroud_transition_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\signal.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\simple_adv_object_image.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\simple_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\simulated_combat.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\simulated_combat_creature.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\single_use_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\skeleton_transformer_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\skill.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\skill_button.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\skill_choice_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\skill_icon.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\skill_properties.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\skill_set.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\skill_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\sorted_clip_list.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\sound.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\sound_cache.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\sound_configurations.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\spell.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\spell_actor_animation.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\spell_ai_importance_map.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\spell_artifact_cost.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\spell_effect_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\spell_icon.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\spell_icon_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\spell_properties.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\spell_set.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\spell_sparks.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\spellbook_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\split_creatures_dialog.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\square.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\standard_c_file.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\standard_campaign_id.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\standard_fonts.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\stat_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\static_vector.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\stationary_adventure_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\stationary_combat_object.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\steal_enchantment.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\stoning_animation.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\streambuf_adv_map_point.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\streambuf_bitset.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\streambuf_map_point_2d.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\streambuf_operators.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\string_insensitive_compare.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\string_pair.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\string_table.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\string_vector.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\strip_resource_name.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\summoning_spell.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\surface_description.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\table.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\teleport_ability.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\terrain.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\terrain_subtype.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\terrain_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\text_edit_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\text_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\thieves_guild_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\thread.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\threat_footprint.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\tile_height.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\tile_size.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\tile_visibility_data.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\timed_callback.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\timed_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\timed_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\toggle_button.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_building.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_drawing.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_image_level.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_list.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_list_bitmaps.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_list_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_prison_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_properties.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_school_skills.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_scriptable_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_type.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_type_set.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\town_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\transition_calculator.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\transition_coordinates.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\transition_mask.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\transitions.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\translation_animation.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\treasure_chest_window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\treasure_subtype.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\triggerable_event.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\turn_duration_timer.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\two_way_facing.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\uncopyable.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\underlay_adv_object_image.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\university_diploma.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\va.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\vector_set.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\viewed_list.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\visibility_point.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\war_institute.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\wave_stream.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\weekly_generator.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\window.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\window_background.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\window_clip_list.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\window_paint_surface.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\window_rect.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\windows_game.h
# End Source File
# Begin Source File

SOURCE=..\..\include\game\windows_rect.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# End Group
# End Target
# End Project
