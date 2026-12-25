#include "precompiled.h"

#include "script_simple_expression.h"

#include "adventure_map.h"
#include "va.h"

VA(0x008361e0, 0x10)
int t_script_expression_day::evaluate(t_expression_context_global const& context) const
{
	return context.adventure_map->get_day() + 1;
}

VA(0x008361f0, 0x1a)
int t_script_expression_day_of_week::evaluate(t_expression_context_global const& context) const
{
	return context.adventure_map->get_day() % k_days_in_week + 1;
}

VA(0x00836210, 0x24)
int t_script_expression_week::evaluate(t_expression_context_global const& context) const
{
	return context.adventure_map->get_day() / k_days_in_week + 1;
}

VA(0x00836240, 0x31)
int t_script_expression_week_of_month::evaluate(t_expression_context_global const& context) const
{
	return context.adventure_map->get_day() / k_days_in_week % 4 + 1;
}

VA(0x00836280, 0x24)
int t_script_expression_month::evaluate(t_expression_context_global const& context) const
{
	return context.adventure_map->get_day() / k_days_in_month + 1;
}

bool t_script_expression_true::evaluate(t_expression_context_global const& context) const
{
	return true;
}

bool t_script_expression_false::evaluate(t_expression_context_global const& context) const
{
	return false;
}
