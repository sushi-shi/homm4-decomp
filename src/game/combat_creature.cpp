#include "precompiled.h"

#include "combat_creature.h"

#include "abstract_grail_data_source.h"
#include "angle.h"
#include "animated_window.h"
#include "animation.h"
#include "artifact.h"
#include "artifact_props.h"
#include "attack.h"
#include "attack_angle.h"
#include "battlefield.h"
#include "battlefield_window.h"
#include "can_cast.h"
#include "check_artifact_influence.h"
#include "combat_action_message.h"
#include "combat_ai_melee_action.h"
#include "combat_footprint.h"
#include "combat_label.h"
#include "combat_object_list.h"
#include "combat_object_model_cache.h"
#include "combat_path_finder.h"
#include "combat_reader.h"
#include "combat_side.h"
#include "combat_sounds.h"
#include "combat_spell.h"
#include "combat_spell_registration.h"
#include "creature.h"
#include "creature_array.h"
#include "creature_stack.h"
#include "creature_traits.h"
#include "delay_effect.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "get_artifact_damage_modifier.h"
#include "martyr.h"
#include "pixel_24.h"
#include "play_combat_animation.h"
#include "replace_keywords.h"
#include "sound.h"
#include "sound_configurations.h"
#include "streambuf_operators.h"
#include "spell_effect_window.h"
#include "spell_properties.h"
#include "stationary_combat_object.h"
#include "threat_footprint.h"

// Evidence: the places of the asserts and the lengths of their conditions are those of the debug
// build, the words are ours.

VA(0x005eae80, 0x1a)
t_abstract_combat_creature::t_spell_effect::t_spell_effect()
{
	power = 0;
	is_active = false;
	memset(sources, 0, sizeof(sources));
	duration = 0;
}

t_combat_creature_ai_data::t_combat_creature_ai_data()
{
	is_nudged = false;
	approximate_lifespan = -1;
	clear();
}

VA(0x005eaea0, 0x99)
void t_combat_creature_ai_data::clear()
{
	closest_melee_target = NULL;
	closest_melee_target_is_valid = false;
	value_per_hit = -1.0;
	ranged_value_per_hit = -1.0;
	melee_value_per_hit = -1.0;
	spellcasting_value_per_hit = -1.0;
	tactics_value_per_hit = -1.0;
	for (int i = 0; i < ELEMENTS_OF(path_finders); i++)
		path_finders[i].reset();
	for (i = 0; i < k_attack_type_count; i++)
	{
		damage_done_limits[i] = -1;
		damage_taken_limits[i] = -1;
		threat_type_weights[i] = -1.0;
	}
}

VA(0x005eaf40, 0x270)
t_combat_creature::t_combat_creature(t_battlefield& battlefield)
	: t_combat_actor(&battlefield), m_battlefield(battlefield)
{
	initialize();
}

// Puts a stack of an army on the battlefield. It brings its wounds, its spells and its morale,
// to which the army adds its part for the alignment of the stack; the attacker looks to the
// northeast and the defender to the southwest. It prefers to shoot, else to strike and return,
// else to fight hand to hand, and a creature whose own spell is no curse prefers to cast it.
// A hero's default spell is the highest damage spell for one target that the hero knows and
// can pay, and without such a one the highest other spell for one target.
VA(0x005eb4a0, 0x73d)
t_combat_creature::t_combat_creature(t_battlefield& battlefield, t_creature_stack* stack, int place, t_creature_array const* army,
                                     double scale, bool defender)
	: t_combat_actor(&battlefield, stack->get_combat_model(scale), k_combat_actor_action_wait, k_direction_northeast),
	  t_abstract_combat_creature(stack, place, defender, battlefield.get_magic_dampener_bonus(defender)), m_battlefield(battlefield)
{
	initialize();
	m_wounds = stack->get_wounds();
	m_defense_factors[k_melee_attack] = stack->get_defense_bonus(false);
	m_defense_factors[k_ranged_attack] = stack->get_defense_bonus(true);
	transfer_spells(stack);
	m_battlefield_id = m_battlefield.get_new_battlefield_id();
	m_morale = stack->get_morale();
	if (army != NULL)
		m_morale += army->get_morale(stack->get_alignment());
	for (t_creature_ability ability = t_creature_ability(0); ability < k_ability_count; enum_incr(ability))
	{
		m_abilities[ability] = stack->has_ability(ability);
		m_own_abilities[ability] = m_abilities[ability];
	}
	if (has_ability(k_ability_stone_skin))
		set_spell(k_spell_stoneskin, t_combat_action_message(), 0, k_spell_source_artifact);
	if (stack->has_ability(k_ability_block))
		m_block_chance = 30;
	check_artifacts(*this);
	set_sounds();

	t_creature_type type = stack->get_creature_type();

	if (has_ability(k_ability_ranged))
		m_preferred_action = k_combat_cursor_mode_ranged;
	else if (has_ability(k_ability_strike_and_return))
		m_preferred_action = k_combat_cursor_mode_strike_and_return;
	else
		m_preferred_action = k_combat_cursor_mode_melee;
	m_default_spell = k_spell_none;
	if (type != k_creature_none)
	{
		m_default_spell = ::get_default_spell(type);
		if (m_default_spell != k_spell_none && !is_curse(m_default_spell))
			m_preferred_action = k_combat_cursor_mode_spell;
	}
	else
	{
		for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
		{
			if (is_single_target(spell) && knows_spell(spell) && get_spell_cost(spell) <= m_spell_points)
			{
				if (m_default_spell != k_spell_none)
				{
					if (is_damage(m_default_spell) != is_damage(spell))
					{
						if (is_damage(m_default_spell))
							continue;
					}
					else if (get_spell_level(spell) <= get_spell_level(m_default_spell))
						continue;
				}
				m_default_spell = spell;
			}
		}
	}

	t_counted_ptr<t_combat_label> label;
	t_player_color                color = m_battlefield.get_player_color(defender);

	if (has_action(k_combat_actor_action_base_frame))
		set_current_action(k_combat_actor_action_base_frame);
	else
		set_current_action(k_combat_actor_action_wait);
	if (defender)
		set_current_direction(k_direction_southwest);
	else
		set_current_direction(k_direction_northeast);
	label = new t_combat_label(*this, color, scale);
	check_morale();
}

VA(0x005ebbe0, 0x229)
void t_combat_creature::initialize()
{
	m_ai_data.reset(new t_combat_creature_ai_data);
	m_added_movement = 0;
	m_artifact_spell_cost = 0;
	m_blocking = false;
	m_block_chance = 0;
	m_battlefield_id = k_no_battlefield_id;
	m_defending = false;
	m_got_bad_luck = false;
	m_got_bad_morale = false;
	m_got_good_luck = false;
	m_got_good_morale = false;
	m_guardian_robe = 0;
	m_has_leeched = false;
	m_has_regenerated = false;
	m_has_retaliated = false;
	m_is_elevated = false;
	m_in_water = false;
	m_cheating_state = k_cheating_none;
	m_is_underlay = false;
	m_magic_resistance_bonus = 0;
	m_morale_shown = false;
	m_movement_bonus = 0;
	m_new_damage = 0;
	m_new_damage_is_permanent = false;
	m_new_poison = 0;
	m_normal_alpha = k_opaque_alpha;
	m_offense_bonus = 0;
	m_permanent_deaths = 0;
	m_plague_checked = false;
	m_poison_checked = false;
	m_robe_blocked_damage = false;
	m_selected = false;
	m_waiting = false;
	m_influence_set = false;
	m_speed_bonus = 0;
	m_terrain_bonus = 0;
}

void t_combat_creature::set_sounds()
{
	for (t_combat_actor_action_id action = t_combat_actor_action_id(0); action < k_combat_actor_action_count; enum_incr(action))
		m_sounds[action] = get_combat_sound(*m_creature_stack, action);
}

VA(0x005ebe10, 0xa3)
int t_combat_creature::get_spell_cost(t_spell spell) const
{
	int basic_cost = ::get_spell_cost(spell);
	int cost = m_creature_stack->get_spell_cost(spell);

	if (is_active(k_spell_power_drain))
		cost += basic_cost;
	if (is_active(k_spell_magic_leech))
		cost += basic_cost;
	if (is_active(k_spell_mana_flare))
		cost -= 2;
	if (m_artifact_spell_cost < 0)
		cost = cost * (m_artifact_spell_cost + 100) / 100;
	if (cost < 1)
		cost = 1;
	return cost;
}

VA(0x005ebec0, 0x10)
t_abstract_grail_data_source const& t_combat_creature::get_grail_data() const
{
	return m_battlefield.get_grail_data(m_belongs_to_defender);
}

VA(0x005ebed0, 0xbf)
bool t_combat_creature::can_use_rebirth() const
{
	if (is_active(k_spell_clone) || get_salvageable_bodies() == 0)
		return false;
	if (is_active(k_spell_guardian_angel))
		return true;
	return has_ability(k_ability_rebirth) && get_spell_points() >= get_spell_cost(k_spell_rebirth)
	       && can_affect(k_spell_rebirth, *this);
}

VA(0x005ebf90, 0x9d)
void t_combat_creature::clear_ai_variables()
{
	m_ai_data->clear();
}

VA(0x005ec030, 0xd9)
t_combat_creature* t_combat_creature::get_closest_melee_target() const
{
	if (!m_ai_data->closest_melee_target_is_valid)
	{
		t_battlefield&                   battlefield = m_battlefield;
		t_ai_combat_data_cache&          cache = battlefield.get_data_cache();
		t_combat_creature_list::iterator it = battlefield.creatures_begin();
		t_combat_creature_list::iterator end = battlefield.creatures_end();
		int                              best_time;
		int                              time;

		m_ai_data->closest_melee_target = NULL;
		for (; it != end; ++it)
		{
			t_combat_creature* creature = *it;

			if (creature->belongs_to_defender() == get_controller())
				continue;
			if (creature->get_number() == 0)
				continue;
			if (!cache.get_attack_time(*this, *creature, time))
				continue;
			if (m_ai_data->closest_melee_target != NULL && best_time <= time)
				continue;
			best_time = time;
			m_ai_data->closest_melee_target = creature;
			if (time == 1)
				break;
		}
		m_ai_data->closest_melee_target_is_valid = true;
	}
	return m_ai_data->closest_melee_target;
}

VA(0x005ec110, 0x1b2)
double t_combat_creature::get_ai_ranged_reduction() const
{
	t_battlefield& battlefield = m_battlefield;

	if (!battlefield.can_shoot(*this))
		return 0.0;

	double                           best = 0.0;
	bool                             is_first = true;
	t_combat_creature_list::iterator it = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; it != end; ++it)
	{
		t_combat_creature* creature = *it;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() == get_controller())
			continue;

		double reduction = battlefield.get_range_factor(*this, *creature);

		if (reduction == 0.0)
			continue;

		float ratio = creature->get_defense_bonus(false) * creature->get_defense_basic(false)
		              / (creature->get_defense_bonus(true) * creature->get_defense_basic(true));

		if (ratio > 1.0)
			reduction *= ratio;
		if (!is_first && reduction >= best)
			continue;
		best = reduction;
		is_first = false;
		if (best <= 1.0)
			break;
	}
	if (is_first)
		return 0.0;
	return 1.0 / best;
}

static int const k_turns_without_target = 5;

VA(0x005ec2d0, 0x47)
double t_combat_creature::get_ai_melee_reduction() const
{
	t_combat_creature* target = get_closest_melee_target();
	int                time;

	if (target == NULL)
		time = k_turns_without_target;
	else
	{
		t_battlefield&          battlefield = m_battlefield;
		t_ai_combat_data_cache& cache = battlefield.get_data_cache();

		cache.get_attack_time(*this, *target, time);
	}
	return 1.0 / time;
}

VA(0x005ec320, 0x14b)
double t_combat_creature::get_ai_melee_value_per_hit() const
{
	if (m_ai_data->melee_value_per_hit < 0.0)
	{
		double damage = (get_damage_low() + get_damage_high()) * 0.5;

		m_ai_data->melee_value_per_hit
			= damage * get_offense(false) * (get_attacks(false) + 1) * 0.5 * get_ai_melee_reduction() / get_hit_points();
		if (is_summoned())
			m_ai_data->melee_value_per_hit *= 0.5;
		if (get_hero() != NULL && m_battlefield.get_difficulty() == k_difficulty_novice
		    && !m_battlefield.is_computer_controlled(get_controller()))
			m_ai_data->melee_value_per_hit *= 0.5;
	}
	return m_ai_data->melee_value_per_hit;
}

VA(0x005ec470, 0x14c)
double t_combat_creature::get_ai_ranged_value_per_hit() const
{
	if (m_ai_data->ranged_value_per_hit < 0.0)
	{
		t_battlefield& battlefield = m_battlefield;

		if (battlefield.can_shoot(*this))
		{
			double damage = (get_damage_low() + get_damage_high()) * 0.5;

			m_ai_data->ranged_value_per_hit = damage * get_offense(true) * (get_attacks(true) + 1) * 0.5 * get_ai_ranged_reduction()
			                                  / get_hit_points();
			if (is_summoned())
				m_ai_data->ranged_value_per_hit *= 0.5;
			if (get_hero() != NULL && m_battlefield.get_difficulty() == k_difficulty_novice
			    && !m_battlefield.is_computer_controlled(get_controller()))
				m_ai_data->melee_value_per_hit *= 0.5; // Retail bug: this is the value of the other attack
		}
		else
			m_ai_data->ranged_value_per_hit = 0.0;
	}
	return m_ai_data->ranged_value_per_hit;
}

// What it is worth to heal the friends or, without `living_only`, to bring their dead back. With it
// only the wounds count. A stack that is dead as a whole counts in neither case.
VA(0x005ec5c0, 0x1bd)
double get_estimated_healing_value(t_combat_creature const& caster, t_spell spell, bool living_only)
{
	double                           result = 0.0;
	t_battlefield&                   battlefield = caster.get_battlefield();
	t_combat_creature_list::iterator it = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	int                              number = caster.get_number();

	if (number < 1)
		number = 1;

	int power = caster.get_spell_power(spell, number);

	for (; it != end; ++it)
	{
		t_combat_creature* creature = *it;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() != caster.get_controller())
			continue;
		if (!can_affect(spell, *creature))
			continue;

		int healing = creature->get_wounds();

		if (!living_only)
			healing += (creature->get_original_number() - creature->get_number()) * creature->get_hit_points();
		if (healing > power)
			healing = power;

		double value = healing * creature->get_defense_bonus(false) * creature->get_defense_basic(false);

		if (is_mass_effect(spell))
			result += value;
		else if (result < value)
			result = value;
	}
	return result;
}

VA(0x005ecaa0, 0x116)
static double get_damage_spell_value(t_battlefield& battlefield, bool defender, t_spell spell, int damage)
{
	double                           result = 0.0;
	t_combat_creature_list::iterator it = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; it != end; ++it)
	{
		t_combat_creature* creature = *it;

		if (creature->get_controller() != defender)
			continue;
		if (creature->get_number() == 0)
			continue;
		if (!can_affect(spell, *creature))
			continue;

		double hits = damage;
		double total_hits = creature->get_total_hits();

		if (hits > total_hits)
			hits = total_hits;

		double value = hits * creature->get_defense_bonus(true) * creature->get_defense_basic(true);

		if (result < value)
			result = value;
	}
	return result;
}

VA(0x005ecbc0, 0x242)
static double get_estimated_enchantment_value(t_battlefield& battlefield, bool defender, t_spell spell)
{
	double                           result = 0.0;
	t_combat_creature_list::iterator it = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();

	for (; it != end; ++it)
	{
		t_combat_creature* creature = *it;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() != defender)
			continue;
		if (creature->is_incapacitated())
			continue;
		if (!can_affect(spell, *creature))
			continue;

		double value = creature->get_ai_melee_value_per_hit();
		double ranged_value = creature->get_ai_ranged_value_per_hit();

		if (value < ranged_value)
			value = ranged_value;
		value = value * creature->get_total_hits() * get_ai_spell_value(spell) * 0.005;
		if (affects_offense(spell) && affects_defense(spell))
			value *= 2.0;
		if (is_mass_effect(spell))
			result += value;
		else if (result < value)
			result = value;
	}
	return result;
}

static double get_estimated_hand_of_death_value(t_combat_creature const& caster, t_spell spell)
{
	double                           result = 0.0;
	t_battlefield&                   battlefield = caster.get_battlefield();
	t_combat_creature_list::iterator it = battlefield.creatures_begin();
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	int                              number = caster.get_number();

	if (number < 1)
		number = 1;

	int power = caster.get_spell_power(spell, number);

	for (; it != end; ++it)
	{
		t_combat_creature* creature = *it;

		if (creature->belongs_to_defender() == caster.get_controller())
			continue;
		if (creature->get_number() == 0)
			continue;
		if (!can_affect(spell, *creature))
			continue;

		double hits = power * creature->get_hit_points();
		double total_hits = creature->get_total_hits();

		if (hits > total_hits)
			hits = total_hits;

		double value = hits * creature->get_defense_bonus(true) * creature->get_defense_basic(true);

		if (result < value)
			result = value;
	}
	return result;
}

// Retail bug: Fire Bolt has no value for the computer in the table of the spells. A caster who
// knows nothing better counts as harmless.
VA(0x005ec780, 0x31c)
double t_combat_creature::get_ai_estimated_value(t_spell spell) const
{
	int number = get_number();

	if (number < 1)
		number = 1;
	if (is_damage(spell))
	{
		int power = get_spell_power(spell, number) * get_ai_spell_value(spell);

		return get_damage_spell_value(m_battlefield, !get_controller(), spell, power);
	}
	if (is_summoning(spell))
	{
		int             power = get_spell_power(spell, number);
		t_creature_type type = get_summoned_creature(spell);

		if (type == k_creature_none)
			return get_damage_spell_value(m_battlefield, !get_controller(), spell, power);

		t_creature_traits const& traits = get_traits(type);

		return (traits.damage_low + traits.damage_high) * 0.5 * traits.offense * power * 3.0;
	}
	t_ai_spell_type type = get_ai_spell_type(spell);

	switch (type)
	{
	case k_ai_spell_blessing:
		return get_estimated_enchantment_value(m_battlefield, get_controller(), spell);
	case k_ai_spell_curse:
		return get_estimated_enchantment_value(m_battlefield, !get_controller(), spell);
	case k_ai_spell_hand_of_death:
		return get_estimated_hand_of_death_value(*this, spell);
	case k_ai_spell_healing:
		return get_estimated_healing_value(*this, spell, true);
	case k_ai_spell_resurrection:
		return get_estimated_healing_value(*this, spell, false);
	}
	return 0.0;
}

VA(0x005ece10, 0x13b)
double t_combat_creature::get_ai_spellcasting_value_per_hit() const
{
	if (m_ai_data->spellcasting_value_per_hit < 0.0)
	{
		double value = 0.0;

		if (get_hero() != NULL && m_battlefield.get_difficulty() < k_difficulty_advanced
		    && !m_battlefield.is_computer_controlled(get_controller()))
			value = 0.0;
		else if (can_cast_spells())
		{
			for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
			{
				if (!can_cast(spell))
					continue;

				double spell_value = get_ai_estimated_value(spell);

				if (value < spell_value)
					value = spell_value;
			}
			if (get_number() > 0)
				value /= get_total_hits();
			else
				value /= get_hit_points();
			if (is_summoned())
				value *= 0.5;
		}
		m_ai_data->spellcasting_value_per_hit = value;
	}
	return m_ai_data->spellcasting_value_per_hit;
}

// What the bonuses are worth that the creature gives to its friends, for each of its hit points.
// Those that enemies get from it count against it.
VA(0x005ecf50, 0x1ce)
double t_combat_creature::get_ai_tactics_value_per_hit() const
{
	if (m_ai_data->tactics_value_per_hit < 0.0)
	{
		if (get_hero() != NULL && m_battlefield.get_difficulty() < k_difficulty_advanced
		    && !m_battlefield.is_computer_controlled(get_controller()))
		{
			m_ai_data->tactics_value_per_hit = 0.0;
			return 0.0;
		}

		t_influence_list::const_iterator it = m_influences_given.begin();
		t_influence_list::const_iterator end = m_influences_given.end();
		double                           value = 0.0;

		for (; it != end; ++it)
		{
			t_creature_influence const* influence = *it;
			double                      offense = (influence->offense + influence->tactics_offense) * 0.01;
			double                      defense = (influence->defense + influence->tactics_defense) * 0.01;
			t_combat_creature const&    creature = *influence->creature;
			double                      damage = (creature.get_damage_low() + creature.get_damage_high()) * 0.5 * creature.get_number();

			offense = damage * offense;
			defense = damage * 0.2 * defense;
			if (creature.get_controller() == get_controller())
				value += offense + defense;
			else
				value -= offense + defense;
		}
		value /= get_hit_points();
		if (get_number() > 0)
			value /= get_number();
		m_ai_data->tactics_value_per_hit = value;
	}
	return m_ai_data->tactics_value_per_hit;
}

VA(0x005ed120, 0xa9)
double t_combat_creature::get_ai_value_per_hit() const
{
	if (m_ai_data->value_per_hit < 0.0)
	{
		double value = get_ai_melee_value_per_hit();
		double ranged_value = get_ai_ranged_value_per_hit();

		if (value < ranged_value)
			value = ranged_value;

		double spellcasting_value = get_ai_spellcasting_value_per_hit();

		if (value < spellcasting_value)
			value = spellcasting_value;

		double tactics_value = get_ai_tactics_value_per_hit();

		if (value < tactics_value)
			value = tactics_value;
		m_ai_data->value_per_hit = value;
	}
	return m_ai_data->value_per_hit;
}

// What the loss of so many hit points is worth: most of all the creatures that die of it.
VA(0x005ed1d0, 0x223)
double t_combat_creature::get_ai_value(int damage) const
{
	if (damage < 0)
		return 0.0;

	double value = damage * 0.75;
	int    hit_points = get_hit_points();

	if (is_active(k_spell_celestial_armor))
		damage -= m_spell_effects[k_spell_celestial_armor].power;
	if (is_active(k_spell_life_drain))
		damage -= m_spell_effects[k_spell_life_drain].power;
	if (damage < 0)
		damage = 0;
	damage += m_wounds;

	int losses = damage / hit_points;

	// Retail bug: the losses can fall below 0. Then a small hit is worth less than none, down to a
	// quarter of the hit points that the angel brings back.
	if (is_active(k_spell_guardian_angel))
		losses -= m_spell_effects[k_spell_guardian_angel].power;
	if (losses > m_number)
		losses = m_number;

	damage -= losses * hit_points;
	value += damage * 0.25;
	value += losses * hit_points * 0.5;
	value *= get_ai_value_per_hit();
	if (is_active(k_spell_hypnotize) || is_active(k_spell_short_hypnotism) || is_active(k_spell_berserk))
		value *= 0.5;
	return value;
}

typedef t_artifact_prop::t_effect<t_artifact_prop::t_spell_charges_base, k_artifact_effect_spell_charges> t_spell_charges;

static void recharge_wands(t_combat_creature& creature)
{
	for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
	{
		t_artifact const&                      artifact = creature.get_artifact(slot);
		t_artifact_effect_list const&          effects = artifact.get_effects();
		t_artifact_effect_list::const_iterator end = effects.end();
		t_artifact_effect_list::const_iterator it = effects.begin();

		for (; it != end; ++it)
		{
			t_spell_charges* charges = dynamic_cast<t_spell_charges*>(it->get());

			if (charges != NULL)
				charges->recharge();
		}
	}
}

// A turn, for the time stamps of retaliation: more than the difference between any two of them.
// The stamp is the adjusted speed of the creature that acts, which falls from the first creature of
// a turn to the last. Who has struck back can do so again when it comes down to the same stamp:
//
//          one turn             the next turn
//     high ....... low       high ....... low
//           ^                      ^
//           strikes back           can strike back again
//           stamp - k_turn_time    stamp
int const k_turn_time = 3000000;

VA(0x005ed400, 0x116)
void t_combat_creature::process_new_turn()
{
	m_has_moved = false;
	m_plague_checked = false;
	m_poison_checked = false;
	m_has_regenerated = false;
	m_has_leeched = false;
	m_waiting = false;
	m_ai_data->is_nudged = false;
	if (!is_summoned())
		recharge_wands(*this);
	check_morale();
	if (m_has_retaliated)
		m_retaliation_time += k_turn_time;
}

VA(0x005ed520, 0x4a)
t_counted_ptr<t_playing_sound> t_combat_creature::play_sound(t_combat_actor_action_id action, bool loop) const
{
	if (m_sounds[action] != NULL)
		return m_sounds[action]->play(get_sound_volume(), loop);
	return t_counted_ptr<t_playing_sound>();
}

bool t_combat_creature::is_ranged() const
{
	if (!has_ability(k_ability_ranged))
		return false;
	if (get_shots() <= 0)
		return false;
	return true;
}

VA(0x005ed570, 0xe1)
void t_combat_creature::set_animation(t_combat_actor_action_id action, t_direction direction, t_handler_1<t_combat_creature&> handler)
{
	set_animation(action, direction, handler, t_combat_action_message());
}

VA(0x005ed660, 0x14b)
void t_combat_creature::set_animation(t_combat_actor_action_id action, t_direction direction, t_handler_1<t_combat_creature&> handler,
                                      t_combat_action_message const& message)
{
	t_counted_ptr<t_play_combat_animation> animation;

	animation = new t_play_combat_animation(*this, direction, action, true);
	animation->display_action_message(message);
	animation->set_end_handler(handler);
	m_animation = animation.get();
}

VA(0x005ed7b0, 0xa8)
void t_combat_creature::set_animation(t_combat_actor_action_id action, t_direction direction)
{
	set_animation(action, direction, t_combat_action_message());
}

VA(0x005ed860, 0x167)
void t_combat_creature::set_animation(t_combat_actor_action_id action, t_direction direction, t_combat_action_message const& message)
{
	t_handler_1<t_combat_creature&> handler;

	if (action == k_combat_actor_action_wait)
	{
		assert(!message.is_displayable());
		set_wait_animation();
		return;
	}
	if (action != k_combat_actor_action_fidget)
		handler = bound_handler(m_battlefield, &t_battlefield::end_animation);
	set_animation(action, direction, handler, message);
}

VA(0x005ed9d0, 0x74)
void t_combat_creature::on_placed()
{
	m_battlefield.add(this);
	if (get_number() > 0)
	{
		m_battlefield.add_threat(this);
		if (m_label != NULL && m_label->get_list_position() == NULL)
			m_battlefield.place_object(t_counted_ptr<t_abstract_combat_object>(m_label), m_label->compute_position(true));
	}
}

VA(0x005eda50, 0x1d)
void t_combat_creature::on_removed()
{
	m_battlefield.remove_threat(this);
	m_battlefield.remove(this);
}

VA(0x005eda70, 0xf0)
int t_combat_creature::get_speed() const
{
	int speed = m_creature_stack->get_speed() + m_speed_bonus;

	if (m_battlefield.is_sea_battle() && has_ability(k_ability_sea_bonus))
		speed += 2;
	if (is_active(k_spell_speed))
		speed += 3;
	if (is_active(k_spell_haste) || is_active(k_spell_nature_haste))
		speed += k_haste_speed;
	if (is_active(k_spell_aging))
		speed >>= 1;
	if (is_active(k_spell_slow) || is_active(k_spell_order_slow) || is_active(k_spell_bind_flyer))
		speed >>= 1;
	return speed;
}

VA(0x005edb60, 0x7)
t_combat_label* t_combat_creature::get_label() const
{
	return m_label;
}

VA(0x005edb70, 0x33)
void t_combat_creature::set_label(t_combat_label* label)
{
	m_label = label;
}

// Folded with on_moving.
void t_combat_creature::on_turning()
{
	m_battlefield.remove_threat(this);
}

VA(0x005edbb0, 0xd)
void t_combat_creature::on_turned()
{
	m_battlefield.add_threat(this);
}

VA(0x005edbc0, 0xd)
void t_combat_creature::on_moving()
{
	m_battlefield.remove_threat(this);
}

VA(0x005edbd0, 0x50)
void t_combat_creature::refresh_label_position(bool avoids_others)
{
	if (m_label == NULL)
		return;
	if (get_number() == 0)
		return;
	m_battlefield.move_object(*m_label, m_label->compute_position(avoids_others));
}

VA(0x005edc20, 0x9d)
void t_combat_creature::on_moved(bool cell_changed)
{
	t_battlefield& battlefield = m_battlefield;

	if (cell_changed)
		battlefield.add_threat(this);
	battlefield.set_creature_drawing_order(*this);
	refresh_label_position(true);
	if (m_active_spell_window != NULL)
	{
		t_screen_point position = get_animation_position(m_active_spell_animation.get());

		m_active_spell_window->move(position);
	}
}

// What the creature can do by itself or by the influence of others, and what spells, the tower and
// the cheats add.
VA(0x005edcc0, 0x2f8)
bool t_combat_creature::has_ability(t_creature_ability ability) const
{
	switch (ability)
	{
	case k_ability_area_effect:
		if (m_cheating_state == k_cheating_jack)
			return true;
		break;
	case k_ability_block:
		if (m_block_chance > 0)
			return true;
		break;
	case k_ability_chaos_protection:
		if (is_active(k_spell_protection_from_chaos))
			return true;
		break;
	case k_ability_cold_resistance:
		if (is_active(k_spell_cold_resistance))
			return true;
		break;
	case k_ability_death_protection:
		if (is_active(k_spell_protection_from_death))
			return true;
		break;
	case k_ability_fire_resistance:
		if (is_active(k_spell_fire_resistance))
			return true;
		break;
	case k_ability_first_strike:
		if (is_active(k_spell_first_strike) || is_active(k_spell_snake_strike))
			return true;
		break;
	case k_ability_freeze:
		if (is_active(k_spell_freeze))
			return true;
		break;
	case k_ability_life_protection:
		if (is_active(k_spell_protection_from_life))
			return true;
		break;
	case k_ability_long_range:
	case k_ability_siege_machine:
		if (has_ability(k_ability_no_ranged_penalties))
			return true;
		if (m_is_elevated)
			return true;
		if (is_active(k_spell_precision))
			return true;
		break;
	case k_ability_magic_immunity:
		if (is_active(k_spell_anti_magic))
			return true;
		break;
	case k_ability_magic_mirror:
		if (is_active(k_spell_magic_mirror))
			return true;
		break;
	case k_ability_mechanical:
		if (is_active(k_spell_illusionary_ally) || is_active(k_spell_clone))
			return true;
		break;
	case k_ability_ranged:
		if (m_cheating_state != k_cheating_none)
			return true;
		break;
	case k_ability_undead:
		if (is_active(k_spell_animate_dead) || is_active(k_spell_death_call))
			return true;
		break;
	}
	return m_abilities[ability];
}

VA(0x005ee020, 0xe5)
static int get_damage_bonus(t_combat_creature const& creature, int damage, bool round_up)
{
	if (creature.is_active(k_spell_dragon_strength))
		damage += damage;
	if (round_up)
	{
		if (creature.is_active(k_spell_strength))
			damage += (damage + 3) / 4;
		if (creature.is_active(k_spell_giant_strength))
			damage += (damage + 3) / 4;
	}
	else
	{
		if (creature.is_active(k_spell_strength))
			damage += damage / 4;
		if (creature.is_active(k_spell_giant_strength))
			damage += damage / 4;
	}
	return damage;
}

VA(0x005edfc0, 0x53)
int t_combat_creature::get_damage_low() const
{
	return get_damage_low(k_spell_none, k_spell_none);
}

int t_combat_creature::get_damage_low(t_spell added, t_spell removed) const
{
	int damage;

	if (consider_active(k_spell_bless, added, removed))
	{
		damage = m_creature_stack->get_damage_high();

		return get_damage_bonus(*this, damage, true);
	}

	damage = m_creature_stack->get_damage_low();

	return get_damage_bonus(*this, damage, false);
}

VA(0x005ee110, 0x53)
int t_combat_creature::get_damage_high() const
{
	return get_damage_high(k_spell_none, k_spell_none);
}

int t_combat_creature::get_damage_high(t_spell added, t_spell removed) const
{
	int damage;

	if (consider_active(k_spell_curse, added, removed))
	{
		damage = m_creature_stack->get_damage_low();

		return get_damage_bonus(*this, damage, false);
	}

	damage = m_creature_stack->get_damage_high();

	return get_damage_bonus(*this, damage, true);
}

VA(0x005ee170, 0x20d)
float t_combat_creature::get_offense(bool ranged) const
{
	float offense = m_offense_bonus * 0.01f + 1.0f;

	if (!ranged && has_ability(k_ability_normal_melee) && !m_creature_stack->has_ability(k_ability_normal_melee))
		offense *= m_creature_stack->get_offense(true);
	else
		offense *= m_creature_stack->get_offense(ranged);
	if (is_in_tower())
		offense *= 2.0f;
	if (!ranged)
	{
		if (is_active(k_spell_bloodlust))
			offense *= 1.25f;
		if (m_in_water)
			offense *= 0.75f;
	}
	else if (is_active(k_spell_precision))
		offense *= 1.25f;
	if (has_ability(k_ability_sea_bonus) && m_battlefield.is_sea_battle())
		offense *= 1.5f;
	if (is_active(k_spell_prayer))
		offense *= 1.25f;
	if (is_active(k_spell_binding))
		offense *= 0.5f;
	if (is_active(k_spell_aging))
		offense *= 0.75f;
	if (is_active(k_spell_weakness))
		offense *= 0.75f;
	if (is_active(k_spell_evil_hour))
		offense *= 0.8f;
	if (is_active(k_spell_choking_gas))
		offense *= 0.85f;
	if (m_got_good_morale)
		offense *= 1.25f;
	if (m_got_bad_morale)
		offense *= 0.8f;
	if (m_cheating_state != k_cheating_none)
		offense += 10.0;
	return offense;
}

// What is left of the damage when it reaches this target. It depends on the strength of both, the
// wall between them and the protections of the target, and is never less than 1.
VA(0x005ee380, 0x304)
int t_combat_creature::adjust_attack_damage(int damage, t_attackable_object const& target, bool ranged, int distance,
                                            t_wall_bonus wall_bonus) const
{
	t_battlefield& battlefield = m_battlefield;
	int            result = damage;

	if (!ranged && has_ability(k_ability_charging))
		t_battlefield::adjust_for_charging_bonus(result, distance);
	if (target.is_giant())
	{
		bool giantslayer = has_ability(k_ability_giantslayer);

		if (ranged)
			giantslayer = giantslayer || has_ability(k_ability_ranged_giantslayer);
		else
			giantslayer = giantslayer || has_ability(k_ability_melee_giantslayer);
		if (giantslayer)
			result *= 2;
		else if (is_active(k_spell_slayer))
			result += result >> 1;
	}
	switch (wall_bonus)
	{
	case k_wall_bonus_attacker:
		result = result * battlefield.get_castle_wall_bonus();
		break;
	case k_wall_bonus_defender:
		result = result / battlefield.get_castle_wall_bonus();
		break;
	}

	float offense = get_offense(ranged);

	result = result * get_damage_modifier(target, ranged, offense);

	switch (get_alignment())
	{
	case k_town_life:
		if (target.has_ability(k_ability_life_protection) || target.is_active(k_spell_protection_from_life))
			result = result * 100 / 150;
		break;
	case k_town_order:
		if (target.is_active(k_spell_protection_from_order))
			result = result * 100 / 150;
		break;
	case k_town_death:
		if (target.is_active(k_spell_protection_from_death) || target.has_ability(k_ability_death_protection))
			result = result * 100 / 150;
		break;
	case k_town_chaos:
		if (target.is_active(k_spell_protection_from_chaos) || target.has_ability(k_ability_chaos_protection))
			result = result * 100 / 150;
		break;
	case k_town_nature:
		if (target.is_active(k_spell_protection_from_nature))
			result = result * 100 / 150;
		break;
	}
	if ((has_ability(k_ability_fire_attack) || has_ability(k_ability_breath_attack) || has_ability(k_ability_arc_breath_attack)
	     || (has_ability(k_ability_large_area_effect) && ranged))
	    && target.has_ability(k_ability_fire_resistance))
		result >>= 1;
	if (has_ability(k_ability_cold_attack) && target.has_ability(k_ability_cold_resistance))
		result >>= 1;
	if (result < 1)
		return 1;
	return result;
}

int const k_max_damage_rolls = 10; // of more creatures only so many are rolled, and the result is multiplied

VA(0x005ee690, 0x131)
int t_combat_creature::get_damage(t_attackable_object const& target, bool ranged, int distance, t_wall_bonus wall_bonus) const
{
	int                      low = get_damage_low();
	int                      high = get_damage_high();
	int                      damage = 0;
	int                      i;
	int                      target_id = k_no_battlefield_id;
	t_combat_creature const* creature = dynamic_cast<t_combat_creature const*>(&target);

	if (creature != NULL)
		target_id = creature->m_battlefield_id;
	if (m_number < k_max_damage_rolls)
	{
		for (i = 0; i < m_number; i++)
			damage += get_battlefield().get_random()(low, high, target_id, get_battlefield_id(), k_combat_random_damage);
	}
	else
	{
		for (i = 0; i < k_max_damage_rolls; i++)
			damage += get_battlefield().get_random()(low, high, target_id, get_battlefield_id(), k_combat_random_damage);
		damage = damage * m_number / k_max_damage_rolls;
	}
	return adjust_attack_damage(damage, target, ranged, distance, wall_bonus);
}

VA(0x005ee7d0, 0x39)
int t_combat_creature::get_total_damage_high(t_attackable_object const& target, bool ranged, int distance, t_wall_bonus wall_bonus) const
{
	int damage = get_damage_high() * m_number;

	return adjust_attack_damage(damage, target, ranged, distance, wall_bonus);
}

VA(0x005ee810, 0x39)
int t_combat_creature::get_total_damage_low(t_attackable_object const& target, bool ranged, int distance, t_wall_bonus wall_bonus) const
{
	int damage = get_damage_low() * m_number;

	return adjust_attack_damage(damage, target, ranged, distance, wall_bonus);
}

// How many creatures are left after so much damage.
VA(0x005ee850, 0xcd)
int t_combat_creature::get_adjusted_number(int damage) const
{
	int number = m_number;

	if (damage <= 0)
		return number;
	if (is_active(k_spell_celestial_armor))
		damage -= m_spell_effects[k_spell_celestial_armor].power;
	if (is_active(k_spell_life_drain))
		damage -= m_spell_effects[k_spell_life_drain].power;
	if (damage <= 0)
		return number;

	int hit_points = get_hit_points();
	int killed = (damage + m_wounds) / hit_points;

	if (is_active(k_spell_guardian_angel))
		killed -= m_spell_effects[k_spell_guardian_angel].power;
	if (killed > 0)
		number -= killed;
	return number > 0 ? number : 0;
}

VA(0x005ee990, 0x15a)
static int adjust_projected_damage(t_combat_creature const& attacker, int number, t_attackable_object const& target, int previous_damage,
                                   int damage)
{
	if (attacker.has_ability(k_ability_stone_gaze) && target.is_living_creature())
	{
		t_combat_creature const* creature = dynamic_cast<t_combat_creature const*>(&target);

		if (creature != NULL)
		{
			int chance = attacker.get_stoning_chance(*creature);

			if (chance * number >= 500)
			{
				double factor = chance / 1000.0 * number;

				damage += int(factor * creature->get_hit_points());
			}
		}
	}

	int remaining = target.get_total_hits(true);

	remaining -= previous_damage;

	if (remaining < 0)
		remaining = 0;
	if (damage > remaining)
		damage = remaining;
	if (target.has_ability(k_ability_block))
		damage = (damage * 7 + 5) / 10;
	return damage;
}

VA(0x005ee920, 0x6a)
int t_combat_creature::get_melee_damage(t_attackable_object const& target, int distance) const
{
	int low = get_damage_low();
	int high = get_damage_high();
	int damage = (low + high) * m_number / 2;

	if (distance < 0)
		distance = get_combat_movement();
	damage = adjust_attack_damage(damage, target, false, distance, k_wall_bonus_none);
	damage = adjust_projected_damage(*this, m_number, target, 0, damage);
	return damage;
}

// Adds what one more attack or a retaliation does to one creature.
VA(0x005eeaf0, 0xf1)
void t_combat_creature::get_melee_effect(t_combat_creature const& target, int distance, t_effect_map& result) const
{
	int damage_taken = result[this];
	int number = get_adjusted_number(damage_taken);

	if (number <= 0)
		return;

	int& target_damage = result[&target];
	int  low = get_damage_low();
	int  high = get_damage_high();
	int  damage = (low + high) * number / 2;
	int  movement = get_combat_movement();

	if (distance < 0 || distance > movement)
		distance = movement;
	damage = adjust_attack_damage(damage, target, false, distance, k_wall_bonus_none);
	damage = adjust_projected_damage(*this, number, target, target_damage, damage);
	target_damage += damage;
}

VA(0x005eebf0, 0x44c)
void t_combat_creature::get_melee_effect(t_combat_creature const& target, int distance, t_effect_map& result, t_attack_angle const& angle,
                                         t_map_point_2d const& position) const
{
	t_battlefield const&   battlefield = m_battlefield;
	t_combat_creature_list creatures;
	// Chosen for the match, not proven: the debug build has 16 bytes in its frame here that nothing
	// reads; the names are ours.
	int                    row;
	int                    column;
	int                    count;
	int                    i;

	get_melee_effect(target, distance, result);
	if (battlefield.get_difficulty() >= k_difficulty_intermediate)
	{
		if (has_ability(k_ability_breath_attack))
			creatures = battlefield.get_breath_targets(*this, target, angle.position, position, true);
		else
		{
			bool has_arc_breath = has_ability(k_ability_arc_breath_attack);

			if (has_arc_breath || has_ability(k_ability_hydra_strike) || has_ability(k_ability_3_headed_attack))
			{
				std::list<t_attackable_object*>           objects;
				std::list<t_attackable_object*>::iterator it;
				// Retail bug: this list hides the one above, so the computer player does not
				// count the other targets.
				t_combat_creature_list                    creatures;

				if (has_arc_breath)
					objects = battlefield.get_multi_attack_targets(*this, target, angle, get_attack_range() + k_breath_range, true, false);
				else
					objects = battlefield.get_multi_attack_targets(*this, target, angle, false, true);
				for (it = objects.begin(); it != objects.end(); ++it)
				{
					t_combat_creature* creature = dynamic_cast<t_combat_creature*>(*it);

					if (creature != NULL && creature != &target)
						creatures.push_back(creature);
				}
			}
		}
	}

	t_combat_creature_list::iterator it;
	t_combat_creature_list::iterator end = creatures.end(); // Dead in retail (never read)

	for (it = creatures.begin(); it != creatures.end(); ++it)
		get_melee_effect(**it, distance, result);
}

// `damage_taken` and `previous_damage` are what this creature and the target lost before the shot.
VA(0x005ef040, 0xd5)
int t_combat_creature::get_ranged_damage(t_combat_creature const& target, int damage_taken, int previous_damage) const
{
	if (!is_ranged())
		return 0;

	int number = get_adjusted_number(damage_taken);

	if (number <= 0)
		return 0;
	assert(damage_taken >= 0);
	assert(previous_damage >= 0);

	int            low = get_damage_low();
	int            high = get_damage_high();
	int            damage = (low + high) * number / 2;
	t_battlefield& battlefield = m_battlefield;

	damage = adjust_attack_damage(damage, target, true, 0, k_wall_bonus_none);

	int range_factor = battlefield.get_range_factor(*this, target);

	if (range_factor < 1)
		range_factor = 1;
	damage /= range_factor;
	damage = adjust_projected_damage(*this, number, target, previous_damage, damage);
	return damage;
}

VA(0x005ef120, 0x79)
int t_combat_creature::get_spell_damage(t_combat_creature const& target, t_spell spell) const
{
	return get_spell_damage(target, spell, m_battlefield.get_grail_data(belongs_to_defender()));
}

// Up to version 2.2 the bodies that the guardian angel can bring back did not count: with
// the spell active the number went down again, by the power of the spell or by `count`,
// whichever is less. This version counts them all, so the angel finds no bodies of creatures
// that were killed for good.
//
// Evidence: the code of July 2002 and of US 2.2 in both callers; its length is that of the 79 bytes
// the debug build has more.
void t_combat_creature::increase_permanent_death_count(int count)
{
	m_permanent_deaths += count;
}

// Dead in retail (never called): does the same as change_spell_points.
void t_combat_creature::increase_spell_points(int amount)
{
	m_spell_points += amount;
}

VA(0x005ef1a0, 0xe2)
bool t_combat_creature::is_incapacitated() const
{
	return is_active(k_spell_blind) || is_active(k_spell_frozen) || is_active(k_spell_stun) || is_active(k_spell_terror)
	       || is_active(k_spell_confusion) || is_active(k_spell_summon_stinkbug);
}

// Takes off the damage and the poison that the actions of the turn collected.
VA(0x005ef290, 0x484)
void t_combat_creature::resolve_damage()
{
	// Evidence: the debug build reads a member into a local here; which one is our reading.
	int                     damage = m_new_damage;
	std::string             text = format_string("-%i", m_new_damage); // Dead in retail (never read)
	int                     poison = get_new_poison();
	t_battlefield&          battlefield = m_battlefield;
	t_combat_action_message message = m_new_damage_message;

	if (poison > 0)
	{
		if (!is_active(k_spell_poison))
			set_spell(k_spell_poison, message, 0, k_spell_source_cast);
		m_new_poison = 0;
		m_spell_effects[k_spell_poison].power += poison;
	}
	if (m_spell_effects[k_spell_celestial_armor].is_active)
	{
		int absorbed = m_spell_effects[k_spell_celestial_armor].power;

		if (absorbed > m_new_damage)
			absorbed = m_new_damage;
		m_new_damage -= absorbed;
		m_spell_effects[k_spell_celestial_armor].power -= absorbed;
		if (m_spell_effects[k_spell_celestial_armor].power == 0)
			clear_spell(k_spell_celestial_armor, message);
		battlefield.add_text(*this, format_string("-%i", absorbed), get_message_color(), k_message_icon_absorbed);
	}

	damage = m_new_damage;
	if (m_spell_effects[k_spell_life_drain].is_active)
	{
		if (m_spell_effects[k_spell_life_drain].power > m_new_damage)
		{
			m_spell_effects[k_spell_life_drain].power -= m_new_damage;
			m_new_damage = 0;
		}
		else
		{
			m_new_damage -= m_spell_effects[k_spell_life_drain].power;
			clear_spell(k_spell_life_drain, message);
		}
	}
	m_wounds += m_new_damage;

	int losses = m_wounds / get_hit_points();

	if (damage > 0 || losses > 0)
		battlefield.add_damage_text(*this, damage, losses);
	m_new_damage = 0;
	m_new_damage_message.clear();
	m_got_good_luck = false;
	m_got_bad_luck = false;
	if (is_active(k_spell_blind))
		clear_spell(k_spell_blind, message);
	if (losses == 0)
	{
		m_new_damage_is_permanent = false;
		return;
	}
	if (losses > m_number)
		losses = m_number;
	m_wounds -= losses * get_hit_points();
	m_number -= losses;
	m_last_losses = losses;
	if (m_new_damage_is_permanent)
		increase_permanent_death_count(losses);
	m_new_damage_is_permanent = false;
	if (m_number <= 0)
	{
		m_number = 0;
		m_wounds = 0;
		clear_influence();
	}
	else if (losses > 0 && is_active(k_spell_guardian_angel))
		use_guardian_angel();
	m_battlefield.invalidate(*m_label);
}

// The poison that apply_damage is going to add.
int t_combat_creature::get_new_poison() const
{
	int poison = m_new_poison;

	if (is_active(k_spell_poison))
		poison -= get_effect_power(k_spell_poison);
	if (poison < 0)
		poison = 0;
	return poison;
}

VA(0x005ef720, 0x2c5)
void t_combat_creature::apply_damage(t_battlefield& battlefield, bool show)
{
	int damage = get_new_damage();
	int poison = get_new_poison();

	if (damage == 0 && poison == 0)
		return;

	t_combat_action_message message = m_new_damage_message;

	resolve_damage();
	if (get_number() == 0)
	{
		animate_death(show, message);
		return;
	}
	if (poison > 0)
	{
		t_combat_action_message poison_message(*m_new_poison_attacker, replace_keywords(k_combat_action_cause_effect, "%spell",
		                                                                                 get_short_spell_name(k_spell_poison)),
		                                       k_combat_action_message_priority_normal);

		m_battlefield.start_animation(*this, k_spell_poison, poison_message);
	}
}

VA(0x005ef9f0, 0xe)
bool t_combat_creature::blocks_movement() const
{
	return m_number > 0;
}

VA(0x005efa00, 0x2f)
std::string t_combat_creature::get_object_name() const
{
	return m_creature_stack->get_name(false, m_number);
}

// Every call of the four is expanded, so the program has no copy of its own.
int t_combat_creature::get_tactics_defense_bonus() const
{
	return m_creature_stack->get_tactics_defense_bonus(m_battlefield.is_sea_battle());
}

int t_combat_creature::get_tactics_move_bonus() const
{
	return m_creature_stack->get_tactics_move_bonus(m_battlefield.is_sea_battle());
}

int t_combat_creature::get_tactics_offense_bonus() const
{
	return m_creature_stack->get_tactics_offense_bonus(m_battlefield.is_sea_battle());
}

int t_combat_creature::get_tactics_speed_bonus() const
{
	return m_creature_stack->get_tactics_speed_bonus(m_battlefield.is_sea_battle());
}

VA(0x005efa30, 0x1c)
int t_combat_creature::get_attack_range() const
{
	if (has_ability(k_ability_long_weapon))
		return 6;
	return 2;
}

VA(0x005efa50, 0x1d)
t_missile_type t_combat_creature::get_missile_type() const
{
	if (m_cheating_state == k_cheating_jack)
		return k_missile_boulder;
	return m_creature_stack->get_missile_type();
}

VA(0x005efa70, 0x8)
double t_combat_creature::get_interference_bonus() const
{
	return project_interference_bonus(0);
}

// What a creature that shoots loses when an enemy forces it to fight hand to hand.
VA(0x005efa80, 0x11d)
double t_combat_creature::project_interference_bonus(int damage) const
{
	if (!is_ranged())
		return 0.0;
	int hits = get_total_hits();

	if (damage >= hits)
		return 0.0;

	int    number = get_adjusted_number(damage);
	double average_damage = (get_damage_low() + get_damage_high()) * 0.5;
	double ranged_damage = average_damage * get_offense(true) * (get_attacks(true) + 1) * 0.5;
	double melee_damage = average_damage * get_offense(false) * (get_attacks(false) + 1) * 0.5;

	if (ranged_damage < melee_damage)
		return 0.0;
	return (ranged_damage - melee_damage) * number;
}

VA(0x005efba0, 0x10c)
int t_combat_creature::get_combat_movement() const
{
	int movement = m_creature_stack->get_combat_movement() + m_movement_bonus;

	movement += m_added_movement;

	if (m_battlefield.is_sea_battle() && has_ability(k_ability_sea_bonus))
		movement += 600;
	if (is_active(k_spell_haste) || is_active(k_spell_nature_haste))
		movement += k_haste_movement;
	if (is_active(k_spell_aging))
		movement >>= 1;
	if (is_active(k_spell_slow) || is_active(k_spell_order_slow) || is_active(k_spell_bind_flyer))
		movement >>= 1;
	switch (m_cheating_state)
	{
	case k_cheating_adam:
		movement += 15000;
		break;
	case k_cheating_jack:
		if (movement > 1200)
			movement = 1200;
		break;
	}
	if (movement < 0)
		movement = 0;
	return movement;
}

VA(0x005efcb0, 0x1ee)
double t_combat_creature::get_combat_value() const
{
	int hits = get_total_hits();

	if (hits == 0)
		return 0.0;

	double               melee_value
		= (get_damage_low() + get_damage_high()) * (get_attacks(false) + 1) * 0.25 * get_offense(false) * get_number();
	double               ranged_value
		= (get_damage_low() + get_damage_high()) * (get_attacks(true) + 1) * 0.25 * get_offense(true) * get_number();
	double               melee_defense = hits * get_defense_basic(false) * get_defense_bonus(false);
	double               ranged_defense = hits * get_defense_basic(true) * get_defense_bonus(true);
	double               defense = (melee_defense + ranged_defense) * 0.5;
	double               spellcasting_value = get_ai_spellcasting_value_per_hit() * hits;
	double               value = melee_value;
	t_battlefield const& battlefield = m_battlefield;

	if (melee_value < ranged_value && battlefield.can_shoot(*this))
		value = ranged_value;
	if (value < spellcasting_value)
		value = spellcasting_value;
	return sqrt(value * defense);
}

int t_combat_creature::get_hit_points(t_spell ignored_spell) const
{
	int hit_points = m_creature_stack->get_hit_points();

	if (consider_active(k_spell_giant_strength, k_spell_none, ignored_spell))
		hit_points += (hit_points + 2) >> 2;
	if (consider_active(k_spell_health_boost, k_spell_none, ignored_spell))
		hit_points += (hit_points + 2) >> 2;
	if (consider_active(k_spell_prayer, k_spell_none, ignored_spell))
		hit_points += (hit_points + 2) >> 2;
	if (consider_active(k_spell_dragon_strength, k_spell_none, ignored_spell))
		hit_points += hit_points;
	return hit_points;
}

VA(0x005efea0, 0x8e)
int t_combat_creature::get_hit_points() const
{
	return get_hit_points(k_spell_none);
}

int t_combat_creature::get_base_luck() const
{
	return m_creature_stack->get_luck();
}

VA(0x005eff30, 0x1e)
int t_combat_creature::get_luck_without_spells() const
{
	return get_base_luck() + m_luck_bonus;
}

VA(0x005eff50, 0x8c)
int t_combat_creature::get_luck() const
{
	if (is_active(k_spell_fortune))
		return k_max_luck;
	if (is_active(k_spell_misfortune))
		return -k_max_luck;

	int luck = get_luck_without_spells();

	if (is_active(k_spell_luck))
		luck += 5;
	if (luck < -k_max_luck)
		luck = -k_max_luck;
	if (luck > k_max_luck)
		luck = k_max_luck;
	return luck;
}

VA(0x005effe0, 0x3e)
int t_combat_creature::get_morale_without_spells() const
{
	if (has_ability(k_ability_mechanical) || has_ability(k_ability_undead))
		return 0;
	int morale = m_morale + m_morale_bonus;

	return morale;
}

// Retail bug: Sorrow is asked first, while get_luck asks for Fortune first. A Crusader, or a hero
// with the Harmonic Chainmail, has Mirth all the time and Sorrow cannot take it away, but then
// both are active and the morale is the least one. The text of the class says "always has maximum
// morale". Another Mirth does not help, it is already there. The Bard, with Fortune all the time,
// does keep it under Misfortune.
VA(0x005f0020, 0xf5)
int t_combat_creature::get_morale() const
{
	if (is_active(k_spell_sorrow))
		return -k_max_morale;
	if (is_active(k_spell_spiritual_fervor))
		return k_max_morale;
	if (has_ability(k_ability_mechanical) || has_ability(k_ability_undead))
		return 0;

	int morale = m_morale + m_morale_bonus;

	if (is_active(k_spell_morale))
		morale += 5;
	if (is_active(k_spell_despair))
		morale -= 10;
	if (morale < -k_max_morale)
		morale = -k_max_morale;
	if (morale > k_max_morale)
		morale = k_max_morale;
	return morale;
}

// How wide a blow at several enemies spreads, half of the arc to each side. The cells of a creature
// C of 3 x 3 cells with three heads, which strikes to the northeast with an arc of 135 degrees:
//
//     . . . x x x x x . . .     row - 1 is above
//     . . x x x x x x x . .
//     . x x x x x x x x x .     4 cells far: 2 more than the
//     . x x x x x x x x x .     range of its attack
//     . . . x C C C x . . .
//     . . . . C C C . . . .
//     . . . . C C C . . . .
VA(0x005f0120, 0x47)
int t_combat_creature::get_arc_attack() const
{
	int arc = 90;

	if (has_ability(k_ability_3_headed_attack) || has_ability(k_ability_arc_breath_attack))
		arc = 135;
	if (has_ability(k_ability_hydra_strike))
		arc = 360;
	return arc;
}

VA(0x005f0170, 0x35)
int t_combat_creature::get_arc_threat() const
{
	int arc = 200;

	if (has_ability(k_ability_3_headed_attack))
		arc = 200;
	if (has_ability(k_ability_hydra_strike))
		arc = 360;
	return arc;
}

// The cells in which the creature hinders others, by the direction in which it looks. For one of
// 3 x 3 cells with a range of 2 and an arc of 200 degrees:
//
//     northeast            east
//     . . x x x . .        . . x x x . .     row - 1 is above, column + 1 to the right
//     . x x x x x .        . x x x x x .
//     x x C C C x x        . . C C C x x
//     x x C C C x x        . . C C C x x
//     . . C C C . .        . . C C C x x
//     . . . . . . .        . . . . . x .
//     . . . . . . .        . . . . . . .
VA(0x005f01b0, 0x68)
t_threat_footprint const& t_combat_creature::get_threat_footprint() const
{
	int size = get_attack_range() * 2 + get_footprint_size();
	int arc = get_arc_threat();

	return ::get_threat_footprint(size, m_current_direction, arc);
}

void t_combat_creature::clear_all_spells(t_combat_action_message const& message)
{
	t_spell_list::iterator it;
	t_spell_list::iterator current;

	it = m_active_spells.begin();
	while (it != m_active_spells.end())
	{
		current = it;
		it++;
		assert(is_active(*current));
		if (!is_physical(*current) && can_remove(*current))
			clear_spell(*current, message);
	}
}

// Dead in retail (never called): clear_all_spells() for the spells of one alignment.
//
// Evidence: equal to the debug build in size and in all 18 calls.
void t_combat_creature::clear_spells(t_town_type alignment, t_combat_action_message const& message)
{
	t_spell_list::iterator it;
	t_spell_list::iterator current;

	it = m_active_spells.begin();
	while (it != m_active_spells.end())
	{
		current = it;
		it++;
		assert(is_active(*current));
		if (!is_physical(*current) && get_spell_alignment(*current) == alignment && can_remove(*current))
			clear_spell(*current, message);
	}
}

static void cast_cancellation(t_combat_creature* creature, t_combat_action_message const& message)
{
	t_spell_list const&          spells = creature->get_active_spells();
	t_spell_list::const_iterator it;
	t_spell_list::const_iterator current;

	it = spells.begin();
	while (it != spells.end())
	{
		current = it;
		it++;
		assert(creature->is_active(*current));
		if (!is_physical(*current) && spell_is(*current, k_spell_property_summoning | k_spell_property_blessing)
		    && creature->can_remove(*current))
			creature->clear_spell(*current, message);
	}
}

// Some spells end their opposites, others only work at once and leave nothing behind. The duration
// counts turns, 0 for as long as nothing ends the spell. The turn that the creature has at the
// moment does not count.
VA(0x005f0220, 0x5fc)
void t_combat_creature::set_spell(t_spell spell, t_combat_action_message const& message, int power, t_spell_source source)
{
	t_spell_effect& effect = m_spell_effects[spell];
	int             duration = 0;

	switch (spell)
	{
	case k_spell_anti_magic:
		clear_all_spells(message);
		break;
	case k_spell_berserk:
		clear_spell(k_spell_song_of_peace, message);
		break;
	case k_spell_bless:
		clear_spell(k_spell_curse, message);
		break;
	case k_spell_blind:
		duration = 3;
		break;
	case k_spell_cancellation:
		cast_cancellation(this, message);
		return;
	case k_spell_guardian_angel:
		if (power > m_number)
			power = m_number;
		break;
	case k_spell_confusion:
		duration = 1;
		break;
	case k_spell_cowardice:
		duration = 3;
		break;
	case k_spell_quickness:
		duration = 2;
		break;
	case k_spell_stun:
		duration = 1;
		break;
	case k_spell_summon_stinkbug:
		duration = 1;
		break;
	// The text of the ability says one turn, that of the spell two.
	case k_spell_terror:
		duration = 2;
		break;
	case k_spell_curse:
		clear_spell(k_spell_bless, message);
		break;
	case k_spell_despair:
	case k_spell_sorrow:
		clear_spell(k_spell_spiritual_fervor, message);
		break;
	case k_spell_dispel:
		clear_all_spells(message);
		return;
	case k_spell_fortune:
		clear_spell(k_spell_misfortune, message);
		break;
	case k_spell_frozen:
		duration = 2;
		break;
	case k_spell_haste:
	case k_spell_nature_haste:
		clear_spell(k_spell_slow, message);
		clear_spell(k_spell_order_slow, message);
		break;
	case k_spell_hypnotize:
		// The second one gives the creature back to its owner.
		if (is_active(k_spell_hypnotize) || is_active(k_spell_short_hypnotism))
		{
			clear_spell(k_spell_hypnotize, message);
			clear_spell(k_spell_short_hypnotism, message);
			return;
		}
		duration = 3;
		clear_martyr_clients();
		break;
	case k_spell_life_drain:
		if (m_spell_effects[k_spell_life_drain].is_active)
			power += m_spell_effects[k_spell_life_drain].power;
		break;
	case k_spell_mana:
		increase_spell_points(power);
		return;
	case k_spell_misfortune:
		clear_spell(k_spell_fortune, message);
		break;
	// Retail bug: Despair ends Mirth, but Mirth does not end Despair, it only covers it. Until
	// Mirth is gone nobody sees it, but another Cloud of Despair finds the old one and does
	// nothing.
	case k_spell_morale:
	case k_spell_spiritual_fervor:
		clear_spell(k_spell_sorrow, message);
		break;
	case k_spell_sacred_ground:
		clear_spell(k_spell_animate_dead, message);
		clear_spell(k_spell_death_call, message);
		clear_spell(k_spell_raise_skeletons, message);
		clear_spell(k_spell_raise_ghost, message);
		clear_spell(k_spell_raise_vampires, message);
		break;
	case k_spell_short_hypnotism:
		if (is_active(k_spell_hypnotize) || is_active(k_spell_short_hypnotism))
		{
			clear_spell(k_spell_hypnotize, message);
			clear_spell(k_spell_short_hypnotism, message);
			return;
		}
		duration = 1;
		clear_martyr_clients();
		break;
	case k_spell_order_slow:
	case k_spell_slow:
		clear_spell(k_spell_haste, message);
		clear_spell(k_spell_nature_haste, message);
		break;
	case k_spell_song_of_peace:
		clear_spell(k_spell_berserk, message);
		duration = 1;
		break;
	case k_spell_sanctuary:
		duration = k_sanctuary_turns;
		break;
	}
	if (duration > 0 && this == m_battlefield.get_acting_creature())
		duration++;
	if (!effect.is_active)
	{
		m_active_spells.push_front(spell);
		memset(effect.sources, 0, sizeof(effect.sources));
	}
	effect.is_active = true;
	effect.sources[source] = true;
	effect.power = power;
	effect.duration = duration;
	if (spell == k_spell_berserk || spell == k_spell_hypnotize || spell == k_spell_short_hypnotism)
		change_active_spell_effect();
}

VA(0x005f0820, 0x15)
void t_combat_creature::change_spell_points(int amount)
{
	m_spell_points += amount;
}

VA(0x005f0840, 0x110)
void t_combat_creature::do_update_original_army(t_creature_array** armies)
{
	clear_all_spells(t_combat_action_message());
	t_abstract_combat_creature::do_update_original_army(armies);
}

// Takes over the spells that work on the stack; only the guardian angel stays there.
void t_combat_creature::transfer_spells(t_creature_stack* stack)
{
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (!spell_is(spell, k_spell_property_combat, true))
			continue;
		if (stack->is_spell_active(spell))
		{
			set_spell(spell, t_combat_action_message(), get_spell_power(spell), k_spell_source_cast);
			if (spell != k_spell_guardian_angel)
				stack->set_spell(spell, false);
		}
	}
}

VA(0x005f0950, 0x63)
t_creature_influence_bonus::t_creature_influence_bonus()
{
	defense = 0;
	luck = 0;
	morale = 0;
	movement = 0;
	offense = 0;
	speed = 0;
	spell_cost = 0;
	is_binding = false;
	tactics_speed = 0;
	tactics_move = 0;
	tactics_offense = 0;
	tactics_defense = 0;
	leadership_luck = 0;
	leadership_morale = 0;
	magic_resistance = 0;
}

t_creature_influence::t_creature_influence(t_creature_influence_bonus const& bonus, t_combat_creature* new_creature)
	: t_creature_influence_bonus(bonus), creature(new_creature)
{
	position = NULL;
}

VA(0x005f0b50, 0x1b1)
void t_combat_creature::add_influence(t_combat_creature* target, t_creature_influence_bonus const& bonus)
{
	t_creature_influence* given = new t_creature_influence(bonus, target);
	t_creature_influence* received = new t_creature_influence(bonus, this);

	m_influences_given.push_front(given);
	target->m_influences_received.push_front(received);
	given->position = target->m_influences_received.begin();
	received->position = m_influences_given.begin();
}

VA(0x005f0f00, 0x3e7)
bool t_combat_creature::check_influence(t_combat_creature* target)
{
	t_creature_influence_bonus bonus;
	t_hero*                    hero = get_hero();

	if (hero == NULL)
		return false;
	if (target == this)
		return false;

	int distance = get_edge_distance(*target);

	check_artifact_influence(*this, *target, distance, bonus);
	if (get_controller() == target->get_controller() && target->get_creature_type() != k_creature_none)
	{
		bonus.tactics_speed = get_tactics_speed_bonus();
		bonus.tactics_offense = get_tactics_offense_bonus();
		bonus.tactics_defense = get_tactics_defense_bonus();
		bonus.leadership_luck = get_leadership_luck_bonus();
		bonus.leadership_morale = get_leadership_morale_bonus();
		bonus.tactics_move = get_tactics_move_bonus();
	}
	if (!bonus.abilities.empty() || bonus.defense != 0 || bonus.luck != 0 || bonus.morale != 0 || bonus.movement != 0
	    || bonus.offense != 0 || bonus.speed != 0 || bonus.spell_cost != 0 || !bonus.immunities.empty() || !bonus.spells.empty()
	    || bonus.is_binding || bonus.tactics_defense != 0 || bonus.leadership_luck != 0 || bonus.leadership_morale != 0
	    || bonus.magic_resistance != 0 || bonus.tactics_offense != 0 || bonus.tactics_move != 0 || bonus.tactics_speed != 0)
	{
		add_influence(target, bonus);
		return true;
	}
	return false;
}

// Works out anew what the creature gets from the others. Of each number only the highest counts
// that the artifacts of one hero give, and to it comes the highest from the skills of a hero.
VA(0x005f12f0, 0x7fc)
void t_combat_creature::check_influences()
{
	t_influence_list::iterator it = m_influences_received.begin();
	t_influence_list::iterator end = m_influences_received.end();
	int                        defense = 0;
	int                        luck = 0;
	int                        morale = 0;
	int                        movement = 0;
	int                        offense = 0;
	int                        speed = 0;
	std::bitset<k_spell_count> spells;
	t_hero*                    hero = get_hero();
	t_spell                    spell;
	int                        i;

	if (hero != NULL)
	{
		morale = get_artifact_morale(*hero);
		luck = get_artifact_luck(*hero);
	}
	m_speed_bonus = 0;
	m_offense_bonus = 0;
	m_defense_bonus = 0;
	m_luck_bonus = 0;
	m_magic_resistance_bonus = 0;
	m_morale_bonus = 0;
	m_movement_bonus = 0;
	m_artifact_spell_cost = 0;
	m_influence_immunities.clear();
	memcpy(m_abilities, m_own_abilities, sizeof(m_abilities));
	clear_spell(k_spell_binding, t_combat_action_message());
	for (; it != end; it++)
	{
		t_creature_influence* influence = it->get();

		for (i = 0; i < influence->abilities.size(); i++)
			m_abilities[influence->abilities[i]] = true;
		for (i = 0; i < influence->immunities.size(); i++)
		{
			std::map<t_spell, t_artifact_spell_immunity>::iterator position;
			t_artifact_spell_immunity const&                       immunity = influence->immunities[i];

			position = m_influence_immunities.find(immunity.spell);
			if (position == m_influence_immunities.end())
				m_influence_immunities[immunity.spell] = immunity;
		}
		for (i = 0; i < influence->spells.size(); i++)
			spells.set(influence->spells[i]);
		if (influence->defense > defense)
			defense = influence->defense;
		if (influence->luck > luck)
			luck = influence->luck;
		if (influence->movement > movement)
			movement = influence->movement;
		if (influence->morale > morale)
			morale = influence->morale;
		if (influence->offense > offense)
			offense = influence->offense;
		if (influence->speed > speed)
			speed = influence->speed;
		if (influence->spell_cost < m_artifact_spell_cost)
			m_artifact_spell_cost = influence->spell_cost;
		if (influence->tactics_speed > m_speed_bonus)
			m_speed_bonus = influence->tactics_speed;
		if (influence->tactics_move > m_movement_bonus)
			m_movement_bonus = influence->tactics_move;
		if (influence->tactics_defense > m_defense_bonus)
			m_defense_bonus = influence->tactics_defense;
		if (influence->tactics_offense > m_offense_bonus)
			m_offense_bonus = influence->tactics_offense;
		if (influence->leadership_morale > m_morale_bonus)
			m_morale_bonus = influence->leadership_morale;
		if (influence->leadership_luck > m_luck_bonus)
			m_luck_bonus = influence->leadership_luck;
		if (influence->magic_resistance > m_magic_resistance_bonus)
			m_magic_resistance_bonus = influence->magic_resistance;
		if (influence->is_binding && influence->creature->get_controller() != get_controller())
			set_spell(k_spell_binding, t_combat_action_message(), 0, k_spell_source_cast);
	}
	for (spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (m_spell_effects[spell].is_active && m_spell_effects[spell].sources[k_spell_source_influence] && !spells[spell])
		{
			m_spell_effects[spell].sources[k_spell_source_influence] = false;
			if (!m_spell_effects[spell].sources[k_spell_source_cast] && !m_spell_effects[spell].sources[k_spell_source_artifact])
				clear_spell(spell, t_combat_action_message());
		}
		if (!m_spell_effects[spell].is_active && spells[spell])
			set_spell(spell, t_combat_action_message(), 0, k_spell_source_influence);
	}
	m_defense_bonus += defense;
	m_luck_bonus += luck;
	m_morale_bonus += morale;
	m_movement_bonus += movement;
	m_offense_bonus += offense;
	m_speed_bonus += speed;
}

VA(0x005f1af0, 0x129)
void t_combat_creature::clear_influence()
{
	t_influence_list::iterator it = m_influences_received.begin();
	t_influence_list::iterator stop = m_influences_received.end();

	for (; it != stop; it++)
	{
		t_creature_influence* influence = it->get();

		influence->creature->m_influences_given.erase(influence->position);
	}
	it = m_influences_given.begin();
	stop = m_influences_given.end();
	for (; it != stop; it++)
	{
		t_creature_influence* influence = it->get();

		influence->creature->m_influences_received.erase(influence->position);
		influence->creature->check_influences();
	}
	m_influences_received.clear();
	m_influences_given.clear();
	m_influence_set = false;
	m_in_water = false;
	m_terrain_bonus = 0;
}

// The free space between this creature at `position` and the object, in cells.
VA(0x005f1c20, 0x9b)
int t_combat_creature::get_edge_distance(t_combat_object_base const& object, t_map_point_2d const& position) const
{
	t_map_point_2d delta = get_footprint_center(position);

	delta -= object.get_footprint_center();
	delta.row *= delta.row;
	delta.column *= delta.column;

	int length = sqrt(delta.row + delta.column) + 0.5;

	length -= get_footprint_size() << 3;
	length -= object.get_footprint_size() << 3;
	length += 8;
	return length >> k_subcell_shift;
}

// Retail bug: under the lowered bridge of an open gate lies the moat. Who stands there counts as
// standing in the water, though the search for ways leaves out the cells with has_gate().
static bool check_water(t_combat_creature const& creature)
{
	t_battlefield&            battlefield = creature.get_battlefield();
	t_combat_footprint const& footprint = creature.get_footprint();
	t_map_point_2d            position = creature.get_cell_position();
	int                       size = footprint.get_size();
	t_map_point_2d            offset;
	t_map_point_2d            point;
	bool const*               cell = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;
			point = position + offset;

			t_battlefield_cell const& battlefield_cell = battlefield.get_cell(point);

			if (battlefield_cell.is_quicksand() || battlefield_cell.get_terrain_type() == k_terrain_river)
				return true;
		}
	}
	return false;
}

static bool check_brush_bonus(t_combat_creature const& creature)
{
	t_battlefield&            battlefield = creature.get_battlefield();
	t_combat_footprint const& footprint = creature.get_footprint();
	t_map_point_2d            position = creature.get_cell_position();
	int                       size = footprint.get_size();
	t_map_point_2d            offset;
	t_map_point_2d            point;
	bool const*               cell = footprint.get();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;
			point = position + offset;

			t_battlefield_cell const& battlefield_cell = battlefield.get_cell(point);

			if (battlefield_cell.has_brush() && creature.is_native_terrain(battlefield_cell.get_terrain_type()))
				return true;
		}
	}
	return false;
}

VA(0x005f1cc0, 0x20b)
void t_combat_creature::set_influence()
{
	if (m_influence_set)
		return;

	t_combat_creature_list::iterator it = m_battlefield.creatures_begin();
	t_combat_creature_list::iterator end = m_battlefield.creatures_end();

	m_influence_set = true;
	for (; it != end; it++)
	{
		t_combat_creature* creature = it->get();

		if (creature->get_number() == 0)
			continue;
		if (creature == this)
			continue;
		if (check_influence(creature))
			creature->check_influences();
		creature->check_influence(this);
	}
	check_influences();
	m_in_water = check_water(*this);
	if (check_brush_bonus(*this))
		m_terrain_bonus = 25;
	else
		m_terrain_bonus = 0;
}

VA(0x005f1ed0, 0x282)
float t_combat_creature::get_defense_bonus(bool ranged) const
{
	float bonus = m_defense_factors[ranged];

	if (is_in_tower())
		bonus *= 2.0f;
	if (ranged && is_active(k_spell_blur))
		bonus *= 1.5f;
	bonus = (m_defense_bonus + 100) * bonus * 0.01f;
	if (m_defending)
	{
		bonus *= 1.25f;
		if (is_active(k_spell_divine_protection))
			bonus *= 1.5f;
	}
	if (has_ability(k_ability_sea_bonus) && m_battlefield.is_sea_battle())
		bonus *= 1.5f;
	if (is_active(k_spell_holy_armor))
		bonus *= 1.25f;
	if (is_active(k_spell_stoneskin))
		bonus *= 1.25f;
	if (m_terrain_bonus != 0)
		bonus = (m_terrain_bonus + 100) * bonus * 0.01f;
	if (m_in_water)
		bonus *= 0.8f;
	if (is_active(k_spell_acid))
		bonus *= 0.8f;
	if (is_active(k_spell_aging))
		bonus *= 0.8f;
	if (is_active(k_spell_evil_hour))
		bonus *= 0.8f;
	if (is_active(k_spell_ray_of_suffering))
		bonus *= 0.8f;
	if (is_active(k_spell_choking_gas))
		bonus *= 0.85f;
	return bonus;
}

VA(0x005f2160, 0xce)
int t_combat_creature::get_attacks(bool ranged) const
{
	int attacks = 1;

	if (is_active(k_spell_quickness))
		attacks++;
	if (is_active(k_spell_reflexes))
		attacks++;
	if (ranged)
	{
		if (has_ability(k_ability_shoots_twice))
			attacks++;
		if (has_ability(k_ability_extra_ranged_attack))
			attacks++;
		if (attacks > get_shots())
		{
			attacks = get_shots();
			if (attacks < 1)
				attacks = 1;
		}
	}
	else
	{
		if (has_ability(k_ability_strikes_twice))
			attacks++;
		if (has_ability(k_ability_extra_melee_attack))
			attacks++;
	}
	return attacks;
}

// In percent.
VA(0x005f2230, 0xf5)
int t_combat_creature::get_spell_chance(t_combat_creature const& target, t_spell spell) const
{
	if (!can_affect(*this, spell, target))
		return 0;
	if ((can_resist(spell) || (can_resist_if_enemy(spell) && controlled_by(false) != target.controlled_by(false)))
	    && !has_ability(k_ability_ignore_magic_resistance))
	{
		int chance;

		if (has_ability(k_ability_ignore_wards))
			chance = 100 - target.get_magic_resistance(k_spell_none);
		else
			chance = 100 - target.get_magic_resistance(spell);
		return chance;
	}
	return 100;
}

VA(0x005f2330, 0x60)
int t_combat_creature::get_magic_resistance(t_spell spell) const
{
	int chance = 100 - t_abstract_combat_creature::get_magic_resistance(spell);

	if (has_ability(k_ability_spell_vulnerability))
		return 0;
	if (m_magic_resistance_bonus > 0)
		chance = chance * (100 - m_magic_resistance_bonus) / 100;
	if (chance <= 0)
		return 100;
	return 100 - chance;
}

VA(0x005f2390, 0x3b)
int t_combat_creature::get_magic_resistance(t_combat_creature const& caster, t_spell spell) const
{
	if (caster.has_ability(k_ability_ignore_wards))
		return get_magic_resistance(k_spell_none);
	return get_magic_resistance(spell);
}

VA(0x005f23d0, 0x355)
void t_combat_creature::clear_spell(t_spell spell, t_combat_action_message const& message)
{
	t_spell_effect& effect = m_spell_effects[spell];

	if (!effect.is_active || !can_remove(spell))
		return;

	int old_hit_points = get_hit_points();

	effect.is_active = false;
	memset(effect.sources, 0, sizeof(effect.sources));
	m_active_spells.remove(spell);
	switch (spell)
	{
	case k_spell_animate_dead:
	case k_spell_clone:
	case k_spell_death_call:
	case k_spell_illusionary_ally:
	case k_spell_raise_ghost:
	case k_spell_raise_skeletons:
	case k_spell_raise_vampires:
		m_number = 0;
		m_wounds = 0;
		assert(is_summoned());
		animate_death(false, message);
		return;
	case k_spell_frozen:
		set_color(0, 0, k_normal_saturation, k_normal_brightness);
		break;
	case k_spell_magic_leech:
		m_magic_leech_client = NULL;
		break;
	case k_spell_martyr:
		set_martyr_protector(NULL);
		break;
	case k_spell_berserk:
		change_active_spell_effect();
		break;
	case k_spell_hypnotize:
	case k_spell_short_hypnotism:
		change_active_spell_effect();
		clear_martyr_clients();
		break;
	case k_spell_sanctuary:
		m_battlefield.sanctuary_ended(belongs_to_defender());
		break;
	}

	int hit_points = get_hit_points();

	if (hit_points < old_hit_points)
		m_wounds = m_wounds * hit_points / old_hit_points;
}

int t_combat_creature::get_spell_damage(t_combat_creature const& target, t_spell spell, int power) const
{
	if (!can_affect(*this, spell, target))
		return 0;
	return target.modify_spell_damage(this, power, spell);
}

VA(0x005f2730, 0xdf)
void t_combat_creature::decrement_durations()
{
	t_spell_list::iterator it;

	for (it = m_active_spells.begin(); it != m_active_spells.end();)
	{
		t_spell spell = *it;

		++it;
		assert(is_active(spell));
		if (m_spell_effects[spell].duration == 0)
			continue;
		m_spell_effects[spell].duration--;
		if (m_spell_effects[spell].duration > 0)
			continue;
		clear_spell(spell, t_combat_action_message());
	}
}

// The time counts the turns, 1 for the present one.
VA(0x005f2810, 0x2cc)
bool t_combat_creature::can_retaliate(t_combat_creature const& attacker, bool ranged, int time) const
{
	if (has_retaliated() && time < 2)
		return false;
	// Retail bug: the turns that are left stand in the duration, and the power of these two is
	// always 0. So the computer player believes that a frozen or stunned creature strikes back. The
	// combat itself asks is_awake too.
	if (is_active(k_spell_frozen) && get_effect_power(k_spell_frozen) >= time)
		return false;
	if (is_active(k_spell_stun) && get_effect_power(k_spell_stun) >= time)
		return false;
	if (ranged)
	{
		if (!m_battlefield.can_shoot(*this))
			return false;
	}
	else
	{
		if (attacker.has_ability(k_ability_no_retaliation))
			return false;
		if (attacker.get_attack_range() > get_attack_range() && get_edge_distance(attacker) > get_attack_range())
			return false;
		if (attacker.is_active(k_spell_fear) && can_affect(k_spell_fear_effect, *this) && !has_ability(k_ability_death_protection))
			return false;
		if (attacker.has_ability(k_ability_panic) && can_affect(k_spell_panic, *this) && !has_ability(k_ability_death_protection))
			return false;
	}
	return true;
}

VA(0x005f2ae0, 0x56)
t_spell t_combat_creature::get_default_spell() const
{
	if (m_default_spell == k_spell_none)
		return k_spell_none;
	if (get_spell_cost(m_default_spell) > m_spell_points)
		return k_spell_none;
	if (!is_single_target(m_default_spell))
		return k_spell_none;
	return m_default_spell;
}

DATA_AT(0x00aa6dc0)
static t_external_string const k_combat_action_martyr_protected_effect("combat_action.martyr_protected_effect");

namespace
{
	// Calls two handlers one after the other.
	class t_sequence_actions : public t_handler_base_1<t_combat_creature&>
	{
	public:
		t_sequence_actions(t_handler_1<t_combat_creature&> first, t_handler_1<t_combat_creature&> second)
		{
			m_first = first;
			m_second = second;
		}

		virtual void operator()(t_combat_creature& creature);

	protected:
		t_handler_1<t_combat_creature&> m_first;
		t_handler_1<t_combat_creature&> m_second;
	};

	// Gives half of the damage back to the attacker.
	class t_pain_mirror_action : public t_delayed_effect
	{
	public:
		t_pain_mirror_action(t_counted_ptr<t_combat_creature> creature, t_counted_ptr<t_combat_creature> attacker, int damage,
		                     bool is_permanent);

		virtual void execute(t_window* window);
		virtual void operator()();

	protected:
		t_battlefield&                   m_battlefield;
		t_counted_ptr<t_combat_creature> m_creature;
		t_counted_ptr<t_combat_creature> m_attacker;
		int                              m_damage;
		bool                             m_is_permanent;
	}; // SIZE(t_pain_mirror_action, 0x20)
}

// Notes damage that apply_damage will take off, and returns how much it is. Luck of the creature
// makes it smaller, bad luck greater. A protector takes as much of it as it can bear.
VA(0x005f2c50, 0x42a)
int t_combat_creature::add_damage(int damage, t_combat_creature* attacker, bool luck_applies, bool is_permanent,
                                  t_combat_action_message const& message)
{
	if (damage < 1)
		return 0;
	if (m_guardian_robe > 0)
	{
		m_guardian_robe--;
		m_robe_blocked_damage = true;
		return 0;
	}
	m_new_damage_is_permanent = is_permanent;
	if (luck_applies)
	{
		int luck_roll = get_battlefield().get_random()(10, m_battlefield_id, attacker->get_battlefield_id(), k_combat_random_luck);

		if (luck_roll < get_luck())
		{
			damage = damage * 2 / 3;
			m_got_good_luck = true;
			if (damage < 1)
				damage = 1;
		}
		else if (luck_roll < -get_luck())
		{
			m_got_bad_luck = true;
			damage += damage >> 1;
		}
	}

	int       martyr_damage = 0;
	int       hits;
	t_handler martyr_action;

	if (is_active(k_spell_martyr) && m_martyr_protector->get_number() > 0)
	{
		martyr_damage = damage;

		hits = m_martyr_protector->get_total_hits() - m_martyr_protector->get_new_damage();
		if (hits < 0)
			hits = 0;
		if (hits < martyr_damage)
			martyr_damage = hits;
		damage -= martyr_damage;
		if (martyr_damage > 0)
		{
			t_combat_action_message martyr_message(*this, k_combat_action_martyr_protected_effect, k_combat_action_message_priority_normal);

			m_battlefield.start_animation(*this, k_spell_martyr_client, martyr_message);
			martyr_action = new t_martyr_action(this, m_martyr_protector, martyr_damage, is_permanent);
		}
		if (damage == 0)
			m_new_damage_is_permanent = false;
	}

	hits = get_total_hits();
	if (m_new_damage + damage > hits)
		damage = hits - m_new_damage;
	if (damage < 0)
		damage = 0;
	m_new_damage += damage;
	if (!m_new_damage_message.is_displayable() || m_new_damage_message.get_priority() <= message.get_priority())
		m_new_damage_message = message;
	damage += martyr_damage;
	if (is_active(k_spell_pain_mirror) && attacker != NULL && can_affect(k_spell_pain_mirror, *attacker))
		m_battlefield.add_action(new t_pain_mirror_action(this, attacker, damage, is_permanent), true);
	if (martyr_action != NULL)
		m_battlefield.add_action(martyr_action, true);
	return damage;
}

VA(0x005f3080, 0x44)
void t_combat_creature::check_morale()
{
	m_morale_roll = get_battlefield().get_random()(10, k_no_battlefield_id, get_battlefield_id(), k_combat_random_morale);
	m_got_good_morale = false;
	m_got_bad_morale = false;
	m_morale_shown = false;
}

VA(0x005f30d0, 0x2d)
bool t_combat_creature::got_good_morale() const
{
	if (m_morale_shown)
		return m_got_good_morale;
	return m_morale_roll < get_morale();
}

VA(0x005f3100, 0x7)
bool t_combat_creature::got_bad_morale() const
{
	return m_got_bad_morale;
}

static int const k_morale_speed = 1000; // more than any speed

// The order of the creatures in a round: all with bad morale come after the others, those with good
// morale before, and creatures that wait act in the reverse order at the end.
//
//     2000 + s   1000 + s      s    |    -s     -1000 - s  -2000 - s
//     ---+-----------+---------+----|-----+---------+----------+---->  the last
//       good       normal     bad   |    bad      normal     good
//           have not acted yet      |        wait
//
// s is the speed. Among those that wait the slow ones come before the fast ones.
VA(0x005f3110, 0x62)
int t_combat_creature::get_adjusted_speed() const
{
	int speed = get_speed();

	if (!got_bad_morale())
		speed += k_morale_speed;
	if (got_good_morale())
		speed += k_morale_speed;
	if (is_waiting())
		speed = -speed;
	return speed;
}

VA(0x005f3180, 0x11d)
bool t_combat_creature::moves_before(t_combat_creature const& other, bool last_controller) const
{
	int difference = get_adjusted_speed() - other.get_adjusted_speed();

	if (difference < 0)
		return false;
	if (difference > 0)
		return true;
	if (get_controller() == other.get_controller())
		return false;
	return get_controller() != last_controller;
}

VA(0x005f32a0, 0x22c)
void t_combat_creature::pre_action_flinch(t_combat_action_message const& message)
{
	if (is_active(k_spell_frozen))
		return;

	t_counted_ptr<t_play_combat_animation> animation;

	animation = dynamic_cast<t_play_combat_animation*>(get_animation().get());
	if (animation != NULL && animation->get_action() != k_combat_actor_action_wait
	    && animation->get_action() != k_combat_actor_action_fidget)
		return;

	t_battlefield&                  battlefield = m_battlefield;
	t_handler_1<t_combat_creature&> handler;

	handler = bound_handler(battlefield, &t_battlefield::end_animation);
	animation = new t_play_combat_animation(*this, get_current_direction(), k_combat_actor_action_flinch, false);
	animation->set_end_handler(handler);
	animation->display_action_message(message);
	t_combat_actor::set_animation(animation);
}

DATA_AT(0x00aa6da8)
static t_external_string const k_combat_action_bad_morale("combat_action.bad_morale");

DATA_AT(0x00aa6d90)
static t_external_string const k_combat_action_good_morale("combat_action.good_morale");

// Returns whether the creature has good or bad morale in this turn. Each turn shows it once.
VA(0x005f3710, 0x1d5)
bool t_combat_creature::show_morale_animation()
{
	if (m_morale_shown)
		return false;
	m_morale_shown = true;
	if (9 - m_morale_roll < -get_morale())
	{
		t_combat_action_message message(*this, k_combat_action_bad_morale, k_combat_action_message_priority_normal);

		m_got_bad_morale = true;
		pre_action_flinch(message);
		m_battlefield.start_pre_action_animation(*this, k_spell_sorrow, message);
		return true;
	}
	if (m_morale_roll < get_morale())
	{
		t_combat_action_message message(*this, k_combat_action_good_morale, k_combat_action_message_priority_normal);

		m_got_good_morale = true;
		m_battlefield.start_pre_action_animation(*this, k_spell_spiritual_fervor, message);
		set_animation(k_combat_actor_action_fidget, message);
		return true;
	}
	return false;
}

VA(0x005f38f0, 0x15a)
void t_combat_creature::resurrect(int hit_points, bool show)
{
	int maximum = get_hit_points();
	int count = (maximum - m_wounds + hit_points - 1) / maximum;
	int bodies = m_creature_stack->get_number() - m_permanent_deaths - m_number;

	if (bodies < 0)
		bodies = 0;
	if (count < 0)
		count = 0;
	if (count > bodies)
		count = bodies;
	hit_points -= count * maximum;
	if (hit_points > m_wounds)
		hit_points = m_wounds;
	m_wounds -= hit_points;
	m_number += count;
	assert(m_wounds < maximum);
	hit_points += count * maximum;
	if (hit_points > 0 && show)
		m_battlefield.add_text(*this, format_string("+%i", hit_points), get_message_color(), k_message_icon_heal);
	if (m_label->get_list_position() == NULL)
		m_battlefield.place_object(t_counted_ptr<t_abstract_combat_object>(m_label), m_label->get_position());
	m_battlefield.invalidate(*m_label);
}

DATA_AT(0x00aa6d78)
static t_external_string const k_combat_action_guardian_robe_effect("combat_action.guardian_robe_effect");

VA(0x005f3b60, 0xf0)
bool t_combat_creature::check_guardian_robe()
{
	if (m_robe_blocked_damage)
	{
		t_combat_action_message message(*this, k_combat_action_guardian_robe_effect, k_combat_action_message_priority_normal);

		m_battlefield.start_animation(*this, k_spell_robe_of_the_guardian, message);
		m_robe_blocked_damage = false;
		return true;
	}
	return false;
}

VA(0x005f3c50, 0x59)
bool t_combat_creature::check_flinch(t_combat_action_message const& message)
{
	check_guardian_robe();
	if (m_new_damage <= 0)
		return false;
	if (m_new_damage >= get_total_hits())
		return false;
	set_animation(k_combat_actor_action_flinch, message);
	return true;
}

VA(0x005f3cb0, 0x6c)
void t_combat_creature::kill(int count)
{
	if (count > m_number)
		count = m_number;
	m_last_losses = count;
	m_number -= count;
	if (m_number == 0)
		m_wounds = 0;
	else if (is_active(k_spell_guardian_angel))
		use_guardian_angel();
}

// Creatures that nothing brings back.
VA(0x005f3d20, 0x1e9)
void t_combat_creature::kill_permanently(int count, t_combat_action_message const& message)
{
	t_battlefield& battlefield = m_battlefield;

	if (count > m_number)
		count = m_number;
	if (m_guardian_robe > 0)
	{
		if (m_robe_blocked_damage)
			return;

		t_combat_action_message robe_message(*this, k_combat_action_guardian_robe_effect, k_combat_action_message_priority_normal);

		m_guardian_robe--;
		battlefield.start_animation(*this, k_spell_robe_of_the_guardian, robe_message);
		return;
	}
	increase_permanent_death_count(count);
	m_number -= count;
	battlefield.add_text(*this, format_string("-%i", count), get_message_color(), k_message_icon_killed);
	// Retail bug: this is what remains, not what was lost; the guardian angel brings
	// back up to that many. If nobody remains, it brings back 0, and with older dead
	// there an empty group stands up.
	m_last_losses = m_number;
	if (m_number > 0)
	{
		set_animation(k_combat_actor_action_flinch, message);
		if (m_spell_effects[k_spell_guardian_angel].is_active)
			use_guardian_angel();
	}
	else
	{
		m_wounds = 0;
		m_number = 0;
		animate_death(true, message);
	}
}

VA(0x005f3f10, 0x7)
bool t_combat_creature::is_underlay() const
{
	return m_is_underlay;
}

VA(0x005f3f20, 0x7d)
void t_combat_creature::check_blocking()
{
	m_blocking = false;
	if (is_active(k_spell_frozen) || is_active(k_spell_stun))
		return;
	if (m_block_chance <= 0)
		return;
	if (get_battlefield().get_random()(100, get_battlefield_id(), k_no_battlefield_id, k_combat_random_block) >= m_block_chance)
		return;
	m_blocking = true;
}

VA(0x005f3fa0, 0x20)
void t_combat_creature::set_underlay(bool underlay)
{
	m_is_underlay = underlay;
	if (get_list_position() != NULL)
		m_battlefield.set_drawing_order(*this);
}

VA(0x005f3fc0, 0x45)
bool t_combat_creature::get_controller() const
{
	if (is_active(k_spell_hypnotize) || is_active(k_spell_short_hypnotism))
		return !m_belongs_to_defender;
	return m_belongs_to_defender;
}

VA(0x005f4010, 0x1b)
void t_combat_creature::fade_in(t_combat_action_message const& message)
{
	t_abstract_combat_object::fade_in(m_battlefield, m_normal_alpha, message);
}

VA(0x005f4030, 0x10f)
void t_combat_creature::fade_out(t_combat_action_message const& message)
{
	t_handler handler;

	m_normal_alpha = 0;
	if (is_summoned())
		handler = bound_handler(*this, &t_combat_creature::remove_from_map);
	t_abstract_combat_object::fade_out(m_battlefield, handler, message);
}

VA(0x005f4140, 0x7d)
void t_combat_creature::fade_out(t_handler handler, t_combat_action_message const& message)
{
	t_abstract_combat_object::fade_out(m_battlefield, handler, message);
}

VA(0x005f41c0, 0x39)
void t_combat_creature::set_alpha(t_battlefield& battlefield, int alpha)
{
	assert(alpha >= 0 && alpha <= k_opaque_alpha);
	if (alpha == get_alpha())
		return;
	t_abstract_combat_object::set_alpha(m_battlefield, alpha);

	t_combat_label* label = get_label();

	if (label != NULL)
		label->set_alpha(m_battlefield, alpha);
}

VA(0x005f4220, 0x253)
static void set_shadow(bool enabled, char const* model_name, t_counted_ptr<t_abstract_combat_object>& shadow, t_combat_creature& creature)
{
	t_battlefield& battlefield = creature.get_battlefield();

	if (!enabled)
	{
		if (shadow != NULL)
		{
			battlefield.remove_object(shadow);
			shadow = NULL;
		}
		return;
	}
	if (shadow != NULL)
		return;

	std::string                 name = model_name;
	t_combat_object_model_cache model;

	name += ".";
	name += format_string("%i", creature.get_footprint_size());
	model = get_combat_object_model_cache(name, battlefield.get_model_scale());
	shadow = new t_stationary_combat_object(battlefield, model, false);
	battlefield.place_object(shadow, creature.get_position());
	battlefield.invalidate(*shadow);
}

VA(0x005f4200, 0x1d)
void t_combat_creature::set_selection_shadow(bool enabled)
{
	set_shadow(enabled, "target_shadow", m_selection_shadow, *this);
}

VA(0x005f4480, 0x1d)
void t_combat_creature::set_active_shadow(bool enabled)
{
	set_shadow(enabled, "active_shadow", m_active_shadow, *this);
}

VA(0x005f44a0, 0x92)
int t_combat_creature::get_edge_distance(t_map_point_2d const& position) const
{
	return get_edge_subcell_distance(get_cell_center(position)) >> k_subcell_shift;
}

VA(0x005f4540, 0x6e)
int t_combat_creature::get_edge_subcell_distance(t_map_point_2d const& position) const
{
	t_map_point_2d delta;

	delta = position - get_footprint_center();

	int length = sqrt(delta.row * delta.row + delta.column * delta.column) + 0.5;

	length -= get_footprint_size() << 3;
	return length;
}

VA(0x005f45b0, 0x53)
t_combat_actor_action_id t_combat_creature::get_animation_action() const
{
	t_play_combat_animation* animation = dynamic_cast<t_play_combat_animation*>(get_animation().get());

	if (animation == NULL)
		return k_combat_actor_action_wait;
	return animation->get_action();
}

VA(0x005f4610, 0x18)
bool t_combat_creature::is_busy() const
{
	t_combat_actor_action_id action = get_animation_action();

	return action != k_combat_actor_action_wait && action != k_combat_actor_action_fidget;
}

VA(0x005f4630, 0x2e)
void t_sequence_actions::operator()(t_combat_creature& creature)
{
	m_first(creature);
	m_second(creature);
}

// The handler is called at the end of the animation, after the handler that is already there.
//
// Evidence: the closing `return;`. At the end of the original stands a second destructor of the
// parameter `handler` that nothing reaches, as a second exit from the function leaves it, in
// Complete, the Chinese edition, 2.2, 1.1 and 1.0. None of them has it without the `return;`,
// with the `return;` in the branch or in front of it, with an `else` or with a block. The debug
// build would be the same without it.
VA(0x005f4660, 0x186)
void t_combat_creature::append_handler(t_handler_1<t_combat_creature&> handler)
{
	t_play_combat_animation*        animation = dynamic_cast<t_play_combat_animation*>(get_animation().get());

	assert(animation != NULL);

	t_handler_1<t_combat_creature&> old_handler = animation->get_end_handler();

	if (old_handler.get() != NULL)
		handler = new t_sequence_actions(old_handler, handler);
	animation->set_end_handler(handler);
	return;
}

VA(0x005f49a0, 0xb7)
void t_combat_creature::clear_bindings()
{
	t_influence_list::iterator it = m_influences_given.begin();
	t_influence_list::iterator current;
	t_influence_list::iterator stop = m_influences_given.end();

	while (it != stop)
	{
		t_creature_influence* influence = it->get();

		current = it;
		it++;
		if (!influence->is_binding)
			continue;
		influence->creature->m_influences_received.erase(influence->position);
		influence->creature->check_influences();
		m_influences_given.erase(current);
	}
}

// The other creature cannot move away as long as this one stands beside it.
VA(0x005f4a60, 0x13e)
void t_combat_creature::set_binding(t_combat_creature& target, t_combat_action_message const& message)
{
	t_influence_list::iterator end = m_influences_given.end();
	t_influence_list::iterator it = m_influences_given.begin();

	for (; it != end; it++)
	{
		if (it->get()->creature.get() == &target && it->get()->is_binding)
			break;
	}
	if (it != end)
		return;
	clear_bindings();
	if (!target.is_active(k_spell_binding))
	{
		m_battlefield.start_animation(target, k_spell_binding, message);
		target.set_spell(k_spell_binding, message, 0, k_spell_source_cast);
	}

	t_creature_influence_bonus bonus;

	bonus.is_binding = true;
	add_influence(&target, bonus);
}

VA(0x005f4ba0, 0x1b8)
void t_combat_creature::show_resurrection(t_combat_action_message const& message)
{
	t_counted_ptr<t_play_combat_animation> animation;
	t_handler_1<t_combat_creature&>        handler;

	assert(get_current_action() == k_combat_actor_action_die);
	handler = bound_handler(m_battlefield, &t_battlefield::end_animation);
	animation = new t_play_combat_animation(*this, get_current_direction(), k_combat_actor_action_die, true);
	animation->set_end_handler(handler);
	animation->set_reverse(true);
	animation->display_action_message(message);
	t_combat_actor::set_animation(animation);
	set_underlay(false);
	if (m_label->get_list_position() == NULL)
		m_battlefield.place_object(t_counted_ptr<t_abstract_combat_object>(m_label), m_label->compute_position(true));
	set_influence();
}

VA(0x005f4d60, 0xab)
void t_combat_creature::show_angels(t_window* window, int count)
{
	m_battlefield.add_text(*this, format_string("+%i", count), get_message_color(), k_message_icon_guardian_angel);
	m_battlefield.update_state();
}

DATA_AT(0x00aa6d60)
static t_external_string const k_combat_action_guardian_angel_effect("combat_action.guardian_angel_effect");

VA(0x005f4f20, 0x1dc)
void t_combat_creature::use_guardian_angel()
{
	int                     count = m_last_losses;
	int                     bodies = get_salvageable_bodies();
	t_handler_1<t_window*>  handler;
	t_combat_action_message message(*this, k_combat_action_guardian_angel_effect, k_combat_action_message_priority_normal);

	if (count > m_spell_effects[k_spell_guardian_angel].power)
		count = m_spell_effects[k_spell_guardian_angel].power;
	if (count > bodies)
		count = bodies;
	m_number += count;
	m_spell_effects[k_spell_guardian_angel].power -= count;
	if (m_spell_effects[k_spell_guardian_angel].power == 0)
		clear_spell(k_spell_guardian_angel, message);
	handler = add_2nd_argument(bound_handler(*this, &t_combat_creature::show_angels), count);
	m_battlefield.start_animation(*this, k_spell_guardian_angel, handler, message);
}

VA(0x005f5100, 0x185)
void t_combat_creature::begin_rebirth()
{
	if (get_salvageable_bodies() == 0)
		return;
	if (is_active(k_spell_guardian_angel))
	{
		t_combat_action_message message(*this, k_combat_action_guardian_angel_effect, k_combat_action_message_priority_normal);

		use_guardian_angel();
		show_resurrection(message);
		m_creature_stack->set_spell(k_spell_guardian_angel, false);
	}
	else
	{
		t_counted_ptr<t_combat_spell> spell = create_combat_spell(m_battlefield, k_spell_rebirth);

		spell->set_caster(this);
		spell->begin_casting();
	}
}

VA(0x005f5290, 0x127)
void t_combat_creature::remove_from_map()
{
	clear_influence();
	clear_martyr_clients();
	m_battlefield.remove_object(get_label());
	m_battlefield.remove_object(this);
	m_animation = NULL;
}

VA(0x005f53c0, 0x376)
void t_combat_creature::animate_death(bool show, t_combat_action_message const& message)
{
	t_battlefield& battlefield = m_battlefield;

	if (get_current_action() != k_combat_actor_action_die && show)
	{
		t_handler_1<t_combat_creature&> handler;

		handler = bound_handler(battlefield, &t_battlefield::end_animation);
		set_animation(k_combat_actor_action_die, handler, message);
	}
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (is_active(spell) && !is_summoning(spell) && can_remove(spell) && spell != k_spell_sacred_ground
		    && spell != k_spell_guardian_angel)
			clear_spell(spell, message);
	}
	battlefield.remove_object(get_label());
	if (can_use_rebirth())
	{
		t_handler handler;

		handler = bound_handler(*this, &t_combat_creature::begin_rebirth);
		battlefield.add_action(handler, true);
	}
	else if (is_summoned() || get_salvageable_bodies() == 0)
		fade_out(message);
	clear_influence();
	clear_martyr_clients();
	change_active_spell_effect();
}

// Whether cowardice keeps the creature from attacking the target, because that has at
// least as many hit points.
VA(0x005f5740, 0x60)
bool t_combat_creature::check_cowardice(t_combat_creature const& target) const
{
	if (!is_active(k_spell_cowardice))
		return false;
	return target.get_total_hits() >= get_total_hits();
}

// How many hit points it takes to kill the whole group, with `permanent` also those that the
// guardian angel brings back. The spell counts as if it were not active.
VA(0x005f57a0, 0x223)
int t_combat_creature::get_total_hits(bool permanent, t_spell ignored_spell) const
{
	int hits = m_number * get_hit_points(ignored_spell) - m_wounds;

	if (consider_active(k_spell_celestial_armor, k_spell_none, ignored_spell))
		hits += m_spell_effects[k_spell_celestial_armor].power;
	if (consider_active(k_spell_life_drain, k_spell_none, ignored_spell))
		hits += m_spell_effects[k_spell_life_drain].power;
	if (permanent && m_spell_effects[k_spell_guardian_angel].is_active)
		hits += m_spell_effects[k_spell_guardian_angel].power * get_hit_points(ignored_spell);
	return hits;
}

// Where a line from start to end leaves the creature again.
VA(0x005f5a20, 0x148)
t_map_point_2d t_combat_creature::get_impact_point(t_map_point_2d const& end, t_map_point_2d const& start) const
{
	t_map_point_2d delta = end - start;
	t_map_point_2d position = start;
	t_map_point_2d next;
	t_map_point_2d sum(0, 0);
	int            steps = abs(delta.row);

	if (steps < abs(delta.column))
		steps = abs(delta.column);
	while (position != end && m_battlefield.get_creature(position) != this)
	{
		sum += delta;
		position = start + sum / steps;
	}
	while (position != end)
	{
		sum += delta;
		next = start + sum / steps;
		if (m_battlefield.get_creature(next) != this)
			break;
		position = next;
	}
	return position;
}

VA(0x005f5b70, 0xab)
void t_combat_creature::add_martyr_client(t_counted_ptr<t_combat_creature> client)
{
	m_martyr_clients.push_back(client);
}

VA(0x005f5c20, 0x10d)
void t_combat_creature::clear_martyr_clients()
{
	t_counted_ptr<t_combat_creature> client;

	while (!m_martyr_clients.empty())
	{
		client = m_martyr_clients.front();
		client->clear_spell(k_spell_martyr, t_combat_action_message());
	}
}

VA(0x005f5d30, 0xb0)
void t_combat_creature::remove_martyr_client(t_counted_ptr<t_combat_creature> client)
{
	m_martyr_clients.remove(client);
}

VA(0x005f5de0, 0xd3)
void t_combat_creature::set_martyr_protector(t_counted_ptr<t_combat_creature> protector)
{
	if (m_martyr_protector != NULL)
		m_martyr_protector->remove_martyr_client(this);
	m_martyr_protector = protector;
	if (m_martyr_protector != NULL)
		m_martyr_protector->add_martyr_client(this);
}

// There are pictures of a creature that waits for four directions only. In between, the creature
// turns to the nearest enemy.
VA(0x005f5ec0, 0x312)
t_direction t_combat_creature::get_wait_direction(t_direction direction, t_map_point_2d const& position) const
{
	t_direction result = direction;

	if ((direction & 1) != 0)
	{
		t_battlefield&                   battlefield = m_battlefield;
		t_combat_creature_list::iterator it = battlefield.creatures_begin();
		t_combat_creature_list::iterator end = battlefield.creatures_end();
		t_combat_creature const*         nearest = NULL;
		int                              direction_angle = get_angle(direction);
		int                              nearest_distance;
		int                              nearest_difference;
		int                              angle;

		for (; it != end; it++)
		{
			if (is_friendly(**it))
				continue;
			if ((*it)->get_number() == 0)
				continue;

			int distance = get_edge_distance(**it, position);

			if (nearest != NULL && distance > nearest_distance)
				continue;

			angle = get_angle((*it)->get_footprint_center() - get_footprint_center(position));

			int difference = get_difference(direction_angle, angle);

			if (nearest != NULL && distance == nearest_distance && difference > nearest_difference)
				continue;
			nearest = it->get();
			nearest_distance = distance;
			nearest_difference = difference;
		}
		if (nearest == NULL)
		{
			if (direction > k_direction_south)
				result = counter_clockwise(direction, 1);
			else
				result = clockwise(direction, 1);
		}
		else
		{
			angle = get_angle(nearest->get_footprint_center() - get_footprint_center(position));
			angle = (angle - direction_angle + 720) % 360;
			if (angle > 180)
				result = counter_clockwise(direction, 1);
			else
				result = clockwise(direction, 1);
		}
	}
	return result;
}

VA(0x005f61e0, 0x66)
void t_combat_creature::set_wait_animation()
{
	if (get_number() == 0)
		return;
	set_animation(k_combat_actor_action_wait, get_wait_direction(m_current_direction), t_handler_1<t_combat_creature&>());
}

// Folded with t_combat_object_base::is_permanent.
bool t_combat_creature::is_creature() const
{
	return true;
}

VA(0x005f6250, 0x38)
bool t_combat_creature::is_native_terrain(t_terrain_type terrain) const
{
	if (is_active(k_spell_terrain_walk))
		return true;
	return m_creature_stack->is_native_terrain(terrain);
}

VA(0x005f6290, 0xe)
bool t_combat_creature::can_be_attacked() const
{
	return m_number > 0;
}

// How the target of an attack moves.
VA(0x005f62e0, 0x19b)
static t_combat_actor_action_id get_action(t_combat_creature const& attacker, t_combat_creature const& target, t_direction& direction)
{
	t_combat_actor_action_id action;

	if (target.get_new_damage() >= target.get_total_hits())
	{
		direction = get_direction(target, attacker);
		action = k_combat_actor_action_die;
	}
	else if (target.is_blocking_attack())
	{
		direction = get_direction(target, attacker);
		if (target.has_action(k_combat_actor_action_block, direction))
			action = k_combat_actor_action_block;
		else
			action = k_combat_actor_action_flinch;
	}
	else if (target.get_new_damage() == 0 && target.robe_blocked_damage())
		action = k_combat_actor_action_wait;
	else
	{
		direction = target.get_current_direction();
		action = k_combat_actor_action_flinch;
	}
	return action;
}

VA(0x005f62a0, 0x36)
void t_combat_creature::preload_flinch(t_combat_creature const& attacker)
{
	t_direction              direction;
	t_combat_actor_action_id action = get_action(attacker, *this, direction);

	if (action != k_combat_actor_action_wait)
		m_battlefield.preload(*this, action, direction);
}

VA(0x005f6480, 0x59)
void t_combat_creature::flinch(t_combat_creature const& attacker, t_combat_action_message const& message)
{
	t_direction              direction;
	t_combat_actor_action_id action = get_action(attacker, *this, direction);

	if (action != k_combat_actor_action_wait)
	{
		if (action == k_combat_actor_action_block)
			m_battlefield.start_animation(*this, k_spell_block, message);
		set_animation(action, direction, message);
	}
	check_guardian_robe();
}

VA(0x005f64e0, 0xe)
bool t_combat_creature::is_alive() const
{
	return m_number > 0;
}

VA(0x005f64f0, 0x43)
t_stationary_combat_object* t_combat_creature::get_tower() const
{
	return m_battlefield.get_tower(get_cell_position(), get_footprint());
}

VA(0x005f6540, 0x2e)
bool t_combat_creature::is_giant() const
{
	t_creature_type type = get_creature_type();

	return type != k_creature_none && get_traits(type).level >= k_highest_creature_level;
}

VA(0x005f6570, 0x7)
int t_combat_creature::get_normal_alpha() const
{
	return m_normal_alpha;
}

// Whether the creature, in that place and turned to that angle, keeps the other
// one there from shooting.
VA(0x005f6580, 0x1c3)
bool t_combat_creature::interferes(t_map_point_2d const& center, int angle, t_combat_creature const& target,
                                   t_map_point_2d const& target_position) const
{
	if (!is_awake())
		return false;
	if (target.is_in_tower())
		return false;
	if (target.get_controller() == get_controller() && !is_active(k_spell_berserk))
		return false;
	if (!target.is_alive())
		return false;
	if (!target.is_ranged())
		return false;

	t_map_point_2d offset;
	t_map_point_2d target_center = target.get_footprint_center(target_position);

	offset = target_center - center;

	int target_distance = sqrt(offset.row * offset.row + offset.column * offset.column) + 0.5;
	int range = (get_attack_range() + 1) << k_subcell_shift;

	if (target_distance > range + target.get_half_footprint_size() + get_half_footprint_size())
		return false;

	int target_angle = get_angle(center, target_center);

	if (get_difference(target_angle, angle) * 2 > get_arc_threat())
		return false;
	return true;
}

VA(0x005f6750, 0x7a)
bool t_combat_creature::interferes(t_combat_creature const& target) const
{
	return interferes(get_footprint_center(), get_angle(get_current_direction()), target, target.get_cell_position());
}

VA(0x005f67d0, 0x13b)
void t_combat_creature::get_interfere_with_list(t_combat_creature_list& result, t_map_point_2d const& position, t_direction direction) const
{
	result.clear();

	t_battlefield&                         battlefield = m_battlefield;
	t_combat_creature_list::const_iterator it;
	t_combat_creature_list::const_iterator end = battlefield.creatures_end();
	t_map_point_2d                         center;

	if (!is_awake())
		return;

	int angle = get_angle(direction);

	center = get_footprint_center(position);
	for (it = battlefield.creatures_begin(); it != end; ++it)
	{
		if (interferes(center, angle, **it, (*it)->get_cell_position()))
			result.push_back(*it);
	}
}

VA(0x005f6910, 0x14b)
void t_combat_creature::get_interfered_by_list(t_combat_creature_list& result, t_map_point_2d const& position) const
{
	result.clear();
	if (is_in_tower())
		return;
	if (!is_alive())
		return;
	if (!is_ranged())
		return;

	t_battlefield&                         battlefield = m_battlefield;
	t_combat_creature_list::const_iterator it;
	t_combat_creature_list::const_iterator end = battlefield.creatures_end();

	for (it = battlefield.creatures_begin(); it != end; it++)
	{
		t_combat_creature const& creature = **it;

		if (creature.interferes(creature.get_footprint_center(), get_angle(creature.get_current_direction()), *this, position))
			result.push_back(*it);
	}
}

VA(0x005f6a60, 0x5f)
t_map_point_3d t_combat_creature::get_position_in_tower(t_stationary_combat_object* tower) const
{
	t_battlefield& battlefield = m_battlefield; // Dead in retail (never read)
	t_map_point_3d position;
	int            offset;

	assert(tower != NULL);
	assert(tower->get_obstacle_type() == k_obstacle_castle_tower);
	position = tower->get_position();
	offset = tower->get_half_footprint_size() + 1;
	position.row += offset;
	position.column += offset;
	offset = get_half_footprint_size();
	position.row -= offset;
	position.column -= offset;
	position.height += tower->get_height();
	return position;
}

VA(0x005f6ac0, 0x139)
void t_combat_creature::place_in_tower(t_stationary_combat_object* tower)
{
	t_battlefield& battlefield = m_battlefield;
	t_map_point_3d position;
	t_map_point_2d cell;

	assert(tower != NULL);
	assert(tower->get_obstacle_type() == k_obstacle_castle_tower);
	assert(!m_is_elevated);
	position = get_position_in_tower(tower);
	m_is_elevated = true;
	battlefield.move_object(*this, position);
	cell = get_cell_position();
	set_shadow_displacement(0, battlefield);
	battlefield.unstamp(this, get_footprint(), cell);
	battlefield.stamp(this, tower->get_footprint(), tower->get_cell_position());
}

// Dead in retail (never called).
void t_combat_creature::place_in_tower(t_map_point_2d const& position)
{
	t_battlefield&              battlefield = m_battlefield;
	t_battlefield_cell const&   cell = battlefield.get_cell(position);
	t_stationary_combat_object* tower = cell.get_obstacle();

	place_in_tower(tower);
}

VA(0x005f6c00, 0x4b)
void t_combat_creature::place_in_tower()
{
	t_map_point_2d              position = get_cell_position();
	t_stationary_combat_object* tower = m_battlefield.get_tower(position, get_footprint());

	place_in_tower(tower);
}

VA(0x005f6c50, 0xdb)
void t_combat_creature::remove_from_tower()
{
	t_battlefield&              battlefield = m_battlefield;
	t_map_point_2d              position = get_cell_position();
	int                         size = get_footprint_size();

	position.row += size >> 1;
	position.column += size >> 1;

	t_stationary_combat_object* tower = battlefield.get_cell(position).get_obstacle();

	assert(tower != NULL);
	assert(tower->get_obstacle_type() == k_obstacle_castle_tower);
	assert(m_is_elevated);
	battlefield.unstamp(this, tower->get_footprint(), tower->get_cell_position());
	battlefield.stamp(this, get_footprint(), get_cell_position());
	m_is_elevated = false;
}

VA(0x005f6d30, 0x7)
bool t_combat_creature::is_elevated() const
{
	return m_is_elevated;
}

VA(0x005f6d40, 0x44)
int t_combat_creature::get_depth() const
{
	int depth = t_abstract_combat_object::get_depth();
	int size = get_footprint_size();

	if (size > 4)
	{
		int excess = size - 4;

		depth -= excess << k_subcell_shift;
	}
	if (m_is_elevated && is_underlay())
		depth -= k_underlay_depth;
	return depth;
}

VA(0x005f6d90, 0xe)
t_attackable_object* t_combat_creature::get_attackable_object()
{
	return this;
}

VA(0x005f6da0, 0x7)
t_abstract_combat_object const* t_combat_creature::get_const_object() const
{
	return this;
}

VA(0x005f6db0, 0x156)
t_combat_object_list t_combat_creature::get_objects() const
{
	t_combat_object_list result;

	result.push_back(const_cast<t_combat_creature*>(this));
	return result;
}

// That one attacking creature turns one of the target into stone, in thousandths.
VA(0x005f6f10, 0x5c)
int t_combat_creature::get_stoning_chance(t_combat_creature const& target) const
{
	if (!can_affect(*this, k_spell_stone_gaze, target))
		return 0;

	int chance = get_spell_chance(target, k_spell_stone_gaze);

	chance = target.m_creature_stack->get_stoning_chance() * chance / 100;
	return chance;
}

VA(0x005f6f70, 0x33)
void t_combat_creature::set_retaliated(bool retaliated)
{
	if (m_has_retaliated == retaliated)
		return;
	m_has_retaliated = retaliated;
	if (retaliated)
		m_retaliation_time = m_battlefield.get_retaliation_time_stamp() - k_turn_time;
}

VA(0x005f6fb0, 0x22)
void t_combat_creature::update_retaliation(int time)
{
	if (!m_has_retaliated)
		return;
	if (time > m_retaliation_time)
		return;
	m_has_retaliated = false;
}

// Where a window has to stand to show an animation on the creature. The image stands on the middle
// of the creature if it has no point of its own.
VA(0x005f6fe0, 0xef)
t_screen_point t_combat_creature::get_animation_position(t_animation const* animation) const
{
	t_screen_rect  rect = animation->get_rect();
	t_screen_point size = rect.size();
	t_screen_point base_point = animation->get_base_point();
	t_screen_point point;
	t_map_point_3d center = get_footprint_center();

	center.height += get_height();
	point = m_battlefield.subcell_to_screen_point(center);
	if (animation->x_is_valid())
		point.x -= base_point.x;
	else
		point.x -= size.x >> 1;
	if (animation->y_is_valid())
		point.y -= base_point.y;
	else
		point.y -= size.y;
	if (point.y < 0 && rect.height() < 350)
		point.y = 0;
	return point - rect.top_left();
}

// Of the creature in front.
VA(0x005f70d0, 0x78)
int t_combat_creature::get_remaining_hitpoints() const
{
	int hit_points = get_hit_points();

	if (is_active(k_spell_celestial_armor))
		hit_points += get_effect_power(k_spell_celestial_armor);
	if (is_active(k_spell_life_drain))
		hit_points += get_effect_power(k_spell_life_drain);
	return hit_points - get_wounds();
}

// Berserk and hypnotized creatures have an animation that goes on as long as the spell.
VA(0x005f7150, 0x2c7)
void t_combat_creature::change_active_spell_effect()
{
	if (m_active_spell_window != NULL)
	{
		m_active_spell_window->close();
		m_active_spell_window = NULL;
	}
	m_active_spell_animation = t_cached_ptr<t_animation>();
	if (m_spell_animation != NULL)
		return;
	if (!is_alive())
		return;

	t_battlefield& battlefield = m_battlefield;
	double         scale = battlefield.get_model_scale();

	t_battlefield_window* window = battlefield.get_window();

	if (window == NULL)
		return;
	if (is_active(k_spell_berserk))
		m_active_spell_animation = ::get_spell_animation(k_spell_berserk_effect, scale);
	else if (is_active(k_spell_hypnotize) || is_active(k_spell_short_hypnotism))
		m_active_spell_animation = ::get_spell_animation(k_spell_hypnotize_effect, scale);
	else
		return;

	t_screen_point position;

	position = get_animation_position(m_active_spell_animation.get());
	m_active_spell_window = new t_animated_window(m_active_spell_animation, position, k_normal_animation_speed, battlefield.get_window());
}

VA(0x005f7420, 0xce)
t_pixel_24 const& t_combat_creature::get_message_color() const
{
	static t_pixel_24 const colors[k_player_color_count] =
	{
		t_pixel_24(255, 0, 0),
		t_pixel_24(32, 62, 255),
		t_pixel_24(100, 255, 48),
		t_pixel_24(255, 160, 33),
		t_pixel_24(255, 39, 255),
		t_pixel_24(3, 217, 255),
		t_pixel_24(217, 217, 217)
	};

	t_player_color color = m_battlefield.get_player_color(belongs_to_defender());

	return colors[color];
}

VA(0x005f7500, 0xc1)
double get_total_weight(t_combat_creature::t_effect_map const& effects, bool defender)
{
	t_combat_creature::t_effect_map::const_iterator it = effects.begin();
	t_combat_creature::t_effect_map::const_iterator end = effects.end();
	double                                          result = 0.0;

	for (; it != end; ++it)
	{
		t_combat_creature const* creature = it->first;

		if (creature->belongs_to(defender))
			result -= creature->get_ai_value(it->second);
		else
			result += creature->get_ai_value(it->second);
	}
	return result;
}

VA(0x005f75d0, 0x2e9)
void t_combat_creature::get_melee_exchange_effect(t_combat_creature const& target, int distance, t_effect_map& result,
                                                  t_attack_angle const& angle, t_map_point_2d const& position, bool retaliates,
                                                  bool attacker_first, bool target_first) const
{
	// Evidence: the 12 bytes of this reference stand here in the debug build. Nothing uses it, here
	// and in the next function.
	t_battlefield& battlefield = m_battlefield; // Dead in retail (never read)
	int            attacks = get_attacks(false);

	assert(angle.position != position);
	if (retaliates)
	{
		t_attack_angle target_angle = angle;

		target_angle.position = position;
		target_angle.angle = (angle.angle + 180) % 360;
		attacks--;
		if (attacker_first == target_first)
		{
			t_effect_map target_result;

			get_melee_effect(target, distance, result, angle, position);
			target.get_melee_effect(*this, 0, target_result, target_angle, angle.position);
			t_effect_map::iterator it = target_result.begin();
			t_effect_map::iterator end = target_result.end();

			for (; it != end; ++it)
				result[it->first] += it->second;
		}
		else if (attacker_first && !target_first)
		{
			get_melee_effect(target, distance, result, angle, position);
			target.get_melee_effect(*this, 0, result, target_angle, angle.position);
		}
		else
		{
			target.get_melee_effect(*this, 0, result, target_angle, angle.position);
			get_melee_effect(target, distance, result, angle, position);
		}
	}
	while (attacks-- != 0)
		get_melee_effect(target, distance, result, angle, position);
}

VA(0x005f78c0, 0xe0)
void t_combat_creature::get_melee_exchange_effect(t_combat_creature const& target, int distance, t_effect_map& result,
                                                  t_attack_angle const& angle, t_map_point_2d const& position,
                                                  bool retaliates) const
{
	t_battlefield& battlefield = m_battlefield; // Dead in retail (never read)
	bool           attacker_first = false;
	bool           target_first = false;

	if (retaliates)
	{
		attacker_first = has_ability(k_ability_first_strike) && !target.has_ability(k_ability_first_strike_immunity);
		target_first = target.has_ability(k_ability_first_strike) && !has_ability(k_ability_first_strike_immunity);
		if (!target.is_awake())
		{
			attacker_first = true;
			target_first = false;
		}
		// The attacker stood beside the target already.
		if (!attacker_first && distance < k_first_strike_distance)
			target_first = false;
	}
	get_melee_exchange_effect(target, distance, result, angle, position, retaliates, attacker_first, target_first);
}

// The damage of a turn of shooting. The target can shoot back: the damage of that goes to the
// retaliation target, which is this creature or one that stands in front of it.
VA(0x005f79a0, 0x125)
int t_combat_creature::project_ranged_damage(t_combat_creature const& target, int& retaliation_damage,
                                             t_combat_creature const*& retaliation_target) const
{
	int result = 0;
	int attacks = get_attacks(true);

	retaliation_damage = 0;
	retaliation_target = this;
	if (target.can_retaliate(*this, true, 1) && m_battlefield.get_difficulty() >= k_difficulty_intermediate)
	{
		bool           attacker_first = has_ability(k_ability_ranged_first_strike);
		bool           target_first = target.has_ability(k_ability_ranged_first_strike);
		t_battlefield& battlefield = m_battlefield;

		if (!target.is_awake())
		{
			attacker_first = true;
			target_first = false;
		}
		retaliation_target = battlefield.get_ranged_target(target, *this);
		assert(retaliation_target != NULL);
		attacks--;
		result = get_ranged_damage(target, 0, 0);
		if (attacker_first && !target_first)
			retaliation_damage = target.get_ranged_damage(*retaliation_target, result, 0);
		else
			retaliation_damage = target.get_ranged_damage(*retaliation_target, 0, 0);
	}
	while (attacks-- != 0)
	{
		if (retaliation_target == this)
			result += get_ranged_damage(target, retaliation_damage, result);
		else
			result += get_ranged_damage(target, 0, result);
	}
	return result;
}

VA(0x005f7ad0, 0x142)
t_combat_path_finder& t_combat_creature::get_path_finder(bool ignores_targets) const
{
	t_owned_ptr<t_combat_path_finder>& path_finder = m_ai_data->path_finders[ignores_targets];

	if (path_finder.get() == NULL)
		path_finder.reset(new t_combat_path_finder(*this, ignores_targets));
	return *path_finder;
}

// The base damage above which an attack does no more, because it kills the whole target:
// that of the hardest target.
VA(0x005f7c20, 0x19b)
int t_combat_creature::get_damage_done_limit(bool ranged) const
{
	if (m_ai_data->damage_done_limits[ranged] < 0)
	{
		t_battlefield& battlefield = m_battlefield;

		if (ranged && !battlefield.can_shoot(*this))
		{
			m_ai_data->damage_done_limits[ranged] = 0;
			return 0;
		}

		t_combat_creature_list::iterator it = battlefield.creatures_begin();
		t_combat_creature_list::iterator end = battlefield.creatures_end();
		bool                             is_first = true;

		for (; it != end; ++it)
		{
			t_combat_creature* creature = *it;

			if (creature->belongs_to_defender() == get_controller())
				continue;
			if (creature->get_number() == 0)
				continue;
			if (creature->is_active(k_spell_sanctuary))
				continue;

			int hits = creature->get_total_hits();

			int damage = adjust_attack_damage(100, *creature, ranged, get_combat_movement(), k_wall_bonus_none);

			hits = hits * 100 / damage;
			if (is_first || m_ai_data->damage_done_limits[ranged] < hits)
				m_ai_data->damage_done_limits[ranged] = hits;
			is_first = false;
		}
		if (is_first)
			m_ai_data->damage_done_limits[ranged] = 0;
	}
	return m_ai_data->damage_done_limits[ranged];
}

// The damage that the strongest enemy does in a turn.
VA(0x005f7dc0, 0x29c)
int t_combat_creature::get_damage_taken_limit(bool ranged) const
{
	if (m_ai_data->damage_taken_limits[ranged] < 0)
	{
		t_battlefield&                   battlefield = m_battlefield;
		t_combat_creature_list::iterator it = battlefield.creatures_begin();
		t_combat_creature_list::iterator end = battlefield.creatures_end();

		m_ai_data->damage_taken_limits[ranged] = 0;
		for (; it != end; ++it)
		{
			t_combat_creature* creature = *it;

			if (creature->belongs_to_defender() == get_controller())
				continue;
			if (creature->get_number() == 0)
				continue;
			if (creature->is_incapacitated())
				continue;
			if (creature->is_active(k_spell_song_of_peace))
				continue;
			if (ranged && !battlefield.can_shoot(*creature))
				continue;

			int low = creature->get_damage_low();
			int high = creature->get_damage_high();
			int damage = (low + high) * creature->get_number() * (creature->get_attacks(ranged) + 1) / 4;

			damage = creature->adjust_attack_damage(damage, *this, ranged, creature->get_combat_movement(), k_wall_bonus_none);
			if (m_ai_data->damage_taken_limits[ranged] < damage)
				m_ai_data->damage_taken_limits[ranged] = damage;
		}
	}
	return m_ai_data->damage_taken_limits[ranged];
}

// Which part of the damage comes from melee or from ranged attacks: each enemy
// counts with its better attack.
VA(0x005f8060, 0x348)
double t_combat_creature::get_threat_type_weight(bool ranged) const
{
	if (m_ai_data->threat_type_weights[ranged] < 0.0)
	{
		t_battlefield&                   battlefield = m_battlefield;
		t_combat_creature_list::iterator it = battlefield.creatures_begin();
		t_combat_creature_list::iterator end = battlefield.creatures_end();
		int                              i;

		for (i = 0; i < k_attack_type_count; i++)
			m_ai_data->threat_type_weights[i] = 0.0;
		for (; it != end; ++it)
		{
			t_combat_creature* creature = *it;

			if (creature->belongs_to_defender() == get_controller())
				continue;
			if (creature->get_number() == 0)
				continue;
			if (creature->is_incapacitated())
				continue;
			if (creature->is_active(k_spell_song_of_peace))
				continue;

			int low = creature->get_damage_low();
			int high = creature->get_damage_high();
			int damage = (low + high) * creature->get_number() / 2;
			int damages[k_attack_type_count];

			for (i = 0; i < k_attack_type_count; i++)
			{
				if (i == k_ranged_attack && !battlefield.can_shoot(*creature))
					damages[i] = 0;
				else
				{
					damages[i] = damage * (creature->get_attacks(i != k_melee_attack) + 1) / 2;
					damages[i] = creature->adjust_attack_damage(damages[i], *this, i != k_melee_attack,
					                                            creature->get_combat_movement(), k_wall_bonus_none);
				}
			}
			if (damages[k_melee_attack] > damages[k_ranged_attack])
				m_ai_data->threat_type_weights[k_melee_attack] += damages[k_melee_attack];
			else
				m_ai_data->threat_type_weights[k_ranged_attack] += damages[k_ranged_attack];
		}

		double total = m_ai_data->threat_type_weights[k_melee_attack] + m_ai_data->threat_type_weights[k_ranged_attack];

		if (total != 0.0)
		{
			for (i = 0; i < k_attack_type_count; i++)
				m_ai_data->threat_type_weights[i] /= total;
		}
	}
	return m_ai_data->threat_type_weights[ranged];
}

// What a point of damage per creature is worth in one turn, without the reduction by the enemy.
static double get_basic_damage_multiplier(t_combat_creature const& creature, bool ranged)
{
	return creature.get_number() * creature.get_offense(ranged) * (creature.get_attacks(ranged) + 1) * 0.5;
}

// What it costs the owner if the damage of the creature goes down.
VA(0x005f83b0, 0x2a0)
double t_combat_creature::get_damage_decrease_ai_value(double amount, bool ranged) const
{
	if (is_incapacitated())
		return 0.0;
	if (is_active(k_spell_song_of_peace))
		return 0.0;
	if (amount <= 0.0)
		return 0.0;

	double damage = (get_damage_low() + get_damage_high()) * 0.5;
	double factor = get_basic_damage_multiplier(*this, ranged);

	if (ranged)
		factor *= get_ai_ranged_reduction();
	else
		factor *= get_ai_melee_reduction();

	double old_value = factor * damage;
	double new_value = factor * (damage - amount);
	double other_value = get_ai_spellcasting_value_per_hit();
	double tactics_value = get_ai_tactics_value_per_hit();

	if (other_value < tactics_value)
		other_value = tactics_value;
	other_value *= get_total_hits();
	if (old_value < other_value)
		old_value = other_value;
	if (new_value < other_value)
		new_value = other_value;
	return old_value - new_value;
}

VA(0x005f8650, 0x4e)
double t_combat_creature::get_damage_decrease_ai_value(double amount) const
{
	double result = get_damage_decrease_ai_value(amount, false);

	if (m_battlefield.can_shoot(*this))
	{
		double ranged_value = get_damage_decrease_ai_value(amount, true);

		if (result < ranged_value)
			result = ranged_value;
	}
	return result;
}

// What it gains the owner if the damage of the creature goes up.
VA(0x005f86a0, 0x353)
double t_combat_creature::get_damage_increase_ai_value(double amount, bool ranged) const
{
	if (is_incapacitated())
		return 0.0;
	if (is_active(k_spell_song_of_peace))
		return 0.0;
	if (amount <= 0.0)
		return 0.0;

	double limit = get_damage_done_limit(ranged);

	if (limit <= 0.0)
		return 0.0;

	double damage = (get_damage_low() + get_damage_high()) * 0.5 + amount;
	damage = damage * get_number() * (get_attacks(ranged) + 1) * 0.5;
	if (damage > limit)
		damage = limit;

	double new_value = get_offense(ranged) * damage;

	if (ranged)
		new_value *= get_ai_ranged_reduction();
	else
		new_value *= get_ai_melee_reduction();

	int    hit_points = get_hit_points();
	int    hits = get_total_hits();
	double old_value = get_ai_value_per_hit() * hits;

	new_value = new_value * hits / (get_number() * hit_points);
	if (new_value < old_value)
		return 0.0;
	return new_value - old_value;
}

VA(0x005f8a00, 0x4e)
double t_combat_creature::get_damage_increase_ai_value(double amount) const
{
	double result = get_damage_increase_ai_value(amount, false);

	if (m_battlefield.can_shoot(*this))
	{
		double ranged_value = get_damage_increase_ai_value(amount, true);

		if (result < ranged_value)
			result = ranged_value;
	}
	return result;
}

// What it gains the owner if the defense goes up by this part of it: 0.25 for a quarter.
VA(0x005f8a50, 0x1ba)
double t_combat_creature::get_defense_increase_ai_value(double factor, bool ranged) const
{
	t_battlefield&          battlefield = m_battlefield;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     losses = cache.get_approximate_losses(*this);

	if (losses <= 0)
		return 0.0;
	if (losses >= get_number())
	{
		double old_damage = get_damage_taken_limit(ranged);
		double new_damage = old_damage / (factor + 1.0);
		double hits = get_total_hits();

		if (old_damage > hits)
			old_damage = hits;
		if (new_damage > hits)
			new_damage = hits;
		if (new_damage >= old_damage)
			return 0.0;
		factor = old_damage / new_damage - 1.0;
	}

	double result = get_ai_value_per_hit() * losses * get_hit_points() * factor;

	result *= get_threat_type_weight(ranged);
	return result;
}

// What it costs the owner if the damage that gets through goes up by this part
// of it: 0.25 for a quarter.
VA(0x005f8c10, 0x1ba)
double t_combat_creature::get_defense_decrease_ai_value(double factor, bool ranged) const
{
	t_battlefield&          battlefield = m_battlefield;
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     losses = cache.get_approximate_losses(*this);

	if (losses <= 0)
		return 0.0;
	if (losses >= get_number())
	{
		double old_damage = get_damage_taken_limit(ranged);
		double new_damage = (factor + 1.0) * old_damage;
		double hits = get_total_hits();

		if (old_damage > hits)
			old_damage = hits;
		if (new_damage > hits)
			new_damage = hits;
		if (new_damage <= old_damage)
			return 0.0;
		factor = new_damage / old_damage - 1.0;
	}

	double result = get_ai_value_per_hit() * losses * get_hit_points() * factor;

	result *= get_threat_type_weight(ranged);
	return result;
}

VA(0x005f8dd0, 0xd1)
double t_combat_creature::get_ai_value_per_action() const
{
	return get_ai_value_per_hit() * get_total_hits() * 0.2;
}

static bool can_cast_spells(t_combat_creature const& creature, t_spell const* spells, int count)
{
	for (int i = 0; i < count; i++)
	{
		if (creature.can_cast(spells[i]))
			return true;
	}
	return false;
}

VA(0x005f8eb0, 0x2d)
bool t_combat_creature::has_nonmissile_damage_spells() const
{
	DATA_AT(0x009823c8)
	static t_spell const nonmissile_damage_spells[] =
	{
		k_spell_chain_lightning, k_spell_disintegrate, k_spell_fire_ring, k_spell_fireball, k_spell_implosion,
		k_spell_inferno, k_spell_kreegan_fire, k_spell_lightning
	};

	return ::can_cast_spells(*this, nonmissile_damage_spells, ELEMENTS_OF(nonmissile_damage_spells));
}

VA(0x005f8ee0, 0x2d)
bool t_combat_creature::has_damage_spells() const
{
	DATA_AT(0x009823e8)
	static t_spell const damage_spells[] =
	{
		k_spell_burning_hands, k_spell_chain_lightning, k_spell_disintegrate, k_spell_fire_bolt, k_spell_fire_ring,
		k_spell_fireball, k_spell_ice_bolt, k_spell_implosion, k_spell_inferno, k_spell_kreegan_fire,
		k_spell_lightning, k_spell_magic_arrow, k_spell_magic_fist
	};

	return ::can_cast_spells(*this, damage_spells, ELEMENTS_OF(damage_spells));
}

VA(0x005f8f10, 0x2d)
bool t_combat_creature::has_missile_spells() const
{
	DATA_AT(0x0098241c)
	static t_spell const missile_spells[] =
	{
		k_spell_fire_bolt, k_spell_ice_bolt, k_spell_magic_arrow, k_spell_magic_fist
	};

	return ::can_cast_spells(*this, missile_spells, ELEMENTS_OF(missile_spells));
}

// What it is worth to go farther in a turn: the nearest enemy is reached in fewer turns.
VA(0x005f8f40, 0x256)
double t_combat_creature::get_ai_move_value(int movement) const
{
	t_combat_creature* target = get_closest_melee_target();

	if (target == NULL)
		return 0.0;

	t_battlefield&             battlefield = m_battlefield;
	t_ai_combat_data_cache&    cache = battlefield.get_data_cache();
	t_attack_angle_list const& angles = cache.get_attack_angles(*this, *target, false);
	t_attack_angle const*      angle = angles.get_closest();
	int                        distance = angle->path_cost;
	int                        turn_movement = get_combat_movement();

	if (distance == 0)
		return 0.0;

	int old_turns = (distance + turn_movement - 1) / turn_movement;

	turn_movement += movement;
	if (turn_movement < k_step_cost)
		turn_movement = k_step_cost;

	int new_turns = (distance + turn_movement - 1) / turn_movement;

	if (old_turns == new_turns)
		return 0.0;

	double damage = (get_attacks(false) + 1) * get_offense(false) * get_number() * 0.5;

	damage = (get_damage_low() + get_damage_high()) * damage * 0.5;

	double old_value = damage / old_turns;
	double new_value = damage / new_turns;
	double other_value = get_ai_value_per_hit() * get_number() * get_hit_points();

	if (old_value < new_value)
	{
		if (old_value < other_value)
			old_value = other_value;
		if (old_value >= new_value)
			return 0.0;
	}
	else if (old_value < other_value)
		return 0.0;
	return new_value - old_value;
}

// What it is worth to act before others: the part of the friends that the creature overtakes, and
// it counts itself among them. A point of morale counts like 100 of speed. Below 0 if it falls
// behind.
VA(0x005f91a0, 0x3d7)
double t_combat_creature::get_ai_speed_value(int speed, int morale) const
{
	t_battlefield&                   battlefield = m_battlefield;
	t_combat_creature_list::iterator end = battlefield.creatures_end();
	t_combat_creature_list::iterator it = battlefield.creatures_begin();
	double                           total = 0.0;
	double                           difference = 0.0;
	int                              old_speed = get_speed() + get_morale() * 100;
	int                              new_speed = old_speed + morale * 100 + speed;

	for (; it != end; ++it)
	{
		t_combat_creature* creature = *it;

		if (creature->get_number() == 0)
			continue;
		if (creature->belongs_to_defender() != get_controller())
			continue;
		if (creature->is_incapacitated())
			continue;

		double value = creature->get_ai_value_per_hit() * creature->get_total_hits();

		total += value;

		int other_speed = creature->get_speed() + creature->get_morale() * 100;

		if (new_speed < old_speed)
		{
			if (other_speed <= old_speed && other_speed > new_speed)
				difference -= value;
		}
		else if (other_speed >= old_speed && other_speed < new_speed)
			difference += value;
	}
	if (total == 0.0)
		return 0.0;
	return get_ai_value_per_action() * difference * 0.5 / total;
}

// Joins as many creatures as these hits are, together with the hits of the wounded one. They stand
// on the battlefield only after resurrect.
VA(0x005f9580, 0x108)
void t_combat_creature::add_creatures(int hits)
{
	t_counted_ptr<t_creature> creature;
	int                       old_number = get_number();
	int                       total = get_total_hits() + hits;
	int                       hit_points = get_hit_points();
	int                       new_number = (total + hit_points - 1) / hit_points;
	int                       number = new_number - old_number;

	if (number > 0)
	{
		assert(is_summoned());
		creature = new t_creature(get_creature_type(), number);

		t_creature* stack = dynamic_cast<t_creature*>(get_creature_stack());

		stack->add(*creature);
	}
}

VA(0x005f9690, 0x8f)
void t_combat_creature::on_battlefield_destruction()
{
	clear_influence();
	t_combat_actor::set_animation(NULL);
	set_melee_action(t_counted_ptr<t_combat_ai_melee_action>());
	set_spell_animation(NULL);
	set_magic_leech_client(NULL);
	set_martyr_protector(NULL);
	m_new_poison_attacker = NULL;
	t_abstract_combat_object::on_battlefield_destruction();
}

// Folded with t_adv_blacksmith_base::get_version.
t_combat_object_type t_combat_creature::get_object_type() const
{
	return k_combat_object_creature;
}

static int const k_version_with_sanctuary_end = 3;
static int const k_version = k_version_with_sanctuary_end;

static bool read_abilities(std::streambuf& stream, bool* abilities)
{
	memset(abilities, 0, k_ability_count * sizeof(bool));

	int count = get<unsigned short>(stream);

	while (count-- != 0)
	{
		t_creature_ability ability = t_creature_ability(get<short>(stream));

		abilities[ability] = true;
	}
	return true;
}

VA(0x005f97a0, 0xc87)
bool t_combat_creature::read(t_combat_reader& reader)
{
	std::streambuf& stream = reader.get_stream();
	t_battlefield&  battlefield = reader.get_battlefield();
	int             version = get<unsigned short>(stream);

	if (version < 0 || version > k_version)
		return false;
	if (!t_combat_actor::read(reader))
		return false;
	if (!t_abstract_combat_creature::read(stream))
		return false;

	int place = get<signed char>(stream);

	if (place < 0)
	{
		t_creature_type type = t_creature_type(get<short>(stream));
		int             number = get<unsigned long>(stream);

		m_creature_stack = new t_creature(type, number);
	}
	else
	{
		bool              defender = get<unsigned char>(stream) != 0;
		t_creature_array& army = battlefield.get_army(defender);

		m_creature_stack = &army[place];
	}
	m_model = m_creature_stack->get_combat_model(battlefield.get_model_scale());
	m_active_shadow = reader.read_abstract_object();
	m_ai_data.reset(new t_combat_creature_ai_data);
	::read(stream, m_ai_retaliation_weight_reduction, sizeof(m_ai_retaliation_weight_reduction));
	m_added_movement = get<short>(stream);
	m_artifact_spell_cost = get<short>(stream);
	::read(stream, m_unused_values, sizeof(m_unused_values));
	assert(!m_blocking);
	m_block_chance = get<short>(stream);
	m_default_spell = t_spell(get<short>(stream));
	m_defending = get<unsigned char>(stream) != 0;
	m_defense_bonus = get<short>(stream);
	::read(stream, m_defense_factors, sizeof(m_defense_factors));
	m_got_bad_luck = get<unsigned char>(stream) != 0;
	m_got_bad_morale = get<unsigned char>(stream) != 0;
	m_got_good_luck = get<unsigned char>(stream) != 0;
	m_got_good_morale = get<unsigned char>(stream) != 0;
	m_has_leeched = get<unsigned char>(stream) != 0;
	m_has_regenerated = get<unsigned char>(stream) != 0;
	// Retail bug: a saved game has the bonuses from others, but not who gives them, and
	// nobody asks again: set_influences() belongs to the beginning of a combat. So the
	// bonuses of a hero who dies remain. When one hero moves, the others lose what they have
	// from a second one, until that one moves, too. Water and brush count again only after
	// the next step of the creature itself.
	assert(!m_in_water);
	assert(!m_influence_set);
	m_last_losses = 0;
	m_guardian_robe = get<short>(stream);
	if (version < 2)
		m_battlefield_id = m_battlefield.get_new_battlefield_id();
	else
		m_battlefield_id = get<unsigned long>(stream);

	read_abilities(stream, m_abilities);
	m_is_underlay = get<unsigned char>(stream) != 0;
	m_label = reader.read_label();
	m_luck_bonus = get<short>(stream);
	m_magic_leech_client = reader.read_creature();
	m_magic_resistance_bonus = get<short>(stream);

	int count = get<short>(stream);

	while (count-- != 0)
	{
		t_combat_creature* client = reader.read_creature();

		m_martyr_clients.push_back(client);
	}
	m_martyr_protector = reader.read_creature();
	m_morale = get<short>(stream);
	m_morale_bonus = get<short>(stream);
	m_morale_roll = get<unsigned char>(stream);
	m_morale_shown = get<unsigned char>(stream) != 0;
	m_movement_bonus = get<short>(stream);
	m_new_damage_is_permanent = false;
	m_new_poison = 0;
	m_normal_alpha = get<unsigned char>(stream);
	read_abilities(stream, m_own_abilities);
	m_offense_bonus = get<short>(stream);
	m_plague_checked = get<unsigned char>(stream) != 0;
	m_poison_checked = get<unsigned char>(stream) != 0;
	m_preferred_action = t_combat_cursor_mode(get<signed char>(stream));
	m_retaliation_time = get<long>(stream);
	m_robe_blocked_damage = false;
	m_selected = get<unsigned char>(stream) != 0;
	m_selection_shadow = reader.read_abstract_object();
	assert(m_spell_animation == NULL);
	m_speed_bonus = get<short>(stream);
	m_terrain_bonus = 0;
	m_waiting = get<unsigned char>(stream) != 0;
	if (version >= 1)
		m_is_elevated = get<bool>(stream);
	else
		m_is_elevated = false;
	// In an older game the sanctuary had no end.
	if (version < k_version_with_sanctuary_end && m_spell_effects[k_spell_sanctuary].is_active
	    && m_spell_effects[k_spell_sanctuary].duration <= 0)
		m_spell_effects[k_spell_sanctuary].duration = k_sanctuary_turns;
	for (t_spell spell = t_spell(0); spell < k_spell_count; enum_incr(spell))
	{
		if (m_spell_effects[spell].is_active)
			m_active_spells.push_back(spell);
	}
	set_sounds();
	change_active_spell_effect();

	int hue = m_hue;
	int hue_amount = m_hue_delta;
	int saturation = m_saturation;
	int brightness = m_brightness;

	m_hue = 0;
	m_hue_delta = 0;
	m_saturation = k_normal_saturation;
	m_brightness = k_normal_brightness;
	set_color(hue, hue_amount, saturation, brightness);
	set_wait_animation();
	return true;
}

static bool write_abilities(std::streambuf& stream, bool const* abilities)
{
	int count = 0;
	int i;

	for (i = 0; i < k_ability_count; i++)
	{
		if (abilities[i])
			count++;
	}
	put<short>(stream, count);
	for (i = 0; i < k_ability_count; i++)
	{
		if (abilities[i])
			put<short>(stream, i);
	}
	return true;
}

VA(0x005fa430, 0x9f2)
bool t_combat_creature::write(t_combat_writer& writer) const
{
	std::streambuf&      stream = writer.get_stream();
	t_battlefield const& battlefield = writer.get_battlefield();

	put<unsigned short>(stream, k_version);
	if (!t_combat_actor::write(writer))
		return false;
	if (!t_abstract_combat_creature::write(stream))
		return false;

	int  place = m_original_place;
	bool defender = belongs_to_defender();

	// A hero without a place in the army is looked for: it can have joined during the combat.
	if (place < 0 && get_hero() != NULL)
	{
		for (int i = 0; i < k_combat_side_count; i++)
		{
			int j;

			defender = i != k_combat_side_attacker;

			t_creature_array const& army = battlefield.get_army(defender);

			for (j = 0; j < t_creature_array::k_size; j++)
			{
				if (&army[j] == m_creature_stack.get())
					break;
			}
			if (j < t_creature_array::k_size)
			{
				place = j;
				break;
			}
		}
		// Evidence: the debug build has an assert here; its condition is our reading
		// (i < 2 would be as long).
		assert(place >= 0);
	}
	put<signed char>(stream, place);
	if (place < 0)
	{
		put<short>(stream, get_creature_type());
		put<unsigned long>(stream, get_original_number());
	}
	else
		put<unsigned char>(stream, defender);
	writer.write(m_active_shadow.get());
	::write(stream, m_ai_retaliation_weight_reduction, sizeof(m_ai_retaliation_weight_reduction));
	put<short>(stream, m_added_movement);
	put<short>(stream, m_artifact_spell_cost);
	::write(stream, m_unused_values, sizeof(m_unused_values));
	put<short>(stream, m_block_chance);
	put<short>(stream, m_default_spell);
	put<signed char>(stream, m_defending);
	put<short>(stream, m_defense_bonus);
	::write(stream, m_defense_factors, sizeof(m_defense_factors));
	put<unsigned char>(stream, m_got_bad_luck);
	put<unsigned char>(stream, m_got_bad_morale);
	put<unsigned char>(stream, m_got_good_luck);
	put<unsigned char>(stream, m_got_good_morale);
	put<unsigned char>(stream, m_has_leeched);
	put<unsigned char>(stream, m_has_regenerated);
	put<short>(stream, m_guardian_robe);
	put(stream, m_battlefield_id);

	write_abilities(stream, m_abilities);
	put<unsigned char>(stream, m_is_underlay);
	writer.write(m_label);
	put<short>(stream, m_luck_bonus);
	writer.write(m_magic_leech_client.get());
	put<short>(stream, m_magic_resistance_bonus);
	put<short>(stream, m_martyr_clients.size());
	for (t_combat_creature_list::const_iterator it = m_martyr_clients.begin(); it != m_martyr_clients.end(); ++it)
		writer.write(it->get());
	writer.write(m_martyr_protector.get());
	put<short>(stream, m_morale);
	put<short>(stream, m_morale_bonus);
	put<unsigned char>(stream, m_morale_roll);
	put<unsigned char>(stream, m_morale_shown);
	put<short>(stream, m_movement_bonus);
	put<unsigned char>(stream, m_normal_alpha);
	write_abilities(stream, m_own_abilities);
	put<short>(stream, m_offense_bonus);
	put<unsigned char>(stream, m_plague_checked);
	put<unsigned char>(stream, m_poison_checked);
	put<signed char>(stream, m_preferred_action);
	put<long>(stream, m_retaliation_time);
	put<unsigned char>(stream, m_selected);
	writer.write(m_selection_shadow.get());
	put<short>(stream, m_speed_bonus);
	put<unsigned char>(stream, m_waiting);
	put<bool>(stream, m_is_elevated);
	return true;
}

VA(0x005fae30, 0x45)
void t_combat_creature::add_poison(int damage, t_combat_creature const& attacker)
{
	m_new_poison_attacker = &attacker;
	m_new_poison += damage;
}

VA(0x005fae80, 0x30)
bool t_combat_creature::has_area_effect_attack() const
{
	return has_ability(k_ability_area_effect) || has_ability(k_ability_large_area_effect);
}

DATA_AT(0x00aa6d30)
static t_external_string const k_combat_action_pain_mirror_effect("combat_action.pain_mirror_effect");

VA(0x005fafc0, 0x117)
t_pain_mirror_action::t_pain_mirror_action(t_counted_ptr<t_combat_creature> creature, t_counted_ptr<t_combat_creature> attacker,
                                           int damage, bool is_permanent)
	: m_battlefield(creature->get_battlefield())
{
	m_creature = creature;
	m_attacker = attacker;
	m_damage = (attacker->modify_spell_damage(NULL, damage, k_spell_pain_mirror) + 1) / 2;
	m_is_permanent = is_permanent;
}

VA(0x005fb190, 0x134)
void t_pain_mirror_action::execute(t_window* window)
{
	t_combat_action_message message(*m_creature, k_combat_action_pain_mirror_effect, k_combat_action_message_priority_normal);

	m_attacker->add_damage(m_damage, NULL, false, m_is_permanent, message);
	m_attacker->check_flinch(message);
	m_attacker->apply_damage(m_battlefield, true);
	m_battlefield.update_state();
}

VA(0x005fb2d0, 0x138)
void t_pain_mirror_action::operator()()
{
	t_battlefield& battlefield = m_battlefield;

	battlefield.resolve_attacks();
	if (m_attacker->get_number() == 0 || m_damage <= 0)
		return;

	t_combat_action_message message(*m_creature, k_combat_action_pain_mirror_effect, k_combat_action_message_priority_normal);

	battlefield.start_animation(*m_creature, k_spell_pain_mirror, new t_delay_effect(this), message);
}
