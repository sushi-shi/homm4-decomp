// Makes the expressions of a script out of a map. There is one factory for each kind of expression.
#ifndef EDITOR_SCRIPT_EXPRESSION_FACTORY_H
#define EDITOR_SCRIPT_EXPRESSION_FACTORY_H

#include "fixed_ints.h"
#include "editor_script_expression.h"

class t_editor_script_numeric_expression_factory
{
public:
	virtual std::unique_ptr<t_editor_script_numeric_expression> read(std::streambuf& stream, i32 version) const = 0;

protected:
	t_editor_script_numeric_expression_factory(t_script_numeric_expression_type type);
	~t_editor_script_numeric_expression_factory()
	{
	}
};

class t_editor_script_boolean_expression_factory
{
public:
	virtual std::unique_ptr<t_editor_script_boolean_expression> read(std::streambuf& stream, i32 version) const = 0;

protected:
	t_editor_script_boolean_expression_factory(t_script_boolean_expression_type type);
	~t_editor_script_boolean_expression_factory()
	{
	}
};

#endif
