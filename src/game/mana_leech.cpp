#include "precompiled.h"

#include "mana_leech.h"

#include "battlefield.h"
#include "can_cast.h"
#include "combat_action_message.h"
#include "combat_creature.h"
#include "combat_creature_list.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "missile_type.h"
#include "va.h"

static void               execute_leech(t_combat_creature& creature, t_combat_creature* target, t_combat_action_message message);
static t_combat_creature* find_leech_recipient(t_battlefield& battlefield, t_combat_creature& creature);
static t_combat_creature* find_leech_target(t_battlefield& battlefield, t_combat_creature& creature);
static bool               knows_any_spells(t_combat_creature const& creature);
static void               leech_impact(t_counted_ptr<t_combat_creature> target, t_map_point_2d position,
                                       t_combat_action_message message);
static void               receive_mana(t_counted_ptr<t_combat_creature> creature, t_map_point_2d position, int amount);

DATA(0x00abe548)
static t_external_string const k_text_mana_leech("combat_action.mana_leech_ability");

VA(0x00776b00, 0x349)
bool begin_mana_leech(t_battlefield& battlefield)
{
	t_combat_creature*              creature = battlefield.get_acting_creature();
	t_handler_1<t_combat_creature&> handler;

	if (creature->has_leeched())
		return false;
	creature->set_leeched(true);

	t_combat_creature* target = find_leech_target(battlefield, *creature);

	if (target == 0)
		return false;

	t_handler_1<t_combat_creature&> end_handler;
	t_combat_action_message         message(*creature, k_text_mana_leech, k_combat_action_message_priority_2);

	handler = add_2nd_argument(add_3rd_argument(function_3_handler(execute_leech), message), target);
	end_handler = discard_argument<t_combat_creature&>(bound_handler(battlefield, &t_battlefield::update_state));
	battlefield.begin_spell(target, handler, end_handler, message);
	return true;
}

// The enemy with the least resistance, and of these the nearest one.
static t_combat_creature* find_leech_target(t_battlefield& battlefield, t_combat_creature& creature)
{
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	t_combat_creature*               result = 0;
	int                              result_resistance;
	int                              result_distance;

	for (; iterator != end; iterator++)
	{
		t_combat_creature* target = *iterator;

		if (creature.get_controller() == target->get_controller())
			continue;
		if (target->get_number() == 0)
			continue;
		if (target->get_spell_points() < 1)
			continue;
		if (!can_affect(creature, k_spell_mana_leech, *target))
			continue;
		if (!battlefield.can_see(creature, *target))
			continue;

		int resistance = target->get_magic_resistance(k_spell_mana_leech);
		int distance = creature.get_edge_distance(*target);

		if (result != 0)
		{
			if (resistance > result_resistance)
				continue;
			if (resistance == result_resistance && distance > result_distance)
				continue;
		}
		result_resistance = resistance;
		result_distance = distance;
		result = target;
	}
	return result;
}

VA(0x00776e90, 0x2b1)
static void execute_leech(t_combat_creature& creature, t_combat_creature* target, t_combat_action_message message)
{
	t_battlefield&                                                battlefield = creature.get_battlefield();
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;
	int                                                           amount = creature.get_spell_power(k_spell_mana_leech, -1);

	if (!battlefield.check_resistance(creature, *target, k_spell_mana_leech))
	{
		battlefield.update_state();
		return;
	}
	if (amount > target->get_spell_points())
		amount = target->get_spell_points();
	handler = add_3rd_argument(function_3_handler(leech_impact), message);
	battlefield.launch_missile(k_missile_mana, *target, target->get_body_center(), creature.get_body_center(), handler, message);
	battlefield.add_text(*target, format_string("-%i", amount), target->get_message_color(), k_message_icon_spell_points);
}

VA(0x00777150, 0x38e)
static void leech_impact(t_counted_ptr<t_combat_creature> target, t_map_point_2d, t_combat_action_message message)
{
	t_battlefield&     battlefield = target->get_battlefield();
	t_combat_creature* creature = battlefield.get_acting_creature();
	int                amount = creature->get_spell_power(k_spell_mana_leech, -1);

	if (amount > target->get_spell_points())
		amount = target->get_spell_points();
	target->change_spell_points(-amount);

	t_combat_creature* recipient = find_leech_recipient(battlefield, *creature);

	if (recipient == 0)
	{
		battlefield.update_state();
		return;
	}

	t_direction                                                   direction = get_direction(*creature, *recipient);
	t_handler_2<t_counted_ptr<t_combat_creature>, t_map_point_2d> handler;

	battlefield.set_current_direction(*creature, direction);
	creature->set_wait_animation();
	handler = add_3rd_argument(function_3_handler(receive_mana), amount);
	battlefield.launch_missile(k_missile_mana, *creature, creature->get_spell_origin(), recipient->get_body_center(), handler,
	                           message);
}

// The own creature with the smallest part of its spell points left, and of these the nearest one.
static t_combat_creature* find_leech_recipient(t_battlefield& battlefield, t_combat_creature& creature)
{
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	t_combat_creature*               result = 0;
	float                            result_ratio;
	int                              result_distance;

	for (; iterator != end; iterator++)
	{
		t_combat_creature* recipient = *iterator;

		if (creature.get_controller() != recipient->get_controller())
			continue;
		if (recipient->get_number() == 0)
			continue;
		if (recipient->get_maximum_spell_points() < 1)
			continue;
		if (!knows_any_spells(*recipient))
			continue;

		float ratio = static_cast<float>(recipient->get_spell_points()) / recipient->get_maximum_spell_points();
		int   distance = creature.get_edge_distance(*recipient);

		if (result != 0)
		{
			if (ratio > result_ratio)
				continue;
			if (ratio == result_ratio && distance > result_distance)
				continue;
		}
		result_ratio = ratio;
		result_distance = distance;
		result = recipient;
	}
	return result;
}

VA(0x007774e0, 0x2b)
static bool knows_any_spells(t_combat_creature const& creature)
{
	for (t_spell spell = static_cast<t_spell>(0); spell < k_spell_count; enum_incr(spell))
	{
		if (creature.knows_spell(spell))
			return true;
	}
	return false;
}

VA(0x00777510, 0xfe)
static void receive_mana(t_counted_ptr<t_combat_creature> creature, t_map_point_2d position, int amount)
{
	t_battlefield& battlefield = creature->get_battlefield();

	position = position >> 4;

	t_combat_creature* recipient = battlefield.get_creature(position);

	recipient->change_spell_points(amount);
	battlefield.add_text(*recipient, format_string("+%i", amount), recipient->get_message_color(), k_message_icon_spell_points);
	battlefield.update_state();
}
