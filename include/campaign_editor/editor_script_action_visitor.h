// Visits an action of a script by its class.
//
// Evidence: the table of the class has 108 slots, two for each of the 54 kinds of actions in the
// reverse order of t_script_action_type. The functions for an action that may be changed are the
// only ones with a body: they pass it on as one that may not. The names of the members are ours.
#ifndef EDITOR_SCRIPT_ACTION_VISITOR_H
#define EDITOR_SCRIPT_ACTION_VISITOR_H

#include "editor_hero_attribute.h"
#include "script_action_type.h"

class t_editor_script_boolean_expression;
class t_editor_script_build_building;
class t_editor_script_change_owner;
class t_editor_script_combat;
class t_editor_script_conditional;
class t_editor_script_delete_adv_objects;
class t_editor_script_display_text;
class t_editor_script_give_skill;
class t_editor_script_give_spell;
class t_editor_script_increase_cur_movement;
class t_editor_script_increase_experience;
class t_editor_script_increase_experience_level;
class t_editor_script_increase_skill;
class t_editor_script_numeric_expression;
class t_editor_script_question;
class t_editor_script_sequence;
class t_editor_script_trigger_event;
template <t_script_action_type t_type>
class t_editor_script_adjust_cur_spell_points;
template <t_script_action_type t_type, t_editor_hero_attribute t_attribute>
class t_editor_script_adjust_hero_attribute;
template <t_script_action_type t_type>
class t_editor_script_adjust_luck_or_morale;
template <t_script_action_type t_type>
class t_editor_script_adjust_population;
template <t_script_action_type t_type>
class t_editor_script_artifact_action;
template <t_script_action_type t_type>
class t_editor_script_creature_action;
template <t_script_action_type t_type>
class t_editor_script_material_action;
template <t_script_action_type t_type>
class t_editor_script_set_player_message;
template <t_script_action_type t_type, class t_expression>
class t_editor_script_set_variable;
template <t_script_action_type t_type>
class t_editor_script_simple_action;
template <t_script_action_type t_type>
class t_editor_script_simple_player_action;

typedef t_editor_script_adjust_hero_attribute<k_script_decrease_damage, k_hero_attribute_damage>
	t_editor_script_decrease_damage;
typedef t_editor_script_adjust_hero_attribute<k_script_decrease_max_hit_points, k_hero_attribute_max_hit_points>
	t_editor_script_decrease_max_hit_points;
typedef t_editor_script_adjust_hero_attribute<k_script_decrease_max_spell_points, k_hero_attribute_max_spell_points>
	t_editor_script_decrease_max_spell_points;
typedef t_editor_script_adjust_hero_attribute<k_script_decrease_speed, k_hero_attribute_speed>
	t_editor_script_decrease_speed;
typedef t_editor_script_adjust_hero_attribute<k_script_increase_damage, k_hero_attribute_damage>
	t_editor_script_increase_damage;
typedef t_editor_script_adjust_hero_attribute<k_script_increase_max_hit_points, k_hero_attribute_max_hit_points>
	t_editor_script_increase_max_hit_points;
typedef t_editor_script_adjust_hero_attribute<k_script_increase_max_spell_points, k_hero_attribute_max_spell_points>
	t_editor_script_increase_max_spell_points;
typedef t_editor_script_adjust_hero_attribute<k_script_increase_speed, k_hero_attribute_speed>
	t_editor_script_increase_speed;

class t_editor_script_action_visitor
{
public:
	virtual void visit(t_editor_script_build_building& action)
	{
		visit(static_cast<t_editor_script_build_building const&>(action));
	}
	virtual void visit(t_editor_script_build_building const& action)
	{
	}
	virtual void visit(t_editor_script_change_owner& action)
	{
		visit(static_cast<t_editor_script_change_owner const&>(action));
	}
	virtual void visit(t_editor_script_change_owner const& action)
	{
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_clear_loss_condition_text>& action)
	{
		visit(static_cast<t_editor_script_simple_player_action<k_script_clear_loss_condition_text> const&>(action));
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_clear_loss_condition_text> const& action)
	{
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_clear_loss_message>& action)
	{
		visit(static_cast<t_editor_script_simple_player_action<k_script_clear_loss_message> const&>(action));
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_clear_loss_message> const& action)
	{
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_clear_victory_condition_text>& action)
	{
		visit(static_cast<t_editor_script_simple_player_action<k_script_clear_victory_condition_text> const&>(action));
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_clear_victory_condition_text> const& action)
	{
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_clear_victory_message>& action)
	{
		visit(static_cast<t_editor_script_simple_player_action<k_script_clear_victory_message> const&>(action));
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_clear_victory_message> const& action)
	{
	}
	virtual void visit(t_editor_script_combat& action)
	{
		visit(static_cast<t_editor_script_combat const&>(action));
	}
	virtual void visit(t_editor_script_combat const& action)
	{
	}
	virtual void visit(t_editor_script_conditional& action)
	{
		visit(static_cast<t_editor_script_conditional const&>(action));
	}
	virtual void visit(t_editor_script_conditional const& action)
	{
	}
	virtual void visit(t_editor_script_adjust_cur_spell_points<k_script_decrease_cur_spell_points>& action)
	{
		visit(static_cast<t_editor_script_adjust_cur_spell_points<k_script_decrease_cur_spell_points> const&>(action));
	}
	virtual void visit(t_editor_script_adjust_cur_spell_points<k_script_decrease_cur_spell_points> const& action)
	{
	}
	virtual void visit(t_editor_script_decrease_damage& action)
	{
		visit(static_cast<t_editor_script_decrease_damage const&>(action));
	}
	virtual void visit(t_editor_script_decrease_damage const& action)
	{
	}
	virtual void visit(t_editor_script_adjust_luck_or_morale<k_script_decrease_luck>& action)
	{
		visit(static_cast<t_editor_script_adjust_luck_or_morale<k_script_decrease_luck> const&>(action));
	}
	virtual void visit(t_editor_script_adjust_luck_or_morale<k_script_decrease_luck> const& action)
	{
	}
	virtual void visit(t_editor_script_decrease_max_hit_points& action)
	{
		visit(static_cast<t_editor_script_decrease_max_hit_points const&>(action));
	}
	virtual void visit(t_editor_script_decrease_max_hit_points const& action)
	{
	}
	virtual void visit(t_editor_script_decrease_max_spell_points& action)
	{
		visit(static_cast<t_editor_script_decrease_max_spell_points const&>(action));
	}
	virtual void visit(t_editor_script_decrease_max_spell_points const& action)
	{
	}
	virtual void visit(t_editor_script_adjust_luck_or_morale<k_script_decrease_morale>& action)
	{
		visit(static_cast<t_editor_script_adjust_luck_or_morale<k_script_decrease_morale> const&>(action));
	}
	virtual void visit(t_editor_script_adjust_luck_or_morale<k_script_decrease_morale> const& action)
	{
	}
	virtual void visit(t_editor_script_adjust_population<k_script_decrease_population>& action)
	{
		visit(static_cast<t_editor_script_adjust_population<k_script_decrease_population> const&>(action));
	}
	virtual void visit(t_editor_script_adjust_population<k_script_decrease_population> const& action)
	{
	}
	virtual void visit(t_editor_script_decrease_speed& action)
	{
		visit(static_cast<t_editor_script_decrease_speed const&>(action));
	}
	virtual void visit(t_editor_script_decrease_speed const& action)
	{
	}
	virtual void visit(t_editor_script_delete_adv_objects& action)
	{
		visit(static_cast<t_editor_script_delete_adv_objects const&>(action));
	}
	virtual void visit(t_editor_script_delete_adv_objects const& action)
	{
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_disable_std_victory_condition>& action)
	{
		visit(static_cast<t_editor_script_simple_player_action<k_script_disable_std_victory_condition> const&>(action));
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_disable_std_victory_condition> const& action)
	{
	}
	virtual void visit(t_editor_script_display_text& action)
	{
		visit(static_cast<t_editor_script_display_text const&>(action));
	}
	virtual void visit(t_editor_script_display_text const& action)
	{
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_enable_std_victory_condition>& action)
	{
		visit(static_cast<t_editor_script_simple_player_action<k_script_enable_std_victory_condition> const&>(action));
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_enable_std_victory_condition> const& action)
	{
	}
	virtual void visit(t_editor_script_artifact_action<k_script_give_artifacts>& action)
	{
		visit(static_cast<t_editor_script_artifact_action<k_script_give_artifacts> const&>(action));
	}
	virtual void visit(t_editor_script_artifact_action<k_script_give_artifacts> const& action)
	{
	}
	virtual void visit(t_editor_script_creature_action<k_script_give_creatures>& action)
	{
		visit(static_cast<t_editor_script_creature_action<k_script_give_creatures> const&>(action));
	}
	virtual void visit(t_editor_script_creature_action<k_script_give_creatures> const& action)
	{
	}
	virtual void visit(t_editor_script_material_action<k_script_give_materials>& action)
	{
		visit(static_cast<t_editor_script_material_action<k_script_give_materials> const&>(action));
	}
	virtual void visit(t_editor_script_material_action<k_script_give_materials> const& action)
	{
	}
	virtual void visit(t_editor_script_give_skill& action)
	{
		visit(static_cast<t_editor_script_give_skill const&>(action));
	}
	virtual void visit(t_editor_script_give_skill const& action)
	{
	}
	virtual void visit(t_editor_script_give_spell& action)
	{
		visit(static_cast<t_editor_script_give_spell const&>(action));
	}
	virtual void visit(t_editor_script_give_spell const& action)
	{
	}
	virtual void visit(t_editor_script_increase_cur_movement& action)
	{
		visit(static_cast<t_editor_script_increase_cur_movement const&>(action));
	}
	virtual void visit(t_editor_script_increase_cur_movement const& action)
	{
	}
	virtual void visit(t_editor_script_adjust_cur_spell_points<k_script_increase_cur_spell_points>& action)
	{
		visit(static_cast<t_editor_script_adjust_cur_spell_points<k_script_increase_cur_spell_points> const&>(action));
	}
	virtual void visit(t_editor_script_adjust_cur_spell_points<k_script_increase_cur_spell_points> const& action)
	{
	}
	virtual void visit(t_editor_script_increase_damage& action)
	{
		visit(static_cast<t_editor_script_increase_damage const&>(action));
	}
	virtual void visit(t_editor_script_increase_damage const& action)
	{
	}
	virtual void visit(t_editor_script_increase_experience& action)
	{
		visit(static_cast<t_editor_script_increase_experience const&>(action));
	}
	virtual void visit(t_editor_script_increase_experience const& action)
	{
	}
	virtual void visit(t_editor_script_increase_experience_level& action)
	{
		visit(static_cast<t_editor_script_increase_experience_level const&>(action));
	}
	virtual void visit(t_editor_script_increase_experience_level const& action)
	{
	}
	virtual void visit(t_editor_script_adjust_luck_or_morale<k_script_increase_luck>& action)
	{
		visit(static_cast<t_editor_script_adjust_luck_or_morale<k_script_increase_luck> const&>(action));
	}
	virtual void visit(t_editor_script_adjust_luck_or_morale<k_script_increase_luck> const& action)
	{
	}
	virtual void visit(t_editor_script_increase_max_hit_points& action)
	{
		visit(static_cast<t_editor_script_increase_max_hit_points const&>(action));
	}
	virtual void visit(t_editor_script_increase_max_hit_points const& action)
	{
	}
	virtual void visit(t_editor_script_increase_max_spell_points& action)
	{
		visit(static_cast<t_editor_script_increase_max_spell_points const&>(action));
	}
	virtual void visit(t_editor_script_increase_max_spell_points const& action)
	{
	}
	virtual void visit(t_editor_script_adjust_luck_or_morale<k_script_increase_morale>& action)
	{
		visit(static_cast<t_editor_script_adjust_luck_or_morale<k_script_increase_morale> const&>(action));
	}
	virtual void visit(t_editor_script_adjust_luck_or_morale<k_script_increase_morale> const& action)
	{
	}
	virtual void visit(t_editor_script_adjust_population<k_script_increase_population>& action)
	{
		visit(static_cast<t_editor_script_adjust_population<k_script_increase_population> const&>(action));
	}
	virtual void visit(t_editor_script_adjust_population<k_script_increase_population> const& action)
	{
	}
	virtual void visit(t_editor_script_increase_skill& action)
	{
		visit(static_cast<t_editor_script_increase_skill const&>(action));
	}
	virtual void visit(t_editor_script_increase_skill const& action)
	{
	}
	virtual void visit(t_editor_script_increase_speed& action)
	{
		visit(static_cast<t_editor_script_increase_speed const&>(action));
	}
	virtual void visit(t_editor_script_increase_speed const& action)
	{
	}
	virtual void visit(t_editor_script_simple_action<k_script_no_op>& action)
	{
		visit(static_cast<t_editor_script_simple_action<k_script_no_op> const&>(action));
	}
	virtual void visit(t_editor_script_simple_action<k_script_no_op> const& action)
	{
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_lose>& action)
	{
		visit(static_cast<t_editor_script_simple_player_action<k_script_lose> const&>(action));
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_lose> const& action)
	{
	}
	virtual void visit(t_editor_script_question& action)
	{
		visit(static_cast<t_editor_script_question const&>(action));
	}
	virtual void visit(t_editor_script_question const& action)
	{
	}
	virtual void visit(t_editor_script_simple_action<k_script_remove_script>& action)
	{
		visit(static_cast<t_editor_script_simple_action<k_script_remove_script> const&>(action));
	}
	virtual void visit(t_editor_script_simple_action<k_script_remove_script> const& action)
	{
	}
	virtual void visit(t_editor_script_simple_action<k_script_remove_this_adv_object>& action)
	{
		visit(static_cast<t_editor_script_simple_action<k_script_remove_this_adv_object> const&>(action));
	}
	virtual void visit(t_editor_script_simple_action<k_script_remove_this_adv_object> const& action)
	{
	}
	virtual void visit(t_editor_script_sequence& action)
	{
		visit(static_cast<t_editor_script_sequence const&>(action));
	}
	virtual void visit(t_editor_script_sequence const& action)
	{
	}
	virtual void visit(t_editor_script_set_variable<k_script_set_boolean_variable, t_editor_script_boolean_expression>& action)
	{
		visit(static_cast<t_editor_script_set_variable<k_script_set_boolean_variable, t_editor_script_boolean_expression> const&>(action));
	}
	virtual void visit(t_editor_script_set_variable<k_script_set_boolean_variable, t_editor_script_boolean_expression> const& action)
	{
	}
	virtual void visit(t_editor_script_set_player_message<k_script_set_loss_condition_text>& action)
	{
		visit(static_cast<t_editor_script_set_player_message<k_script_set_loss_condition_text> const&>(action));
	}
	virtual void visit(t_editor_script_set_player_message<k_script_set_loss_condition_text> const& action)
	{
	}
	virtual void visit(t_editor_script_set_player_message<k_script_set_loss_message>& action)
	{
		visit(static_cast<t_editor_script_set_player_message<k_script_set_loss_message> const&>(action));
	}
	virtual void visit(t_editor_script_set_player_message<k_script_set_loss_message> const& action)
	{
	}
	virtual void visit(t_editor_script_set_variable<k_script_set_numeric_variable, t_editor_script_numeric_expression>& action)
	{
		visit(static_cast<t_editor_script_set_variable<k_script_set_numeric_variable, t_editor_script_numeric_expression> const&>(action));
	}
	virtual void visit(t_editor_script_set_variable<k_script_set_numeric_variable, t_editor_script_numeric_expression> const& action)
	{
	}
	virtual void visit(t_editor_script_set_player_message<k_script_set_victory_condition_text>& action)
	{
		visit(static_cast<t_editor_script_set_player_message<k_script_set_victory_condition_text> const&>(action));
	}
	virtual void visit(t_editor_script_set_player_message<k_script_set_victory_condition_text> const& action)
	{
	}
	virtual void visit(t_editor_script_set_player_message<k_script_set_victory_message>& action)
	{
		visit(static_cast<t_editor_script_set_player_message<k_script_set_victory_message> const&>(action));
	}
	virtual void visit(t_editor_script_set_player_message<k_script_set_victory_message> const& action)
	{
	}
	virtual void visit(t_editor_script_artifact_action<k_script_take_artifacts>& action)
	{
		visit(static_cast<t_editor_script_artifact_action<k_script_take_artifacts> const&>(action));
	}
	virtual void visit(t_editor_script_artifact_action<k_script_take_artifacts> const& action)
	{
	}
	virtual void visit(t_editor_script_creature_action<k_script_take_creatures>& action)
	{
		visit(static_cast<t_editor_script_creature_action<k_script_take_creatures> const&>(action));
	}
	virtual void visit(t_editor_script_creature_action<k_script_take_creatures> const& action)
	{
	}
	virtual void visit(t_editor_script_material_action<k_script_take_materials>& action)
	{
		visit(static_cast<t_editor_script_material_action<k_script_take_materials> const&>(action));
	}
	virtual void visit(t_editor_script_material_action<k_script_take_materials> const& action)
	{
	}
	virtual void visit(t_editor_script_trigger_event& action)
	{
		visit(static_cast<t_editor_script_trigger_event const&>(action));
	}
	virtual void visit(t_editor_script_trigger_event const& action)
	{
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_win>& action)
	{
		visit(static_cast<t_editor_script_simple_player_action<k_script_win> const&>(action));
	}
	virtual void visit(t_editor_script_simple_player_action<k_script_win> const& action)
	{
	}

protected:
	~t_editor_script_action_visitor()
	{
	}
};

#endif
