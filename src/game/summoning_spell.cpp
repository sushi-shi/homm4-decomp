#include "precompiled.h"
#include "summoning_spell.h"

#include <assert.h>

#include <stdlib.h>

#include "abstract_combat_ai_spell_action.h"
#include "angle.h"
#include "battlefield.h"
#include "combat_ai.h"
#include "combat_spell_registration.h"
#include "combat_spell_single_target.h"
#include "combat_target.h"
#include "combat_window.h"
#include "creature.h"
#include "creature_traits.h"
#include "elements_of.h"
#include "external_string.h"
#include "map_point_2d_list.h"
#include "replace_keywords.h"
#include "simple_dialog.h"
#include "spell_properties.h"
#include "translation_animation.h"

DATA_AT(0x00995730)
static t_spell const k_summoning_spells[] = {
	k_spell_summon_elf,
	k_spell_summon_tiger,
	k_spell_summon_air_elemental,
	k_spell_summon_cerberus,
	k_spell_summon_demon,
	k_spell_summon_venom_spawn,
	k_spell_summon_devils,
	k_spell_summon_earth_elemental,
	k_spell_summon_faerie_dragon,
	k_spell_summon_fire_elemental,
	k_spell_summon_griffin,
	k_spell_summon_ice_demon,
	k_spell_summon_imps,
	k_spell_summon_leprechaun,
	k_spell_summon_mantis,
	k_spell_summon_phoenix,
	k_spell_summon_satyr,
	k_spell_summon_sprite,
	k_spell_summon_unicorn,
	k_spell_summon_waspwort,
	k_spell_summon_water_elemental,
	k_spell_summon_wolf
};

int const k_summoning_spell_count = ELEMENTS_OF(k_summoning_spells);

DATA_AT(0x00acef1c)
static t_combat_spell_registration<t_summoning_spell> const k_summoning_registration(k_summoning_spells, k_summoning_spell_count);

DATA_AT(0x00acef08)
static t_external_string const k_text_no_room("summoning_no_room.spell");

static int const k_search_margin = 4 << k_subcell_shift; // places so much farther than the nearest one count too

// Retail bug: north and northeast are neighbors, but their numbers differ by 7. So if a caster
// that looks northeast has no room there, the new creature comes to the east, and the north is
// the last choice.
VA(0x0087bac0, 0x307)
bool place_summoned_creature(t_combat_creature const& caster, t_combat_creature* creature)
{
	t_battlefield&      battlefield = caster.get_battlefield();
	t_direction         direction = caster.get_current_direction();
	t_map_point_2d      center = caster.get_footprint_center();
	t_map_point_2d      position;
	t_map_point_2d      offset;
	t_map_point_2d      cell;
	t_map_point_2d_list points;

	offset.row = offset.column = creature->get_footprint_size() << 3;
	points = battlefield.get_placement_points(center, *creature, k_search_margin);
	if (points.empty())
		return false;

	t_map_point_2d_list::iterator iterator;
	t_map_point_2d_list::iterator current;
	int                           best = k_direction_count - 1;

	for (iterator = points.begin(); iterator != points.end(); iterator++)
	{
		cell = *iterator;
		position = cell << k_subcell_shift;
		position += offset;

		int difference = abs(get_direction(center, position) - direction);

		if (difference < best)
			best = difference;
	}

	int count = 0;

	iterator = points.begin();
	while (iterator != points.end())
	{
		current = iterator;
		iterator++;
		cell = *current;
		position = cell << k_subcell_shift;
		position += offset;

		int difference = abs(get_direction(center, position) - direction);

		if (difference > best)
			points.erase(current);
		else
			count++;
	}

	int index = battlefield.get_random()(count, creature->get_battlefield_id(), caster.get_battlefield_id(), k_combat_random_summon_place);

	for (iterator = points.begin(); iterator != points.end(); iterator++)
	{
		if (index-- == 0)
			break;
	}

	t_map_point_2d chosen_cell = *iterator;
	t_map_point_3d destination(chosen_cell << k_subcell_shift, 0);

	destination.height = battlefield.compute_terrain_height_under_object(*creature, destination);
	creature->move(battlefield, destination);
	// Retail bug: the center is in parts of a cell, the other point in cells.
	direction = get_direction(center, chosen_cell);
	direction = creature->get_wait_direction(direction, chosen_cell);
	creature->set_current_direction(direction);
	creature->set_alpha(battlefield, 0);
	return true;
}

VA(0x0087bdd0, 0x3e7)
bool t_summoning_spell::begin_casting()
{
	t_combat_creature* caster = get_caster();
	t_creature_type    type = get_summoned_creature(m_spell);
	int                number = caster->get_spell_power(m_spell);
	t_battlefield&     battlefield = m_battlefield;

	assert(type != k_creature_none);

	t_combat_creature* summoned = battlefield.find_summoned_creature(m_spell, type, caster->get_controller());

	if (summoned != NULL)
	{
		summoned->add_creatures(number * summoned->get_hit_points());
		summoned->set_spell_points(summoned->get_maximum_spell_points());
		m_creature = summoned;
	}
	else
	{
		t_direction                     direction = caster->get_current_direction(); // Dead in retail (never used)
		double                          scale = m_battlefield.get_model_scale();
		bool                            defender = caster->get_controller();
		// Evidence: the game asks for the army and gives none to the creature.
		t_creature_array&               army = battlefield.get_army(m_caster->get_controller());
		t_counted_ptr<t_creature_stack> stack;

		stack = new t_creature(type, number);
		m_creature = new t_combat_creature(m_battlefield, stack, t_creature_array::k_no_slot, NULL, scale, defender);
		if (!place_summoned_creature(*caster, m_creature))
		{
			m_battlefield.get_combat_window()->net_send_skip_creature_id();
			if (!m_battlefield.is_computer_controlled(defender) && !m_battlefield.get_combat_window()->is_remote(defender))
			{
				std::string text = replace_keywords(k_text_no_room, "%creatures", stack->get_name(false));

				ok_dialog(text, false);
			}
			return false;
		}
	}
	battlefield.begin_spell(m_creature);
	return true;
}

double t_summoning_spell::get_cancel_weight(t_combat_creature const& target) const
{
	return 0.0;
}

VA(0x0087c1c0, 0x1c8)
void t_summoning_spell::execute(t_combat_creature& caster)
{
	t_counted_ptr<t_combat_spell> self = this;
	t_battlefield&                battlefield = m_battlefield;
	t_combat_action_message       message(caster, get_action_text(false), k_combat_action_message_priority_normal);

	pay_cost();
	if (m_creature->get_alpha() == 0)
	{
		battlefield.set_spell(NULL);
		m_creature->set_alpha(m_battlefield, 0);
		battlefield.place_object(m_creature, t_map_point_2d(m_creature->get_position()));
		m_creature->set_wait_animation();
		m_creature->set_influence();
		m_creature->set_spell(m_spell, message, 0, k_spell_source_cast);
		m_creature->fade_in(message);
	}
	else
		m_creature->resurrect(caster.get_spell_power(m_spell) * m_creature->get_hit_points(), true);
	play_sound();
}

// The distance of the next enemy, 1 if there is none.
static int get_closest_enemy(t_combat_creature const& creature, t_map_point_2d const& position)
{
	t_battlefield&                   battlefield = creature.get_battlefield();
	t_combat_creature_list::iterator iterator = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	int                              result = 1;
	bool                             is_first = true;

	for (; iterator != end; ++iterator)
	{
		t_combat_creature* other = *iterator;

		if (other->get_number() == 0)
			continue;
		if (other->belongs_to_defender() == creature.get_controller())
			continue;

		int distance = other->get_edge_distance(position);

		if (!is_first && distance >= result)
			continue;
		is_first = false;
		result = distance;
	}
	return result;
}

VA(0x0087c390, 0x3b7)
double get_summoning_value(t_combat_creature const& caster, t_combat_creature const& target, t_creature_type type, int number)
{
	t_battlefield&                   battlefield = caster.get_battlefield();
	t_creature_traits const&         traits = get_traits(type); // Dead in retail (never read)
	double                           scale = battlefield.get_model_scale();
	bool                             defender = caster.get_controller();
	// Evidence: the game asks for the army and gives none to the creature.
	t_creature_array&                army = battlefield.get_army(defender);
	t_counted_ptr<t_combat_creature> creature;
	t_creature_stack*                stack = new t_creature(type, number);

	creature = new t_combat_creature(battlefield, stack, t_creature_array::k_no_slot, NULL, scale, defender);

	double                           damage = (creature->get_damage_low() + creature->get_damage_high()) * 0.5;
	double                           value = (creature->get_attacks(false) + 1) * damage * creature->get_offense(false) * 0.5;
	int                              nearest = get_closest_enemy(*creature, target.get_cell_position());
	int                              movement = creature->get_combat_movement();
	int                              turns = (nearest * k_step_cost + movement - 1) / movement;

	if (turns > 1)
		value /= turns;
	if (creature->has_ability(k_ability_ranged) && nearest > 2)
	{
		double ranged_value = (creature->get_attacks(true) + 1) * damage * creature->get_offense(true) * 0.5
		                      / creature->get_range_effect(nearest, false);

		if (value < ranged_value)
			value = ranged_value;
	}
	return get_friendly_weighing_factor(battlefield, caster.get_controller()) * number * value;
}

VA(0x0087c750, 0x31a)
t_combat_spell::t_action_list t_summoning_spell::generate_combat_ai_action_list(t_combat_ai& ai)
{
	t_action_list      list;
	t_combat_creature* caster = get_caster();
	t_creature_type    type = get_summoned_creature(m_spell);
	int                number = caster->get_spell_power(m_spell);
	t_battlefield&     battlefield = m_battlefield;

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return list;
	if (get_approximate_battle_length(m_battlefield) < 2)
		return list;

	assert(type != k_creature_none);

	double             weight;
	t_combat_creature* summoned = battlefield.find_summoned_creature(m_spell, type, caster->get_controller());

	if (summoned != NULL)
		weight = summoned->get_ai_value_per_hit() * number * summoned->get_hit_points();
	else
		weight = get_summoning_value(*m_caster, *m_caster, type, number);
	list.push_back(new t_combat_ai_spell_action(m_battlefield, this, weight));
	return list;
}

VA(0x0087ca70, 0x66)
bool t_summoning_spell::cast_on(t_counted_ptr<t_combat_creature> caster, t_counted_ptr<t_combat_creature> target, int power,
                                bool mirrored)
{
	return true;
}

VA(0x0087cae0, 0x8)
void t_summoning_spell::begin_remote_casting(t_combat_target_list const& targets)
{
	begin_casting();
}

VA(0x0087caf0, 0xb2)
void t_summoning_spell::initiate_remote_casting()
{
	net_send_spell(t_combat_target_list());
}

namespace
{
// Create Illusion and Phantom Image: makes a copy of a creature that fights for the caster.
class t_summon_phantom : public t_combat_spell_single_target
{
public:
	t_summon_phantom(t_battlefield& battlefield, t_spell spell);

	virtual double ai_weight(t_combat_creature const& target) const;
	virtual void   cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power);
	virtual double get_cancel_weight(t_combat_creature const& target) const;
}; // SIZE(t_summon_phantom, 0x3c)

DATA_AT(0x00acef04)
t_combat_spell_registration<t_summon_phantom> const k_phantom_registration(k_spell_illusionary_ally);

DATA_AT(0x00acef00)
t_combat_spell_registration<t_summon_phantom> const k_clone_registration(k_spell_clone);
}

static int const k_phantom_alpha = 10; // one can see through it a little

t_summon_phantom::t_summon_phantom(t_battlefield& battlefield, t_spell spell) : t_combat_spell_single_target(battlefield, spell)
{
}

VA(0x0087ccb0, 0x2f4)
double t_summon_phantom::ai_weight(t_combat_creature const& target) const
{
	t_combat_creature* caster = get_caster();
	int                power = caster->get_spell_power(m_spell);
	t_battlefield&     battlefield = m_battlefield;

	if (target.get_hero() != NULL)
		return 0.0;
	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (get_approximate_battle_length(m_battlefield) < 2)
		return 0.0;

	double damage = (target.get_damage_low() + target.get_damage_high()) * 0.5;
	double value = (target.get_attacks(false) + 1) * damage * target.get_offense(false) * 0.5;

	if (target.get_controller() == m_caster->get_controller())
		value *= target.get_ai_melee_reduction();
	if (battlefield.can_shoot(target) && target.get_controller() == m_caster->get_controller())
	{
		double ranged_value = (target.get_attacks(true) + 1) * damage * target.get_offense(true) * 0.5 * target.get_ai_ranged_reduction();

		if (value < ranged_value)
			value = ranged_value;
	}

	value = power * value / target.get_hit_points() * 0.5 * get_friendly_weighing_factor(m_battlefield, m_caster->get_controller());
	return value;
}

VA(0x0087cfb0, 0x91)
double t_summon_phantom::get_cancel_weight(t_combat_creature const& target) const
{
	double value = target.get_ai_value(target.get_total_hits());

	if (!spellcasting_is_worthwhile(m_battlefield, m_caster->get_controller()))
		return 0.0;
	if (target.belongs_to_defender() == m_caster->get_controller())
		value = -value;
	return value;
}

VA(0x0087d050, 0x469)
void t_summon_phantom::cast_and_mirror(t_counted_ptr<t_combat_creature> target, int power)
{
	t_combat_creature*                     caster = get_caster();
	t_direction                            direction = caster->get_current_direction(); // Dead in retail (never used)
	double                                 scale = m_battlefield.get_model_scale();
	bool                                   defender = caster->get_controller();
	t_counted_ptr<t_combat_creature>       creature;
	t_battlefield&                         battlefield = m_battlefield;
	// Evidence: the game asks for the army and gives none to the creature.
	t_creature_array&                      army = battlefield.get_army(m_caster->get_controller());
	t_combat_action_message                message(*m_caster, get_action_text(false), k_combat_action_message_priority_normal);
	t_counted_ptr<t_translation_animation> animation;
	t_combat_creature*                     summoned = battlefield.find_summoned_creature(m_spell, target->get_creature_type(),
	                                                                                     caster->get_controller());

	if (summoned != NULL)
	{
		summoned->add_creatures(power);
		play_sound();
		summoned->resurrect(power, true);
		return;
	}
	else
	{
		t_creature_stack* stack = target->get_creature_stack();

		if (stack->get_hero() == NULL)
			stack = new t_creature(stack->get_creature_type(), (power + stack->get_hit_points() - 1) / stack->get_hit_points());
		creature = new t_combat_creature(m_battlefield, stack, t_creature_array::k_no_slot, NULL, scale, defender);
		creature->set_current_direction(target->get_current_direction());
		creature->set_spell_points(0);
		creature->set_number(0);
		if (!place_summoned_creature(*caster, creature))
			return;

		t_map_point_3d position = creature->get_position();

		creature->set_alpha(m_battlefield, k_phantom_alpha);
		creature->set_normal_alpha(k_phantom_alpha);
		creature->set_maximum_alpha(k_phantom_alpha);
		m_battlefield.place_object(creature, target->get_position());
		creature->resurrect(power, false);
		animation = new t_translation_animation(*creature, position);
		animation->display_action_message(message);
		creature->set_animation(animation);
		creature->set_influence();
		play_sound();
		creature->set_spell(m_spell, message, 0, k_spell_source_cast);
	}
}
