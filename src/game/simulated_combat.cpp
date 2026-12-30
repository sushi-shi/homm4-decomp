#include "precompiled.h"

#include <assert.h>

#include "enum_operators.h"

#include "simulated_combat.h"

#include "adventure_ai.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "ai_value.h"
#include "cached_grail_data_source.h"
#include "can_cast.h"
#include "combat_action_message.h"
#include "combat_creature.h"
#include "combat_path.h"
#include "combat_side.h"
#include "combat_start_position.h"
#include "creature.h"
#include "creature_traits.h"
#include "hero.h"
#include "minimum_maximum.h"
#include "player.h"
#include "random.h"
#include "report_combat_results.h"
#include "simulated_combat_creature.h"
#include "spell_properties.h"
#include "town.h"

#include <stdlib.h>
#include <string.h>

// Evidence: the places of the asserts and the lengths of their conditions are those of the debug
// build, the words are ours.

DATA_AT(0x009940f8)
static float const k_value_of_defeat = -500000.0f;

// What the walls of the defender's town are worth: none, fort, citadel, castle.
DATA_AT(0x00994100)
static double const k_castle_bonus[k_town_image_level_count] = { 1.0, 1.25, 1.5, 2.0 };

// Retail bug: t_combat_creature::transfer_spells takes over the spells that work on the stack and
// ends them there; here nobody does. A hero who has drunk a Potion of Immortality on the map dies
// like any other. The boost of a fountain counts, because the getters of the hero ask for it, but
// it stays until a combat is played.
//
// Retail bug: the range of the Catapult has a penalty here. It has k_ability_no_ranged_penalties,
// and only t_combat_creature::has_ability knows that k_ability_long_range is a part of that.
VA(0x00845410, 0x169)
t_simulated_combat_creature::t_simulated_combat_creature(t_creature_stack* stack, int place, bool defender, double effectiveness,
                                                         t_abstract_grail_data_source const& grail_data, int magic_dampener)
	: t_abstract_combat_creature(stack, place, defender, magic_dampener), m_grail_data(grail_data)
{
	m_effectiveness = effectiveness;
	m_position = 0;
	m_wounds = stack->get_wounds();
	m_offense = 1.0;
	m_defense = 1.0;
	m_spell_offense = 1.0;
	m_spell_defense = 1.0;
	m_lifespan = -1;
	m_first_casualty_time = -1;
}

// For the computer's forecast of a combat that is already being played.
//
// Retail bug: the loop over the spells does nothing. The base class has copied the effects with
// everything else, so each spell is active already and set_spell() returns at once. And what it
// would do to offense and defense initialize() sets anew when the combat runs. So the forecast does
// not know the blessings and curses that raise or lower the offense and defense of the creatures.
VA(0x008456b0, 0x2d7)
t_simulated_combat_creature::t_simulated_combat_creature(t_combat_creature const& creature)
	: t_abstract_combat_creature(creature), m_grail_data(creature.get_grail_data())
{
	m_effectiveness = 1.0;
	m_position = creature.get_cell_position().row;
	m_offense = 1.0;
	m_defense = 1.0;
	m_spell_offense = 1.0;
	m_spell_defense = 1.0;
	m_lifespan = -1;
	m_first_casualty_time = -1;

	t_spell_list const&          spells = creature.get_active_spells();
	t_spell_list::const_iterator spell = spells.begin();
	t_spell_list::const_iterator end = spells.end();

	for (; spell != end; ++spell)
		set_spell(*spell, 0, k_spell_source_cast);
}

VA(0x00845b50, 0x7)
t_abstract_grail_data_source const& t_simulated_combat_creature::get_grail_data() const
{
	return m_grail_data;
}

VA(0x00845b60, 0x94)
void t_simulated_combat_creature::add_wounds(int damage, int time)
{
	if (m_number == 0)
		return;

	int hit_points = get_hit_points();
	int losses;

	m_wounds += damage;
	losses = m_wounds / hit_points;
	m_wounds -= losses * hit_points;
	m_number -= losses;
	if (losses > 0 && m_first_casualty_time < 0)
		m_first_casualty_time = time;
	if (m_number <= 0)
	{
		m_number = 0;
		m_wounds = 0;
		m_lifespan = time;
	}
}

bool t_simulated_combat_creature::can_retaliate(t_simulated_combat_creature const& attacker) const
{
	if (m_has_retaliated)
		return false;
	if (get_position() != attacker.get_position())
	{
		if (!can_shoot())
			return false;
	}
	else
	{
		if (attacker.has_ability(k_ability_no_retaliation))
			return false;
		if (attacker.has_ability(k_ability_long_weapon) && !has_ability(k_ability_long_weapon))
			return false;
	}
	return true;
}

bool t_simulated_combat_creature::can_shoot() const
{
	return m_shots > 0 && has_ability(k_ability_ranged);
}

VA(0x00845c00, 0x188)
void t_simulated_combat_creature::do_attack(t_simulated_combat_creature& target, bool first_strike, bool target_first_strike,
                                            int attacks, int time)
{
	int damage;

	if (first_strike && target_first_strike)
	{
		first_strike = false;
		target_first_strike = false;
	}
	if (!target.can_retaliate(*this))
	{
		damage = get_damage(target);
		target.add_wounds(damage, time);
	}
	else
	{
		if (first_strike)
		{
			damage = get_damage(target);
			target.add_wounds(damage, time);
			if (target.get_number() > 0)
			{
				damage = target.get_damage(*this);
				add_wounds(damage, time);
			}
		}
		else if (target_first_strike)
		{
			damage = target.get_damage(*this);
			add_wounds(damage, time);
			if (get_number() > 0)
			{
				damage = get_damage(target);
				target.add_wounds(damage, time);
			}
		}
		else
		{
			int target_damage;

			damage = get_damage(target);
			target_damage = target.get_damage(*this);
			add_wounds(target_damage, time);
			target.add_wounds(damage, time);
		}
		if (!target.has_ability(k_ability_unlimited_retaliation))
			target.set_retaliated(true);
	}
	while (--attacks > 0 && get_number() > 0 && target.get_number() > 0)
	{
		damage = get_damage(target);
		target.add_wounds(damage, time);
	}
}

// Retail bug: an artifact that gives a further attack does nothing here, and in do_ranged_attack
// neither (the Sword of Swiftness, the Bow of the Elf King). t_combat_creature::get_attacks asks
// for k_ability_extra_melee_attack and k_ability_extra_ranged_attack too.
void t_simulated_combat_creature::do_melee(t_simulated_combat_creature& target, int time)
{
	bool first_strike = has_ability(k_ability_first_strike) && !target.has_ability(k_ability_first_strike_immunity);
	bool target_first_strike = target.has_ability(k_ability_first_strike) && !has_ability(k_ability_first_strike_immunity);
	int  attacks = 1;

	if (has_ability(k_ability_strikes_twice))
		attacks++;
	do_attack(target, first_strike, target_first_strike, attacks, time);
}

void t_simulated_combat_creature::do_ranged_attack(t_simulated_combat_creature& target, int time)
{
	bool first_strike = has_ability(k_ability_ranged_first_strike);
	bool target_first_strike = target.has_ability(k_ability_ranged_first_strike);
	int  attacks = 1;

	if (has_ability(k_ability_shoots_twice))
		attacks++;
	if (attacks > m_shots)
		attacks = m_shots;
	do_attack(target, first_strike, target_first_strike, attacks, time);
	m_shots -= attacks;
}

// Retail bug: the defense factor of walls, the skill Defense and spells is taken from the creature
// that strikes, and that of the target is not read. So the skill and spells for the defense protect
// nobody here and lower the damage of their own side, and Misfortune, Disrupting Ray and Acid make
// the enemy strike harder. A castle raises both factors of its side alike and changes nothing. What
// does count is the defense of the target itself, in get_damage_modifier().
VA(0x00845d90, 0x11a)
int t_simulated_combat_creature::get_damage(t_simulated_combat_creature const& target) const
{
	int    distance = abs(get_position() - target.get_position());
	bool   ranged = distance > 0;
	double damage = get_damage_low() + get_damage_high();
	double defense = m_defense;

	damage *= get_number() * m_offense * m_effectiveness;
	if (ranged)
		defense = get_range_effect(distance, false) * defense;
	damage = damage * 0.5 / defense;
	damage *= get_damage_modifier(target, ranged);
	if (damage < 1.0)
		damage = 1.0;
	return static_cast<int>(damage);
}

void t_simulated_combat_creature::process_new_turn()
{
	set_moved(false);
	set_retaliated(false);
}

void t_simulated_combat_creature::heal(int hits)
{
	m_wounds -= hits;
	if (m_wounds < 0)
		m_wounds = 0;
}

VA(0x00845eb0, 0x88)
void t_simulated_combat_creature::resurrect(int hits)
{
	m_wounds -= hits;
	if (m_wounds < 0)
	{
		int maximum = get_original_number();
		int hit_points = get_hit_points();
		int count = (hit_points - m_wounds - 1) / hit_points;

		m_number += count;
		if (m_number > maximum)
		{
			m_number = maximum;
			m_wounds = 0;
		}
		else
			m_wounds += count * hit_points;
	}
}

// A blessing of 25 percent multiplies the factor by 125 / 100, a curse of 25 percent by 100 / 125.
void t_simulated_combat_creature::set_enchantment(t_spell spell, int multiplier, int divisor)
{
	if (affects_magic(spell))
	{
		if (affects_offense(spell))
			m_spell_offense = m_spell_offense * multiplier / divisor;
		if (affects_defense(spell))
			m_spell_defense = m_spell_defense * multiplier / divisor;
	}
	else
	{
		if (affects_offense(spell))
			m_offense = m_offense * multiplier / divisor;
		if (affects_defense(spell))
			m_defense = m_defense * multiplier / divisor;
	}
}

VA(0x00845f40, 0xb1)
void t_simulated_combat_creature::set_spell(t_spell spell, int power, t_spell_source source)
{
	set_spell(spell, t_combat_action_message(), power, source);
}

// For a blessing or a curse `power` is what the spells that work on the caster add, in percent; for
// the other spells it is hit points.
VA(0x00846000, 0x2f0)
void t_simulated_combat_creature::set_spell(t_spell spell, t_combat_action_message const& message, int power,
                                            t_spell_source source)
{
	t_spell_effect& effect = m_spell_effects[spell];

	if (effect.is_active)
		return;

	t_ai_spell_type type = get_ai_spell_type(spell);
	double          value;

	if (type == k_ai_spell_blessing || type == k_ai_spell_curse)
	{
		value = get_ai_spell_value(spell);
		if (!affects_magic(spell))
			value = value * (power + 100) * 0.01;
	}
	else
		value = power;
	if (!affects_magic(spell) && type == k_ai_spell_curse)
		value = value * (100 - get_magic_resistance(spell)) / (m_spell_defense * 100.0);
	switch (type)
	{
	case k_ai_spell_blessing:
		set_enchantment(spell, static_cast<int>(value + 100.0), 100);
		break;
	case k_ai_spell_curse:
		set_enchantment(spell, 100, static_cast<int>(value + 100.0));
		break;
	case k_ai_spell_healing:
		heal(static_cast<int>(value));
		return;
	case k_ai_spell_resurrection:
		resurrect(static_cast<int>(value));
		return;
	}
	effect.power = static_cast<int>(value);
	effect.is_active = true;
}

// Only the rows of the battlefield count here. A distance is the difference of two rows,
// and two creatures in one row can strike each other. The armies start in the loose
// formation, whatever their own is:
//
//      row       24        33                              76        85
//                 |         |                               |         |
//      place    1 3 5    0 2 4 6                         0 2 4 6    1 3 5
//                  defender                                  attacker
VA(0x00846640, 0x1a3)
static void add_creatures(t_creature_array& army, t_simulated_combat_creature_list& creatures, bool defender,
                          double effectiveness, t_abstract_grail_data_source const& grail_data, int magic_dampener)
{
	t_map_point_2d const* positions = k_combat_start_position[k_formation_loose][defender];

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() == 0)
			continue;
		if (army[i].is_dead() || army[i].get_wounds() >= army[i].get_hit_points())
			continue;

		t_simulated_combat_creature* creature
			= new t_simulated_combat_creature(&army[i], i, defender, effectiveness, grail_data, magic_dampener);

		creature->set_position(positions[i].row);
		creatures.push_back(creature);
	}
}

void t_simulated_combat_creature::cast_spell_on(t_spell spell, t_simulated_combat_creature& target)
{
	double          power;
	t_ai_spell_type type = get_ai_spell_type(spell);

	switch (type)
	{
	case k_ai_spell_blessing:
	case k_ai_spell_curse:
		power = (m_spell_offense - 1.0) * 100.0;
		break;
	default:
		power = m_spell_offense * get_spell_power(spell);
		break;
	}
	target.set_spell(spell, static_cast<int>(power), k_spell_source_cast);
}

VA(0x008462f0, 0x342)
t_simulated_combat::t_simulated_combat(t_creature_array& attacker, t_player* attacking_player, int attacker_magic_dampener,
                                       t_creature_array& defender, t_player* defending_player, int defender_magic_dampener,
                                       t_adventure_map& map, t_adv_map_point const& location, t_town* town,
                                       t_combat_escape_data const& escape_data)
	: m_escape_data(escape_data)
{
	int i;

	m_armies[k_combat_side_attacker] = &attacker;
	m_armies[k_combat_side_defender] = &defender;
	m_magic_dampener[k_combat_side_attacker] = attacker_magic_dampener;
	m_magic_dampener[k_combat_side_defender] = defender_magic_dampener;
	m_keeps_artifacts = false;
	for (i = 0; i < k_combat_side_count; i++)
	{
		t_abstract_grail_data_source const& grail_data = m_armies[i]->get_grail_data();

		m_grail_data[i].reset(new t_cached_grail_data_source(grail_data));
	}
	m_spellcasting_enabled[k_combat_side_attacker] = true;
	m_spellcasting_enabled[k_combat_side_defender] = true;
	m_players[k_combat_side_attacker] = attacking_player;
	m_players[k_combat_side_defender] = defending_player;
	// Luck: each side fights with 85 to 115 percent of its strength.
	add_creatures(attacker, m_creatures, false, random(85, 115) * 0.01, *m_grail_data[k_combat_side_attacker],
	              attacker_magic_dampener);
	add_creatures(defender, m_creatures, true, random(85, 115) * 0.01, *m_grail_data[k_combat_side_defender],
	              defender_magic_dampener);
	m_leaders[k_combat_side_attacker] = &attacker.get_leader();
	m_leaders[k_combat_side_defender] = &defender.get_leader();
	m_result = k_combat_result_none;
	m_location = location;
	m_town = town;
	m_at_sea = false;
	if (!location.on_bridge && map.is_valid(location) && map.get_tile(location).get_terrain() == k_terrain_water)
		m_at_sea = true;
}

VA(0x00846850, 0x291)
t_simulated_combat::t_simulated_combat(t_creature_array** armies, t_player** players, t_town* town, t_adv_map_point const& location,
                                       bool at_sea, t_abstract_grail_data_source const& attacker_grail_data,
                                       int attacker_magic_dampener, t_abstract_grail_data_source const& defender_grail_data,
                                       int defender_magic_dampener, t_combat_escape_data const& escape_data)
	: m_escape_data(escape_data)
{
	t_adventure_map* map = armies[k_combat_side_attacker]->get_map();
	int              i;

	if (map == NULL)
		map = armies[k_combat_side_defender]->get_map();
	m_grail_data[k_combat_side_attacker].reset(new t_cached_grail_data_source(attacker_grail_data));
	m_grail_data[k_combat_side_defender].reset(new t_cached_grail_data_source(defender_grail_data));
	m_magic_dampener[k_combat_side_attacker] = attacker_magic_dampener;
	m_magic_dampener[k_combat_side_defender] = defender_magic_dampener;
	m_spellcasting_enabled[k_combat_side_attacker] = true;
	m_spellcasting_enabled[k_combat_side_defender] = true;
	m_keeps_artifacts = false;
	for (i = 0; i < k_combat_side_count; i++)
	{
		m_armies[i] = armies[i];
		m_players[i] = players[i];
		m_leaders[i] = &armies[i]->get_leader();
	}
	m_result = k_combat_result_none;
	m_location = location;
	m_town = town;
	m_at_sea = at_sea;
}

VA(0x00846af0, 0x139)
t_simulated_combat::~t_simulated_combat()
{
}

VA(0x00846c30, 0xb1)
void t_simulated_combat::add(t_simulated_combat_creature* creature)
{
	m_creatures.push_back(creature);
}

VA(0x00846e90, 0x91)
static int get_spell_damage(t_simulated_combat_creature const& caster, t_spell spell, t_simulated_combat_creature const& target,
                            int power)
{
	int damage = static_cast<int>(power * caster.get_spell_offense() * (100 - target.get_magic_resistance(spell))
	                   / (target.get_spell_defense() * 100.0));
	int hits = target.get_total_hits();

	if (damage > hits)
		damage = hits;
	return damage;
}

inline int get_spell_damage(t_simulated_combat_creature const& caster, t_spell spell, t_simulated_combat_creature const& target)
{
	return get_spell_damage(caster, spell, target, caster.get_spell_power(spell));
}

// The value of a damage spell is the number of creatures that it hits: two for Fireball and Chain
// Lightning, three for Inferno. The others behind the target are the first ones in the list.
//
// Retail bug: for Poison and Retribution the value means turns, and here they strike three enemies.
// Nobody casts Fire Aura, whose value is 3 as well: it works on friends only.
//
// Evidence: in table.Spells Plague, which strikes everybody each turn, has the value 3 too, and
// Armageddon, which strikes once, has 1.
VA(0x00846cf0, 0x1a0)
void t_simulated_combat::cast_damage(t_simulated_combat_creature& caster, t_spell spell, t_simulated_combat_creature& target)
{
	int count = get_ai_spell_value(spell) - 1;

	target.add_wounds(get_spell_damage(caster, spell, target), m_turns);
	if (count <= 0)
		return;

	t_simulated_combat_creature_list::iterator creature;

	for (creature = m_creatures.begin(); creature != m_creatures.end(); ++creature)
	{
		t_simulated_combat_creature& other = **creature;

		if (&other == &target)
			continue;
		if (other.get_number() == 0)
			continue;
		if (other.belongs_to_defender() == caster.belongs_to_defender())
			continue;
		if (!can_affect_target(caster, spell, other))
			continue;
		other.add_wounds(get_spell_damage(caster, spell, other), m_turns);
		if (--count == 0)
			break;
	}
}

// Retail bug: a damage spell that hits all creatures costs its spell points and does nothing. It
// goes the way of the enchantments, and set_spell() only marks it as active. So a hero who knows
// Armageddon, Plague, Holy Shout or Life Drain can waste turns in a quick combat.
//
// Evidence: these four, and no other spell, have "Mass Effect" and the type "damage" in
// table.Spells. Holy Shout is k_spell_divine_retribution.
VA(0x00846f30, 0x2c8)
void t_simulated_combat::cast_spell(t_simulated_combat_creature& caster, t_spell spell, t_simulated_combat_creature* target,
                                    t_simulated_combat_creature* second_target)
{
	int             cost = caster.get_spell_cost(spell);
	int             spell_points = caster.get_spell_points();
	t_ai_spell_type type = get_ai_spell_type(spell);

	caster.set_spell_points(spell_points - cost);
	if (is_mass_effect(spell))
	{
		t_simulated_combat_creature_list::iterator creature;

		for (creature = m_creatures.begin(); creature != m_creatures.end(); ++creature)
		{
			target = *creature;
			if (target->get_number() == 0)
				continue;
			if (!can_affect_target(caster, spell, *target))
				continue;
			caster.cast_spell_on(spell, *target);
		}
		return;
	}
	switch (type)
	{
	case k_ai_spell_summoning:
		cast_summoning(caster, spell);
		break;
	case k_ai_spell_sacrifice:
	{
		int hits = target->get_total_hits();

		target->add_wounds(hits, m_turns);
		second_target->resurrect(hits * 2);
		break;
	}
	case k_ai_spell_damage:
		cast_damage(caster, spell, *target);
		break;
	case k_ai_spell_hand_of_death:
	{
		double damage = caster.get_spell_offense() * caster.get_spell_power(spell) * target->get_hit_points();

		damage = damage * (100 - target->get_magic_resistance(spell)) / (target->get_spell_defense() * 100.0);
		target->add_wounds(static_cast<int>(damage), m_turns);
		break;
	}
	default:
		caster.cast_spell_on(spell, *target);
		break;
	}
}

VA(0x00847200, 0x20a)
void t_simulated_combat::cast_summoning(t_simulated_combat_creature& caster, t_spell spell)
{
	t_creature_type type = get_summoned_creature(spell);
	int             count = caster.get_spell_power(spell);

	// Animate Dead, Death Call, Create Illusion and Phantom Image name no creature. Pikemen stand
	// in, with as many hit points as the spell has power.
	if (type == k_creature_none)
	{
		type = k_creature_pikeman;
		count /= get_traits(type).hit_points;
		if (count < 1)
			return;
	}

	bool                         defender = caster.belongs_to_defender();
	t_creature_stack*            stack = new t_creature(type, count);
	t_simulated_combat_creature* creature = new t_simulated_combat_creature(
		stack, t_creature_array::k_no_slot, defender, caster.get_effectiveness(), caster.get_grail_data(),
		m_magic_dampener[defender]);

	creature->set_offense(m_offense[defender]);
	creature->set_defense(m_defense[defender]);
	creature->set_position(caster.get_position());
	creature->set_moved(true);
	m_creatures.push_back(creature);
}

// The creature casts a spell if that does more damage, else it goes for the nearest enemy: of two
// equally near ones for the one that cannot strike back.
VA(0x00847410, 0x3ad)
bool t_simulated_combat::choose_action(t_simulated_combat_creature& creature)
{
	t_simulated_combat_creature_list::iterator other;
	t_simulated_combat_creature*               target = NULL;
	int                                        position = creature.get_position();
	bool                                       defender = creature.belongs_to_defender();
	int                                        distance;

	for (other = m_creatures.begin(); other != m_creatures.end(); ++other)
	{
		t_simulated_combat_creature* candidate = *other;

		if (candidate->belongs_to_defender() == defender)
			continue;
		if (candidate->get_number() == 0)
			continue;

		int new_distance = abs(candidate->get_position() - position);

		if (target != NULL)
		{
			if (distance < new_distance)
				continue;
			if (distance == new_distance && !target->can_retaliate(creature))
				continue;
		}
		distance = new_distance;
		target = candidate;
	}
	if (target == NULL)
		return false;

	int                          damage = creature.get_damage(*target);
	t_spell                      spell = k_spell_none;
	t_simulated_combat_creature* spell_target = NULL;
	t_simulated_combat_creature* second_target = NULL;

	if (m_spellcasting_enabled[creature.get_controller()])
	{
		if (damage < choose_spell(creature, spell, spell_target, second_target))
		{
			cast_spell(creature, spell, spell_target, second_target);
			creature.set_moved(true);
			return true;
		}
	}

	bool can_shoot = false;

	if (distance != 0 && creature.can_shoot())
		can_shoot = true;
	// An enemy that shoots better over this distance is not shot at but approached.
	if (can_shoot && target->can_shoot())
	{
		int range_effect = creature.get_range_effect(distance, false);

		if (target->get_range_effect(distance, false) < range_effect)
			can_shoot = false;
	}
	if (can_shoot)
		creature.do_ranged_attack(*target, m_turns);
	else
	{
		if (distance > 0)
		{
			int movement = creature.get_combat_movement() / k_step_cost;

			if (movement > distance)
				movement = distance;
			if (target->get_position() > position)
				creature.set_position(position + movement);
			else
				creature.set_position(position - movement);
			distance = abs(target->get_position() - creature.get_position());
		}
		if (distance == 0)
			creature.do_melee(*target, m_turns);
	}
	creature.set_moved(true);
	return true;
}

// A spell for several creatures takes the first enemies in the list, as cast_damage() does, and the
// best one of the rest.
VA(0x008477c0, 0x2a8)
int t_simulated_combat::choose_damage_target(t_simulated_combat_creature const& caster, t_spell spell,
                                             t_simulated_combat_creature*& target)
{
	t_simulated_combat_creature_list::iterator creature;
	int                                        total = 0;
	int                                        count = get_ai_spell_value(spell);

	creature = m_creatures.begin();
	target = NULL;
	if (count > 1)
	{
		for (; creature != m_creatures.end(); ++creature)
		{
			t_simulated_combat_creature* other = *creature;

			if (other->get_number() == 0)
				continue;
			if (other->belongs_to_defender() == caster.belongs_to_defender())
				continue;
			if (!can_affect_target(caster, spell, *other))
				continue;
			total += get_spell_damage(caster, spell, *other);
			target = other;
			count--;
			if (count == 1)
			{
				++creature;
				break;
			}
		}
	}

	int best = 0;

	for (; creature != m_creatures.end(); ++creature)
	{
		t_simulated_combat_creature* other = *creature;

		if (other->get_number() == 0)
			continue;
		if (other->belongs_to_defender() == caster.belongs_to_defender())
			continue;
		if (!can_affect_target(caster, spell, *other))
			continue;

		int damage = get_spell_damage(caster, spell, *other);

		if (damage > best)
		{
			best = damage;
			target = other;
		}
	}
	return total + best;
}

// `target` dies, and `second_target` gets back twice the hit points that it had. First comes the
// creature that lacks most, then the victim with the largest gain. If 100 hit points are missing,
// one with 60 is worth 40: the 100 that come back less its own.
VA(0x00847a90, 0x1a9)
int t_simulated_combat::choose_sacrifice_target(t_simulated_combat_creature const& caster, t_simulated_combat_creature*& target,
                                                t_simulated_combat_creature*& second_target)
{
	t_simulated_combat_creature_list::iterator creature;
	int                                        best = 0;

	target = NULL;
	second_target = NULL;
	for (creature = m_creatures.begin(); creature != m_creatures.end(); ++creature)
	{
		t_simulated_combat_creature* other = *creature;

		if (other->get_number() == 0)
			continue;
		if (other->belongs_to_defender() != caster.belongs_to_defender())
			continue;
		if (!can_affect_target(caster, k_spell_sacrifice_client, *other))
			continue;

		int missing = other->get_original_number() * other->get_hit_points() - other->get_total_hits();

		if (second_target == NULL || missing > best)
		{
			best = missing;
			second_target = other;
		}
	}
	if (second_target == NULL || best == 0)
		return -1;

	int missing_hits = best;

	for (creature = m_creatures.begin(); creature != m_creatures.end(); ++creature)
	{
		t_simulated_combat_creature* other = *creature;

		if (other == second_target)
			continue;
		if (other->belongs_to_defender() != caster.belongs_to_defender())
			continue;
		if (other->is_summoned())
			continue;
		if (!can_affect_target(caster, k_spell_sacrifice, *other))
			continue;

		int hits = other->get_total_hits();

		if (hits >= missing_hits)
			continue;

		int value = hits * 2;

		if (value > missing_hits)
			value = missing_hits;
		value -= hits;
		if (target == NULL || value > best)
		{
			target = other;
			best = value;
		}
	}
	if (target == NULL || best <= 0)
		return -1;
	return best;
}

// The hit points of the summoned creatures. Spells on the caster that strengthen its own
// count here, but cast_summoning does not ask for them.
static int get_summoning_value(t_simulated_combat_creature const& caster, t_spell spell)
{
	t_creature_type type = get_summoned_creature(spell);
	int             count = static_cast<int>(caster.get_spell_power(spell) * caster.get_spell_offense());

	if (type == k_creature_none)
	{
		type = k_creature_pikeman;
		count /= get_traits(type).hit_points;
		if (count < 1)
			return 0;
	}
	return get_traits(type).hit_points * count;
}

VA(0x00847c40, 0x1c8)
int t_simulated_combat::choose_spell(t_simulated_combat_creature const& caster, t_spell& spell, t_simulated_combat_creature*& target,
                                     t_simulated_combat_creature*& second_target)
{
	int                          best = -1;
	t_simulated_combat_creature* new_target = NULL;
	t_simulated_combat_creature* new_second_target = NULL;

	if (caster.get_spell_points() <= 0)
		return -1;
	spell = k_spell_none;
	target = NULL;
	second_target = NULL;
	for (t_spell new_spell = t_spell(0); new_spell < k_spell_count; enum_incr(new_spell))
	{
		if (!caster.can_cast(new_spell))
			continue;

		int value = choose_spell_target(caster, new_spell, new_target, new_second_target);

		if (value <= 0)
			continue;
		if (spell != k_spell_none && value <= best)
			continue;
		spell = new_spell;
		target = new_target;
		second_target = new_second_target;
		best = value;
	}
	return best;
}

// Retail bug: Rebirth is cast like Resurrection, on any friend who has lost somebody. In
// a combat that is played t_rebirth_spell always works on its caster. And here no
// phoenix rises when it dies.
VA(0x00847e10, 0xed)
int t_simulated_combat::choose_spell_target(t_simulated_combat_creature const& caster, t_spell spell,
                                            t_simulated_combat_creature*& target)
{
	t_simulated_combat_creature_list::iterator creature;
	int                                        best = 0;
	t_ai_spell_type                            type;

	target = NULL;
	type = get_ai_spell_type(spell);
	for (creature = m_creatures.begin(); creature != m_creatures.end(); ++creature)
	{
		t_simulated_combat_creature* other = *creature;

		if (other->get_number() == 0)
			continue;
		if (!can_affect_target(caster, spell, *other))
			continue;
		if (type == k_ai_spell_blessing && other->belongs_to_defender() != caster.belongs_to_defender())
			continue;
		if ((type == k_ai_spell_curse || type == k_ai_spell_hand_of_death)
		    && other->belongs_to_defender() == caster.belongs_to_defender())
			continue;

		int value = get_spell_target_value(caster, spell, *other);

		if (target == NULL || value > best)
		{
			target = other;
			best = value;
		}
	}
	return best;
}

int t_simulated_combat::choose_spell_target(t_simulated_combat_creature const& caster, t_spell spell,
                                            t_simulated_combat_creature*& target, t_simulated_combat_creature*& second_target)
{
	t_ai_spell_type type = get_ai_spell_type(spell);

	target = NULL;
	second_target = NULL;
	if (is_mass_effect(spell))
		return get_mass_spell_value(caster, spell);
	switch (type)
	{
	case k_ai_spell_none:
		return -1;
	case k_ai_spell_summoning:
		return get_summoning_value(caster, spell);
	case k_ai_spell_sacrifice:
		return choose_sacrifice_target(caster, target, second_target);
	case k_ai_spell_damage:
		return choose_damage_target(caster, spell, target);
	default:
		return choose_spell_target(caster, spell, target);
	}
}

// Everybody whom the spell can affect gets it, friend and foe. It is worth casting if one's own
// side comes off better, both in all and for each hit point.
//
// Retail bug: only creatures that the spell can affect are counted. If it works on one side alone,
// both products below are 0 and the spell is given up. So nobody casts Mass Bless, Mass Slow or any
// other mass spell for friends or for enemies alone in a quick combat.
//
// Retail bug: all that is no blessing counts as harm, the healing of all friends too.
VA(0x00847f00, 0x18e)
int t_simulated_combat::get_mass_spell_value(t_simulated_combat_creature const& caster, t_spell spell) const
{
	t_simulated_combat_creature_list::const_iterator creature;
	int                                              values[k_combat_side_count];
	int                                              hits[k_combat_side_count];
	bool                                             side;

	memset(values, 0, sizeof(values));
	memset(hits, 0, sizeof(hits));
	for (creature = m_creatures.begin(); creature != m_creatures.end(); ++creature)
	{
		t_simulated_combat_creature const* other = *creature;

		if (other->get_number() == 0)
			continue;
		if (!can_affect_target(caster, spell, *other))
			continue;

		int total_hits = other->get_total_hits();

		hits[other->belongs_to_defender()] += total_hits;

		int value = get_spell_target_value(caster, spell, *other);

		values[other->belongs_to_defender()] += value;
	}
	side = caster.belongs_to_defender();
	if (get_ai_spell_type(spell) == k_ai_spell_blessing)
	{
		if (values[side] < values[!side])
			return -1;
		if (hits[!side] * values[side] <= hits[side] * values[!side])
			return -1;
		return values[side] - values[!side];
	}
	if (values[side] >= values[!side])
		return -1;
	if (hits[!side] * values[side] >= hits[side] * values[!side])
		return -1;
	return values[!side] - values[side];
}

// `has_casters` tells for each side whether it has a caster.
//
// Retail bug: Mass Curse and Defender have neither the mark "Offense" nor "Defense" in the table
// of the spells, so they are worth 0 and nobody casts them in a quick combat. Curse has the first.
static int get_enchantment_value(t_simulated_combat_creature const& caster, t_spell spell, t_simulated_combat_creature const& target,
                                 int value, bool const* has_casters)
{
	int result = 0;

	if (affects_offense(spell) && (!affects_magic(spell) || target.casts_spells()))
		result = value;
	if (affects_defense(spell) && (!affects_magic(spell) || has_casters[!target.belongs_to_defender()]))
		result += value;
	if (!affects_magic(spell))
		result = static_cast<int>(result * caster.get_spell_offense());
	return result;
}

// In hit points. An enchantment is worth half of what it changes: a blessing of 50 percent is worth
// a quarter of the target's hit points, a curse of 50 percent, which leaves 100 / 150 of the
// strength, a sixth.
VA(0x00848090, 0x418)
int t_simulated_combat::get_spell_target_value(t_simulated_combat_creature const& caster, t_spell spell,
                                               t_simulated_combat_creature const& target) const
{
	int             enchantment_value = 0;
	t_ai_spell_type type = get_ai_spell_type(spell);

	switch (type)
	{
	case k_ai_spell_blessing:
		enchantment_value = static_cast<int>(target.get_total_hits() * get_ai_spell_value(spell) / 200.0);
		return get_enchantment_value(caster, spell, target, enchantment_value, m_has_casters);
	case k_ai_spell_curse:
	{
		int strength = get_ai_spell_value(spell);

		if (!affects_magic(spell))
			strength = static_cast<int>(strength / target.get_spell_defense());

		enchantment_value = (target.get_total_hits() - target.get_total_hits() * 100 / (strength + 100)) / 2;
		return get_enchantment_value(caster, spell, target, enchantment_value, m_has_casters);
	}
	case k_ai_spell_damage:
		return get_spell_damage(caster, spell, target);
	case k_ai_spell_hand_of_death:
		return get_spell_damage(caster, spell, target, caster.get_spell_power(spell) * target.get_hit_points());
	case k_ai_spell_healing:
	{
		double offense = caster.get_spell_offense();
		int    value = static_cast<int>(caster.get_spell_power(spell) * offense);

		if (value > target.get_wounds())
			value = target.get_wounds();
		return value;
	}
	case k_ai_spell_resurrection:
	{
		double offense = caster.get_spell_offense();
		int    value = static_cast<int>(caster.get_spell_power(spell) * offense);
		int    missing = target.get_original_number() * target.get_hit_points() - target.get_total_hits();

		if (missing < value)
			value = missing;
		return value;
	}
	}
	assert(false);
	return 0;
}

VA(0x008484b0, 0x1a6)
void t_simulated_combat::initialize()
{
	t_simulated_combat_creature_list::iterator iterator;
	int                                        i;
	t_town_image_level                         level;
	bool                                       defender;

	m_result = k_combat_result_none;
	m_turns = 1;
	memset(m_has_casters, 0, sizeof(m_has_casters));
	for (i = 0; i < k_combat_side_count; i++)
	{
		m_offense[i] = 1.0;
		m_defense[i] = 1.0;
	}
	for (iterator = m_creatures.begin(); iterator != m_creatures.end(); ++iterator)
	{
		t_simulated_combat_creature* creature = *iterator;
		t_creature_stack*            stack = creature->get_creature_stack();

		defender = creature->belongs_to_defender();
		if (creature->casts_spells())
			m_has_casters[defender] = true;

		double offense = stack->get_tactics_offense_bonus(m_at_sea) * 0.01 + 1.0;

		if (offense > m_offense[defender])
			m_offense[defender] = offense;

		double defense = stack->get_tactics_defense_bonus(m_at_sea) * 0.01 + 1.0;

		if (defense > m_defense[defender])
			m_defense[defender] = defense;
	}
	level = m_armies[k_combat_side_defender]->get_castle_level();
	m_defense[k_combat_side_defender] *= k_castle_bonus[level];
	m_offense[k_combat_side_defender] *= k_castle_bonus[level];
	for (iterator = m_creatures.begin(); iterator != m_creatures.end(); ++iterator)
	{
		t_simulated_combat_creature* creature = *iterator;

		// Heroes have no creature type: walls and Tactics help the creatures alone.
		if (creature->get_creature_type() == k_creature_none)
			continue;
		defender = creature->belongs_to_defender();
		creature->set_offense(m_offense[defender]);
		creature->set_defense(m_defense[defender]);
	}
}

VA(0x00848660, 0x105)
void t_simulated_combat::run()
{
	bool                                       last_defender = true;
	t_simulated_combat_creature_list::iterator iterator;
	t_simulated_combat_creature*               next;

	initialize();
	do
	{
		next = select_next_creature(last_defender);
		if (next == NULL)
		{
			for (iterator = m_creatures.begin(); iterator != m_creatures.end(); ++iterator)
				iterator->get()->process_new_turn();
			next = select_next_creature(last_defender);
			if (next == NULL)
				break;
			m_turns++;
		}
		last_defender = next->belongs_to_defender();
	} while (choose_action(*next));

	bool attacker_lives = false;
	bool defender_lives = false;

	// Who still stands outlives the combat. A first casualty in turn 100 stands for none.
	for (iterator = m_creatures.begin(); iterator != m_creatures.end(); iterator++)
	{
		t_simulated_combat_creature* creature = *iterator;

		if (creature->get_number() <= 0)
			continue;
		if (creature->get_first_casualty_time() < 0)
			creature->set_first_casualty_time(100);
		creature->set_lifespan(m_turns + 1);
		if (creature->is_summoned())
			continue;
		if (creature->belongs_to_defender())
			defender_lives = true;
		else
			attacker_lives = true;
	}
	if (!attacker_lives && !defender_lives)
		m_result = k_combat_result_both_lost;
	else if (!attacker_lives)
		m_result = k_combat_result_attacker_defeated;
	else
		m_result = k_combat_result_defender_defeated;
}

VA(0x00848770, 0x15c)
void t_simulated_combat::report_results(t_adventure_frame* frame)
{
	bool remote = m_players[k_combat_side_defender] != NULL && !m_players[k_combat_side_defender]->is_computer()
	              && !m_players[k_combat_side_defender]->is_local();
	bool local = (m_players[k_combat_side_attacker] != NULL && !m_players[k_combat_side_attacker]->is_computer()
	              && m_players[k_combat_side_attacker]->is_local())
	             || (m_players[k_combat_side_defender] != NULL && !m_players[k_combat_side_defender]->is_computer()
	                 && m_players[k_combat_side_defender]->is_local());

	if (remote)
	{
		t_adventure_map* map = m_armies[k_combat_side_attacker]->get_map();
		int              player_numbers[k_combat_side_count];

		if (map == NULL)
			map = m_armies[k_combat_side_defender]->get_map();
		for (int i = 0; i < k_combat_side_count; i++)
		{
			if (m_players[i] != NULL)
				player_numbers[i] = map->get_player_number(m_players[i]->get_color());
			else
				player_numbers[i] = k_no_player_number;
		}
		send_combat_report(m_armies, player_numbers, m_losses, m_result, m_town, m_leaders, m_escape_data);
	}
	if (local)
		report_combat_results(m_armies, m_players, m_losses, m_result, frame, m_town != NULL, m_leaders, m_escape_data);
}

VA(0x008488d0, 0xa)
void t_simulated_combat::set_keeps_artifacts(bool keeps_artifacts)
{
	m_keeps_artifacts = keeps_artifacts;
}

VA(0x008488e0, 0x102)
void t_simulated_combat::record_results(t_adventure_frame* frame)
{
	t_simulated_combat_creature_list::iterator iterator;
	int                                        i;

	// Without a human no hero dies, unless both sides lose everything: the fallen ones get one hit
	// point back.
	if ((m_players[k_combat_side_attacker] == NULL || m_players[k_combat_side_attacker]->is_computer())
	    && (m_players[k_combat_side_defender] == NULL || m_players[k_combat_side_defender]->is_computer())
	    && m_result != k_combat_result_both_lost)
	{
		for (iterator = m_creatures.begin(); iterator != m_creatures.end(); iterator++)
		{
			t_simulated_combat_creature* creature = *iterator;

			if (creature->get_hero() == NULL)
				continue;
			creature->resurrect(1);
		}
	}
	for (iterator = m_creatures.begin(); iterator != m_creatures.end(); iterator++)
	{
		t_simulated_combat_creature* creature = *iterator;

		if (!m_keeps_artifacts)
			creature->redistribute_artifacts(m_armies, m_artifacts);
		creature->record_losses(m_losses);
		creature->update_original_army(m_armies);
	}
	for (i = 0; i < k_combat_side_count; i++)
	{
		if (m_players[i] == NULL || m_players[i]->is_computer())
			m_armies[i]->consolidate();
	}
	post_process_combat_results(m_armies, m_players, m_losses, m_result, frame, m_town, m_escape_data);
}

VA(0x008489f0, 0x83)
void t_simulated_combat::finalize_combat(t_adventure_frame* frame, bool const* are_real_armies, t_counted_ptr<t_army>& new_army)
{
	for (int i = 0; i < k_combat_side_count; i++)
	{
		for (int j = 0; j < t_creature_array::k_size; j++)
			(*m_armies[i])[j].clear_temporary_bonuses();
	}
	post_process_apply_combat_surrender(m_armies, m_players, m_losses, m_result, m_location, frame, m_town, m_artifacts,
	                                    m_keeps_artifacts, are_real_armies, new_army, m_escape_data);
}

// The fastest creature that has not moved yet. The last one that moved belongs to the defender if
// `last_defender` is true.
//
// Retail bug: of two equally fast creatures it takes the one of the side that moved last. In a
// combat that is played it is the other side's turn (t_combat_creature::moves_before). So here all
// creatures of one speed on one side move before the first one of the other side, and if nobody has
// moved yet the defender begins, where in the played combat the attacker does.
VA(0x00848a80, 0x76)
t_simulated_combat_creature* t_simulated_combat::select_next_creature(bool last_defender)
{
	t_simulated_combat_creature_list::iterator iterator;
	t_simulated_combat_creature*               best = NULL;
	int                                        best_speed;

	for (iterator = m_creatures.begin(); iterator != m_creatures.end(); ++iterator)
	{
		t_simulated_combat_creature* creature = *iterator;

		if (creature->get_number() == 0)
			continue;
		if (creature->has_moved())
			continue;

		int speed = creature->get_speed();

		if (best != NULL)
		{
			if (speed < best_speed)
				continue;
			if (speed == best_speed && best->belongs_to_defender() == last_defender)
				continue;
		}
		best_speed = speed;
		best = creature;
	}
	return best;
}

VA(0x00848b00, 0x3d)
void t_simulated_combat::set_effectiveness(bool defender, double effectiveness)
{
	t_simulated_combat_creature_list::iterator iterator;

	for (iterator = m_creatures.begin(); iterator != m_creatures.end(); ++iterator)
	{
		t_simulated_combat_creature* creature = *iterator;

		if (creature->belongs_to_defender() != defender)
			continue;
		creature->set_effectiveness(effectiveness);
	}
}

VA(0x00848b40, 0x48)
void t_simulated_combat::update_attacking_force()
{
	t_simulated_combat_creature_list::iterator iterator;
	int                                        i;

	for (iterator = m_creatures.begin(); iterator != m_creatures.end(); iterator++)
	{
		t_simulated_combat_creature* creature = *iterator;

		if (!creature->belongs_to_defender())
			creature->update_original_army(m_armies);
	}
	for (i = 0; i < k_combat_side_count; i++)
	{
		if (m_players[i] == NULL)
			m_armies[i]->consolidate();
	}
}

// What the combat brings the attacker in the eyes of the computer: the value of the enemy army, the
// experience, and the creatures that Necromancy raises or Resurrection saves. What it loses itself
// counts only against a neutral army.
VA(0x00848b90, 0x3fe)
float t_simulated_combat::query_combat_value() const
{
	t_adventure_ai const&                            ai = m_armies[k_combat_side_attacker]->get_map()->get_ai();
	t_ai_army                                        attacker(m_armies[k_combat_side_attacker]->get_map(),
	                                                          m_armies[k_combat_side_attacker]->get_owner());
	t_ai_army                                        defender(m_armies[k_combat_side_defender]->get_map(),
	                                                          m_armies[k_combat_side_defender]->get_owner());
	int                                              attacker_index = 0;
	int                                              defender_index = 0;
	t_creature_array                                 losses[k_combat_side_count];
	t_simulated_combat_creature_list::const_iterator iterator;
	float                                            result;
	float                                            aggression;

	for (iterator = m_creatures.begin(); iterator != m_creatures.end(); iterator++)
	{
		t_simulated_combat_creature const* creature = *iterator;

		creature->record_losses(losses);
		if (creature->get_number() == 0 || creature->is_summoned())
			continue;
		if (creature->belongs_to_defender())
		{
			if (defender_index > t_creature_array::k_size - 1)
			{
				assert(false);
				continue;
			}
			if (creature->get_hero() != NULL)
				defender.add(creature->get_creature_stack(), defender_index++);
			else
				defender.add(creature->get_creature_type(), creature->get_number(), defender_index++);
		}
		else
		{
			if (attacker_index > t_creature_array::k_size - 1)
			{
				assert(false);
				continue;
			}
			if (creature->get_hero() != NULL)
				attacker.add(creature->get_creature_stack(), attacker_index++);
			else
				attacker.add(creature->get_creature_type(), creature->get_number(), attacker_index++);
		}
	}
	aggression = ai.scale_for_combat_aggression(m_armies[k_combat_side_attacker]->get_owner(),
	                                            m_armies[k_combat_side_defender]->get_owner());

	float old_army_value = m_armies[k_combat_side_defender]->ai_value(); // Dead in retail (never read)
	float new_army_value = defender.ai_value(); // Dead in retail (never read)

	result = 0;
	if (m_armies[k_combat_side_defender]->get_owner() == NULL)
		result = attacker.ai_value() - m_armies[k_combat_side_attacker]->ai_value();
	if (attacker_won(get_result()))
	{
		result += m_armies[k_combat_side_defender]->ai_value() * aggression;
		result += ai_value_of_xp_for_army(m_armies[k_combat_side_attacker],
		                                  m_armies[k_combat_side_defender]->get_experience_value());

		t_creature_array raised;
		t_creature_array resurrected;
		t_hero*          hero = NULL;

		do_necromancy(*m_armies[k_combat_side_attacker], m_armies[k_combat_side_attacker]->get_owner(),
		              losses[k_combat_side_defender], &hero, raised);
		result += raised.ai_value();
		do_resurrection(*m_armies[k_combat_side_attacker], losses[k_combat_side_attacker], resurrected, false);
		result += resurrected.ai_value();
	}
	else
		result = k_value_of_defeat;
	return result;
}

VA(0x00848f90, 0x17e)
float t_simulated_combat::query_value_drop() const
{
	t_ai_army                                        survivors(m_armies[k_combat_side_attacker]->get_map(),
	                                                           m_armies[k_combat_side_attacker]->get_owner());
	int                                              count = 0;
	t_simulated_combat_creature_list::const_iterator iterator;
	float                                            value;

	for (iterator = m_creatures.begin(); iterator != m_creatures.end(); iterator++)
	{
		t_simulated_combat_creature const* creature = *iterator;

		if (creature->belongs_to(true) || creature->get_number() == 0 || creature->is_summoned())
			continue;
		if (count > t_creature_array::k_size - 1)
			break;
		if (creature->get_hero() != NULL)
			survivors.add(creature->get_creature_stack(), count++);
		else
			survivors.add(creature->get_creature_type(), creature->get_number(), count++);
	}
	value = m_armies[k_combat_side_attacker]->ai_value();
	if (value == 0.0f)
		return 0.0f;
	return 1.0f - survivors.ai_value() / value;
}

VA(0x00849110, 0x4)
t_creature_array const* t_simulated_combat::get_losses() const
{
	return m_losses;
}
