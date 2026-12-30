// The kinds of expressions in the scripts of a map: those with a number and
// those with true or false.
//
// Evidence: the numbers and their meaning come from the tables of keywords in
// script_expression_type and from the classes t_script_numeric_expression_base<number, class> and
// t_script_boolean_expression_base. The names of the values follow the keywords of the campaign
// editor's texts, such as script_numeric_day_of_week_str and script_boolean_has_artifact_str; k_ in
// front is ours.
#ifndef SCRIPT_EXPRESSION_TYPE_H
#define SCRIPT_EXPRESSION_TYPE_H

#include <string>

#include "script_context_type.h"

enum t_script_numeric_expression_type
{
	k_script_numeric_none = -1, // no such keyword; the name is ours
	k_script_numeric_creatures_in_army,
	k_script_numeric_day,
	k_script_numeric_day_of_week,
	k_script_numeric_divided_by,
	k_script_numeric_hero_experience_level,
	k_script_numeric_hero_skill_mastery,
	k_script_numeric_literal,
	k_script_numeric_material_quantity,
	k_script_numeric_minus,
	k_script_numeric_month,
	k_script_numeric_negate,
	k_script_numeric_player_number,
	k_script_numeric_plus,
	k_script_numeric_random,
	k_script_numeric_remainder,
	k_script_numeric_times,
	k_script_numeric_total_creatures_in_army,
	k_script_numeric_total_heroes_in_army,
	k_script_numeric_variable,
	k_script_numeric_week,
	k_script_numeric_week_of_month,
	k_script_numeric_expression_type_count
};

enum t_script_boolean_expression_type
{
	k_script_boolean_none = -1, // no such keyword; the name is ours
	k_script_boolean_and,
	k_script_boolean_army_has_alignment,
	k_script_boolean_army_has_hero,
	k_script_boolean_can_give_skill,
	k_script_boolean_equals,
	k_script_boolean_false,
	k_script_boolean_greater_than,
	k_script_boolean_greater_than_or_equals,
	k_script_boolean_has_artifact,
	k_script_boolean_hero_is_dead,
	k_script_boolean_hero_is_imprisoned,
	k_script_boolean_less_than,
	k_script_boolean_less_than_or_equals,
	k_script_boolean_not,
	k_script_boolean_or,
	k_script_boolean_player_is_alignment,
	k_script_boolean_player_is_color,
	k_script_boolean_player_is_computer,
	k_script_boolean_player_is_eliminated,
	k_script_boolean_player_is_human,
	k_script_boolean_player_owns_hero,
	k_script_boolean_player_owns_town,
	k_script_boolean_true,
	k_script_boolean_variable,
	k_script_boolean_expression_type_count
};

// The word that stands for the expression in a file.
std::string const& get_keyword(t_script_numeric_expression_type type);
std::string const& get_keyword(t_script_boolean_expression_type type);
// The type for a keyword in upper or lower case, or none.
t_script_numeric_expression_type get_script_numeric_expression_type(std::string const& keyword);
t_script_boolean_expression_type get_script_boolean_expression_type(std::string const& keyword);
// Whether the editor offers the expression to a script of this kind.
bool available(t_script_numeric_expression_type type, t_script_context context);
bool available(t_script_boolean_expression_type type, t_script_context context);

#endif
