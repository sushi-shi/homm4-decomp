#include "precompiled.h"

#include "script_variable_expression.h"

#include "adventure_map.h"
#include "script_context.h"
#include "va.h"

VA(0x00837350, 0x21)
int t_script_numeric_variable::evaluate(t_expression_context_global const& context) const
{
	int value;

	assert(context.adventure_map != 0);
	if (!context.adventure_map->get_numeric_script_variable(get_name(), value))
		return 0;
	return value;
}

VA(0x00837380, 0x21)
bool t_script_boolean_variable::evaluate(t_expression_context_global const& context) const
{
	bool value;

	assert(context.adventure_map != 0);
	if (!context.adventure_map->get_boolean_script_variable(get_name(), value))
		return false;
	return value;
}
