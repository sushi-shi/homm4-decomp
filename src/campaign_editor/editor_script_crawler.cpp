#include "fixed_ints.h"
#include "editor_script_crawler.h"

#include "editor_script_action_subtypes.h"
#include "editor_script_expression_subtypes.h"

inline void t_editor_script_crawler::crawl(t_editor_script_branch_action_base const& action)
{
	action.get_true_subaction().accept(*this);
	action.get_false_subaction().accept(*this);
}

inline void t_editor_script_crawler::crawl(t_editor_script_sequence_base const& action)
{
	i32 count = action.get_subaction_count();

	for (i32 index = 0; index < count; index++)
		action.get_subaction(index).accept(*this);
}

inline void t_editor_script_crawler::crawl(t_editor_script_binary_expression<t_editor_script_numeric_expression> const& expression)
{
	expression.get_left_subexpression().accept(*this);
	expression.get_right_subexpression().accept(*this);
}

inline void t_editor_script_crawler::crawl(t_editor_script_binary_expression<t_editor_script_boolean_expression> const& expression)
{
	expression.get_left_subexpression().accept(*this);
	expression.get_right_subexpression().accept(*this);
}

inline void t_editor_script_crawler::crawl(t_editor_script_unary_expression<t_editor_script_numeric_expression> const& expression)
{
	expression.get_subexpression().accept(*this);
}

inline void t_editor_script_crawler::crawl(t_editor_script_unary_expression<t_editor_script_boolean_expression> const& expression)
{
	expression.get_subexpression().accept(*this);
}

void t_editor_script_crawler::visit(t_editor_script_combat const& action)
{
	crawl(action);
}

void t_editor_script_crawler::visit(t_editor_script_conditional const& action)
{
	action.get_condition().accept(*this);
	crawl(action);
}

void t_editor_script_crawler::visit(t_editor_script_display_text const& action)
{
	crawl(action);
}

void t_editor_script_crawler::visit(t_editor_script_question const& action)
{
	crawl(action);
}

void t_editor_script_crawler::visit(t_editor_script_sequence const& action)
{
	crawl(action);
}

void t_editor_script_crawler::visit(t_editor_script_set_boolean_variable const& action)
{
	action.get_expression().accept(*this);
}

void t_editor_script_crawler::visit(t_editor_script_set_numeric_variable const& action)
{
	action.get_expression().accept(*this);
}

void t_editor_script_crawler::visit(t_editor_script_multiplicative_expression<k_script_numeric_divided_by> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_additive_expression<k_script_numeric_minus> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_unary_arithmetic_expression<k_script_numeric_negate> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_additive_expression<k_script_numeric_plus> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_multiplicative_expression<k_script_numeric_remainder> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_multiplicative_expression<k_script_numeric_times> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_binary_logical_expression<k_script_boolean_and> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_unary_logical_expression<k_script_boolean_not> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_binary_logical_expression<k_script_boolean_or> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_relational_expression<k_script_boolean_equals> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_relational_expression<k_script_boolean_greater_than> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_relational_expression<k_script_boolean_greater_than_or_equals> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_relational_expression<k_script_boolean_less_than> const& expression)
{
	crawl(expression);
}

void t_editor_script_crawler::visit(t_editor_script_relational_expression<k_script_boolean_less_than_or_equals> const& expression)
{
	crawl(expression);
}
