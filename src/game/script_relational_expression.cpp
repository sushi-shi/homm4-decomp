#include "precompiled.h"

#include "script_relational_expression.h"

bool t_script_relational_expression::evaluate(t_expression_context_hero const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

bool t_script_relational_expression::evaluate(t_expression_context_town const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

bool t_script_relational_expression::evaluate(t_expression_context_object const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

bool t_script_relational_expression::evaluate(t_expression_context_army const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

bool t_script_relational_expression::evaluate(t_expression_context_global const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

bool t_script_expression_equals::do_evaluation(int left, int right) const
{
	return left == right;
}

bool t_script_expression_less_than::do_evaluation(int left, int right) const
{
	return left < right;
}

bool t_script_expression_greater_than::do_evaluation(int left, int right) const
{
	return left > right;
}

bool t_script_expression_less_than_or_equals::do_evaluation(int left, int right) const
{
	return left <= right;
}

bool t_script_expression_greater_than_or_equals::do_evaluation(int left, int right) const
{
	return left >= right;
}
