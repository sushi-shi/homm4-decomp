// The expressions that compute with numbers.
#ifndef SCRIPT_ARITHMETIC_EXPRESSION_H
#define SCRIPT_ARITHMETIC_EXPRESSION_H

#include "script_compound_expression.h"

class t_script_unary_arithmetic_expression
	: public t_script_unary_expression<t_abstract_script_numeric_expression, t_abstract_script_numeric_expression>
{
public:
	virtual int evaluate(t_expression_context_hero const& context) const;
	virtual int evaluate(t_expression_context_town const& context) const;
	virtual int evaluate(t_expression_context_object const& context) const;
	virtual int evaluate(t_expression_context_army const& context) const;
	virtual int evaluate(t_expression_context_global const& context) const;

protected:
	virtual int do_evaluation(int value) const = 0;
}; // SIZE(t_script_unary_arithmetic_expression, 0xc)

class t_script_expression_negate : public t_script_unary_arithmetic_expression
{
protected:
	virtual int do_evaluation(int value) const;
}; // SIZE(t_script_expression_negate, 0xc)

template <>
class t_script_numeric_expression<k_script_numeric_negate>
	: public t_script_numeric_expression_base<k_script_numeric_negate, t_script_expression_negate>
{
};

class t_script_binary_arithmetic_expression
	: public t_script_binary_expression<t_abstract_script_numeric_expression, t_abstract_script_numeric_expression>
{
public:
	virtual int evaluate(t_expression_context_hero const& context) const;
	virtual int evaluate(t_expression_context_town const& context) const;
	virtual int evaluate(t_expression_context_object const& context) const;
	virtual int evaluate(t_expression_context_army const& context) const;
	virtual int evaluate(t_expression_context_global const& context) const;

protected:
	virtual int do_evaluation(int left, int right) const = 0;
}; // SIZE(t_script_binary_arithmetic_expression, 0x10)

class t_script_expression_plus : public t_script_binary_arithmetic_expression
{
protected:
	virtual int do_evaluation(int left, int right) const;
}; // SIZE(t_script_expression_plus, 0x10)

template <>
class t_script_numeric_expression<k_script_numeric_plus>
	: public t_script_numeric_expression_base<k_script_numeric_plus, t_script_expression_plus>
{
};

class t_script_expression_minus : public t_script_binary_arithmetic_expression
{
protected:
	virtual int do_evaluation(int left, int right) const;
}; // SIZE(t_script_expression_minus, 0x10)

template <>
class t_script_numeric_expression<k_script_numeric_minus>
	: public t_script_numeric_expression_base<k_script_numeric_minus, t_script_expression_minus>
{
};

class t_script_expression_times : public t_script_binary_arithmetic_expression
{
protected:
	virtual int do_evaluation(int left, int right) const;
}; // SIZE(t_script_expression_times, 0x10)

template <>
class t_script_numeric_expression<k_script_numeric_times>
	: public t_script_numeric_expression_base<k_script_numeric_times, t_script_expression_times>
{
};

class t_script_expression_divided_by : public t_script_binary_arithmetic_expression
{
protected:
	virtual int do_evaluation(int left, int right) const;
}; // SIZE(t_script_expression_divided_by, 0x10)

template <>
class t_script_numeric_expression<k_script_numeric_divided_by>
	: public t_script_numeric_expression_base<k_script_numeric_divided_by, t_script_expression_divided_by>
{
};

class t_script_expression_remainder : public t_script_binary_arithmetic_expression
{
protected:
	virtual int do_evaluation(int left, int right) const;
}; // SIZE(t_script_expression_remainder, 0x10)

template <>
class t_script_numeric_expression<k_script_numeric_remainder>
	: public t_script_numeric_expression_base<k_script_numeric_remainder, t_script_expression_remainder>
{
};

#endif
