// The expressions that compute with numbers.
#ifndef SCRIPT_ARITHMETIC_EXPRESSION_H
#define SCRIPT_ARITHMETIC_EXPRESSION_H

#include "fixed_ints.h"
#include "script_compound_expression.h"

class t_script_unary_arithmetic_expression
	: public t_script_unary_expression<t_abstract_script_numeric_expression, t_abstract_script_numeric_expression>
{
public:
	virtual i32 evaluate(t_expression_context_hero const& context) const;
	virtual i32 evaluate(t_expression_context_town const& context) const;
	virtual i32 evaluate(t_expression_context_object const& context) const;
	virtual i32 evaluate(t_expression_context_army const& context) const;
	virtual i32 evaluate(t_expression_context_global const& context) const;

protected:
	virtual i32 do_evaluation(i32 value) const = 0;
};

class t_script_expression_negate : public t_script_unary_arithmetic_expression
{
protected:
	virtual i32 do_evaluation(i32 value) const;
};

template <>
class t_script_numeric_expression<k_script_numeric_negate>
	: public t_script_numeric_expression_base<k_script_numeric_negate, t_script_expression_negate>
{
};

class t_script_binary_arithmetic_expression
	: public t_script_binary_expression<t_abstract_script_numeric_expression, t_abstract_script_numeric_expression>
{
public:
	virtual i32 evaluate(t_expression_context_hero const& context) const;
	virtual i32 evaluate(t_expression_context_town const& context) const;
	virtual i32 evaluate(t_expression_context_object const& context) const;
	virtual i32 evaluate(t_expression_context_army const& context) const;
	virtual i32 evaluate(t_expression_context_global const& context) const;

protected:
	virtual i32 do_evaluation(i32 left, i32 right) const = 0;
};

class t_script_expression_plus : public t_script_binary_arithmetic_expression
{
protected:
	virtual i32 do_evaluation(i32 left, i32 right) const;
};

template <>
class t_script_numeric_expression<k_script_numeric_plus>
	: public t_script_numeric_expression_base<k_script_numeric_plus, t_script_expression_plus>
{
};

class t_script_expression_minus : public t_script_binary_arithmetic_expression
{
protected:
	virtual i32 do_evaluation(i32 left, i32 right) const;
};

template <>
class t_script_numeric_expression<k_script_numeric_minus>
	: public t_script_numeric_expression_base<k_script_numeric_minus, t_script_expression_minus>
{
};

class t_script_expression_times : public t_script_binary_arithmetic_expression
{
protected:
	virtual i32 do_evaluation(i32 left, i32 right) const;
};

template <>
class t_script_numeric_expression<k_script_numeric_times>
	: public t_script_numeric_expression_base<k_script_numeric_times, t_script_expression_times>
{
};

class t_script_expression_divided_by : public t_script_binary_arithmetic_expression
{
protected:
	virtual i32 do_evaluation(i32 left, i32 right) const;
};

template <>
class t_script_numeric_expression<k_script_numeric_divided_by>
	: public t_script_numeric_expression_base<k_script_numeric_divided_by, t_script_expression_divided_by>
{
};

class t_script_expression_remainder : public t_script_binary_arithmetic_expression
{
protected:
	virtual i32 do_evaluation(i32 left, i32 right) const;
};

template <>
class t_script_numeric_expression<k_script_numeric_remainder>
	: public t_script_numeric_expression_base<k_script_numeric_remainder, t_script_expression_remainder>
{
};

#endif
