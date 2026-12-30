#include "precompiled.h"

#include "script_specific_hero_boolean_expression.h"

#include "adventure_map.h"
#include "hero.h"
#include "script_context.h"
#include "streambuf_operators.h"

bool t_script_specific_hero_boolean_expression::read(std::streambuf& stream, i32 version)
{
	if (!t_abstract_script_boolean_expression::read(stream, version))
		return false;
	return read_string16(stream, m_hero_name);
}

bool t_script_specific_hero_boolean_expression::read_from_map(std::streambuf& stream, i32 version)
{
	return read_string16(stream, m_hero_name) && !m_hero_name.empty();
}

bool t_script_specific_hero_boolean_expression::write(std::streambuf& stream) const
{
	if (!t_abstract_script_boolean_expression::write(stream))
		return false;
	return write_string16(stream, m_hero_name);
}

bool t_script_specific_hero_boolean_expression::evaluate(t_expression_context_hero const& context) const
{
	assert(context.adventure_map != NULL);

	t_hero const* hero = context.adventure_map->get_mapped_hero(m_hero_name);

	return do_evaluate(hero);
}

bool t_script_specific_hero_boolean_expression::evaluate(t_expression_context_town const& context) const
{
	assert(context.adventure_map != NULL);

	t_hero const* hero = context.adventure_map->get_mapped_hero(m_hero_name);

	return do_evaluate(hero);
}

bool t_script_specific_hero_boolean_expression::evaluate(t_expression_context_object const& context) const
{
	assert(context.adventure_map != NULL);

	t_hero const* hero = context.adventure_map->get_mapped_hero(m_hero_name);

	return do_evaluate(hero);
}

bool t_script_specific_hero_boolean_expression::evaluate(t_expression_context_army const& context) const
{
	assert(context.adventure_map != NULL);

	t_hero const* hero = context.adventure_map->get_mapped_hero(m_hero_name);

	return do_evaluate(hero);
}

bool t_script_specific_hero_boolean_expression::evaluate(t_expression_context_global const& context) const
{
	assert(context.adventure_map != NULL);

	t_hero const* hero = context.adventure_map->get_mapped_hero(m_hero_name);

	return do_evaluate(hero);
}

bool t_script_hero_is_dead::do_evaluate(t_hero const* hero) const
{
	return hero != NULL ? hero->is_dead() : false;
}

bool t_script_hero_is_imprisoned::do_evaluate(t_hero const* hero) const
{
	return hero != NULL ? hero->is_imprisoned() : false;
}
