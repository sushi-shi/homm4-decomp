// Visits a condition of a script by its class.
//
// Evidence: the table that t_editor_script_crawler has for this base holds 48 functions, two for
// each of the 24 kinds of conditions in the reverse order of t_script_boolean_expression_type; the
// classes are named by the type information. As in t_editor_script_action_visitor the functions
// for a condition that may be changed pass it on as one that may not. The names of the members
// are ours.
#ifndef EDITOR_SCRIPT_EXPRESSION_VISITOR_H
#define EDITOR_SCRIPT_EXPRESSION_VISITOR_H

#include "script_expression_type.h"
#include "script_target_type.h"

class t_editor_script_boolean_variable;
class t_editor_script_can_give_skill;
class t_editor_script_has_artifact;
class t_editor_script_player_is_color;
class t_editor_script_player_owns_town;
template <t_script_boolean_expression_type t_type>
class t_editor_script_binary_logical_expression;
template <t_script_boolean_expression_type t_type>
class t_editor_script_relational_expression;
template <t_script_boolean_expression_type t_type>
class t_editor_script_simple_boolean_expression;
template <t_script_boolean_expression_type t_type>
class t_editor_script_simple_player_boolean_expression;
template <t_script_boolean_expression_type t_type>
class t_editor_script_specific_hero_boolean_expression;
template <t_script_boolean_expression_type t_type, class t_target>
class t_editor_script_targeted_alignment_boolean_expression;
template <t_script_boolean_expression_type t_type, class t_target>
class t_editor_script_targeted_specific_hero_boolean_expression;
template <t_script_boolean_expression_type t_type>
class t_editor_script_unary_logical_expression;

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
}; // SIZE(t_editor_script_boolean_expression_visitor, 0x4)

#endif
