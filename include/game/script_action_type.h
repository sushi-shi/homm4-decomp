// The kinds of actions in the scripts of a map.
//
// Evidence: the numbers and their meaning come from the table of keywords in script_action_type and
// from the classes t_script_action_base<number, class>. The names of the values follow the keywords
// of the campaign editor's texts, such as script_action_win_str; k_script_ in front is ours.
#ifndef SCRIPT_ACTION_TYPE_H
#define SCRIPT_ACTION_TYPE_H

#include <string>

#include "script_context_type.h"

enum t_script_action_type
{
	k_script_build_building,
	k_script_change_owner,
	k_script_clear_loss_condition_text,
	k_script_clear_loss_message,
	k_script_clear_victory_condition_text,
	k_script_clear_victory_message,
	k_script_combat,
	k_script_conditional,
	k_script_decrease_cur_spell_points,
	k_script_decrease_damage,
	k_script_decrease_luck,
	k_script_decrease_max_hit_points,
	k_script_decrease_max_spell_points,
	k_script_decrease_morale,
	k_script_decrease_population,
	k_script_decrease_speed,
	k_script_delete_adv_objects,
	k_script_disable_std_victory_condition,
	k_script_display_text,
	k_script_enable_std_victory_condition,
	k_script_give_artifacts,
	k_script_give_creatures,
	k_script_give_materials,
	k_script_give_skill,
	k_script_give_spell,
	k_script_increase_cur_movement,
	k_script_increase_cur_spell_points,
	k_script_increase_damage,
	k_script_increase_experience,
	k_script_increase_experience_level,
	k_script_increase_luck,
	k_script_increase_max_hit_points,
	k_script_increase_max_spell_points,
	k_script_increase_morale,
	k_script_increase_population,
	k_script_increase_skill,
	k_script_increase_speed,
	k_script_no_op,
	k_script_lose,
	k_script_question,
	k_script_remove_script,
	k_script_remove_this_adv_object,
	k_script_sequence,
	k_script_set_boolean_variable,
	k_script_set_loss_condition_text,
	k_script_set_loss_message,
	k_script_set_numeric_variable,
	k_script_set_victory_condition_text,
	k_script_set_victory_message,
	k_script_take_artifacts,
	k_script_take_creatures,
	k_script_take_materials,
	k_script_trigger_event,
	k_script_win,
	k_script_action_type_count
};

// The word that stands for the action in a file.
std::string const& get_keyword(t_script_action_type type);
// The type for a keyword in upper or lower case, or a value outside the enumeration.
t_script_action_type get_script_action_type(std::string const& keyword);
// Whether the editor offers the action to a script of this kind.
bool available(t_script_action_type type, t_script_context context);

#endif
