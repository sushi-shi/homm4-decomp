#include "precompiled.h"

#include "script_arithmetic_expression.h"

i32 t_script_binary_arithmetic_expression::evaluate(t_expression_context_hero const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

i32 t_script_binary_arithmetic_expression::evaluate(t_expression_context_town const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

i32 t_script_binary_arithmetic_expression::evaluate(t_expression_context_object const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

i32 t_script_binary_arithmetic_expression::evaluate(t_expression_context_army const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

i32 t_script_binary_arithmetic_expression::evaluate(t_expression_context_global const& context) const
{
	return do_evaluation(get_left_subexpression().evaluate(context), get_right_subexpression().evaluate(context));
}

i32 t_script_expression_plus::do_evaluation(i32 left, i32 right) const
{
	return left + right;
}

i32 t_script_expression_minus::do_evaluation(i32 left, i32 right) const
{
	return left - right;
}

i32 t_script_expression_times::do_evaluation(i32 left, i32 right) const
{
	return left * right;
}

// Retail bug: meant to divide by 1 in place of 0, this returns the divisor, or 1 if the quotient is
// 0. It still divides by 0. 7 / 2 gives 2, and 1 / 2 gives 1.
i32 t_script_expression_divided_by::do_evaluation(i32 left, i32 right) const
{
#if HOMM4_FIX_BUGS
	return left / (right ? right : 1);
#else
	return left / right ? right : 1;
#endif
}

// Retail bug: the same as with the division. In the contest map "Who First" a script
// wakes the dragons if `dow % 2 == 0`, but `dow % 2` is 2 on odd days and 1 on even
// ones, so they sleep for ever.
i32 t_script_expression_remainder::do_evaluation(i32 left, i32 right) const
{
#if HOMM4_FIX_BUGS
	return left % (right ? right : 1);
#else
	return left % right ? right : 1;
#endif
}

i32 t_script_unary_arithmetic_expression::evaluate(t_expression_context_hero const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

i32 t_script_unary_arithmetic_expression::evaluate(t_expression_context_town const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

i32 t_script_unary_arithmetic_expression::evaluate(t_expression_context_object const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

i32 t_script_unary_arithmetic_expression::evaluate(t_expression_context_army const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

i32 t_script_unary_arithmetic_expression::evaluate(t_expression_context_global const& context) const
{
	return do_evaluation(get_subexpression().evaluate(context));
}

// Retail bug: this is 1 for 0 and 0 for all other numbers, not the negative number. No map uses it.
i32 t_script_expression_negate::do_evaluation(i32 value) const
{
#if HOMM4_FIX_BUGS
	return -value;
#else
	return !value;
#endif
}
