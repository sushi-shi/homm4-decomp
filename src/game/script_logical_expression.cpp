#include "precompiled.h"

#include "script_logical_expression.h"

#include "va.h"

bool t_script_binary_logical_expression::evaluate(t_expression_context_hero const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

bool t_script_binary_logical_expression::evaluate(t_expression_context_town const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

bool t_script_binary_logical_expression::evaluate(t_expression_context_object const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

bool t_script_binary_logical_expression::evaluate(t_expression_context_army const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

bool t_script_binary_logical_expression::evaluate(t_expression_context_global const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

VA(0x0082ed80, 0x1d)
bool t_script_expression_or::do_evaluation(bool left, bool right) const
{
	return left || right;
}

VA(0x0082eda0, 0x1d)
bool t_script_expression_and::do_evaluation(bool left, bool right) const
{
	return left && right;
}

VA(0x0082edc0, 0x1e)
bool t_script_unary_logical_expression::evaluate(t_expression_context_hero const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

VA(0x0082ede0, 0x1e)
bool t_script_unary_logical_expression::evaluate(t_expression_context_town const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

VA(0x0082ee00, 0x1e)
bool t_script_unary_logical_expression::evaluate(t_expression_context_object const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

VA(0x0082ee20, 0x1e)
bool t_script_unary_logical_expression::evaluate(t_expression_context_army const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

VA(0x0082ee40, 0x1e)
bool t_script_unary_logical_expression::evaluate(t_expression_context_global const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

bool t_script_expression_not::do_evaluation(bool value) const
{
	return !value;
}
