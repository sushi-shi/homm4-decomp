#include "precompiled.h"

#include "script_hero_numeric_expression.h"

#include "hero.h"
#include "script_context.h"
#include "script_targeting.h"
#include "streambuf_operators.h"
#include "va.h"

VA(0x0082CB70, 0x2f)
int t_script_hero_experience_level::evaluate(t_expression_context_hero const& context) const
{
	t_hero const* hero = select_hero_by_target(get_target(), 0, context.hero, context.army, context.other_army);

	return hero != 0 ? hero->get_level() : 0;
}

VA(0x0082CBA0, 0x2d)
int t_script_hero_experience_level::evaluate(t_expression_context_town const& context) const
{
	t_hero const* hero = select_hero_by_target(get_target(), context.army, 0, 0, context.other_army);

	return hero != 0 ? hero->get_level() : 0;
}

int t_script_hero_experience_level::evaluate(t_expression_context_object const& context) const
{
	assert(false);
	return 0;
}

VA(0x0082CBD0, 0x2d)
int t_script_hero_experience_level::evaluate(t_expression_context_army const& context) const
{
	t_hero const* hero = select_hero_by_target(get_target(), 0, 0, context.army, context.other_army);

	return hero != 0 ? hero->get_level() : 0;
}

int t_script_hero_experience_level::evaluate(t_expression_context_global const& context) const
{
	assert(false);
	return 0;
}

VA(0x0082CC00, 0xa8)
bool t_script_hero_skill_mastery::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_hero_numeric_expression::read_from_map(stream, version))
		return false;
	m_skill_type = static_cast<t_skill_type>(get<unsigned char>(stream));
	return m_skill_type >= 0 && m_skill_type < k_skill_type_count;
}

VA(0x0082CCB0, 0x8f)
bool t_script_hero_skill_mastery::read(std::streambuf& stream, int version)
{
	if (!t_script_hero_numeric_expression::read(stream, version))
		return false;
	m_skill_type = get<t_skill_type>(stream);
	return m_skill_type >= 0 && m_skill_type < k_skill_type_count;
}

bool t_script_hero_skill_mastery::write(std::streambuf& stream) const
{
	if (!t_script_hero_numeric_expression::write(stream))
		return false;
	put(stream, m_skill_type);
	return true;
}

VA(0x0082CD40, 0x3b)
int t_script_hero_skill_mastery::evaluate(t_expression_context_hero const& context) const
{
	t_hero const* hero = select_hero_by_target(get_target(), 0, context.hero, context.army, context.other_army);

	return hero != 0 ? hero->get_skill(get_skill_type()) : 0;
}

VA(0x0082CD80, 0x39)
int t_script_hero_skill_mastery::evaluate(t_expression_context_town const& context) const
{
	t_hero const* hero = select_hero_by_target(get_target(), context.army, 0, 0, context.other_army);

	return hero != 0 ? hero->get_skill(get_skill_type()) : 0;
}

int t_script_hero_skill_mastery::evaluate(t_expression_context_object const& context) const
{
	assert(false);
	return 0;
}

VA(0x0082CDC0, 0x39)
int t_script_hero_skill_mastery::evaluate(t_expression_context_army const& context) const
{
	t_hero const* hero = select_hero_by_target(get_target(), 0, 0, context.army, context.other_army);

	return hero != 0 ? hero->get_skill(get_skill_type()) : 0;
}

int t_script_hero_skill_mastery::evaluate(t_expression_context_global const& context) const
{
	assert(false);
	return 0;
}
