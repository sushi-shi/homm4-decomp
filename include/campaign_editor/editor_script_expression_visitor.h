// Visits an expression of a script by its class: the numbers and the conditions.
//
// Evidence: the tables that t_editor_script_crawler has for these bases hold 42 and 48 functions,
// two for each of the 21 kinds of numbers and the 24 kinds of conditions, in the reverse order of
// the enumerations in script_expression_type.h; the classes are named by the type information. As
// in t_editor_script_action_visitor the functions for an expression that may be changed pass it on
// as one that may not. The names of the members are ours.
#ifndef EDITOR_SCRIPT_EXPRESSION_VISITOR_H
#define EDITOR_SCRIPT_EXPRESSION_VISITOR_H

#include "script_expression_type.h"
#include "script_target_type.h"

class t_editor_script_boolean_variable;
class t_editor_script_can_give_skill;
class t_editor_script_creatures_in_army;
class t_editor_script_has_artifact;
class t_editor_script_hero_skill_mastery;
class t_editor_script_material_quantity;
class t_editor_script_numeric_literal;
class t_editor_script_numeric_variable;
class t_editor_script_player_is_color;
class t_editor_script_player_owns_town;
class t_editor_script_random_number;
template <t_script_numeric_expression_type t_type>
class t_editor_script_additive_expression;
template <t_script_boolean_expression_type t_type>
class t_editor_script_binary_logical_expression;
template <t_script_numeric_expression_type t_type>
class t_editor_script_multiplicative_expression;
template <t_script_boolean_expression_type t_type>
class t_editor_script_relational_expression;
template <t_script_boolean_expression_type t_type>
class t_editor_script_simple_boolean_expression;
template <t_script_numeric_expression_type t_type>
class t_editor_script_simple_numeric_expression;
template <t_script_boolean_expression_type t_type>
class t_editor_script_simple_player_boolean_expression;
template <t_script_boolean_expression_type t_type>
class t_editor_script_specific_hero_boolean_expression;
template <t_script_boolean_expression_type t_type, class t_target>
class t_editor_script_targeted_alignment_boolean_expression;
template <t_script_numeric_expression_type t_type, class t_target>
class t_editor_script_targeted_numeric_expression;
template <t_script_boolean_expression_type t_type, class t_target>
class t_editor_script_targeted_specific_hero_boolean_expression;
template <t_script_numeric_expression_type t_type>
class t_editor_script_unary_arithmetic_expression;
template <t_script_boolean_expression_type t_type>
class t_editor_script_unary_logical_expression;

class t_editor_script_numeric_expression_visitor
{
public:
	virtual void visit(t_editor_script_creatures_in_army& expression)
	{
		visit(static_cast<t_editor_script_creatures_in_army const&>(expression));
	}
	virtual void visit(t_editor_script_creatures_in_army const& expression)
	{
	}
	virtual void visit(t_editor_script_simple_numeric_expression<k_script_numeric_day>& expression)
	{
		visit(static_cast<t_editor_script_simple_numeric_expression<k_script_numeric_day> const&>(expression));
	}
	virtual void visit(t_editor_script_simple_numeric_expression<k_script_numeric_day> const& expression)
	{
	}
	virtual void visit(t_editor_script_simple_numeric_expression<k_script_numeric_day_of_week>& expression)
	{
		visit(static_cast<t_editor_script_simple_numeric_expression<k_script_numeric_day_of_week> const&>(expression));
	}
	virtual void visit(t_editor_script_simple_numeric_expression<k_script_numeric_day_of_week> const& expression)
	{
	}
	virtual void visit(t_editor_script_multiplicative_expression<k_script_numeric_divided_by>& expression)
	{
		visit(static_cast<t_editor_script_multiplicative_expression<k_script_numeric_divided_by> const&>(expression));
	}
	virtual void visit(t_editor_script_multiplicative_expression<k_script_numeric_divided_by> const& expression)
	{
	}
	virtual void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_hero_experience_level, t_script_hero_target>& expression)
	{
		visit(static_cast<t_editor_script_targeted_numeric_expression<k_script_numeric_hero_experience_level, t_script_hero_target> const&>(expression));
	}
	virtual void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_hero_experience_level, t_script_hero_target> const& expression)
	{
	}
	virtual void visit(t_editor_script_hero_skill_mastery& expression)
	{
		visit(static_cast<t_editor_script_hero_skill_mastery const&>(expression));
	}
	virtual void visit(t_editor_script_hero_skill_mastery const& expression)
	{
	}
	virtual void visit(t_editor_script_numeric_literal& expression)
	{
		visit(static_cast<t_editor_script_numeric_literal const&>(expression));
	}
	virtual void visit(t_editor_script_numeric_literal const& expression)
	{
	}
	virtual void visit(t_editor_script_material_quantity& expression)
	{
		visit(static_cast<t_editor_script_material_quantity const&>(expression));
	}
	virtual void visit(t_editor_script_material_quantity const& expression)
	{
	}
	virtual void visit(t_editor_script_additive_expression<k_script_numeric_minus>& expression)
	{
		visit(static_cast<t_editor_script_additive_expression<k_script_numeric_minus> const&>(expression));
	}
	virtual void visit(t_editor_script_additive_expression<k_script_numeric_minus> const& expression)
	{
	}
	virtual void visit(t_editor_script_simple_numeric_expression<k_script_numeric_month>& expression)
	{
		visit(static_cast<t_editor_script_simple_numeric_expression<k_script_numeric_month> const&>(expression));
	}
	virtual void visit(t_editor_script_simple_numeric_expression<k_script_numeric_month> const& expression)
	{
	}
	virtual void visit(t_editor_script_unary_arithmetic_expression<k_script_numeric_negate>& expression)
	{
		visit(static_cast<t_editor_script_unary_arithmetic_expression<k_script_numeric_negate> const&>(expression));
	}
	virtual void visit(t_editor_script_unary_arithmetic_expression<k_script_numeric_negate> const& expression)
	{
	}
	virtual void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_player_number, t_script_player_target>& expression)
	{
		visit(static_cast<t_editor_script_targeted_numeric_expression<k_script_numeric_player_number, t_script_player_target> const&>(expression));
	}
	virtual void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_player_number, t_script_player_target> const& expression)
	{
	}
	virtual void visit(t_editor_script_additive_expression<k_script_numeric_plus>& expression)
	{
		visit(static_cast<t_editor_script_additive_expression<k_script_numeric_plus> const&>(expression));
	}
	virtual void visit(t_editor_script_additive_expression<k_script_numeric_plus> const& expression)
	{
	}
	virtual void visit(t_editor_script_random_number& expression)
	{
		visit(static_cast<t_editor_script_random_number const&>(expression));
	}
	virtual void visit(t_editor_script_random_number const& expression)
	{
	}
	virtual void visit(t_editor_script_multiplicative_expression<k_script_numeric_remainder>& expression)
	{
		visit(static_cast<t_editor_script_multiplicative_expression<k_script_numeric_remainder> const&>(expression));
	}
	virtual void visit(t_editor_script_multiplicative_expression<k_script_numeric_remainder> const& expression)
	{
	}
	virtual void visit(t_editor_script_multiplicative_expression<k_script_numeric_times>& expression)
	{
		visit(static_cast<t_editor_script_multiplicative_expression<k_script_numeric_times> const&>(expression));
	}
	virtual void visit(t_editor_script_multiplicative_expression<k_script_numeric_times> const& expression)
	{
	}
	virtual void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_total_creatures_in_army, t_script_army_target>& expression)
	{
		visit(static_cast<t_editor_script_targeted_numeric_expression<k_script_numeric_total_creatures_in_army, t_script_army_target> const&>(expression));
	}
	virtual void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_total_creatures_in_army, t_script_army_target> const& expression)
	{
	}
	virtual void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_total_heroes_in_army, t_script_army_target>& expression)
	{
		visit(static_cast<t_editor_script_targeted_numeric_expression<k_script_numeric_total_heroes_in_army, t_script_army_target> const&>(expression));
	}
	virtual void visit(t_editor_script_targeted_numeric_expression<k_script_numeric_total_heroes_in_army, t_script_army_target> const& expression)
	{
	}
	virtual void visit(t_editor_script_numeric_variable& expression)
	{
		visit(static_cast<t_editor_script_numeric_variable const&>(expression));
	}
	virtual void visit(t_editor_script_numeric_variable const& expression)
	{
	}
	virtual void visit(t_editor_script_simple_numeric_expression<k_script_numeric_week>& expression)
	{
		visit(static_cast<t_editor_script_simple_numeric_expression<k_script_numeric_week> const&>(expression));
	}
	virtual void visit(t_editor_script_simple_numeric_expression<k_script_numeric_week> const& expression)
	{
	}
	virtual void visit(t_editor_script_simple_numeric_expression<k_script_numeric_week_of_month>& expression)
	{
		visit(static_cast<t_editor_script_simple_numeric_expression<k_script_numeric_week_of_month> const&>(expression));
	}
	virtual void visit(t_editor_script_simple_numeric_expression<k_script_numeric_week_of_month> const& expression)
	{
	}

protected:
	~t_editor_script_numeric_expression_visitor()
	{
	}
};

class t_editor_script_boolean_expression_visitor
{
public:
	virtual void visit(t_editor_script_binary_logical_expression<k_script_boolean_and>& expression)
	{
		visit(static_cast<t_editor_script_binary_logical_expression<k_script_boolean_and> const&>(expression));
	}
	virtual void visit(t_editor_script_binary_logical_expression<k_script_boolean_and> const& expression)
	{
	}
	virtual void visit(t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_army_has_alignment, t_script_army_target>& expression)
	{
		visit(static_cast<t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_army_has_alignment, t_script_army_target> const&>(expression));
	}
	virtual void visit(t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_army_has_alignment, t_script_army_target> const& expression)
	{
	}
	virtual void visit(t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_army_has_hero, t_script_army_target>& expression)
	{
		visit(static_cast<t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_army_has_hero, t_script_army_target> const&>(expression));
	}
	virtual void visit(t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_army_has_hero, t_script_army_target> const& expression)
	{
	}
	virtual void visit(t_editor_script_can_give_skill& expression)
	{
		visit(static_cast<t_editor_script_can_give_skill const&>(expression));
	}
	virtual void visit(t_editor_script_can_give_skill const& expression)
	{
	}
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_equals>& expression)
	{
		visit(static_cast<t_editor_script_relational_expression<k_script_boolean_equals> const&>(expression));
	}
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_equals> const& expression)
	{
	}
	virtual void visit(t_editor_script_simple_boolean_expression<k_script_boolean_false>& expression)
	{
		visit(static_cast<t_editor_script_simple_boolean_expression<k_script_boolean_false> const&>(expression));
	}
	virtual void visit(t_editor_script_simple_boolean_expression<k_script_boolean_false> const& expression)
	{
	}
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_greater_than>& expression)
	{
		visit(static_cast<t_editor_script_relational_expression<k_script_boolean_greater_than> const&>(expression));
	}
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_greater_than> const& expression)
	{
	}
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_greater_than_or_equals>& expression)
	{
		visit(static_cast<t_editor_script_relational_expression<k_script_boolean_greater_than_or_equals> const&>(expression));
	}
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_greater_than_or_equals> const& expression)
	{
	}
	virtual void visit(t_editor_script_has_artifact& expression)
	{
		visit(static_cast<t_editor_script_has_artifact const&>(expression));
	}
	virtual void visit(t_editor_script_has_artifact const& expression)
	{
	}
	virtual void visit(t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_dead>& expression)
	{
		visit(static_cast<t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_dead> const&>(expression));
	}
	virtual void visit(t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_dead> const& expression)
	{
	}
	virtual void visit(t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_imprisoned>& expression)
	{
		visit(static_cast<t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_imprisoned> const&>(expression));
	}
	virtual void visit(t_editor_script_specific_hero_boolean_expression<k_script_boolean_hero_is_imprisoned> const& expression)
	{
	}
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_less_than>& expression)
	{
		visit(static_cast<t_editor_script_relational_expression<k_script_boolean_less_than> const&>(expression));
	}
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_less_than> const& expression)
	{
	}
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_less_than_or_equals>& expression)
	{
		visit(static_cast<t_editor_script_relational_expression<k_script_boolean_less_than_or_equals> const&>(expression));
	}
	virtual void visit(t_editor_script_relational_expression<k_script_boolean_less_than_or_equals> const& expression)
	{
	}
	virtual void visit(t_editor_script_unary_logical_expression<k_script_boolean_not>& expression)
	{
		visit(static_cast<t_editor_script_unary_logical_expression<k_script_boolean_not> const&>(expression));
	}
	virtual void visit(t_editor_script_unary_logical_expression<k_script_boolean_not> const& expression)
	{
	}
	virtual void visit(t_editor_script_binary_logical_expression<k_script_boolean_or>& expression)
	{
		visit(static_cast<t_editor_script_binary_logical_expression<k_script_boolean_or> const&>(expression));
	}
	virtual void visit(t_editor_script_binary_logical_expression<k_script_boolean_or> const& expression)
	{
	}
	virtual void visit(t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_player_is_alignment, t_script_player_target>& expression)
	{
		visit(static_cast<t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_player_is_alignment, t_script_player_target> const&>(expression));
	}
	virtual void visit(t_editor_script_targeted_alignment_boolean_expression<k_script_boolean_player_is_alignment, t_script_player_target> const& expression)
	{
	}
	virtual void visit(t_editor_script_player_is_color& expression)
	{
		visit(static_cast<t_editor_script_player_is_color const&>(expression));
	}
	virtual void visit(t_editor_script_player_is_color const& expression)
	{
	}
	virtual void visit(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_computer>& expression)
	{
		visit(static_cast<t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_computer> const&>(expression));
	}
	virtual void visit(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_computer> const& expression)
	{
	}
	virtual void visit(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_eliminated>& expression)
	{
		visit(static_cast<t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_eliminated> const&>(expression));
	}
	virtual void visit(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_eliminated> const& expression)
	{
	}
	virtual void visit(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_human>& expression)
	{
		visit(static_cast<t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_human> const&>(expression));
	}
	virtual void visit(t_editor_script_simple_player_boolean_expression<k_script_boolean_player_is_human> const& expression)
	{
	}
	virtual void visit(t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_player_owns_hero, t_script_player_target>& expression)
	{
		visit(static_cast<t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_player_owns_hero, t_script_player_target> const&>(expression));
	}
	virtual void visit(t_editor_script_targeted_specific_hero_boolean_expression<k_script_boolean_player_owns_hero, t_script_player_target> const& expression)
	{
	}
	virtual void visit(t_editor_script_player_owns_town& expression)
	{
		visit(static_cast<t_editor_script_player_owns_town const&>(expression));
	}
	virtual void visit(t_editor_script_player_owns_town const& expression)
	{
	}
	virtual void visit(t_editor_script_simple_boolean_expression<k_script_boolean_true>& expression)
	{
		visit(static_cast<t_editor_script_simple_boolean_expression<k_script_boolean_true> const&>(expression));
	}
	virtual void visit(t_editor_script_simple_boolean_expression<k_script_boolean_true> const& expression)
	{
	}
	virtual void visit(t_editor_script_boolean_variable& expression)
	{
		visit(static_cast<t_editor_script_boolean_variable const&>(expression));
	}
	virtual void visit(t_editor_script_boolean_variable const& expression)
	{
	}

protected:
	~t_editor_script_boolean_expression_visitor()
	{
	}
}; // SIZE(t_editor_script_boolean_expression_visitor, 0x4)

#endif
