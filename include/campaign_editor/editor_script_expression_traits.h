// Values for the script expression editor and for actions that use an expression.
//
// Evidence: the editors call the same two constructors of default expressions,
// 0x004b8ce0 and 0x004b9a50. The names come from different lists for each kind.
#ifndef EDITOR_SCRIPT_EXPRESSION_TRAITS_H
#define EDITOR_SCRIPT_EXPRESSION_TRAITS_H

#include "edit_script_context_info.h"
#include "editor_script_expression_values.h"

template <class t_expression>
struct t_editor_script_expression_traits;

template <>
struct t_editor_script_expression_traits<t_editor_script_numeric_expression>
{
	static std::auto_ptr<t_editor_script_numeric_expression> default_expression()
	{
		return std::auto_ptr<t_editor_script_numeric_expression>(new t_editor_script_numeric_literal(0));
	}

	static t_editor_name_set const& get_names(t_edit_script_context_info const& context)
	{
		return context.get_numeric_variable_names();
	}
	static void add_name(t_edit_script_context_info const& context, std::string const& name)
	{
		context.add_numeric_variable_name(name);
	}
};

template <>
struct t_editor_script_expression_traits<t_editor_script_boolean_expression>
{
	static std::auto_ptr<t_editor_script_boolean_expression> default_expression()
	{
		return std::auto_ptr<t_editor_script_boolean_expression>(
			new t_editor_script_simple_boolean_expression<k_script_boolean_false>);
	}

	static t_editor_name_set const& get_names(t_edit_script_context_info const& context)
	{
		return context.get_boolean_variable_names();
	}
	static void add_name(t_edit_script_context_info const& context, std::string const& name)
	{
		context.add_boolean_variable_name(name);
	}
};

#endif
