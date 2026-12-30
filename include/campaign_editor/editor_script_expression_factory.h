// Makes the expressions of a script out of a map. There is one factory for each kind of expression.
//
// Evidence: both classes are in the type information with one virtual function each. The names of
// the members are ours.
#ifndef EDITOR_SCRIPT_EXPRESSION_FACTORY_H
#define EDITOR_SCRIPT_EXPRESSION_FACTORY_H

#include "editor_script_expression.h"

class t_editor_script_numeric_expression_factory
{
public:
	virtual std::auto_ptr<t_editor_script_numeric_expression> read(std::streambuf& stream, int version) const = 0;

protected:
	t_editor_script_numeric_expression_factory(t_script_numeric_expression_type type);
	~t_editor_script_numeric_expression_factory()
	{
	}
}; // SIZE(t_editor_script_numeric_expression_factory, 0x4)

class t_editor_script_boolean_expression_factory
{
public:
	virtual std::auto_ptr<t_editor_script_boolean_expression> read(std::streambuf& stream, int version) const = 0;

protected:
	t_editor_script_boolean_expression_factory(t_script_boolean_expression_type type);
	~t_editor_script_boolean_expression_factory()
	{
	}
}; // SIZE(t_editor_script_boolean_expression_factory, 0x4)

#endif
