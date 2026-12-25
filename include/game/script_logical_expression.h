// The expressions `not`, `and` and `or`. Both parts are always evaluated.
#ifndef SCRIPT_LOGICAL_EXPRESSION_H
#define SCRIPT_LOGICAL_EXPRESSION_H

#include "script_compound_expression.h"

class t_script_unary_logical_expression
	: public t_script_unary_expression<t_abstract_script_boolean_expression, t_abstract_script_boolean_expression>
{
public:
	virtual bool evaluate(t_expression_context_hero const& context) const;
	virtual bool evaluate(t_expression_context_town const& context) const;
	virtual bool evaluate(t_expression_context_object const& context) const;
	virtual bool evaluate(t_expression_context_army const& context) const;
	virtual bool evaluate(t_expression_context_global const& context) const;

protected:
	virtual bool do_evaluation(bool value) const = 0;
}; // SIZE(t_script_unary_logical_expression, 0xc)

class t_script_expression_not : public t_script_unary_logical_expression
{
protected:
	virtual bool do_evaluation(bool value) const;
}; // SIZE(t_script_expression_not, 0xc)

template <>
class t_script_boolean_expression<k_script_boolean_not>
	: public t_script_boolean_expression_base<k_script_boolean_not, t_script_expression_not>
{
};

class t_script_binary_logical_expression
	: public t_script_binary_expression<t_abstract_script_boolean_expression, t_abstract_script_boolean_expression>
{
public:
	virtual bool evaluate(t_expression_context_hero const& context) const;
	virtual bool evaluate(t_expression_context_town const& context) const;
	virtual bool evaluate(t_expression_context_object const& context) const;
	virtual bool evaluate(t_expression_context_army const& context) const;
	virtual bool evaluate(t_expression_context_global const& context) const;

protected:
	virtual bool do_evaluation(bool left, bool right) const = 0;
}; // SIZE(t_script_binary_logical_expression, 0x10)

class t_script_expression_and : public t_script_binary_logical_expression
{
protected:
	virtual bool do_evaluation(bool left, bool right) const;
}; // SIZE(t_script_expression_and, 0x10)

template <>
class t_script_boolean_expression<k_script_boolean_and>
	: public t_script_boolean_expression_base<k_script_boolean_and, t_script_expression_and>
{
};

class t_script_expression_or : public t_script_binary_logical_expression
{
protected:
	virtual bool do_evaluation(bool left, bool right) const;
}; // SIZE(t_script_expression_or, 0x10)

template <>
class t_script_boolean_expression<k_script_boolean_or>
	: public t_script_boolean_expression_base<k_script_boolean_or, t_script_expression_or>
{
};

#endif
