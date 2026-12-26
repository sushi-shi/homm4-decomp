#include "precompiled.h"

#include "creature_array.h"
#include "hero.h"
#include "script_context.h"
#include "script_targeting.h"
#include "streambuf_operators.h"
#include "string_insensitive_compare.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "script_army_boolean_expression.h"

std::string const& t_script_army_has_hero::get_hero_name() const
{
	return m_hero_name;
}

VA(0x00821080, 0xa8)
bool t_script_army_has_alignment::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_army_boolean_expression::read_from_map(stream, version))
		return false;
	m_alignment = static_cast<t_town_type>(get<unsigned char>(stream));
	return m_alignment >= 0 && m_alignment < k_town_type_count;
}

VA(0x00821130, 0x79)
bool t_script_army_has_alignment::read(std::streambuf& stream, int version)
{
	if (!t_script_army_boolean_expression::read(stream, version))
		return false;
	m_alignment = get<t_town_type>(stream);
	return true;
}

bool t_script_army_has_alignment::write(std::streambuf& stream) const
{
	if (!t_script_army_boolean_expression::write(stream))
		return false;
	put(stream, m_alignment);
	return true;
}

VA(0x008211b0, 0x28)
bool t_script_army_has_alignment::evaluate(t_expression_context_hero const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), 0, context.army, context.other_army);

	return do_evaluate(army);
}

VA(0x008211e0, 0x28)
bool t_script_army_has_alignment::evaluate(t_expression_context_town const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), context.army, 0, context.other_army);

	return do_evaluate(army);
}

bool t_script_army_has_alignment::evaluate(t_expression_context_object const& context) const
{
	assert(false);
	return false;
}

VA(0x00821210, 0x28)
bool t_script_army_has_alignment::evaluate(t_expression_context_army const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), 0, context.army, context.other_army);

	return do_evaluate(army);
}

bool t_script_army_has_alignment::evaluate(t_expression_context_global const& context) const
{
	assert(false);
	return false;
}

VA(0x00821240, 0x40)
bool t_script_army_has_alignment::do_evaluate(t_creature_array const* army) const
{
	if (army == 0)
		return false;
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if ((*army)[i].get_alignment() == get_alignment())
			return true;
	}
	return false;
}

VA(0x00821280, 0x71)
bool t_script_army_has_hero::read_from_map(std::streambuf& stream, int version)
{
	return t_script_army_boolean_expression::read_from_map(stream, version) && read_string16(stream, m_hero_name);
}

bool t_script_army_has_hero::read(std::streambuf& stream, int version)
{
	if (!t_script_army_boolean_expression::read(stream, version))
		return false;
	return read_string16(stream, m_hero_name);
}

bool t_script_army_has_hero::write(std::streambuf& stream) const
{
	if (!t_script_army_boolean_expression::write(stream))
		return false;
	return write_string16(stream, m_hero_name);
}

bool t_script_army_has_hero::evaluate(t_expression_context_hero const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), 0, context.army, context.other_army);

	return do_evaluate(army);
}

bool t_script_army_has_hero::evaluate(t_expression_context_town const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), context.army, 0, context.other_army);

	return do_evaluate(army);
}

bool t_script_army_has_hero::evaluate(t_expression_context_object const& context) const
{
	assert(false);
	return false;
}

bool t_script_army_has_hero::evaluate(t_expression_context_army const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), 0, context.army, context.other_army);

	return do_evaluate(army);
}

bool t_script_army_has_hero::evaluate(t_expression_context_global const& context) const
{
	assert(false);
	return false;
}

VA(0x00821300, 0xd6)
bool t_script_army_has_hero::do_evaluate(t_creature_array const* army) const
{
	if (army == 0)
		return false;
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = (*army)[i].get_hero();

		if (hero != 0 && string_insensitive_compare(hero->get_name(false), get_hero_name()) == 0)
			return true;
	}
	return false;
}
