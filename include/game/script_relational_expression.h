// The comparisons of two numbers.
#ifndef SCRIPT_RELATIONAL_EXPRESSION_H
#define SCRIPT_RELATIONAL_EXPRESSION_H

#include "script_compound_expression.h"

class t_script_relational_expression
	: public t_script_binary_expression<t_abstract_script_boolean_expression, t_abstract_script_numeric_expression>
{
public:
	virtual bool evaluate(t_expression_context_hero const& context) const;
	virtual bool evaluate(t_expression_context_town const& context) const;
	virtual bool evaluate(t_expression_context_object const& context) const;
	virtual bool evaluate(t_expression_context_army const& context) const;
	virtual bool evaluate(t_expression_context_global const& context) const;

protected:
	virtual bool do_evaluation(int left, int right) const = 0;
}; // SIZE(t_script_relational_expression, 0x10)

class t_script_expression_equals : public t_script_relational_expression
{
protected:
	virtual bool do_evaluation(int left, int right) const;
}; // SIZE(t_script_expression_equals, 0x10)

template <>
class t_script_boolean_expression<k_script_boolean_equals>
	: public t_script_boolean_expression_base<k_script_boolean_equals, t_script_expression_equals>
{
};

class t_script_expression_less_than : public t_script_relational_expression
{
protected:
	virtual bool do_evaluation(int left, int right) const;
}; // SIZE(t_script_expression_less_than, 0x10)

template <>
class t_script_boolean_expression<k_script_boolean_less_than>
	: public t_script_boolean_expression_base<k_script_boolean_less_than, t_script_expression_less_than>
{
};

class t_script_expression_greater_than : public t_script_relational_expression
{
protected:
	virtual bool do_evaluation(int left, int right) const;
}; // SIZE(t_script_expression_greater_than, 0x10)

template <>
class t_script_boolean_expression<k_script_boolean_greater_than>
	: public t_script_boolean_expression_base<k_script_boolean_greater_than, t_script_expression_greater_than>
{
};

class t_script_expression_less_than_or_equals : public t_script_relational_expression
{
protected:
	virtual bool do_evaluation(int left, int right) const;
}; // SIZE(t_script_expression_less_than_or_equals, 0x10)

template <>
class t_script_boolean_expression<k_script_boolean_less_than_or_equals>
	: public t_script_boolean_expression_base<k_script_boolean_less_than_or_equals, t_script_expression_less_than_or_equals>
{
};

class t_script_expression_greater_than_or_equals : public t_script_relational_expression
{
protected:
	virtual bool do_evaluation(int left, int right) const;
}; // SIZE(t_script_expression_greater_than_or_equals, 0x10)

template <>
class t_script_boolean_expression<k_script_boolean_greater_than_or_equals>
	: public t_script_boolean_expression_base<k_script_boolean_greater_than_or_equals, t_script_expression_greater_than_or_equals>
{
};

#endif
