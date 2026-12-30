#include "precompiled.h"

#include "script_creatures_in_army.h"

#include "creature.h"
#include "creature_array.h"
#include "script_context.h"
#include "script_targeting.h"
#include "streambuf_operators.h"

VA(0x00825cd0, 0x7d)
int t_script_creatures_in_army::evaluate(t_expression_context_hero const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), NULL, context.army, context.other_army);

	return do_evaluate(army);
}

VA(0x00825d50, 0x7d)
int t_script_creatures_in_army::evaluate(t_expression_context_town const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), context.army, NULL, context.other_army);

	return do_evaluate(army);
}

int t_script_creatures_in_army::evaluate(t_expression_context_object const& context) const
{
	assert(false);
	return 0;
}

VA(0x00825dd0, 0x7d)
int t_script_creatures_in_army::evaluate(t_expression_context_army const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), NULL, context.army, context.other_army);

	return do_evaluate(army);
}

int t_script_creatures_in_army::evaluate(t_expression_context_global const& context) const
{
	assert(false);
	return 0;
}

int t_script_creatures_in_army::do_evaluate(t_creature_array const* army) const
{
	int result = 0;

	if (army != NULL)
	{
		for (int i = 0; i < t_creature_array::k_size; i++)
		{
			t_creature const* creature = (*army)[i].get_creature();

			if (creature != NULL && creature->get_creature_type() == get_creature_type())
				result += creature->get_number();
		}
	}
	return result;
}

VA(0x00825e50, 0xa8)
bool t_script_creatures_in_army::read_from_map(std::streambuf& stream, int version)
{
	if (!t_script_targeted_numeric_expression<t_script_army_target>::read_from_map(stream, version))
		return false;
	m_creature_type = static_cast<t_creature_type>(get<unsigned short>(stream));
	return m_creature_type >= 0 && m_creature_type < k_creature_count;
}

bool t_script_creatures_in_army::read(std::streambuf& stream, int version)
{
	if (!t_script_targeted_numeric_expression<t_script_army_target>::read(stream, version))
		return false;
	m_creature_type = get<t_creature_type>(stream);
	return true;
}

VA(0x00825f00, 0xcc)
bool t_script_creatures_in_army::write(std::streambuf& stream) const
{
	if (!t_script_targeted_numeric_expression<t_script_army_target>::write(stream))
		return false;
	put(stream, m_creature_type);
	return true;
}

VA(0x00825fd0, 0x54)
int t_script_total_creatures_in_army::evaluate(t_expression_context_hero const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), NULL, context.army, context.other_army);

	return do_evaluate(army);
}

VA(0x00826030, 0x54)
int t_script_total_creatures_in_army::evaluate(t_expression_context_town const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), context.army, NULL, context.other_army);

	return do_evaluate(army);
}

int t_script_total_creatures_in_army::evaluate(t_expression_context_object const& context) const
{
	assert(false);
	return 0;
}

VA(0x00826090, 0x54)
int t_script_total_creatures_in_army::evaluate(t_expression_context_army const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), NULL, context.army, context.other_army);

	return do_evaluate(army);
}

int t_script_total_creatures_in_army::evaluate(t_expression_context_global const& context) const
{
	assert(false);
	return 0;
}

int t_script_total_creatures_in_army::do_evaluate(t_creature_array const* army) const
{
	int result = 0;

	if (army != NULL)
	{
		for (int i = 0; i < t_creature_array::k_size; i++)
		{
			t_creature const* creature = (*army)[i].get_const_creature();

			if (creature != NULL)
				result += creature->get_number();
		}
	}
	return result;
}

VA(0x008260f0, 0x4e)
int t_script_total_heroes_in_army::evaluate(t_expression_context_hero const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), NULL, context.army, context.other_army);

	return do_evaluate(army);
}

VA(0x00826140, 0x4e)
int t_script_total_heroes_in_army::evaluate(t_expression_context_town const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), context.army, NULL, context.other_army);

	return do_evaluate(army);
}

VA(0x00826190, 0x5)
int t_script_total_heroes_in_army::evaluate(t_expression_context_object const& context) const
{
	assert(false);
	return 0;
}

VA(0x008261a0, 0x4e)
int t_script_total_heroes_in_army::evaluate(t_expression_context_army const& context) const
{
	t_creature_array const* army = select_army_by_target(get_target(), NULL, context.army, context.other_army);

	return do_evaluate(army);
}

int t_script_total_heroes_in_army::evaluate(t_expression_context_global const& context) const
{
	assert(false);
	return 0;
}

int t_script_total_heroes_in_army::do_evaluate(t_creature_array const* army) const
{
	int result = 0;

	if (army != NULL)
	{
		for (int i = 0; i < t_creature_array::k_size; i++)
		{
			t_hero const* hero = (*army)[i].get_const_hero();

			if (hero != NULL)
				result++;
		}
	}
	return result;
}
