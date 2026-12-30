#include "stdafx.h"

#include "campaign_editor_strings.h"

namespace
{
	// The name of a text in the table of the editor's texts.
	//
	// Evidence: the function stands in front of the first text and each of them calls it; its
	// name is ours.
	VA(0x004724d0, 0x86)
	std::string get_table_key(std::string key)
	{
		return key + ".camp_ed";
	}
}

DATA_AT(0x00832bf8)
t_external_string const k_ai_importance_high_str(get_table_key("ai_importance_high"));

DATA_AT(0x00832958)
t_external_string const k_ai_importance_normal_str(get_table_key("ai_importance_normal"));

DATA_AT(0x00832be0)
t_external_string const k_ai_importance_vital_str(get_table_key("ai_importance_vital"));

DATA_AT(0x008344e8)
t_external_string const k_artifact_ai_importance_format_str(get_table_key("artifact_ai_importance_format"));

DATA_AT(0x008342d8)
t_external_string const k_artifact_dialog_edit_title_str(get_table_key("Edit Artifact Title"));

DATA_AT(0x008338e8)
t_external_string const k_bad_type_load_from_aop_message_str(get_table_key("bad_type_load_from_aop_message"));

DATA_AT(0x00832250)
t_external_string const k_bad_type_load_from_file_message_str(get_table_key("bad_type_load_from_file_message"));

DATA_AT(0x008339c0)
t_external_string const k_bad_type_paste_message_str(get_table_key("bad_type_paste_message"));

DATA_AT(0x00832520)
t_external_string const k_brush_layer_fill_factor_range_error(get_table_key("brush_layer_fill_factor_range_error"));

DATA_AT(0x008336f0)
t_external_string const k_brush_layer_depth_range_error(get_table_key("brush_layer_depth_range_error"));

DATA_AT(0x00832e98)
t_external_string const k_brush_layer_extend_amount_range_error(get_table_key("brush_layer_extend_amount_range_error"));

DATA_AT(0x00832b38)
t_external_string const k_brush_not_named_error(get_table_key("brush_not_named_error"));

DATA_AT(0x008332b8)
t_external_string const k_campaign_file_invalid_fmt_str(get_table_key("campaign_file_invalid"));

DATA_AT(0x00833210)
t_external_string const k_campaign_properties_title(get_table_key("campaign_properties_title"));

DATA_AT(0x00832370)
t_external_string const k_cant_edit_object_str(get_table_key("cant_edit_object"));

DATA_AT(0x00834278)
t_external_string const k_context_menu_delete_str(get_table_key("delete.context_menu"));

DATA_AT(0x00833f00)
t_external_string const k_context_menu_properties_str(get_table_key("properties.context_menu"));

DATA_AT(0x00832490)
t_external_string const k_context_menu_weight_str(get_table_key("weight.context_menu"));

DATA_AT(0x00833af8)
t_external_string const k_caption_create_second_level_str(get_table_key("caption_create_second_level_str"));

DATA_AT(0x00832298)
t_external_string const k_caption_destroy_second_level_str(get_table_key("caption_destroy_second_level_str"));

DATA_AT(0x00833648)
t_external_string const k_copied_obstacle_brush_name(get_table_key("copied_obstacle_brush_name"));

DATA_AT(0x00832760)
t_external_string const k_creatures_with_artifacts_fmt_str(get_table_key("creatures_with_artifacts"));

DATA_AT(0x00833c60)
t_external_string const k_delete_obstacle_brush_confirm(get_table_key("delete_obstacle_brush_confirm"));

DATA_AT(0x008338d0)
t_external_string const k_edit_carryin_caption(get_table_key("campaign.edit_carryin_caption"));

DATA_AT(0x00832f28)
t_external_string const k_edit_carryin_title(get_table_key("campaign.edit_carryin_title"));

DATA_AT(0x00832238)
t_external_string const k_empty_slot_str(get_table_key("empty_slot"));

DATA_AT(0x00832a60)
t_external_string const k_enter_string_min_max_error(get_table_key("enter_string_min_max_error"));

DATA_AT(0x00833c18)
t_external_string const k_enter_weight_title(get_table_key("obstacle_brush.enter_weight_title"));

DATA_AT(0x00833870)
t_external_string const k_enter_weight_text(get_table_key("obstacle_brush.enter_weight_text"));

DATA_AT(0x00834638)
t_external_string const k_error_campaign_max_human_positions_range_str(get_table_key("campaign.error_max_human_positions_range"));

DATA_AT(0x008325e0)
t_external_string const k_error_campaign_max_less_than_choices_str(get_table_key("campaign.error_max_less_than_choices"));

DATA_AT(0x00834410)
t_external_string const k_error_campaign_no_choice_text_str(get_table_key("campaign.error_no_choice_text"));

DATA_AT(0x00833db0)
t_external_string const k_error_campaign_no_carryin_names_str(get_table_key("campaign.error_no_carryin_names"));

DATA_AT(0x00833c90)
t_external_string const k_error_campaign_no_choice_portrait_str(get_table_key("campaign.error_no_choice_portrait"));

DATA_AT(0x00832358)
t_external_string const k_error_campaign_no_name_str(get_table_key("campaign.error_no_name"));

DATA_AT(0x00832658)
t_external_string const k_error_campaign_not_enough_choices_str(get_table_key("campaign.error_not_enough_choices"));

DATA_AT(0x00832808)
t_external_string const k_error_map_no_loss_condition_str(get_table_key("map_properties_winloss.error_no_loss_condition"));

DATA_AT(0x00834758)
t_external_string const k_error_map_no_victory_condition_str(get_table_key("map_properties_winloss.error_no_victory_condition"));

DATA_AT(0x00832748)
t_external_string const k_error_obelisk_needed_too_high_str(get_table_key("Error Obelisk Needed Too High"));

DATA_AT(0x008340c8)
t_external_string const k_error_obelisk_needed_too_low_str(get_table_key("Error Obelisk Needed Too Low"));

DATA_AT(0x008338a0)
t_external_string const k_error_obelisk_no_reward_str(get_table_key("Error Obelisk No Reward"));

DATA_AT(0x008342a8)
t_external_string const k_error_player_max_level_too_low_str(get_table_key("player_properties.error_max_level_too_low"));

DATA_AT(0x00833d08)
t_external_string const k_error_player_no_humans_str(get_table_key("player_properties.error_no_humans"));

DATA_AT(0x00834698)
t_external_string const k_error_rereading_default_obstacle_brushes(get_table_key("error_rereading_default_obstacle_brushes"));

DATA_AT(0x00832568)
t_external_string const k_error_saving_obstacle_brushes(get_table_key("error_saving_obstacle_brushes"));

DATA_AT(0x008323a0)
t_external_string const k_failed_to_load_campaign_file_str(get_table_key("failed_to_load_campaign_file"));

DATA_AT(0x00833720)
t_external_string const k_failed_to_paint_obstacles_warning(get_table_key("failed_to_paint_obstacles_warning"));

DATA_AT(0x008345f0)
t_external_string const k_failed_to_register_clipboard_format_str(get_table_key("failed_to_register_clipboard_format"));

DATA_AT(0x008345a8)
t_external_string const k_failed_to_save_campaign_file_fmt_str(get_table_key("failed_to_save_campaign_file"));

DATA_AT(0x00834068)
t_external_string const k_failed_to_save_campaign_file_str(get_table_key("failed_to_save_unnamed_campaign_file"));

DATA_AT(0x008340e0)
t_external_string const k_female_str(get_table_key("female"));

DATA_AT(0x00834080)
t_external_string const k_garrison_event_begin_combat_str(get_table_key("garrison_event.begin_combat"));

DATA_AT(0x00832af0)
t_external_string const k_garrison_event_lose_combat_str(get_table_key("garrison_event.lose_combat"));

DATA_AT(0x00833ae0)
t_external_string const k_garrison_event_win_combat_str(get_table_key("garrison_event.win_combat"));

DATA_AT(0x00833600)
t_external_string const k_garrison_event_entered_str(get_table_key("garrison_event.entered"));

DATA_AT(0x008324c0)
t_external_string const k_gray_player_name_str(get_table_key("gray_player_name"));

DATA_AT(0x00833de0)
t_external_string const k_hero_str(get_table_key("hero"));

DATA_AT(0x00833138)
t_external_string const k_hero_level_fmt_str(get_table_key("hero_level"));

DATA_AT(0x00834368)
t_external_string const k_incorrect_campaign_version_str(get_table_key("incorrect_campaign_file_version"));

DATA_AT(0x00832730)
t_external_string const k_leveled_hero_fmt_str(get_table_key("leveled_hero"));

DATA_AT(0x00832478)
t_external_string const k_male_str(get_table_key("male"));

DATA_AT(0x00832a48)
t_external_string const k_material_reward_create_title_str(get_table_key("Material Reward Create Title"));

DATA_AT(0x008331f8)
t_external_string const k_material_reward_edit_title_str(get_table_key("Material Reward Edit Title"));

DATA_AT(0x00832328)
t_external_string const k_menu_group_name_str(get_table_key("menu_group_name"));

DATA_AT(0x00833d80)
t_external_string const k_mini_map_caption_str(get_table_key("mini_map_caption"));

DATA_AT(0x00834248)
t_external_string const k_move_layer_text(get_table_key("move_layer_text"));

DATA_AT(0x00833378)
t_external_string const k_move_layer_title(get_table_key("move_layer_title"));

DATA_AT(0x00832ad8)
t_external_string const k_multiple_artifacts_fmt_str(get_table_key("multiple_artifacts"));

DATA_AT(0x00834518)
t_external_string const k_named_hero_fmt_str(get_table_key("named_hero"));

DATA_AT(0x00832850)
t_external_string const k_new_campaign_name(get_table_key("new_campaign_name"));

DATA_AT(0x008334f8)
t_external_string const k_new_carryin_caption(get_table_key("campaign.new_carryin_caption"));

DATA_AT(0x00833618)
t_external_string const k_new_carryin_title(get_table_key("campaign.new_carryin_title"));

DATA_AT(0x00832868)
t_external_string const k_new_stack_menu_creature_str(get_table_key("creature.new_stack_menu"));

DATA_AT(0x00832ac0)
t_external_string const k_new_stack_menu_hero_str(get_table_key("hero.new_stack_menu"));

DATA_AT(0x00832610)
t_external_string const k_no_more_artifacts_for_ai_importance_str(get_table_key("no_more_artifacts_for_ai_importance"));

DATA_AT(0x00832898)
t_external_string const k_no_players_str(get_table_key("player_properties.no_players_message"));

DATA_AT(0x008322f8)
t_external_string const k_obelisk_object_message_str(get_table_key("obelisk object message"));

DATA_AT(0x00833be8)
t_external_string const k_obelisk_object_message_title_str(get_table_key("obelisk object message title"));

DATA_AT(0x00833888)
t_external_string const k_obelisk_reward_material_format_str(get_table_key("Obelisk Reward Material Format"));

DATA_AT(0x00832778)
t_external_string const k_obelisk_reward_multiple_artifacts_format_str(get_table_key("Obelisk Reward Multiple Artifacts Format"));

DATA_AT(0x00833570)
t_external_string const k_obelisk_reward_one_artifact_format_str(get_table_key("Obelisk Reward One Artifact Format"));

DATA_AT(0x008343b0)
t_external_string const k_object_properties_fmt_str(get_table_key("object_properties"));

DATA_AT(0x008330f0)
t_external_string const k_obstacle_brush_overwrite_existing(get_table_key("obstacle_brush_overwrite_existing"));

DATA_AT(0x00833300)
t_external_string const k_one_artifact_str(get_table_key("one_artifact"));

DATA_AT(0x00833cc0)
t_external_string const k_palette_group_listbox_str(get_table_key("palette_group_listbox"));

DATA_AT(0x00832f88)
t_external_string const k_palette_listbox_str(get_table_key("palette_listbox"));

DATA_AT(0x00833a98)
t_external_string const k_player_name_fmt_str(get_table_key("player_name"));

DATA_AT(0x00833150)
t_external_string const k_query_create_second_level_str(get_table_key("query_create_second_level_str"));

DATA_AT(0x00832340)
t_external_string const k_query_destroy_second_level_str(get_table_key("query_destroy_second_level_str"));

DATA_AT(0x008343f8)
t_external_string const k_random_str(get_table_key("random"));

DATA_AT(0x008324d8)
t_external_string const k_road_eraser_str(get_table_key("road_eraser"));

DATA_AT(0x00832fb8)
t_external_string const k_rock_terrain_eraser_str(get_table_key("rock_terrain_eraser"));

DATA_AT(0x00833690)
t_external_string const k_secondary_skill_fmt_str(get_table_key("secondary_skill"));

DATA_AT(0x00834200)
t_external_string const k_sexed_hero_fmt_str(get_table_key("sexed_hero"));

DATA_AT(0x00833798)
t_external_string const k_splash_window_message_str(get_table_key("splash_window_message"));

DATA_AT(0x00832700)
t_external_string const k_standard_button_group_name_str(get_table_key("standard_button_group_name"));

DATA_AT(0x00833e58)
t_external_string const k_standard_toolbar_str(get_table_key("standard_toolbar"));

DATA_AT(0x00833fd8)
t_external_string const k_tool_options_caption_str(get_table_key("tool_options_caption"));

DATA_AT(0x00833288)
t_external_string const k_town_alignment_fmt_str(get_table_key("town_alignment"));

DATA_AT(0x008337c8)
t_external_string const k_unknown_str(get_table_key("unknown"));

DATA_AT(0x00834290)
t_external_string const k_unlimited_str(get_table_key("unlimited"));

DATA_AT(0x00834458)
t_external_string const k_script_no_op_description_str(get_table_key("script_no_op_description_str"));

DATA_AT(0x00832ee0)
t_external_string const k_script_lose_description_fmt_str(get_table_key("script_lose_description_fmt_str"));

DATA_AT(0x008329b8)
t_external_string const k_script_remove_script_description_str(get_table_key("script_remove_script_description_str"));

DATA_AT(0x00834860)
t_external_string const k_script_win_description_fmt_str(get_table_key("script_win_description_fmt_str"));

DATA_AT(0x00832cb8)
t_external_string const k_script_if_then_fmt_str(get_table_key("script_if_then_fmt_str"));

DATA_AT(0x00833a80)
t_external_string const k_script_else_str(get_table_key("script_else_str"));

DATA_AT(0x008335e8)
t_external_string const k_script_question_description_fmt_str(get_table_key("script_question_description_fmt_str"));

DATA_AT(0x00832988)
t_external_string const k_script_set_variable_description_fmt_str(get_table_key("script_set_variable_description_fmt_str"));

DATA_AT(0x00834578)
t_external_string const k_script_set_loss_condition_text_description_fmt_str(get_table_key("script_set_loss_condition_text_description_fmt_str"));

DATA_AT(0x008326d0)
t_external_string const k_script_set_victory_condition_text_description_fmt_str(get_table_key("script_set_victory_condition_text_description_fmt_str"));

DATA_AT(0x008344d0)
t_external_string const k_script_clear_loss_condition_text_description_fmt_str(get_table_key("script_clear_loss_condition_text_description_fmt_str"));

DATA_AT(0x008344b8)
t_external_string const k_script_clear_victory_condition_text_description_fmt_str(get_table_key("script_clear_victory_condition_text_description_fmt_str"));

DATA_AT(0x00834260)
t_external_string const k_script_disable_std_victory_condition_description_fmt_str(get_table_key("script_disable_std_victory_condition_description_fmt_str"));

DATA_AT(0x00834008)
t_external_string const k_script_display_text_description_fmt_str(get_table_key("script_display_text_description_fmt_str"));

DATA_AT(0x00833ab0)
t_external_string const k_script_enable_std_victory_condition_description_fmt_str(get_table_key("script_enable_std_victory_condition_description_fmt_str"));

DATA_AT(0x00832670)
t_external_string const k_script_give_artifacts_description_fmt_str(get_table_key("script_give_artifacts_description_fmt_str"));

DATA_AT(0x008332a0)
t_external_string const k_script_take_artifacts_description_fmt_str(get_table_key("script_take_artifacts_description_fmt_str"));

DATA_AT(0x00832ef8)
t_external_string const k_script_adjust_hero_attribute_description_fmt_str(get_table_key("script_adjust_hero_attribute_description_fmt_str"));

DATA_AT(0x008335d0)
t_external_string const k_script_adjust_cur_spell_points_description_fmt_str(get_table_key("script_adjust_cur_spell_points_description_fmt_str"));

DATA_AT(0x00833360)
t_external_string const k_script_increase_experience_description_fmt_str(get_table_key("script_increase_experience_description_fmt_str"));

DATA_AT(0x00833d20)
t_external_string const k_script_increase_experience_level_description_fmt_str(get_table_key("script_increase_experience_level_description_fmt_str"));

DATA_AT(0x00834788)
t_external_string const k_script_adjust_luck_or_morale_description_fmt_str(get_table_key("script_adjust_luck_or_morale_description_fmt_str"));

DATA_AT(0x00833348)
t_external_string const k_increase_str(get_table_key("increase_str"));

DATA_AT(0x00832640)
t_external_string const k_decrease_str(get_table_key("decrease_str"));

DATA_AT(0x008321c0)
t_external_string const k_script_adjust_attribute_permanently_str(get_table_key("script_adjust_attribute_permanently_str"));

DATA_AT(0x00834650)
t_external_string const k_script_adjust_attribute_temporarily_str(get_table_key("script_adjust_attribute_temporarily_str"));

DATA_AT(0x00832388)
t_external_string const k_luck_str(get_table_key("luck_str"));

DATA_AT(0x00834380)
t_external_string const k_morale_str(get_table_key("morale_str"));

DATA_AT(0x00833a38)
t_external_string const k_script_give_materials_description_fmt_str(get_table_key("script_give_materials_description_fmt_str"));

DATA_AT(0x00833e40)
t_external_string const k_script_take_materials_description_fmt_str(get_table_key("script_take_materials_description_fmt_str"));

DATA_AT(0x00833708)
t_external_string const k_script_give_spell_description_fmt_str(get_table_key("script_give_spell_description_fmt_str"));

DATA_AT(0x00832eb0)
t_external_string const k_script_increase_cur_movement_description_fmt_str(get_table_key("script_increase_cur_movement_description_fmt_str"));

DATA_AT(0x00833ff0)
t_external_string const k_script_change_owner_description_fmt_str(get_table_key("script_change_owner_description_fmt_str"));

DATA_AT(0x00833ee8)
t_external_string const k_script_increase_skill_description_fmt_str(get_table_key("script_increase_skill_description_fmt_str"));

DATA_AT(0x008345c0)
t_external_string const k_script_give_skill_description_fmt_str(get_table_key("script_give_skill_description_fmt_str"));

DATA_AT(0x00834470)
t_external_string const k_script_give_creatures_description_fmt_str(get_table_key("script_give_creatures_description_fmt_str"));

DATA_AT(0x00833738)
t_external_string const k_script_take_creatures_description_fmt_str(get_table_key("script_take_creatures_description_fmt_str"));

DATA_AT(0x00833768)
t_external_string const k_script_delete_adv_objects_description_fmt_str(get_table_key("script_delete_adv_objects_description_fmt_str"));

DATA_AT(0x00834038)
t_external_string const k_script_trigger_event_description_fmt_str(get_table_key("script_trigger_event_description_fmt_str"));

DATA_AT(0x00833f48)
t_external_string const k_script_decrease_population_description_fmt_str(get_table_key("script_decrease_population_description_fmt_str"));

DATA_AT(0x00832c28)
t_external_string const k_script_increase_population_description_fmt_str(get_table_key("script_increase_population_description_fmt_str"));

DATA_AT(0x00832c40)
t_external_string const k_script_build_building_description_fmt_str(get_table_key("script_build_building_description_fmt_str"));

DATA_AT(0x008340b0)
t_external_string const k_script_combat_description_fmt_str(get_table_key("script_combat_description_fmt_str"));

DATA_AT(0x008331b0)
t_external_string const k_script_remove_this_adv_object_description_str(get_table_key("script_remove_this_adv_object_description_str"));

DATA_AT(0x008322b0)
t_external_string const k_script_set_loss_message_description_fmt_str(get_table_key("script_set_loss_message_description_fmt_str"));

DATA_AT(0x00834530)
t_external_string const k_script_set_victory_message_description_fmt_str(get_table_key("script_set_victory_message_description_fmt_str"));

DATA_AT(0x008342f0)
t_external_string const k_script_clear_loss_message_description_fmt_str(get_table_key("script_clear_loss_message_description_fmt_str"));

DATA_AT(0x00833e10)
t_external_string const k_script_clear_victory_message_description_fmt_str(get_table_key("script_clear_victory_message_description_fmt_str"));

DATA_AT(0x00832fe8)
t_external_string const k_script_true_description_str(get_table_key("script_true_description_str"));

DATA_AT(0x00833eb8)
t_external_string const k_script_false_description_str(get_table_key("script_false_description_str"));

DATA_AT(0x00834170)
t_external_string const k_script_and_description_str(get_table_key("script_and_description_str"));

DATA_AT(0x008347e8)
t_external_string const k_script_or_description_str(get_table_key("script_or_description_str"));

DATA_AT(0x00833270)
t_external_string const k_script_not_description_str(get_table_key("script_not_description_str"));

DATA_AT(0x00833318)
t_external_string const k_script_day_description_str(get_table_key("script_day_description_str"));

DATA_AT(0x00834680)
t_external_string const k_script_day_of_week_description_str(get_table_key("script_day_of_week_description_str"));

DATA_AT(0x00833030)
t_external_string const k_script_week_description_str(get_table_key("script_week_description_str"));

DATA_AT(0x00832f58)
t_external_string const k_script_week_of_month_description_str(get_table_key("script_week_of_month_description_str"));

DATA_AT(0x00833a08)
t_external_string const k_script_month_description_str(get_table_key("script_month_description_str"));

DATA_AT(0x00832688)
t_external_string const k_script_remainder_description_str(get_table_key("script_remainder_description_str"));

DATA_AT(0x008329a0)
t_external_string const k_script_random_number_description_fmt_str(get_table_key("script_random_number_description_fmt_str"));

DATA_AT(0x00833b10)
t_external_string const k_script_can_give_skill_description_fmt_str(get_table_key("script_can_give_skill_description_fmt_str"));

DATA_AT(0x00832ec8)
t_external_string const k_script_player_is_computer_description_fmt_str(get_table_key("script_player_is_computer_description_fmt_str"));

DATA_AT(0x00832598)
t_external_string const k_script_player_is_eliminated_description_fmt_str(get_table_key("script_player_is_eliminated_description_fmt_str"));

DATA_AT(0x00833fa8)
t_external_string const k_script_player_is_human_description_fmt_str(get_table_key("script_player_is_human_description_fmt_str"));

DATA_AT(0x00834140)
t_external_string const k_script_player_is_alignment_description_fmt_str(get_table_key("script_player_is_alignment_description_fmt_str"));

DATA_AT(0x008336a8)
t_external_string const k_script_player_is_color_description_fmt_str(get_table_key("script_player_is_color_description_fmt_str"));

DATA_AT(0x008336c0)
t_external_string const k_script_player_owns_hero_description_fmt_str(get_table_key("script_player_owns_hero_description_fmt_str"));

DATA_AT(0x008335a0)
t_external_string const k_script_player_owns_town_description_fmt_str(get_table_key("script_player_owns_town_description_fmt_str"));

DATA_AT(0x00832e08)
t_external_string const k_script_creatures_in_army_description_fmt_str(get_table_key("script_creatures_in_army_description_fmt_str"));

DATA_AT(0x00832418)
t_external_string const k_script_hero_experience_level_description_fmt_str(get_table_key("script_hero_experience_level_description_fmt_str"));

DATA_AT(0x00832e38)
t_external_string const k_script_hero_skill_mastery_description_fmt_str(get_table_key("script_hero_skill_mastery_description_fmt_str"));

DATA_AT(0x00833750)
t_external_string const k_script_material_quantity_description_fmt_str(get_table_key("script_material_quantity_description_fmt_str"));

DATA_AT(0x00833468)
t_external_string const k_script_hero_is_dead_description_fmt_str(get_table_key("script_hero_is_dead_description_fmt_str"));

DATA_AT(0x008331e0)
t_external_string const k_script_hero_is_imprisoned_description_fmt_str(get_table_key("script_hero_is_imprisoned_description_fmt_str"));

DATA_AT(0x008328e0)
t_external_string const k_script_has_artifact_description_fmt_str(get_table_key("script_has_artifact_description_fmt_str"));

DATA_AT(0x00833cd8)
t_external_string const k_script_army_has_alignment_description_fmt_str(get_table_key("script_army_has_alignment_description_fmt_str"));

DATA_AT(0x008324f0)
t_external_string const k_script_army_has_hero_description_fmt_str(get_table_key("script_army_has_hero_description_fmt_str"));

DATA_AT(0x008329e8)
t_external_string const k_script_total_creatures_in_army_description_fmt_str(get_table_key("script_total_creatures_in_army_description_fmt_str"));

DATA_AT(0x00833408)
t_external_string const k_script_total_heroes_in_army_description_fmt_str(get_table_key("script_total_heroes_in_army_description_fmt_str"));

DATA_AT(0x008343c8)
t_external_string const k_script_player_number_description_fmt_str(get_table_key("script_player_number_description_fmt_str"));

DATA_AT(0x00832928)
t_external_string const k_invalid_script_variable_name_str(get_table_key("invalid_script_variable_name_str"));

DATA_AT(0x008341e8)
t_external_string const k_invalid_script_hero_name_str(get_table_key("invalid_script_hero_name_str"));

DATA_AT(0x00832550)
t_external_string const k_invalid_script_town_name_str(get_table_key("invalid_script_town_name_str"));

DATA_AT(0x008322e0)
t_external_string const k_script_action_requires_at_least_one_artifact_str(get_table_key("script_action_requires_at_least_one_artifact_str"));

DATA_AT(0x00832fa0)
t_external_string const k_script_action_requires_at_least_one_material_str(get_table_key("script_action_requires_at_least_one_material_str"));

DATA_AT(0x00833e70)
t_external_string const k_script_action_requires_at_least_one_stack_str(get_table_key("script_action_requires_at_least_one_stack_str"));

DATA_AT(0x008334c8)
t_external_string const k_script_numeric_creatures_in_army_str(get_table_key("script_numeric_creatures_in_army_str"));

DATA_AT(0x00833228)
t_external_string const k_script_numeric_day_str(get_table_key("script_numeric_day_str"));

DATA_AT(0x008326a0)
t_external_string const k_script_numeric_day_of_week_str(get_table_key("script_numeric_day_of_week_str"));

DATA_AT(0x008346c8)
t_external_string const k_script_numeric_divided_by_str(get_table_key("script_numeric_divided_by_str"));

DATA_AT(0x00833978)
t_external_string const k_script_numeric_hero_experience_level_str(get_table_key("script_numeric_hero_experience_level_str"));

DATA_AT(0x008330d8)
t_external_string const k_script_numeric_hero_skill_mastery_str(get_table_key("script_numeric_hero_skill_mastery_str"));

DATA_AT(0x00833960)
t_external_string const k_script_numeric_literal_str(get_table_key("script_numeric_literal_str"));

DATA_AT(0x00832df0)
t_external_string const k_script_numeric_material_quantity_str(get_table_key("script_numeric_material_quantity_str"));

DATA_AT(0x00832a00)
t_external_string const k_script_numeric_minus_str(get_table_key("script_numeric_minus_str"));

DATA_AT(0x008328b0)
t_external_string const k_script_numeric_month_str(get_table_key("script_numeric_month_str"));

DATA_AT(0x00832b20)
t_external_string const k_script_numeric_negate_str(get_table_key("script_numeric_negate_str"));

DATA_AT(0x00832310)
t_external_string const k_script_numeric_player_number_str(get_table_key("script_numeric_player_number_str"));

DATA_AT(0x00834230)
t_external_string const k_script_numeric_plus_str(get_table_key("script_numeric_plus_str"));

DATA_AT(0x00833900)
t_external_string const k_script_numeric_random_str(get_table_key("script_numeric_random_str"));

DATA_AT(0x00833f18)
t_external_string const k_script_numeric_remainder_str(get_table_key("script_numeric_remainder_str"));

DATA_AT(0x008324a8)
t_external_string const k_script_numeric_times_str(get_table_key("script_numeric_times_str"));

DATA_AT(0x00832f70)
t_external_string const k_script_numeric_total_creatures_in_army_str(get_table_key("script_numeric_total_creatures_in_army_str"));

DATA_AT(0x00834620)
t_external_string const k_script_numeric_total_heroes_in_army_str(get_table_key("script_numeric_total_heroes_in_army_str"));

DATA_AT(0x00832ca0)
t_external_string const k_script_numeric_variable_str(get_table_key("script_numeric_variable_str"));

DATA_AT(0x00833dc8)
t_external_string const k_script_numeric_week_str(get_table_key("script_numeric_week_str"));

DATA_AT(0x00833e88)
t_external_string const k_script_numeric_week_of_month_str(get_table_key("script_numeric_week_of_month_str"));

DATA_AT(0x008346b0)
t_external_string const k_script_boolean_and_str(get_table_key("script_boolean_and_str"));

DATA_AT(0x00834218)
t_external_string const k_script_boolean_army_has_alignment_str(get_table_key("script_boolean_army_has_alignment_str"));

DATA_AT(0x00833330)
t_external_string const k_script_boolean_army_has_hero_str(get_table_key("script_boolean_army_has_hero_str"));

DATA_AT(0x008343e0)
t_external_string const k_script_boolean_can_give_skill_str(get_table_key("script_boolean_can_give_skill_str"));

DATA_AT(0x00834770)
t_external_string const k_script_boolean_equals_str(get_table_key("script_boolean_equals_str"));

DATA_AT(0x00832bb0)
t_external_string const k_script_boolean_false_str(get_table_key("script_boolean_false_str"));

DATA_AT(0x00833f90)
t_external_string const k_script_boolean_greater_than_str(get_table_key("script_boolean_greater_than_str"));

DATA_AT(0x00832400)
t_external_string const k_script_boolean_greater_than_or_equals_str(get_table_key("script_boolean_greater_than_or_equals_str"));

DATA_AT(0x00833588)
t_external_string const k_script_boolean_has_artifact_str(get_table_key("script_boolean_has_artifact_str"));

DATA_AT(0x00832c10)
t_external_string const k_script_boolean_hero_is_dead_str(get_table_key("script_boolean_hero_is_dead_str"));

DATA_AT(0x008330a8)
t_external_string const k_script_boolean_hero_is_imprisoned_str(get_table_key("script_boolean_hero_is_imprisoned_str"));

DATA_AT(0x008337b0)
t_external_string const k_script_boolean_less_than_str(get_table_key("script_boolean_less_than_str"));

DATA_AT(0x00833528)
t_external_string const k_script_boolean_less_than_or_equals_str(get_table_key("script_boolean_less_than_or_equals_str"));

DATA_AT(0x00832718)
t_external_string const k_script_boolean_not_str(get_table_key("script_boolean_not_str"));

DATA_AT(0x00832cd0)
t_external_string const k_script_boolean_or_str(get_table_key("script_boolean_or_str"));

DATA_AT(0x008347d0)
t_external_string const k_script_boolean_player_is_alignment_str(get_table_key("script_boolean_player_is_alignment_str"));

DATA_AT(0x008332e8)
t_external_string const k_script_boolean_player_is_color_str(get_table_key("script_boolean_player_is_color_str"));

DATA_AT(0x008339f0)
t_external_string const k_script_boolean_player_is_computer_str(get_table_key("script_boolean_player_is_computer_str"));

DATA_AT(0x00833e28)
t_external_string const k_script_boolean_player_is_eliminated_str(get_table_key("script_boolean_player_is_eliminated_str"));

DATA_AT(0x00833bb8)
t_external_string const k_script_boolean_player_is_human_str(get_table_key("script_boolean_player_is_human_str"));

DATA_AT(0x00833018)
t_external_string const k_script_boolean_player_owns_hero_str(get_table_key("script_boolean_player_owns_hero_str"));

DATA_AT(0x00832c88)
t_external_string const k_script_boolean_player_owns_town_str(get_table_key("script_boolean_player_owns_town_str"));

DATA_AT(0x008345d8)
t_external_string const k_script_boolean_true_str(get_table_key("script_boolean_true_str"));

DATA_AT(0x00832bc8)
t_external_string const k_script_boolean_variable_str(get_table_key("script_boolean_variable_str"));

DATA_AT(0x008327a8)
t_external_string const k_script_stack_target_this_str(get_table_key("script_stack_target_this_str"));

DATA_AT(0x00833cf0)
t_external_string const k_script_stack_target_this_army_str(get_table_key("script_stack_target_this_army_str"));

DATA_AT(0x00832268)
t_external_string const k_script_stack_target_opposing_army_str(get_table_key("script_stack_target_opposing_army_str"));

DATA_AT(0x00832220)
t_external_string const k_script_stack_target_garrison_str(get_table_key("script_stack_target_garrison_str"));

DATA_AT(0x008340f8)
t_external_string const k_script_hero_target_this_str(get_table_key("script_hero_target_this_str"));

DATA_AT(0x00833ea0)
t_external_string const k_script_hero_target_this_army_any_str(get_table_key("script_hero_target_this_army_any_str"));

DATA_AT(0x008338b8)
t_external_string const k_script_hero_target_opposing_army_any_str(get_table_key("script_hero_target_opposing_army_any_str"));

DATA_AT(0x00834338)
t_external_string const k_script_hero_target_garrison_any_str(get_table_key("script_hero_target_garrison_any_str"));

DATA_AT(0x00832a78)
t_external_string const k_script_hero_target_this_army_most_powerful_str(get_table_key("script_hero_target_this_army_most_powerful_str"));

DATA_AT(0x00834398)
t_external_string const k_script_hero_target_opposing_army_most_powerful_str(get_table_key("script_hero_target_opposing_army_most_powerful_str"));

DATA_AT(0x00832538)
t_external_string const k_script_hero_target_garrison_most_powerful_str(get_table_key("script_hero_target_garrison_most_powerful_str"));

DATA_AT(0x00833078)
t_external_string const k_script_hero_target_this_army_least_powerful_str(get_table_key("script_hero_target_this_army_least_powerful_str"));

DATA_AT(0x00832ce8)
t_external_string const k_script_hero_target_opposing_army_least_powerful_str(get_table_key("script_hero_target_opposing_army_least_powerful_str"));

DATA_AT(0x008341b8)
t_external_string const k_script_hero_target_garrison_least_powerful_str(get_table_key("script_hero_target_garrison_least_powerful_str"));

DATA_AT(0x00834098)
t_external_string const k_script_army_target_this_str(get_table_key("script_army_target_this_str"));

DATA_AT(0x00833c48)
t_external_string const k_script_army_target_garrison_str(get_table_key("script_army_target_garrison_str"));

DATA_AT(0x008342c0)
t_external_string const k_script_army_target_opposing_str(get_table_key("script_army_target_opposing_str"));

DATA_AT(0x00832b50)
t_external_string const k_script_player_target_owner_str(get_table_key("script_player_target_owner_str"));

DATA_AT(0x00833b88)
t_external_string const k_script_player_target_current_str(get_table_key("script_player_target_current_str"));

DATA_AT(0x00833498)
t_external_string const k_script_player_target_opposing_str(get_table_key("script_player_target_opposing_str"));

DATA_AT(0x00833f78)
t_external_string const k_script_action_build_building_str(get_table_key("script_action_build_building_str"));

DATA_AT(0x00833630)
t_external_string const k_script_action_change_owner_str(get_table_key("script_action_change_owner_str"));

DATA_AT(0x00832b68)
t_external_string const k_script_action_clear_loss_condition_text_str(get_table_key("script_action_clear_loss_condition_text_str"));

DATA_AT(0x00832c70)
t_external_string const k_script_action_clear_loss_message_str(get_table_key("script_action_clear_loss_message_str"));

DATA_AT(0x008346f8)
t_external_string const k_script_action_clear_victory_condition_text_str(get_table_key("script_action_clear_victory_condition_text_str"));

DATA_AT(0x00832208)
t_external_string const k_script_action_clear_victory_message_str(get_table_key("script_action_clear_victory_message_str"));

DATA_AT(0x008323e8)
t_external_string const k_script_action_combat_str(get_table_key("script_action_combat_str"));

DATA_AT(0x00834188)
t_external_string const k_script_action_conditional_str(get_table_key("script_action_conditional_str"));

DATA_AT(0x00832790)
t_external_string const k_script_action_decrease_cur_spell_points_str(get_table_key("script_action_decrease_cur_spell_points_str"));

DATA_AT(0x00833120)
t_external_string const k_script_action_decrease_damage_str(get_table_key("script_action_decrease_damage_str"));

DATA_AT(0x00833678)
t_external_string const k_script_action_decrease_luck_str(get_table_key("script_action_decrease_luck_str"));

DATA_AT(0x00832d30)
t_external_string const k_script_action_decrease_max_hit_points_str(get_table_key("script_action_decrease_max_hit_points_str"));

DATA_AT(0x00832e80)
t_external_string const k_script_action_decrease_max_spell_points_str(get_table_key("script_action_decrease_max_spell_points_str"));

DATA_AT(0x008330c0)
t_external_string const k_script_action_decrease_morale_str(get_table_key("script_action_decrease_morale_str"));

DATA_AT(0x008333c0)
t_external_string const k_script_action_decrease_population_str(get_table_key("script_action_decrease_population_str"));

DATA_AT(0x00833c78)
t_external_string const k_script_action_decrease_speed_str(get_table_key("script_action_decrease_speed_str"));

DATA_AT(0x00833828)
t_external_string const k_script_action_delete_adv_objects_str(get_table_key("script_action_delete_adv_objects_str"));

DATA_AT(0x00832b98)
t_external_string const k_script_action_disable_std_victory_condition_str(get_table_key("script_action_disable_std_victory_condition_str"));

DATA_AT(0x00833660)
t_external_string const k_script_action_display_text_str(get_table_key("script_action_display_text_str"));

DATA_AT(0x008329d0)
t_external_string const k_script_action_enable_std_victory_condition_str(get_table_key("script_action_enable_std_victory_condition_str"));

DATA_AT(0x008331c8)
t_external_string const k_script_action_give_artifacts_str(get_table_key("script_action_give_artifacts_str"));

DATA_AT(0x00832f10)
t_external_string const k_script_action_give_creatures_str(get_table_key("script_action_give_creatures_str"));

DATA_AT(0x008333a8)
t_external_string const k_script_action_give_materials_str(get_table_key("script_action_give_materials_str"));

DATA_AT(0x008341a0)
t_external_string const k_script_action_give_skill_str(get_table_key("script_action_give_skill_str"));

DATA_AT(0x00834440)
t_external_string const k_script_action_give_spell_str(get_table_key("script_action_give_spell_str"));

DATA_AT(0x00834500)
t_external_string const k_script_action_increase_cur_movement_str(get_table_key("script_action_increase_cur_movement_str"));

DATA_AT(0x008336d8)
t_external_string const k_script_action_increase_cur_spell_points_str(get_table_key("script_action_increase_cur_spell_points_str"));

DATA_AT(0x00832910)
t_external_string const k_script_action_increase_damage_str(get_table_key("script_action_increase_damage_str"));

DATA_AT(0x00834878)
t_external_string const k_script_action_increase_experience_str(get_table_key("script_action_increase_experience_str"));

DATA_AT(0x008332d0)
t_external_string const k_script_action_increase_experience_level_str(get_table_key("script_action_increase_experience_level_str"));

DATA_AT(0x00834020)
t_external_string const k_script_action_increase_luck_str(get_table_key("script_action_increase_luck_str"));

DATA_AT(0x008339d8)
t_external_string const k_script_action_increase_max_hit_points_str(get_table_key("script_action_increase_max_hit_points_str"));

DATA_AT(0x00832b80)
t_external_string const k_script_action_increase_max_spell_points_str(get_table_key("script_action_increase_max_spell_points_str"));

DATA_AT(0x00833198)
t_external_string const k_script_action_increase_morale_str(get_table_key("script_action_increase_morale_str"));

DATA_AT(0x00834428)
t_external_string const k_script_action_increase_population_str(get_table_key("script_action_increase_population_str"));

DATA_AT(0x008326e8)
t_external_string const k_script_action_increase_speed_str(get_table_key("script_action_increase_speed_str"));

DATA_AT(0x00832aa8)
t_external_string const k_script_action_increase_skill_str(get_table_key("script_action_increase_skill_str"));

DATA_AT(0x00832e20)
t_external_string const k_script_action_no_op_str(get_table_key("script_action_no_op_str"));

DATA_AT(0x008323b8)
t_external_string const k_script_action_lose_str(get_table_key("script_action_lose_str"));

DATA_AT(0x00832e50)
t_external_string const k_script_action_question_str(get_table_key("script_action_question_str"));

DATA_AT(0x00832838)
t_external_string const k_script_action_remove_script_str(get_table_key("script_action_remove_script_str"));

DATA_AT(0x00833450)
t_external_string const k_script_action_remove_this_adv_object_str(get_table_key("script_action_remove_this_adv_object_str"));

DATA_AT(0x00833ac8)
t_external_string const k_script_action_sequence_str(get_table_key("script_action_sequence_str"));

DATA_AT(0x00834110)
t_external_string const k_script_action_set_boolean_variable_str(get_table_key("script_action_set_boolean_variable_str"));

DATA_AT(0x00833df8)
t_external_string const k_script_action_set_loss_condition_text_str(get_table_key("script_action_set_loss_condition_text_str"));

DATA_AT(0x00833d50)
t_external_string const k_script_action_set_loss_message_str(get_table_key("script_action_set_loss_message_str"));

DATA_AT(0x008337e0)
t_external_string const k_script_action_set_numeric_variable_str(get_table_key("script_action_set_numeric_variable_str"));

DATA_AT(0x00833b70)
t_external_string const k_script_action_set_victory_condition_text_str(get_table_key("script_action_set_victory_condition_text_str"));

DATA_AT(0x00832b08)
t_external_string const k_script_action_set_victory_message_str(get_table_key("script_action_set_victory_message_str"));

DATA_AT(0x008333d8)
t_external_string const k_script_action_take_artifacts_str(get_table_key("script_action_take_artifacts_str"));

DATA_AT(0x00833b58)
t_external_string const k_script_action_take_creatures_str(get_table_key("script_action_take_creatures_str"));

DATA_AT(0x00832940)
t_external_string const k_script_action_take_materials_str(get_table_key("script_action_take_materials_str"));

DATA_AT(0x00832a30)
t_external_string const k_script_action_trigger_event_str(get_table_key("script_action_trigger_event_str"));

DATA_AT(0x00833048)
t_external_string const k_script_action_win_str(get_table_key("script_action_win_str"));

DATA_AT(0x008347a0)
t_external_string const k_timed_event_description_fmt_str(get_table_key("timed_event_description_fmt_str"));

DATA_AT(0x00832a18)
t_external_string const k_none_str(get_table_key("none_str"));

DATA_AT(0x00832580)
t_external_string const k_event_category_built_in_str(get_table_key("event_category_built_in_str"));

DATA_AT(0x008347b8)
t_external_string const k_event_category_timed_str(get_table_key("event_category_timed_str"));

DATA_AT(0x008339a8)
t_external_string const k_event_category_triggerable_str(get_table_key("event_category_triggerable_str"));

DATA_AT(0x008335b8)
t_external_string const k_event_category_continuous_str(get_table_key("event_category_continuous_str"));

DATA_AT(0x00833090)
t_external_string const k_event_category_placed_str(get_table_key("event_category_placed_str"));

DATA_AT(0x00833f60)
t_external_string const k_export_brush_filter_name(get_table_key("export_brush_filter_name"));

DATA_AT(0x008327d8)
t_external_string const k_hero_event_begin_combat_str(get_table_key("hero_event_begin_combat_str"));

DATA_AT(0x00833258)
t_external_string const k_hero_event_lose_combat_str(get_table_key("hero_event_lose_combat_str"));

DATA_AT(0x00833438)
t_external_string const k_hero_event_win_combat_str(get_table_key("hero_event_win_combat_str"));

DATA_AT(0x00833ca8)
t_external_string const k_town_event_begin_combat_str(get_table_key("town_event_begin_combat_str"));

DATA_AT(0x008326b8)
t_external_string const k_town_event_lose_combat_str(get_table_key("town_event_lose_combat_str"));

DATA_AT(0x00833918)
t_external_string const k_town_event_win_combat_str(get_table_key("town_event_win_combat_str"));

DATA_AT(0x008333f0)
t_external_string const k_town_event_entered_str(get_table_key("town_event_entered_str"));

DATA_AT(0x00833bd0)
t_external_string const k_hero_attribute_damage_name_str(get_table_key("hero_attribute_damage_name_str"));

DATA_AT(0x00834800)
t_external_string const k_hero_attribute_max_hit_points_name_str(get_table_key("hero_attribute_max_hit_points_name_str"));

DATA_AT(0x00834128)
t_external_string const k_hero_attribute_speed_name_str(get_table_key("hero_attribute_speed_name_str"));

DATA_AT(0x00832460)
t_external_string const k_hero_attribute_max_spell_points_name_str(get_table_key("hero_attribute_max_spell_points_name_str"));

DATA_AT(0x00834608)
t_external_string const k_map_properties_str(get_table_key("map_properties_str"));

DATA_AT(0x00834488)
t_external_string const k_row_coordinate_label_str(get_table_key("row_coordinate_label_str"));

DATA_AT(0x00832e68)
t_external_string const k_column_coordinate_label_str(get_table_key("column_coordinate_label_str"));

DATA_AT(0x00832da8)
t_external_string const k_level_coordinate_label_str(get_table_key("level_coordinate_label_str"));

DATA_AT(0x00832d18)
t_external_string const k_random_town_village_hall_str(get_table_key("random_town_village_hall_str"));

DATA_AT(0x00834668)
t_external_string const k_random_town_hall_str(get_table_key("random_town_hall_str"));

DATA_AT(0x008327f0)
t_external_string const k_random_town_city_hall_str(get_table_key("random_town_city_hall_str"));

DATA_AT(0x00832508)
t_external_string const k_random_town_fort_str(get_table_key("random_town_fort_str"));

DATA_AT(0x00833840)
t_external_string const k_random_town_citadel_str(get_table_key("random_town_citadel_str"));

DATA_AT(0x00832d60)
t_external_string const k_random_town_castle_str(get_table_key("random_town_castle_str"));

DATA_AT(0x00832fd0)
t_external_string const k_random_town_shipyard_str(get_table_key("random_town_shipyard_str"));

DATA_AT(0x00833810)
t_external_string const k_random_town_caravan_str(get_table_key("random_town_caravan_str"));

DATA_AT(0x00834050)
t_external_string const k_random_town_prison_str(get_table_key("random_town_prison_str"));

DATA_AT(0x00833b40)
t_external_string const k_random_town_tavern_str(get_table_key("random_town_tavern_str"));

DATA_AT(0x00834320)
t_external_string const k_random_town_blacksmith_str(get_table_key("random_town_blacksmith_str"));

DATA_AT(0x00833540)
t_external_string const k_random_town_grail_str(get_table_key("random_town_grail_str"));

DATA_AT(0x00834158)
t_external_string const k_random_town_dwelling_1_str(get_table_key("random_town_dwelling_1_str"));

DATA_AT(0x00833a68)
t_external_string const k_random_town_dwelling_2_str(get_table_key("random_town_dwelling_2_str"));

DATA_AT(0x008327c0)
t_external_string const k_random_town_dwelling_3_str(get_table_key("random_town_dwelling_3_str"));

DATA_AT(0x00834350)
t_external_string const k_random_town_dwelling_4_str(get_table_key("random_town_dwelling_4_str"));

DATA_AT(0x00833c30)
t_external_string const k_random_town_dwelling_5_str(get_table_key("random_town_dwelling_5_str"));

DATA_AT(0x00833420)
t_external_string const k_random_town_dwelling_6_str(get_table_key("random_town_dwelling_6_str"));

DATA_AT(0x00832880)
t_external_string const k_random_town_dwelling_7_str(get_table_key("random_town_dwelling_7_str"));

DATA_AT(0x00834710)
t_external_string const k_random_town_dwelling_8_str(get_table_key("random_town_dwelling_8_str"));

DATA_AT(0x00832178)
t_external_string const k_random_town_mage_guild_1_str(get_table_key("random_town_mage_guild_1_str"));

DATA_AT(0x00833f30)
t_external_string const k_random_town_mage_guild_2_str(get_table_key("random_town_mage_guild_2_str"));

DATA_AT(0x00833390)
t_external_string const k_random_town_mage_guild_3_str(get_table_key("random_town_mage_guild_3_str"));

DATA_AT(0x008328c8)
t_external_string const k_random_town_mage_guild_4_str(get_table_key("random_town_mage_guild_4_str"));

DATA_AT(0x00834308)
t_external_string const k_random_town_mage_guild_5_str(get_table_key("random_town_mage_guild_5_str"));

DATA_AT(0x00833108)
t_external_string const k_random_town_library_1_str(get_table_key("random_town_library_1_str"));

DATA_AT(0x008325c8)
t_external_string const k_random_town_library_2_str(get_table_key("random_town_library_2_str"));

DATA_AT(0x00833a50)
t_external_string const k_reset_brush_confirm(get_table_key("reset_brush_confirm"));

DATA_AT(0x008321a8)
t_external_string const k_script_combat_target_tab_label_str(get_table_key("script_combat_target_tab_label_str"));

DATA_AT(0x008346e0)
t_external_string const k_script_combat_troops_tab_label_str(get_table_key("script_combat_troops_tab_label_str"));

DATA_AT(0x00832f40)
t_external_string const k_script_combat_subaction_tab_label_str(get_table_key("script_combat_subaction_tab_label_str"));

DATA_AT(0x00833510)
t_external_string const k_default_timed_event_name_str(get_table_key("default_timed_event_name_str"));

DATA_AT(0x008325f8)
t_external_string const k_default_triggerable_event_name_str(get_table_key("default_triggerable_event_name_str"));

DATA_AT(0x00834548)
t_external_string const k_default_continuous_event_name_str(get_table_key("default_continuous_event_name_str"));

DATA_AT(0x00832628)
t_external_string const k_default_placed_event_name_str(get_table_key("default_placed_event_name_str"));

DATA_AT(0x00833060)
t_external_string const k_built_in_event_type_name_str(get_table_key("built_in_event_type_name_str"));

DATA_AT(0x00833ed0)
t_external_string const k_timed_event_type_name_str(get_table_key("timed_event_type_name_str"));

DATA_AT(0x008323d0)
t_external_string const k_triggerable_event_type_name_str(get_table_key("triggerable_event_type_name_str"));

DATA_AT(0x00832d90)
t_external_string const k_continuous_event_type_name_str(get_table_key("continuous_event_type_name_str"));

DATA_AT(0x00833ba0)
t_external_string const k_placed_event_type_name_str(get_table_key("placed_event_type_name_str"));

DATA_AT(0x00834830)
t_external_string const k_quest_proposal_message_str(get_table_key("quest_proposal_message_str"));

DATA_AT(0x00832430)
t_external_string const k_quest_progress_message_str(get_table_key("quest_progress_message_str"));

DATA_AT(0x00833948)
t_external_string const k_quest_completion_question_str(get_table_key("quest_completion_question_str"));

DATA_AT(0x008337f8)
t_external_string const k_quest_completed_message_str(get_table_key("quest_completed_message_str"));

DATA_AT(0x00832820)
t_external_string const k_triggered_script_str(get_table_key("triggered_script_str"));

DATA_AT(0x008325b0)
t_external_string const k_quest_completion_script_str(get_table_key("quest_completion_script_str"));

DATA_AT(0x00832970)
t_external_string const k_prison_property_title(get_table_key("prison_property_title"));

DATA_AT(0x00834590)
t_external_string const k_army_properties_str(get_table_key("army_properties_str"));

DATA_AT(0x00834818)
t_external_string const k_army_event_begin_combat_str(get_table_key("army_event_begin_combat_str"));

DATA_AT(0x00833fc0)
t_external_string const k_army_event_lose_combat_str(get_table_key("army_event_lose_combat_str"));

DATA_AT(0x00832c58)
t_external_string const k_army_event_win_combat_str(get_table_key("army_event_win_combat_str"));

DATA_AT(0x008321d8)
t_external_string const k_team_player_format_str(get_table_key("team_player_format_str"));

DATA_AT(0x00833a20)
t_external_string const k_file_is_not_single_scenario_fmt_str(get_table_key("file_is_not_single_scenario_fmt_str"));

DATA_AT(0x008322c8)
t_external_string const k_adventure_map_prologue_page_title_str(get_table_key("adventure_map_prologue_page_title_str"));

DATA_AT(0x00833480)
t_external_string const k_adventure_map_epilogue_page_title_str(get_table_key("adventure_map_epilogue_page_title_str"));

DATA_AT(0x00833000)
t_external_string const k_text_file_filter_name_str(get_table_key("text_file_filter_name"));

DATA_AT(0x00832d78)
t_external_string const k_failed_to_import_text_str(get_table_key("failed_to_import_text"));

DATA_AT(0x00832dd8)
t_external_string const k_failed_to_import_text_fmt_str(get_table_key("failed_to_import_text_fmt"));

DATA_AT(0x00834560)
t_external_string const k_edit_hero_mastery_menu_basic_str(get_table_key("basic.edit_hero"));

DATA_AT(0x00832d00)
t_external_string const k_edit_hero_mastery_menu_advanced_str(get_table_key("advanced.edit_hero"));

DATA_AT(0x00833858)
t_external_string const k_edit_hero_mastery_menu_expert_str(get_table_key("expert.edit_hero"));

DATA_AT(0x008341d0)
t_external_string const k_edit_hero_mastery_menu_master_str(get_table_key("master.edit_hero"));

DATA_AT(0x00833180)
t_external_string const k_edit_hero_mastery_menu_grandmaster_str(get_table_key("grandmaster.edit_hero"));

DATA_AT(0x008328f8)
t_external_string const k_artifact_slot_bow_str(get_table_key("bow.slot_properties"));

DATA_AT(0x00833990)
t_external_string const k_artifact_slot_feet_str(get_table_key("feet.slot_properties"));

DATA_AT(0x00832280)
t_external_string const k_artifact_slot_head_str(get_table_key("head.slot_properties"));

DATA_AT(0x00832448)
t_external_string const k_artifact_slot_left_ring_str(get_table_key("left_ring.slot_properties"));

DATA_AT(0x00834728)
t_external_string const k_artifact_slot_misc_1_str(get_table_key("misc_1.slot_properties"));

DATA_AT(0x00832a90)
t_external_string const k_artifact_slot_misc_2_str(get_table_key("misc_2.slot_properties"));

DATA_AT(0x008334e0)
t_external_string const k_artifact_slot_misc_3_str(get_table_key("misc_3.slot_properties"));

DATA_AT(0x00833d38)
t_external_string const k_artifact_slot_misc_4_str(get_table_key("misc_4.slot_properties"));

DATA_AT(0x00833d98)
t_external_string const k_artifact_slot_neck_str(get_table_key("neck.slot_properties"));

DATA_AT(0x00832dc0)
t_external_string const k_artifact_slot_right_ring_str(get_table_key("right_ring.slot_properties"));

DATA_AT(0x008344a0)
t_external_string const k_artifact_slot_shield_str(get_table_key("shield.slot_properties"));

DATA_AT(0x00833d68)
t_external_string const k_artifact_slot_shoulders_str(get_table_key("shoulders.slot_properties"));

DATA_AT(0x00833168)
t_external_string const k_artifact_slot_torso_str(get_table_key("torso.slot_properties"));

DATA_AT(0x008334b0)
t_external_string const k_artifact_slot_weapon_str(get_table_key("weapon.slot_properties"));

DATA_AT(0x00833c00)
t_external_string const k_town_properties_spell_mage_guild_str(get_table_key("mage_guild.edit_town"));

DATA_AT(0x00832d48)
t_external_string const k_town_properties_spell_first_library_str(get_table_key("first_library.edit_town"));

DATA_AT(0x008321f0)
t_external_string const k_town_properties_spell_second_library_str(get_table_key("second_library.edit_town"));

DATA_AT(0x00832190)
t_external_string const k_bad_type_load_from_brush_import_message_str(get_table_key("bad_type_load_from_brush_import_message"));

DATA_AT(0x00834848)
t_external_string const k_bad_type_load_from_brush_message_str(get_table_key("bad_type_load_from_brush_message"));

DATA_AT(0x00833558)
t_external_string const k_no_obstacle_brushes_str(get_table_key("no_obstacle_brushes"));

DATA_AT(0x00833780)
t_external_string const k_brush_size_small_str(get_table_key("brush_size.small"));

DATA_AT(0x00833b28)
t_external_string const k_brush_size_medium_str(get_table_key("brush_size.medium"));

DATA_AT(0x00833930)
t_external_string const k_brush_size_large_str(get_table_key("brush_size.large"));

DATA_AT(0x00833240)
t_external_string const k_brush_size_extra_large_str(get_table_key("brush_size.extra_large"));

DATA_AT(0x00834740)
t_external_string const k_obstacle_paint_brush_layer_name(get_table_key("obstacle_paint_brush_layer_name"));

