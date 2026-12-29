#include "precompiled.h"

#include "script_has_artifact.h"

#include "army_array.h"
#include "creature_array.h"
#include "default_artifacts.h"
#include "enum_operators.h"
#include "hero.h"
#include "player.h"
#include "script_context.h"
#include "script_targeting.h"
#include "streambuf_operators.h"
#include "town.h"

VA(0x0082c260, 0x70)
bool t_script_has_artifact::evaluate(t_expression_context_hero const& context) const
{
	if (m_is_player_target)
	{
		t_player const* player = select_player_by_target(m_target.player, context.adventure_map, NULL, context.player,
		                                                 context.other_player);

		return do_evaluate(player);
	}
	if (m_target.stack == k_script_stack_target_this)
		return do_evaluate(context.hero);

	t_creature_array const* army = select_creature_array_by_target(m_target.stack, NULL, context.army, context.other_army);

	return do_evaluate(army);
}

VA(0x0082c2d0, 0x73)
bool t_script_has_artifact::evaluate(t_expression_context_town const& context) const
{
	if (m_is_player_target)
	{
		t_player const* player = select_player_by_target(m_target.player, context.adventure_map, context.object,
		                                                 context.army != NULL ? context.army->get_owner() : NULL,
		                                                 context.other_player);

		return do_evaluate(player);
	}

	t_creature_array const* army = select_creature_array_by_target(m_target.stack, context.army, NULL, context.other_army);

	return do_evaluate(army);
}

VA(0x0082c350, 0x55)
bool t_script_has_artifact::evaluate(t_expression_context_army const& context) const
{
	if (m_is_player_target)
	{
		t_player const* player = select_player_by_target(m_target.player, context.adventure_map, NULL, context.player,
		                                                 context.other_player);

		return do_evaluate(player);
	}

	t_creature_array const* army = select_creature_array_by_target(m_target.stack, NULL, context.army, context.other_army);

	return do_evaluate(army);
}

VA(0x0082c3b0, 0x35)
bool t_script_has_artifact::evaluate(t_expression_context_object const& context) const
{
	if (m_is_player_target)
	{
		t_player const* player = select_player_by_target(m_target.player, context.adventure_map, NULL, NULL, NULL);

		return do_evaluate(player);
	}
	assert(false);
	return false;
}

bool t_script_has_artifact::evaluate(t_expression_context_global const& context) const
{
	if (m_is_player_target)
	{
		t_player const* player = select_player_by_target(m_target.player, context.adventure_map, NULL, NULL, NULL);

		return do_evaluate(player);
	}
	assert(false);
	return false;
}

VA(0x0082c3f0, 0x65)
bool t_script_has_artifact::do_evaluate(t_creature_stack const* stack) const
{
	if (stack == NULL)
		return false;

	int i;

	for (i = 0; i < stack->get_backpack_count(); i++)
	{
		if (stack->get_backpack_slot(i).get_icon() == m_artifact.get_icon())
			return true;
	}
	for (t_artifact_slot slot = k_artifact_slot_bow; slot < k_artifact_slot_hero_count; enum_incr(slot))
	{
		t_artifact const& artifact = stack->get_artifact(slot);

		if (artifact.get_icon() == m_artifact.get_icon())
			return true;
	}
	return false;
}

VA(0x0082c460, 0x39)
bool t_script_has_artifact::do_evaluate(t_creature_array const* army) const
{
	if (army == NULL)
		return false;
	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const* stack = &(*army)[i];

		if (do_evaluate(stack))
			return true;
	}
	return false;
}

VA(0x0082c4a0, 0xec)
bool t_script_has_artifact::do_evaluate(t_player const* player) const
{
	if (player == NULL)
		return false;

	t_army_array const* armies = player->get_armies();

	if (armies == NULL)
		return false;

	int count = armies->size();

	for (int i = 0; i < count; i++)
	{
		t_counted_ptr<t_army> army = (*armies)[i];

		if (army.get() == NULL)
			continue;
		if (do_evaluate(&army->get_creatures()))
			return true;
	}
	return false;
}

VA(0x0082c590, 0xc7)
bool t_script_has_artifact::read(std::streambuf& stream, int version)
{
	if (!t_abstract_script_boolean_expression::read(stream, version))
		return false;
	m_is_player_target = get<bool>(stream);
	if (m_is_player_target)
		m_target.player = get<t_script_player_target>(stream);
	else
		m_target.stack = get<t_script_stack_target>(stream);
	return m_artifact.read(stream);
}

VA(0x0082c660, 0x148)
bool t_script_has_artifact::read_from_map(std::streambuf& stream, int version)
{
	bool valid;

	m_is_player_target = get<unsigned char>(stream) != 0;
	if (m_is_player_target)
		valid = read_script_target_from_map(stream, version, m_target.player);
	else
		valid = read_script_target_from_map(stream, version, m_target.stack);
	if (!valid)
		return false;
	return ::read_from_map(stream, m_artifact);
}

VA(0x0082c7b0, 0xf9)
bool t_script_has_artifact::write(std::streambuf& stream) const
{
	if (!t_abstract_script_boolean_expression::write(stream))
		return false;
	put(stream, m_is_player_target);
	if (m_is_player_target)
		put(stream, m_target.player);
	else
		put(stream, m_target.stack);
	return m_artifact.write(stream);
}
