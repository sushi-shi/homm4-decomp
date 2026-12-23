#include "precompiled.h"

#include "script_relational_expression.h"

#include "va.h"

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

VA(0x00832a90, 0x12)
bool t_script_expression_equals::do_evaluation(int left, int right) const
{
	return left == right;
}

VA(0x00832ab0, 0x12)
bool t_script_expression_less_than::do_evaluation(int left, int right) const
{
	return left < right;
}

VA(0x00832ad0, 0x12)
bool t_script_expression_greater_than::do_evaluation(int left, int right) const
{
	return left > right;
}

VA(0x00832af0, 0x12)
bool t_script_expression_less_than_or_equals::do_evaluation(int left, int right) const
{
	return left <= right;
}

VA(0x00832b10, 0x12)
bool t_script_expression_greater_than_or_equals::do_evaluation(int left, int right) const
{
	return left >= right;
}
