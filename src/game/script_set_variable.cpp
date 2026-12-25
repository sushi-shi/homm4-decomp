#include "precompiled.h"

#include "script_set_variable.h"

#include "adventure_map.h"
#include "va.h"

VA(0x00835320, 0x64)
void t_script_set_numeric_variable::execute(t_script_context_hero const& context,
                                            t_counted_ptr<t_script_action_execution_context>& execution) const
{
	int value = get_expression().evaluate(t_expression_context_hero(context));

	context.adventure_map->set_numeric_script_variable(get_variable_name(), value);
}

VA(0x00835390, 0x74)
void t_script_set_numeric_variable::execute(t_script_context_town const& context,
                                            t_counted_ptr<t_script_action_execution_context>& execution) const
{
	int value = get_expression().evaluate(t_expression_context_town(context));

	context.adventure_map->set_numeric_script_variable(get_variable_name(), value);
}

VA(0x00835410, 0x39)
void t_script_set_numeric_variable::execute(t_script_context_object const& context,
                                            t_counted_ptr<t_script_action_execution_context>& execution) const
{
	int value = get_expression().evaluate(t_expression_context_object(context));

	context.adventure_map->set_numeric_script_variable(get_variable_name(), value);
}

VA(0x00835450, 0x6d)
void t_script_set_numeric_variable::execute(t_script_context_army const& context,
                                            t_counted_ptr<t_script_action_execution_context>& execution) const
{
	int value = get_expression().evaluate(t_expression_context_army(context));

	context.adventure_map->set_numeric_script_variable(get_variable_name(), value);
}

VA(0x008354c0, 0x2c)
void t_script_set_numeric_variable::execute(t_script_context_global const& context,
                                            t_counted_ptr<t_script_action_execution_context>& execution) const
{
	int value = get_expression().evaluate(t_expression_context_global(context));

	context.adventure_map->set_numeric_script_variable(get_variable_name(), value);
}

VA(0x008354f0, 0x6c)
void t_script_set_boolean_variable::execute(t_script_context_hero const& context,
                                            t_counted_ptr<t_script_action_execution_context>& execution) const
{
	bool value = get_expression().evaluate(t_expression_context_hero(context));

	context.adventure_map->set_boolean_script_variable(get_variable_name(), value);
}

VA(0x00835560, 0x7c)
void t_script_set_boolean_variable::execute(t_script_context_town const& context,
                                            t_counted_ptr<t_script_action_execution_context>& execution) const
{
	bool value = get_expression().evaluate(t_expression_context_town(context));

	context.adventure_map->set_boolean_script_variable(get_variable_name(), value);
}

VA(0x008355e0, 0x41)
void t_script_set_boolean_variable::execute(t_script_context_object const& context,
                                            t_counted_ptr<t_script_action_execution_context>& execution) const
{
	bool value = get_expression().evaluate(t_expression_context_object(context));

	context.adventure_map->set_boolean_script_variable(get_variable_name(), value);
}

VA(0x00835630, 0x75)
void t_script_set_boolean_variable::execute(t_script_context_army const& context,
                                            t_counted_ptr<t_script_action_execution_context>& execution) const
{
	bool value = get_expression().evaluate(t_expression_context_army(context));

	context.adventure_map->set_boolean_script_variable(get_variable_name(), value);
}

VA(0x008356b0, 0x34)
void t_script_set_boolean_variable::execute(t_script_context_global const& context,
                                            t_counted_ptr<t_script_action_execution_context>& execution) const
{
	bool value = get_expression().evaluate(t_expression_context_global(context));

	context.adventure_map->set_boolean_script_variable(get_variable_name(), value);
}
