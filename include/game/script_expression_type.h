// The kinds of expressions in the scripts of a map: those with a number and
// those with true or false.
//
// Evidence: the numbers and their meaning come from the tables of keywords in
// script_expression_type and from the classes t_script_numeric_expression_base<number, class> and
// t_script_boolean_expression_base. The names of the values are ours.
#ifndef SCRIPT_EXPRESSION_TYPE_H
#define SCRIPT_EXPRESSION_TYPE_H

#include <string>

#include "script_context_type.h"

enum t_script_numeric_expression_type
{
	k_expression_creatures_in_army,
	k_expression_day,
	k_expression_day_of_week,
	k_expression_divided_by,
	k_expression_hero_experience_level,
	k_expression_hero_skill_mastery,
	k_expression_numeric_literal,
	k_expression_material_quantity,
	k_expression_minus,
	k_expression_month,
	k_expression_negate,
	k_expression_player_number,
	k_expression_plus,
	k_expression_random_number,
	k_expression_remainder,
	k_expression_times,
	k_expression_total_creatures_in_army,
	k_expression_total_heroes_in_army,
	k_expression_numeric_variable,
	k_expression_week,
	k_expression_week_of_month,
	k_script_numeric_expression_type_count
};

enum t_script_boolean_expression_type
{
	k_expression_and,
	k_expression_army_has_alignment,
	k_expression_army_has_hero,
	k_expression_can_give_skill,
	k_expression_equals,
	k_expression_false,
	k_expression_greater_than,
	k_expression_greater_than_or_equals,
	k_expression_has_artifact,
	k_expression_hero_is_dead,
	k_expression_hero_is_imprisoned,
	k_expression_less_than,
	k_expression_less_than_or_equals,
	k_expression_not,
	k_expression_or,
	k_expression_player_is_alignment,
	k_expression_player_is_color,
	k_expression_player_is_computer,
	k_expression_player_is_eliminated,
	k_expression_player_is_human,
	k_expression_player_owns_hero,
	k_expression_player_owns_town,
	k_expression_true,
	k_expression_boolean_variable,
	k_script_boolean_expression_type_count
};

// The word that stands for the expression in a file.
std::string const& get_keyword(t_script_numeric_expression_type type);
std::string const& get_keyword(t_script_boolean_expression_type type);
// The type for a keyword in upper or lower case, or a value outside the enumeration.
t_script_numeric_expression_type get_script_numeric_expression_type(std::string const& keyword);
t_script_boolean_expression_type get_script_boolean_expression_type(std::string const& keyword);
// Whether the editor offers the expression to a script of this kind.
bool available(t_script_numeric_expression_type type, t_script_context context);
bool available(t_script_boolean_expression_type type, t_script_context context);

#endif
