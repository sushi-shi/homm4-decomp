// The number of the types of expressions and the function for their keywords, by the enumeration.
//
// Evidence: in the debug map the name of the class has no mark of a source file, and the asserts
// behind it in abstract_script_expression.cpp stand in front of line 128.
#ifndef SCRIPT_EXPRESSION_TYPE_TYPE_TRAITS_H
#define SCRIPT_EXPRESSION_TYPE_TYPE_TRAITS_H

#include <string>

#include "script_expression_type.h"

template <class t_type>
struct t_script_expression_type_type_traits;

template <>
struct t_script_expression_type_type_traits<t_script_numeric_expression_type>
{
	enum
	{
		k_type_count = k_script_numeric_expression_type_count
	};

	static t_script_numeric_expression_type get_type(std::string const& keyword)
	{
		return get_script_numeric_expression_type(keyword);
	}
};

template <>
struct t_script_expression_type_type_traits<t_script_boolean_expression_type>
{
	enum
	{
		k_type_count = k_script_boolean_expression_type_count
	};

	static t_script_boolean_expression_type get_type(std::string const& keyword)
	{
		return get_script_boolean_expression_type(keyword);
	}
};

#endif
