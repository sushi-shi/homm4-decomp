#include "precompiled.h"

#include "script_arithmetic_expression.h"

#include "va.h"

VA(0x0081fac0, 0x2e)
int t_script_binary_arithmetic_expression::evaluate(t_expression_context_hero const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

VA(0x0081faf0, 0x2e)
int t_script_binary_arithmetic_expression::evaluate(t_expression_context_town const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

VA(0x0081fb20, 0x2e)
int t_script_binary_arithmetic_expression::evaluate(t_expression_context_object const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

VA(0x0081fb50, 0x2e)
int t_script_binary_arithmetic_expression::evaluate(t_expression_context_army const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

VA(0x0081fb80, 0x2e)
int t_script_binary_arithmetic_expression::evaluate(t_expression_context_global const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

VA(0x0081fbb0, 0xd)
int t_script_expression_plus::do_evaluation(int left, int right) const
{
	return left + right;
}

VA(0x0081fbc0, 0xd)
int t_script_expression_minus::do_evaluation(int left, int right) const
{
	return left - right;
}

VA(0x0081fbd0, 0xc)
int t_script_expression_times::do_evaluation(int left, int right) const
{
	return left * right;
}

// Retail bug: meant to divide by 1 in place of 0, this returns the divisor, or 1 if the quotient is
// 0. It still divides by 0.
VA(0x0081fbe0, 0x19)
int t_script_expression_divided_by::do_evaluation(int left, int right) const
{
	return left / right ? right : 1;
}

// Retail bug: the same as with the division.
VA(0x0081fc00, 0x19)
int t_script_expression_remainder::do_evaluation(int left, int right) const
{
	return left % right ? right : 1;
}

int t_script_unary_arithmetic_expression::evaluate(t_expression_context_hero const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

int t_script_unary_arithmetic_expression::evaluate(t_expression_context_town const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

int t_script_unary_arithmetic_expression::evaluate(t_expression_context_object const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

int t_script_unary_arithmetic_expression::evaluate(t_expression_context_army const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

int t_script_unary_arithmetic_expression::evaluate(t_expression_context_global const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

// Retail bug: this is 1 for 0 and 0 for all other numbers, not the negative number.
VA(0x0081fc20, 0xe)
int t_script_expression_negate::do_evaluation(int value) const
{
	return !value;
}
