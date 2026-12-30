#include "precompiled.h"

#include "ai_value.h"

#include "abstract_town.h"
#include "adventure_ai.h"
#include "adventure_map.h"
#include "artifact_effect_visitor.h"
#include "artifact_prop_ability.h"
#include "artifact_properties.h"
#include "artifact_props.h"
#include "building_traits.h"
#include "creature_array.h"
#include "creature_stack.h"
#include "creature_traits.h"
#include "default_artifacts.h"
#include "enum_operators.h"
#include "get_artifact_damage_modifier.h"
#include "hero.h"
#include "material_values.h"
#include "minimum_maximum.h"
#include "offense_type.h"
#include "player.h"
#include "single_use_object.h"
#include "skill_properties.h"
#include "spell_properties.h"

#include <assert.h>
#include <math.h>
#include <set>
#include <vector>

DATA_AT(0x0097a7a0)
float const k_ai_creature_value_modifier = 1.0f;

DATA_AT(0x0097a7a4)
int const k_ai_mine_value_multiplier = 3;

DATA_AT(0x0097a7a8)
static float const k_value_of_experience = 0.001f;

DATA_AT(0x0097a7ac)
static float const k_value_of_morale = 0.07f;

DATA_AT(0x0097a7b0)
static float const k_value_of_luck = 0.25f;

// The tables have one number for each mastery.
DATA_AT(0x0097a7b4)
static float const k_tactics_values[k_skill_mastery_count] = { 0.2f, 0.4f, 0.6f, 0.8f, 1.0f };

DATA_AT(0x0097a7c8)
static float const k_value_of_ranged_attack = 0.3f;

// The spell that stands for all spells of an alignment.
DATA_AT(0x0097a7cc)
static t_spell const k_generic_spells[5] = {
	k_spell_holy_word, k_spell_magic_fist, k_spell_poison, k_spell_firebreathing, k_spell_strength
};

DATA_AT(0x0097a7e0)
static float const k_minimum_magic_value = 0.05f; // magic counts at least this part of the army

DATA_AT(0x0097a7e4)
static float const k_necromancy_values[k_skill_mastery_count] = { 0.1f, 0.04545f, 0.04347f, 0.04166f, 0.04f };

DATA_AT(0x0097a7f8)
static float const k_charm_values[k_skill_mastery_count] = { 0.15f, 0.04347f, 0.04166f, 0.04f, 0.03846f };

DATA_AT(0x0097a80c)
static float const k_resurrection_values[k_skill_mastery_count] = { 0.2f, 0.08333f, 0.07692f, 0.03571f, 0.03448f };

DATA_AT(0x0097a820)
static float const k_combat_values[k_skill_mastery_count] = { 1.045f, 0.349f, 0.503f, 0.303f, 0.3f };

DATA_AT(0x0097a834)
static float const k_scouting_values[k_skill_mastery_count] = { 0.03f, 0.048f, 0.065f, 0.06f, 0.065f };

DATA_AT(0x0097a848)
static float const k_toughness_values[k_skill_mastery_count] = { 0.25f, 0.165f, 0.25f, 0.165f, 0.25f };

DATA_AT(0x0097a85c)
static float const k_resistance_values[k_skill_mastery_count] = { 0.1f, 0.045f, 0.052f, 0.024f, 0.048f };

DATA_AT(0x0097a870)
static float const k_pathfinding_values[k_skill_mastery_count] = { 0.125f, 0.15f, 0.2f, 0.2f, 0.2f };

DATA_AT(0x0097a884)
static float const k_seamanship_values[k_skill_mastery_count] = { 0.125f, 0.15f, 0.2f, 0.2f, 0.2f };

DATA_AT(0x0097a898)
static int const   k_stealth_values[k_skill_mastery_count] = { 155, 155, 129, 181, 621 };

DATA_AT(0x0097a8ac)
static int const   k_estates_values[k_skill_mastery_count] = { 700, 1050, 1400, 1750, 2100 };

DATA_AT(0x0097a8c0)
static float const k_charm_maximums[k_skill_mastery_count] = { 60, 120, 180, 240, 300 };

// Retail bug: Advanced has the number of Basic. The game raises undead for 80 there, see
// k_necromancy_limits.
DATA_AT(0x0097a8d4)
static float const k_necromancy_maximums[k_skill_mastery_count] = { 40, 40, 120, 160, 200 };

DATA_AT(0x0097a8e8)
static float const k_value_of_normal_melee = 0.05f;

bool ai_is_hero_ranged(t_hero const* hero)
{
	return hero->ai_get_total_offense(k_offense_ranged) > hero->ai_get_total_offense(k_offense_melee);
}

VA(0x00519000, 0x2c)
bool player_can_afford(t_creature_array const* army, int gold)
{
	t_player const* player = army->get_owner();

	assert(player != NULL);

	t_material_array const& funds = player->get_funds();

	return funds[k_gold] >= gold;
}

// Evidence: folded with t_combat_object_base::is_permanent.
bool ai_wants_primary_skill(t_hero const* hero, t_skill_type skill, t_creature_array const* army)
{
	return true;
}

VA(0x00519030, 0x35)
int get_player_number(t_creature_array const& army)
{
	return army.get_map()->get_player_number(army.get_owner()->get_color());
}

float ai_extract_hit_points(float value)
{
	return value * 0.4f;
}

float ai_extract_damage(float value)
{
	return value * 0.6f;
}

// Retail bug: the artifacts give percent and the skills levels, and both are divided by 10. So an
// artifact that makes a spell stronger by 25 percent counts as 250.
VA(0x00519070, 0x178)
float ai_get_spell_power_bonus(t_spell spell, t_hero const* hero)
{
	switch (get_spell_alignment(spell))
	{
	case k_town_life:
		return (hero->get_skill(k_skill_spirit) + hero->get_skill(k_skill_healing) + 2
		        + get_artifact_spell_power_modifier(*hero, spell))
		     / 10.0f;
	case k_town_order:
		return (hero->get_skill(k_skill_mind) + hero->get_skill(k_skill_enchantment) + 2
		        + get_artifact_spell_power_modifier(*hero, spell))
		     / 10.0f;
	case k_town_death:
		return (hero->get_skill(k_skill_demonology) + hero->get_skill(k_skill_black) + 2
		        + get_artifact_spell_power_modifier(*hero, spell))
		     / 10.0f;
	case k_town_chaos:
		return (hero->get_skill(k_skill_pyromancy) + hero->get_skill(k_skill_conjuration)
		        + (hero->get_skill(k_skill_sorcery) + 1) * 2 + 2 + get_artifact_spell_power_modifier(*hero, spell))
		     / 10.0f;
	case k_town_nature:
		return (hero->get_skill(k_skill_meditation) + hero->get_skill(k_skill_herbalism) + 2
		        + get_artifact_spell_power_modifier(*hero, spell))
		     / 10.0f;
	default:
		assert(false);
		return 0;
	}
}

float ai_get_value_of_additional_level(t_skill_type skill)
{
	if (skill == k_skill_sorcery)
		return 0.2f;
	return 0.1f;
}

VA(0x005191f0, 0x3e)
float ai_get_spell_damage(t_spell spell, t_hero const* hero)
{
	float bonus = ai_get_spell_power_bonus(spell, hero);

	return get_basic_spell_power(spell, hero->get_level(), (bonus + 1.0f) * 100.0f);
}

// Evidence: the debug build has no local in any of the functions on the way, and the game
// multiplies by 0.01 in front of the table of tactics: without the parentheses the constant comes
// last in ai_bonus_for_generalship_skills.
float ai_bonus_for_speed(int speed)
{
	return (speed * 0.01f);
}

// Evidence: the debug build calls it with a constant for both haste spells, next to
// ai_bonus_for_speed. The game has only the sum, 0.04; the equal shares follow the fountain and the
// emerald of speed, which the computer counts as 2.
float ai_bonus_for_move_speed(int speed)
{
	return speed * 0.01f;
}

VA(0x00519230, 0x4b)
float ai_bonus_for_luck(int luck)
{
	if (luck == 0)
		return 0;
	if (luck > k_max_luck)
		luck = k_max_luck;
	else if (luck < -k_max_luck)
		luck = -k_max_luck;
	return k_value_of_luck * (luck / 10.0f);
}

VA(0x00519280, 0x4b)
float ai_bonus_for_morale(int morale)
{
	if (morale == 0)
		return 0;
	if (morale > k_max_morale)
		morale = k_max_morale;
	else if (morale < -k_max_morale)
		morale = -k_max_morale;
	return k_value_of_morale * (morale / 10.0f);
}

float ai_bonus_for_luck_change(int old_luck, int new_luck)
{
	if (old_luck == new_luck)
		return 0;
	return ai_bonus_for_luck(new_luck) - ai_bonus_for_luck(old_luck);
}

float ai_bonus_for_morale_change(int old_morale, int new_morale)
{
	if (old_morale == new_morale)
		return 0;
	return ai_bonus_for_morale(new_morale) - ai_bonus_for_morale(old_morale);
}

VA(0x005192d0, 0x119)
float ai_value_of_luck_change(t_creature_array const& army, t_qualified_adv_object_type const& source, int change)
{
	float result = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = army[i];

		if (stack.get_number() == 0 || stack.has_temporary_bonus(source))
			continue;

		int luck = stack.get_luck();

		result += stack.ai_value() * ai_bonus_for_luck_change(luck, luck + change);
	}
	return result;
}

VA(0x005193f0, 0x108)
float ai_value_of_morale_change(t_creature_array const& army, t_qualified_adv_object_type const& source, int change)
{
	float result = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = army[i];

		if (stack.get_number() == 0 || stack.has_temporary_bonus(source))
			continue;

		int morale = stack.get_morale();

		result += stack.ai_value() * ai_bonus_for_morale_change(morale, morale + change);
	}
	return result;
}

VA(0x00519500, 0x1f)
float ai_value_of_xp(t_creature_array const* army, int experience)
{
	if (army->get_living_hero_count() == 0)
		return 0;
	return experience * k_value_of_experience;
}

VA(0x00519520, 0x1f)
float ai_value_of_xp_for_army(t_creature_array const* army, int experience)
{
	return ai_value_of_xp(army, experience);
}

// Dead in retail (never called), as the two for an army below.
//
// Evidence: length and distances in the debug build, which differ in nothing from those of
// the twins for the speed.
float ai_value_of_additional_move_speed(t_creature_stack const* stack, int speed)
{
	float bonus = ai_bonus_for_move_speed(speed);

	return bonus * stack->ai_value();
}

VA(0x00519540, 0x16)
float ai_value_of_additional_speed(t_creature_stack const* stack, int speed)
{
	float bonus = ai_bonus_for_speed(speed);

	return bonus * stack->ai_value();
}

// Dead in retail (never called).
float ai_value_of_additional_speed(t_creature_array const* army, int speed)
{
	return ai_bonus_for_speed(speed) * army->ai_value();
}

// Dead in retail (never called).
float ai_value_of_additional_move_speed(t_creature_array const* army, int speed)
{
	return ai_bonus_for_move_speed(speed) * army->ai_value();
}

VA(0x00519560, 0x66)
float ai_value_of_additional_spell_points(t_hero const* hero, int spell_points)
{
	int maximum = hero->get_maximum_spell_points();

	if (maximum == 0 || hero->is_dead())
		return 0;

	float value = hero->ai_value();

	if (value == 0)
		return 0;
	return (float(maximum + spell_points) / maximum - 1.0f) * value;
}

// Dead in retail (never read): what the function below computes, with the
// numbers of any creature. ai_value_of_magic_skill_increase calls it and drops the
// answer.
//
// Evidence: size and both calls are those of the debug build, sqrt() with a quotient of two
// of the parameters and then a product with the third. Chosen for the match, not proven:
// which of the three is which, and the operators, as the other three would fit as well. They
// follow the function below.
float ai_value_of_additional_hit_points(float additional_defense, float defense, float value)
{
	return sqrt(additional_defense / defense) * value;
}

VA(0x005195d0, 0x4c)
float ai_value_of_additional_hit_points(t_creature_stack const* stack, int hit_points)
{
	float defense = stack->ai_get_total_defense();
	float additional_defense = hit_points * stack->ai_get_average_defense();

	return sqrt(additional_defense / defense) * sqrt(stack->ai_get_total_offense() * defense);
}

float ai_value_of_additional_damage(t_hero const* hero, int damage, t_offense_type type)
{
	float offense = hero->ai_get_total_offense(type);
	float additional_offense = damage * 2;

	if (type != k_offense_spell)
		additional_offense *= hero->get_offense(type == k_offense_ranged);
	return sqrt(additional_offense / offense) * sqrt(hero->ai_get_total_defense() * offense);
}

VA(0x00519620, 0x62)
float ai_value_of_additional_damage(t_creature_stack const* stack, bool ranged, int low, int high)
{
	float offense = stack->ai_get_total_offense(ranged);
	float additional_offense = (low + high) * stack->get_offense(ranged);

	return sqrt(additional_offense / offense) * sqrt(stack->ai_get_total_defense() * offense);
}

// Dead in retail (never called).
//
// Evidence: length and distances in the debug build, one byte less than the function above.
float ai_value_of_additional_damage(t_creature_stack const* stack, bool ranged, int damage)
{
	float offense = stack->ai_get_total_offense(ranged);
	float additional_offense = damage * 2 * stack->get_offense(ranged);

	return sqrt(additional_offense / offense) * sqrt(stack->ai_get_total_defense() * offense);
}

VA(0x00519690, 0x65)
float ai_value_of_additional_damage(t_creature_stack const* stack, int damage)
{
	float offense = maximum(stack->ai_get_total_offense(true), stack->ai_get_total_offense(false));

	return sqrt(damage * 2 / offense) * sqrt(stack->ai_get_total_defense() * offense);
}

VA(0x00519700, 0xb3)
float ai_value_of_additional_damage(t_creature_stack const* stack, int low, int high)
{
	int melee = stack->ai_get_total_offense(false);
	int ranged = stack->ai_get_total_offense(true);

	if (ranged > melee)
		return sqrt((low + high) * stack->get_offense(true) / ranged)
		       * sqrt(static_cast<double>(ranged * stack->ai_get_total_defense()));
	return sqrt((low + high) * stack->get_offense(false) / melee)
	       * sqrt(static_cast<double>(melee * stack->ai_get_total_defense()));
}

// Retail bug: a grandmaster of Tactics reads past the table, in this function and the next, and
// gets the 0.3 of k_value_of_ranged_attack in place of 1.0.
//
// What stands round k_tactics_values, for this and the other readers that leave the table:
//
//      index    -1  |  0    1    2    3    4  |  5   |  6 to 10
//             ------+-------------------------+------+-----------------
//              0.25 | 0.2  0.4  0.6  0.8  1.0 | 0.3  | k_generic_spells
//
// The spells are whole numbers and read as a float almost 0.
inline float ai_bonus_for_leadership_skill(t_skill_mastery leadership, t_skill_mastery tactics)
{
	return ai_bonus_for_morale(leadership + 1) * k_tactics_values[tactics + 1];
}

inline float ai_bonus_for_tactics_skill(t_skill_mastery tactics)
{
	return ai_bonus_for_speed(tactics + 1) * k_tactics_values[tactics + 1];
}

// Retail bug: a leader counts only with a mastery above the best defense, not above the best
// leadership so far, and the divisions by 20 leave nothing of offense and defense.
VA(0x005197c0, 0x18c)
float ai_bonus_for_generalship_skills(t_creature_array const* army, bool including_dead)
{
	assert(army != NULL);

	float result = 0;

	t_skill_mastery best_offense = k_mastery_none;
	t_skill_mastery offense_tactics = k_mastery_none; // Dead in retail (never read)
	t_skill_mastery best_defense = k_mastery_none;
	t_skill_mastery defense_tactics = k_mastery_none; // Dead in retail (never read)
	t_skill_mastery best_leadership = k_mastery_none;
	t_skill_mastery leader_tactics = k_mastery_none;
	t_skill_mastery best_tactics = k_mastery_none;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = (*army)[i].get_const_hero();

		if (hero == NULL || (hero->is_dead() && !including_dead))
			continue;

		t_skill_mastery offense = hero->get_skill(k_skill_offense);
		t_skill_mastery tactics = hero->get_skill(k_skill_tactics);

		if (offense > best_offense)
		{
			best_offense = offense;
			offense_tactics = tactics;
		}

		t_skill_mastery defense = hero->get_skill(k_skill_defense);

		if (defense > best_defense)
		{
			best_defense = defense;
			defense_tactics = tactics;
		}

		t_skill_mastery leadership = hero->get_skill(k_skill_leadership);

		if (leadership > best_defense)
		{
			best_leadership = leadership;
			leader_tactics = tactics;
		}
		if (tactics > best_tactics)
			best_tactics = tactics;
	}

	float offense_bonus = (best_offense + 1) / 20 * k_tactics_values[best_offense];
	float defense_bonus = (best_defense + 1) / 20 * k_tactics_values[best_defense];

	result = offense_bonus + defense_bonus + ai_bonus_for_leadership_skill(best_leadership, leader_tactics)
	       + ai_bonus_for_tactics_skill(best_tactics);
	return result;
}

// Retail bug: this is always 0. The skills that a skill needs are compared with the skill itself,
// and none needs itself. Every secondary skill needs another one, so the division is safe.
float ai_value_of_related_skills(t_skill skill, t_hero const* hero, t_creature_array const* army)
{
	if (is_primary_skill(skill.type))
		return 0;

	float                       result = 0;
	std::vector<t_skill> const& requirements = get_requirements(skill);
	int                         count = requirements.size();

	for (int i = 0; i < count; i++)
	{
		t_skill const& requirement = requirements[i];

		if (skill.mastery == requirement.mastery && skill.type == requirement.type)
			result += ai_value_of_skill_increase(hero, skill, army, false);
	}
	return result / count;
}

// Retail bug: in front of the first number of k_tactics_values stands not 0, but the 0.25 of
// k_value_of_luck. So the first level of Tactics changes the bonus by -0.05 and not by 0.2.
float ai_value_of_tactics_increase(t_hero const* hero, t_skill_mastery mastery, t_creature_array const* army)
{
	float change = k_tactics_values[mastery] - k_tactics_values[mastery - 1];
	float speed_value = army->ai_value() * 0.01f * change;
	// Retail bug: only the defense is divided.
	float bonus = (hero->get_skill(k_skill_offense) + (hero->get_skill(k_skill_defense) + 2) / 20
	               + ai_bonus_for_morale(hero->get_skill(k_skill_leadership) + 1))
	            * change;

	return army->ai_value_creatures(true) * bonus + speed_value;
}

float ai_value_of_combat_increase(t_hero const* hero, t_skill_mastery mastery)
{
	return hero->ai_value() * k_combat_values[mastery];
}

float ai_value_of_archery_increase(t_hero const* hero, t_skill_mastery mastery)
{
	DATA_AT(0x00a542b4)
	static float values[k_skill_mastery_count] = { 0.25f, 0.165f, 0.25f, 0.165f, k_value_of_ranged_attack };

	return hero->ai_value() * values[mastery];
}

float ai_value_of_scouting_increase(t_hero const* hero, t_skill_mastery mastery, t_creature_array const* army)
{
	return army->ai_value() * k_scouting_values[mastery];
}

float ai_value_of_toughness_increase(t_hero const* hero, t_skill_mastery mastery)
{
	return hero->ai_value() * k_toughness_values[mastery];
}

float ai_value_of_resistance_increase(t_hero const* hero, t_skill_mastery mastery)
{
	return hero->ai_value() * k_resistance_values[mastery];
}

// Retail bug: the growth is looked up and not used, so of each dwelling only one creature counts.
VA(0x00519950, 0x194)
float ai_value_of_nobility_increase(t_hero const* hero, t_skill_mastery mastery, t_creature_array const* army)
{
	t_abstract_town* town = hero->get_nobility_town();

	if (town == NULL)
		return 0;

	float           experience = 0;
	t_town_building building = k_building_dwelling_1;

	while (building <= k_building_dwelling_8)
	{
		if (town->has(building))
		{
			t_creature_type creature = get_traits(town->get_type(), building).creature;
			int             growth = get_traits(creature).growth; // Dead in retail (never read)

			experience += get_traits(creature).experience;
		}
		enum_incr(building, 1);
	}

	float bonus = hero->get_skill_power(t_skill(k_skill_nobility, mastery)) - town->get_nobility_bonus();

	if (bonus <= 0)
		return 0;
	return experience * (bonus * 0.01f);
}

// Retail bug: the morale is that of the mastery which the hero has already, so the first level of
// Leadership is worth nothing. The table belongs to Tactics.
float ai_value_of_leadership_increase(t_hero const* hero, t_skill_mastery mastery, t_creature_array const* army)
{
	return ai_bonus_for_morale(hero->get_skill(k_skill_leadership) + 1) * k_tactics_values[mastery]
	       * army->ai_value_creatures(true);
}

float ai_value_of_pathfinding_increase(t_hero const* hero, t_skill_mastery mastery, t_creature_array const* army)
{
	t_adventure_ai const& ai = army->get_map()->get_ai();

	return ai.get_rough_coverage() * k_pathfinding_values[mastery] * army->ai_value();
}

float ai_value_of_seamanship_increase(t_hero const* hero, t_skill_mastery mastery, t_creature_array const* army)
{
	return (1.0f - army->get_map()->get_ai().get_land_coverage()) * k_seamanship_values[mastery] * army->ai_value();
}

float ai_value_of_stealth_increase(t_hero const* hero, t_skill_mastery mastery, t_creature_array const* army)
{
	return k_stealth_values[mastery] + k_stealth_values[mastery] * army->get_map()->get_day() / k_days_in_week;
}

float ai_value_of_estates_increase(t_hero const* hero, t_skill_mastery mastery, t_creature_array const* army)
{
	return k_estates_values[mastery] * army->get_owner()->get_material_value(k_gold);
}

// Retail bug: the wood and the ore are multiplied from the second mastery on, and crystal counts
// twice, the gems not at all.
VA(0x00519b10, 0xdc)
float ai_value_of_mining(t_hero const* hero, t_skill_mastery mastery, t_creature_array const* army)
{
	t_material_values const& values = army->get_owner()->get_material_values();
	float                    result = 0;

	switch (mastery)
	{
	case k_mastery_basic:
		result = (values[k_wood] + values[k_ore]) * 1.4f;
		break;
	case k_mastery_advanced:
		result = values[k_wood] * values[k_ore] * 1.4f
		       + (values[k_crystal] + values[k_crystal] + values[k_mercury] + values[k_sulfur]) * 0.7f;
		break;
	case k_mastery_expert:
		result = values[k_wood] * values[k_ore] * 2.3333333f
		       + (values[k_crystal] + values[k_crystal] + values[k_mercury] + values[k_sulfur]);
		break;
	case k_mastery_master:
		result = values[k_wood] * values[k_ore] * 3.5f
		       + (values[k_crystal] + values[k_crystal] + values[k_mercury] + values[k_sulfur]) * 1.75f;
		break;
	case k_mastery_grandmaster:
		result = values[k_wood] * values[k_ore] * 7.0f
		       + (values[k_crystal] + values[k_crystal] + values[k_mercury] + values[k_sulfur]) * 3.5f;
		break;
	}
	return result;
}

float ai_value_of_mining_increase(t_hero const* hero, t_skill_mastery mastery, t_creature_array const* army)
{
	return ai_value_of_mining(hero, mastery, army) - ai_value_of_mining(hero, enum_subtract(mastery, 1), army);
}

VA(0x00519bf0, 0x184)
float ai_value_of_magic_skill_increase(t_town_type alignment, t_hero const* hero, t_skill skill, t_creature_array const* army)
{
	if (!hero->can_learn(skill))
		return 0;

	t_adventure_ai const& ai = army->get_map()->get_ai(); // Dead in retail (never read)
	int                   mastery = hero->get_skill(t_skill_type(k_skill_life + alignment)) + 1;
	float                 bonus = ai_get_spell_power_bonus(k_generic_spells[alignment], hero);
	float                 power = mastery * 10 + 30 + (mastery + 3) * hero->get_level();
	float                 defense = hero->ai_get_total_defense(); // Dead in retail (never read)

	if (is_primary_skill(skill.type))
	{
		// Dead in retail (never read): what a level more is worth by its hit points.
		//
		// Evidence: the debug build calls an ordinary function here that no release shows. Of the
		// functions of this file only this one has no effect; nobody else calls it, and nobody else
		// reads defense. By the length the other two arguments are a constant kept in memory and an
		// integer; these two are chosen, not proven.
		float value_of_hit_points = ai_value_of_additional_hit_points(k_ai_creature_value_modifier, defense, mastery);
		float additional_bonus = ai_get_value_of_additional_level(skill.type) + bonus;
		float additional_power = hero->get_level() + 10 + power;
		float value = ai_value_of_generic_damage_spell_amount(hero, additional_power * additional_bonus);

		return maximum(army->ai_value() * k_minimum_magic_value, value);
	}

	float value = ai_value_of_generic_damage_spell_amount(hero, power * bonus);

	return value > 0 ? value : 0;
}

VA(0x00519d80, 0x644)
float ai_value_of_skill_increase(t_hero const* hero, t_skill skill, t_creature_array const* army, bool including_related)
{
	assert(hero != NULL);
	if (!hero->can_learn(skill) || skill.mastery <= hero->get_skill(skill.type))
		return 0;

	float result = 0;

	switch (skill.type)
	{
	case k_skill_tactics:
		result = ai_value_of_tactics_increase(hero, skill.mastery, army);
		break;
	case k_skill_offense:
	case k_skill_defense:
	{
		// Retail bug: the table is read with the skill instead of the mastery. The numbers of both
		// skills lie behind the table, where the spells of k_generic_spells read as almost 0. So
		// the first level is worth nothing, and each further one counts as a loss.
		float bonus = k_tactics_values[skill.type];

		if (skill.mastery > k_mastery_basic)
			bonus -= k_tactics_values[enum_subtract(skill.mastery, 1)];
		result = bonus * 0.05f * army->ai_value_creatures(false);
		break;
	}
	case k_skill_leadership:
		result = ai_value_of_leadership_increase(hero, skill.mastery, army);
		break;
	case k_skill_combat:
		result = ai_value_of_combat_increase(hero, skill.mastery);
		break;
	case k_skill_toughness:
		result = ai_value_of_toughness_increase(hero, skill.mastery);
		break;
	case k_skill_archery:
		result = ai_value_of_archery_increase(hero, skill.mastery);
		break;
	case k_skill_resistance:
		result = ai_value_of_resistance_increase(hero, skill.mastery);
		break;
	case k_skill_scouting:
		result = ai_value_of_scouting_increase(hero, skill.mastery, army);
		break;
	case k_skill_pathfinding:
		result = ai_value_of_pathfinding_increase(hero, skill.mastery, army);
		break;
	case k_skill_seamanship:
		result = ai_value_of_seamanship_increase(hero, skill.mastery, army);
		break;
	case k_skill_stealth:
		result = ai_value_of_stealth_increase(hero, skill.mastery, army);
		break;
	case k_skill_nobility:
		result = ai_value_of_nobility_increase(hero, skill.mastery, army);
		break;
	case k_skill_estates:
		result = ai_value_of_estates_increase(hero, skill.mastery, army);
		break;
	case k_skill_mining:
		result = ai_value_of_mining_increase(hero, skill.mastery, army);
		break;
	case k_skill_diplomacy:
		result = 0;
		break;
	case k_skill_life:
	case k_skill_healing:
	case k_skill_spirit:
		result = ai_value_of_magic_skill_increase(k_town_life, hero, skill, army);
		break;
	case k_skill_resurrection:
		result = army->ai_value() * k_resurrection_values[skill.mastery];
		break;
	case k_skill_order:
	case k_skill_enchantment:
	case k_skill_mind:
		result = ai_value_of_magic_skill_increase(k_town_order, hero, skill, army);
		break;
	case k_skill_charm:
	{
		result = k_charm_values[skill.mastery] * army->ai_value();

		float maximum = k_charm_maximums[skill.mastery] * (hero->get_level() * 0.1 + 1.0);

		if (result > maximum)
			result = maximum;
		break;
	}
	case k_skill_death:
	case k_skill_black:
	case k_skill_demonology:
		result = ai_value_of_magic_skill_increase(k_town_death, hero, skill, army);
		break;
	case k_skill_necromancy:
	{
		result = k_necromancy_values[skill.mastery] * army->ai_value();

		float maximum = k_necromancy_maximums[skill.mastery] * (hero->get_level() * 0.1 + 1.0);

		if (result > maximum)
			result = maximum;
		break;
	}
	case k_skill_chaos:
	case k_skill_conjuration:
	case k_skill_pyromancy:
	case k_skill_sorcery:
		result = ai_value_of_magic_skill_increase(k_town_chaos, hero, skill, army);
		break;
	case k_skill_nature:
	case k_skill_herbalism:
	case k_skill_meditation:
		result = ai_value_of_magic_skill_increase(k_town_nature, hero, skill, army);
		break;
	case k_skill_summoning:
		// Retail bug: the first mastery is 0, so the first level of Summoning is worth nothing.
		result = skill.mastery * 20;
		result += hero->get_level() * result * 0.1;
		break;
	}
	if (including_related)
		result += ai_value_of_related_skills(skill, hero, army);
	return result;
}

VA(0x0051a3d0, 0x48)
float ai_value_of_skill_increase_minus_cost(t_hero const* hero, t_skill skill, int cost, t_creature_array const* army,
                                            bool including_related)
{
	float value = ai_value_of_skill_increase(hero, skill, army, including_related);

	value -= cost * army->get_owner()->get_material_value(k_gold);
	return value;
}

// Dead in retail (never called): the mean of what the skills that a hero does not know are worth.
//
// Evidence: equal to the debug build in size and in all 10 calls.
float ai_average_skill_value(float cost, t_skill_type first, t_skill_type last, t_creature_array const* army,
                             t_single_use_object const* object)
{
	float result = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = (*army)[i].get_const_hero();

		if (hero == NULL || (object != NULL && hero->has_visited(*object)))
			continue;

		float sum = 0;
		int   count = 0;

		for (t_skill_type type = first; type <= last; enum_incr(type, 1))
		{
			if (hero->get_skill(type) == k_mastery_none && hero->can_learn(t_skill(type, k_mastery_basic)))
			{
				float value = ai_value_of_skill_increase(hero, t_skill(type, k_mastery_basic), army, true) - cost;

				if (value > 0)
				{
					sum += value;
					count++;
				}
			}
		}
		result += sum / count;
	}
	return result;
}

// Retail bug: here and below the value is asked for the basic mastery, which the hero has already.
// It is 0, less than the price, so no skill is ever counted, and 0 is divided by 0 for every hero.
// The result is no number and never above 0: the computer does not go to a War Institute or a
// library, and its heroes learn nothing there.
VA(0x0051a420, 0x10d)
float ai_average_of_upgradable_skill_value(float cost, t_skill_type first, t_skill_type last, t_creature_array const* army,
                                           t_single_use_object const* object)
{
	float result = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = (*army)[i].get_const_hero();

		if (hero == NULL || (object != NULL && hero->has_visited(*object)))
			continue;

		float sum = 0;
		int   count = 0;

		for (t_skill_type type = first; type <= last; enum_incr(type, 1))
		{
			t_skill_mastery mastery = hero->get_skill(type);

			if (mastery > k_mastery_none && mastery < k_mastery_grandmaster)
			{
				if (hero->can_learn(t_skill(type, enum_add(mastery, 1))))
				{
					float value = ai_value_of_skill_increase(hero, t_skill(type, k_mastery_basic), army, true) - cost;

					if (value > 0)
					{
						sum += value;
						count++;
					}
				}
			}
		}
		result += sum / count;
	}
	return result;
}

VA(0x0051a530, 0xb4)
float ai_average_of_upgradable_skill_value(t_hero const* hero, float cost, t_skill_type first, t_skill_type last,
                                           t_creature_array const* army, t_single_use_object const* object)
{
	assert(hero != NULL);

	float sum = 0;
	int   count = 0;

	for (t_skill_type type = first; type <= last; enum_incr(type, 1))
	{
		t_skill_mastery mastery = hero->get_skill(type);

		if (mastery > k_mastery_none && mastery < k_mastery_grandmaster)
		{
			if (hero->can_learn(t_skill(type, enum_add(mastery, 1))))
			{
				float value = ai_value_of_skill_increase(hero, t_skill(type, k_mastery_basic), army, true) - cost;

				if (value > 0)
				{
					sum += value;
					count++;
				}
			}
		}
	}
	return sum / count;
}

VA(0x0051a5f0, 0xcb)
float ai_summed_skill_value(float cost, t_skill_type first, t_skill_type last, t_creature_array const* army)
{
	float result = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = (*army)[i].get_const_hero();

		if (hero != NULL)
		{
			for (t_skill_type type = first; type <= last; enum_incr(type))
			{
				if (hero->get_skill(type) == k_mastery_none && hero->can_learn(t_skill(type, k_mastery_basic)))
				{
					float value = ai_value_of_skill_increase(hero, t_skill(type, k_mastery_basic), army, true) - cost;

					if (value > 0)
						result += value;
				}
			}
		}
	}
	return result;
}

// Retail bug: a hero who wants none of the skills, or none at its price, divides 0 by 0. Then the
// value for the whole army is no number, which is not above 0, so the computer passes the place by
// although another hero of the army could learn there.
VA(0x0051a6c0, 0x159)
float ai_summed_primary_skill_value(float cost, bool might, t_creature_array const* army, t_single_use_object const* object)
{
	t_skill_type first;
	t_skill_type last;

	if (might)
	{
		first = k_skill_tactics;
		last = k_skill_nobility;
	}
	else
	{
		first = k_skill_life;
		last = k_skill_nature;
	}

	float result = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = (*army)[i].get_const_hero();

		if (hero == NULL || hero->get_primary_skill_count() >= k_primary_skill_limit
		    || (object != NULL && hero->has_visited(*object)))
			continue;

		int   count = 0;
		float sum = 0;

		for (t_skill_type type = first; type <= last; enum_incr(type, 1))
		{
			if (hero->get_skill(type) > k_mastery_none || !ai_wants_primary_skill(hero, type, army))
				continue;

			float value = ai_value_of_skill_increase_minus_cost(hero, t_skill(type, k_mastery_basic), cost, army, true);

			if (value > 0)
			{
				sum += value;
				count++;
			}
		}
		result += sum / count;
	}
	return result;
}

// The later in the game, the more of the enemies are strong monsters: from a tenth to six tenths.
float ai_get_slayer_value_multiplier(int day)
{
	float result = 0.1f;
	int   week = day / k_days_in_week;

	if (week > 2)
	{
		result = (week - 1) * 0.1;
		if (result > 0.6f)
			result = 0.6f;
	}
	return result;
}

float ai_value_of_evil_hour(t_hero const* hero, t_creature_array const* army, float value)
{
	float loss = 0;
	float modifier = ai_bonus_for_generalship_skills(army, false);

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = (*army)[i];

		if (stack.get_alignment() == k_town_life)
		{
			float stack_value = stack.ai_value();

			if (stack.get_const_creature() != NULL)
				stack_value *= modifier + 1.0f;
			loss += stack_value * 0.2f;
		}
	}
	return (value * 0.4) - loss;
}

float ai_value_of_prayer_spell(t_hero const* hero, t_creature_array const* army)
{
	float result = 0;
	float modifier = ai_bonus_for_generalship_skills(army, false);

	float factor = 0.25f;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = (*army)[i];
		t_town_type             alignment = stack.get_alignment(); // Dead in retail (never read)
		float                   value = stack.ai_value();

		if (stack.get_const_creature() != NULL)
			value *= modifier + 1.0f;
		if (stack.get_alignment() == k_town_life)
			result += value * factor;
	}
	return result;
}

VA(0x0051a820, 0x198)
float ai_value_of_drain_life_spell(t_hero const* hero, t_creature_array const* army, float army_value)
{
	float loss = 0;
	float modifier = ai_bonus_for_generalship_skills(army, false);
	float damage = ai_get_spell_damage(k_spell_life_drain, hero);

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = (*army)[i];
		t_town_type             alignment = stack.get_alignment();
		float                   value = stack.ai_value();

		if (stack.get_const_creature() != NULL)
			value *= modifier + 1.0f;
		if (alignment == k_town_life || alignment == k_town_nature)
		{
			float offense = hero->ai_get_total_offense(k_offense_melee);

			// Retail bug: the losses of the stacks are not added up.
			if (offense < damage)
				loss = value;
			else
				loss = damage / offense * value;
		}
	}

	float result = ai_value_of_additional_hit_points(hero, damage * 2);
	float enemy_value = army_value * 0.2f;
	int   hit_points = ai_extract_hit_points(enemy_value);

	// Retail bug: a spell that does more damage than the enemy has hit points gets nothing for the
	// enemy.
	if (damage > hit_points)
		return result - loss;
	return damage / hit_points * enemy_value + result - loss;
}

float ai_value_of_celestial_armor_spell(t_hero const* hero, t_creature_array const* army, float value)
{
	float amount = ai_get_spell_damage(k_spell_celestial_armor, hero);

	return ai_value_of_additional_hit_points(hero, amount);
}

float ai_value_of_vampiric_touch(t_hero const* hero, t_creature_array const* army)
{
	float                   best;
	float                   total;
	t_creature_stack const* stack = army->ai_get_most_powerful(best, total);
	float                   damage = stack->ai_get_total_offense(false) * 0.5f;

	return ai_value_of_additional_damage(stack, damage);
}

VA(0x0051a9c0, 0xbb)
float ai_value_of_generic_spell(t_hero const* hero, t_creature_array const* army, t_town_type alignment, int level)
{
	t_skill_mastery mastery = hero->get_skill(t_skill_type(k_skill_life + alignment));

	if (mastery < level - 1)
		return 0;

	float bonus = ai_get_spell_power_bonus(k_generic_spells[alignment], hero);
	float power = mastery * 10 + (mastery + 3) * hero->get_level() + 30;
	float value = ai_value_of_generic_damage_spell_amount(hero, power * bonus);

	return maximum(army->ai_value() * k_minimum_magic_value, value);
}

VA(0x0051aa80, 0x2e)
float ai_value_of_generic_damage_spell_amount(t_hero const* hero, int amount)
{
	float value = sqrt(float(amount * 2 * hero->ai_get_total_defense()));

	return value - hero->ai_value();
}

float ai_value_of_generic_damage_spell(t_hero const* hero, t_spell spell, float factor)
{
	int amount = ai_get_spell_damage(spell, hero) * factor;

	return ai_value_of_generic_damage_spell_amount(hero, amount);
}

float ai_value_of_augmented_attack_spell(t_hero const* hero, t_creature_array const* army)
{
	int   i;
	float best = 0;
	int   damage = ai_get_spell_damage(k_spell_firebreathing, hero);

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = (*army)[i];
		float                   value = ai_value_of_additional_damage(&stack, damage);

		if (value > best)
			best = value;
	}
	return best;
}

VA(0x0051aab0, 0xbe)
float ai_value_of_generic_healing_spell(t_hero const* hero, t_spell spell, t_creature_array const* army)
{
	int                     most_hit_points = 0;
	t_creature_stack const* best = NULL;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = (*army)[i];
		int                     hit_points = stack.get_hit_points();

		if (hit_points > most_hit_points)
		{
			best = &stack;
			most_hit_points = hit_points;
		}
	}

	int amount = ai_get_spell_damage(spell, hero);
	int hit_points = best->get_hit_points(); // Dead in retail (never read)

	if (amount > most_hit_points)
		amount = most_hit_points;

	float value = sqrt(float((best->ai_get_total_offense(false) + amount) * best->ai_get_total_defense(false)));

	return value - best->ai_value();
}

// Retail bug: a stack counts as healed by the whole amount, also where it has fewer hit points. The
// smaller of the two is worked out and goes nowhere.
VA(0x0051ab70, 0xb4)
float ai_value_of_generic_mass_healing_spell(t_hero const* hero, t_spell spell, t_creature_array const* army)
{
	float result = 0;
	int   amount = ai_get_spell_damage(spell, hero);

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = (*army)[i];
		int                     hit_points = stack.get_hit_points();
		int                     healing; // Dead in retail (never used)

		if (amount < hit_points)
			healing = amount;
		else
			healing = hit_points;

		float value = sqrt(float((stack.ai_get_total_offense(false) + amount) * stack.ai_get_total_defense(false)));

		result += value - stack.ai_value();
	}
	return result;
}

// Retail bug: where a spell has a creature of its own, its power is the number of creatures that
// come, not what they are worth. So the computer sees next to nothing in these spells.
float ai_value_of_summoning_spell(t_hero const* hero, t_spell spell)
{
	return ai_get_spell_damage(spell, hero);
}

float ai_value_of_multiplicative_spell(float value, t_spell spell)
{
	return get_spell_level(spell) * value * 0.1;
}

VA(0x0051ac30, 0xf7)
float ai_value_of_healing_spell(t_hero const* hero, t_spell spell, t_creature_array const* army)
{
	switch (spell)
	{
	case k_spell_regeneration:
		return ai_value_of_generic_healing_spell(hero, spell, army) * 3.0f;
	case k_spell_divine_intervention:
	case k_spell_mass_healing:
		return ai_value_of_generic_mass_healing_spell(hero, spell, army);
	}
	return ai_value_of_generic_healing_spell(hero, spell, army);
}

VA(0x0051ad30, 0x125)
float ai_value_of_generic_spell(t_hero const* hero, t_spell spell, t_creature_array const* army)
{
	float value = army->ai_value();

	switch (spell)
	{
	case k_spell_fire_aura_effect:
	case k_spell_fire_shield:
	case k_spell_panic:
		return ai_value_of_multiplicative_spell(value * 0.5f, spell);
	case k_spell_rock_growth:
	case k_spell_sanctuary:
		return value * 0.005;
	case k_spell_summon_boat:
		// Retail bug: the boat is worth the more, the less water the map has.
		return army->get_map()->get_ai().get_land_coverage() * value;
	}
	return ai_value_of_multiplicative_spell(value, spell);
}

VA(0x0051ae60, 0x2ca)
float ai_value_of_curse_spell(t_hero const* hero, t_spell spell, t_creature_array const* army)
{
	float value = army->ai_value();
	float half_value = value * 0.5f;

	switch (spell)
	{
	case k_spell_berserk:
	case k_spell_blind:
	case k_spell_cancellation:
	case k_spell_cloud_of_confusion:
	case k_spell_confusion:
	case k_spell_cowardice:
	case k_spell_forgetfulness:
	case k_spell_order_slow:
	case k_spell_slow:
	case k_spell_song_of_peace:
	case k_spell_steal_enchantment:
	case k_spell_summon_stinkbug:
	case k_spell_terror:
		return ai_value_of_multiplicative_spell(half_value, spell);
	case k_spell_acid:
		return half_value * 0.1f;
	case k_spell_curse:
		return half_value * 0.09f;
	case k_spell_despair:
	{
		int morale = 2;

		return half_value * (k_value_of_morale * (morale / 10.0f)) * 1.15f;
	}
	case k_spell_evil_hour:
		return ai_value_of_evil_hour(hero, army, value);
	case k_spell_choking_gas:
		return half_value * 0.15f;
	case k_spell_hypnotize:
		return ai_extract_damage(half_value);
	case k_spell_mass_curse:
		return value * 0.09f;
	case k_spell_mass_misfortune:
		return k_value_of_luck * value;
	case k_spell_mass_sorrow:
		return k_value_of_morale * value;
	case k_spell_mass_weakness:
		return value * 0.11f;
	case k_spell_misfortune:
		return k_value_of_luck * half_value;
	case k_spell_ray_of_suffering:
		return half_value * 0.2f;
	case k_spell_sorrow:
		return k_value_of_morale * half_value;
	case k_spell_weakness:
		return half_value * 0.11f;
	}
	return ai_value_of_multiplicative_spell(value, spell);
}

VA(0x0051b130, 0x3b3)
float ai_value_of_damage_spell(t_hero const* hero, t_spell spell, t_creature_array const* army)
{
	switch (spell)
	{
	case k_spell_firebreathing:
	case k_spell_poison_attack:
		return ai_value_of_augmented_attack_spell(hero, army);
	case k_spell_fire_ring:
	case k_spell_kreegan_fire:
		return ai_value_of_generic_damage_spell(hero, spell, 1.05f);
	case k_spell_holy_retribution:
	case k_spell_poison:
		return ai_value_of_generic_damage_spell(hero, spell, 3.0f);
	case k_spell_burning_hands:
		return ai_value_of_generic_damage_spell(hero, spell, 1.1f);
	case k_spell_chain_lightning:
		return ai_value_of_generic_damage_spell(hero, spell, 1.94f);
	case k_spell_fireball:
		return ai_value_of_generic_damage_spell(hero, spell, 1.15f);
	case k_spell_inferno:
		return ai_value_of_generic_damage_spell(hero, spell, 1.25f);
	case k_spell_life_drain:
		return ai_value_of_drain_life_spell(hero, army, army->ai_value());
	}
	return ai_value_of_generic_damage_spell(hero, spell, 1.0f);
}

// What a spell that helps the caster's side is worth to the computer, as a share of the worth
// of the army: a spell for one target counts on the strongest stack, a mass spell on the whole
// army. Most have a fixed share, such as 9% for Bless, 25% for Fortune and 7% for Spiritual
// Fervor. The rest get a tenth for each level of the spell, on the strongest stack if they
// are listed here and on the whole army if not.
VA(0x0051b4f0, 0x530)
float ai_value_of_bless_spell(t_hero const* hero, t_spell spell, t_creature_array const* army)
{
	float                   best;
	float                   total;
	t_creature_stack const* stack = army->ai_get_most_powerful(best, total);

	if (stack == NULL)
		return 0;
	switch (spell)
	{
	case k_spell_anti_magic:
	case k_spell_cold_resistance:
	case k_spell_dispel:
	case k_spell_displacement:
	case k_spell_exorcism:
	case k_spell_fear:
	case k_spell_fire_resistance:
	case k_spell_first_strike:
	case k_spell_magic_resistance:
	case k_spell_martyr:
	case k_spell_pain_mirror:
	case k_spell_blur:
	case k_spell_precision:
	case k_spell_protection_from_chaos:
	case k_spell_protection_from_death:
	case k_spell_protection_from_life:
	case k_spell_protection_from_nature:
	case k_spell_protection_from_order:
	case k_spell_quickness:
	case k_spell_reflexes:
	case k_spell_smoke:
	case k_spell_snake_strike:
	case k_spell_speed:
	case k_spell_teleport:
	case k_spell_terrain_walk:
		return ai_value_of_multiplicative_spell(best, spell);
	case k_spell_haste:
	case k_spell_nature_haste:
		return (ai_bonus_for_speed(2) + ai_bonus_for_move_speed(2)) * best;
	case k_spell_fortune:
	case k_spell_luck:
		return k_value_of_luck * best;
	case k_spell_bless:
	case k_spell_divine_protection:
		return best * 0.09f;
	case k_spell_bloodlust:
	case k_spell_holy_armor:
	case k_spell_stoneskin:
	case k_spell_strength:
		return best * 0.11f;
	case k_spell_bloodfrenzy:
	case k_spell_divine_aura:
		return total * 0.11f;
	case k_spell_celestial_armor:
		return ai_value_of_celestial_armor_spell(hero, army, best);
	case k_spell_freeze:
		return best * 0.3f;
	case k_spell_health_boost:
		return ai_value_of_additional_hit_points(stack, stack->get_hit_points() * 0.25f);
	case k_spell_giant_strength:
		return best * 0.2f;
	case k_spell_mass_bless:
		return total * 0.09f;
	case k_spell_mass_fortune:
		return k_value_of_luck * total;
	case k_spell_mass_haste:
		return (ai_bonus_for_speed(2) + ai_bonus_for_move_speed(2)) * total;
	case k_spell_mass_slayer:
		return ai_get_slayer_value_multiplier(army->get_map()->get_day()) * total * 0.25f;
	case k_spell_mass_spiritual_fervor:
		return k_value_of_morale * total;
	case k_spell_morale:
		return k_value_of_morale * best * 0.5f;
	case k_spell_prayer:
		return ai_value_of_prayer_spell(hero, army);
	case k_spell_slayer:
		return ai_get_slayer_value_multiplier(army->get_map()->get_day()) * best * 0.25f;
	case k_spell_spiritual_fervor:
		return k_value_of_morale * best;
	case k_spell_vampiric_touch:
		return ai_value_of_vampiric_touch(hero, army);
	case k_spell_quicksand:
		return total * 0.005;
	}
	return ai_value_of_multiplicative_spell(total, spell);
}

VA(0x0051ba20, 0x2f9)
float ai_value_of_spell(t_hero const* hero, t_spell spell, t_creature_array const* army, bool ignore_requirements)
{
	if (!ignore_requirements && (!hero->can_learn(spell) || hero->get_maximum_spell_points() < get_spell_cost(spell)))
		return 0;
	switch (get_ai_spell_type(spell))
	{
	case k_ai_spell_blessing:
		return ai_value_of_bless_spell(hero, spell, army);
	case k_ai_spell_curse:
		return ai_value_of_curse_spell(hero, spell, army);
	case k_ai_spell_damage:
		return ai_value_of_damage_spell(hero, spell, army);
	case k_ai_spell_healing:
		return ai_value_of_healing_spell(hero, spell, army);
	case k_ai_spell_summoning:
		return ai_value_of_summoning_spell(hero, spell);
	}
	return ai_value_of_generic_spell(hero, spell, army);
}

// Dead in retail (never called): the spell of the hero that does the most damage, and how much that
// is. The computer player keeps the list of such spells for it.
//
// Evidence: size and all 9 calls are those of the debug build. Nothing else there uses the
// operator[] of a constant std::vector<t_spell>, or t_adventure_ai::get_damage_spells().
t_spell ai_get_best_spell(t_hero const* hero, t_creature_array const* army, int& value)
{
	float                       best_damage = 0;
	t_spell                     best_spell = k_spell_none;
	std::vector<t_spell> const& spells = army->get_map()->get_ai().get_damage_spells();
	int                         count = spells.size();

	for (int i = 0; i < count; i++)
	{
		t_spell spell = spells[i];

		if (!hero->in_spellbook(spell))
			continue;

		float damage = ai_get_spell_damage(spell, hero);

		if (damage > best_damage)
		{
			best_damage = damage;
			best_spell = spell;
		}
	}
	value = best_damage;
	return best_spell;
}

VA(0x0051bd20, 0x245)
t_artifact_value_query::t_artifact_value_query(t_creature_array const* army, t_creature_stack const* stack, t_artifact_type type)
	: army(army), stack(stack), replaced_value(0), is_rejected(false), value(0)
{
	artifact = get_default_artifact(type);
}

t_artifact_value_query::t_artifact_value_query() : army(NULL), stack(NULL), replaced_value(0), is_rejected(false), value(0)
{
}

float get_generic_hero_artifact_effect_value(t_artifact const& artifact)
{
	float result = 0.1f;

	if (get_level(artifact.get_icon()) == k_artifact_major)
		result *= 2;
	return result;
}

// Dead in retail (never called).
//
// Evidence: equal to the debug build in size and in all 3 calls, which are those of the function
// above. The two numbers are taken from there.
float get_generic_creature_artifact_effect_value(t_artifact const& artifact)
{
	float result = 0.1f;

	if (get_level(artifact.get_icon()) == k_artifact_major)
		result *= 2;
	return result;
}

// Adds up what the effects of an artifact are worth to a hero of an army.
class t_artifact_value_visitor : public t_artifact_effect_visitor
{
public:
	t_artifact_value_visitor(t_creature_stack const* stack, t_creature_array const* army);

	virtual bool visit_ability(t_artifact_prop::t_give_ability& effect);
	virtual bool visit_aligned_bonus(t_artifact_prop::t_aligned_bonus_base& effect);
	virtual bool visit_combat(t_artifact_prop::t_combat& effect);
	virtual bool visit_damage(t_artifact_prop::t_damage_bonus_base& effect);
	virtual bool visit_growth(t_artifact_prop::t_creature_growth& effect);
	virtual bool visit_income(t_artifact_prop::t_income& effect);
	virtual bool visit_movement(t_artifact_prop::t_movement& effect);
	virtual bool visit_skill(t_artifact_prop::t_skill_effect& effect);
	virtual bool visit_spell(t_artifact_prop::t_single_spell& effect);
	virtual bool visit_spell_attack(t_artifact_prop::t_spell_with_attack_base& effect);
	virtual bool visit_spell_charges(t_artifact_prop::t_spell_charges_base& effect);
	virtual bool visit_spell_cost(t_artifact_prop::t_spell_cost_base& effect);
	virtual bool visit_spell_list(t_artifact_prop::t_spell_list_effect& effect);

	float get_value() const
	{
		return m_value;
	}
	void clear_value()
	{
		m_value = 0;
	}

protected:
	t_creature_array const* m_army;
	t_creature_stack const* m_stack;
	t_player const*         m_player;
	float                   m_value;
};

t_artifact_value_visitor::t_artifact_value_visitor(t_creature_stack const* stack, t_creature_array const* army)
	: m_army(army), m_stack(stack), m_player(NULL), m_value(0)
{
	assert(m_army != NULL && m_stack != NULL);
	m_player = m_army->get_owner();
	assert(m_player != NULL);
}

VA(0x0051bf80, 0x2e3)
bool t_artifact_value_visitor::visit_ability(t_artifact_prop::t_give_ability& effect)
{
	t_hero const* hero = m_stack->get_const_hero();

	if (hero == NULL)
		return false;
	switch (effect.get_ability())
	{
	case k_ability_first_strike_immunity:
	case k_ability_ignore_wards:
	case k_ability_ignore_zones_of_control:
	case k_ability_long_range:
	case k_ability_long_weapon:
	case k_ability_negate_mind_immunity:
	case k_ability_panic:
	case k_ability_ranged_stun:
	case k_ability_regeneration:
	case k_ability_stunning:
	case k_ability_vampire:
		m_value += m_stack->ai_value() * get_generic_hero_artifact_effect_value(*m_artifact);
		break;
	case k_ability_area_effect:
		m_value += ai_value_of_additional_damage(hero, hero->ai_get_total_offense(k_offense_ranged) * 0.3, k_offense_ranged);
		break;
	// Retail bug: here and below the whole product is the condition, so the value
	// is always 0.5 or 1.
	case k_ability_extra_melee_attack:
		m_value += m_stack->ai_value() * k_value_of_ranged_attack * ai_is_hero_ranged(hero) ? 0.5f : 1.0f;
		break;
	case k_ability_extra_ranged_attack:
		m_value += m_stack->ai_value() * k_value_of_ranged_attack * ai_is_hero_ranged(hero) ? 1.0f : 0.5f;
		break;
	case k_ability_melee_giantslayer:
		m_value += m_stack->ai_value() * 0.0625f * ai_is_hero_ranged(hero) ? 0.5f : 1.0f;
		break;
	case k_ability_normal_melee:
		m_value += m_army->ai_value_creatures(true) * k_value_of_normal_melee;
		break;
	case k_ability_ranged_giantslayer:
		m_value += m_stack->ai_value() * 0.0625f * ai_is_hero_ranged(hero) ? 1.0f : 0.5f;
		break;
	}
	return false;
}

bool t_artifact_value_visitor::visit_aligned_bonus(t_artifact_prop::t_aligned_bonus_base& effect)
{
	return false;
}

// Retail bug: the division by 200 leaves whole numbers only. Every shield and every armor
// below 200, up to the plate mail with its 100, counts as nothing, and one with 300
// counts like one with 200.
//
// Retail bug: the amount of a weapon is a percentage, and is taken for points of damage.
VA(0x0051c270, 0x173)
bool t_artifact_value_visitor::visit_combat(t_artifact_prop::t_combat& effect)
{
	t_hero const* hero = m_stack->get_const_hero();

	if (hero == NULL)
		return false;

	t_artifact_target target = effect.get_target();

	switch (effect.get_effect())
	{
	case k_artifact_effect_defense:
	{
		float factor = effect.get_amount() / 200;

		if (target == k_artifact_target_owner)
			m_value += hero->ai_value() * factor;
		else
			m_value += m_army->ai_value_creatures(true) * factor;
		break;
	}
	case k_artifact_effect_demon_slayer:
	{
		float hero_value = hero->ai_value() * 0.3f;
		float army_value = m_army->ai_value_creatures(true) * 0.2247f;

		m_value += hero_value + army_value;
		break;
	}
	case k_artifact_effect_weapon:
	{
		bool ranged = false;

		ranged = effect.affects_ranged();
		if (ranged && effect.affects_melee())
			ranged = ai_is_hero_ranged(hero);
		m_value += ai_value_of_additional_damage(hero, effect.get_amount(), ranged ? k_offense_ranged : k_offense_melee);
		break;
	}
	}
	return false;
}

// The game works out whether the hero shoots with it, but uses that for nothing.
VA(0x0051c3f0, 0xc0)
bool t_artifact_value_visitor::visit_damage(t_artifact_prop::t_damage_bonus_base& effect)
{
	t_hero const* hero = m_stack->get_const_hero();

	if (hero == NULL)
		return false;

	int  bonuses = hero->get_level() / effect.get_levels_per_bonus();
	int  damage = effect.get_amount() + effect.get_additional_bonus() * bonuses;
	bool ranged = false;

	ranged = effect.affects_ranged();
	if (ranged && effect.affects_melee())
		ranged = ai_is_hero_ranged(hero);
	m_value += ai_value_of_additional_damage(hero, damage);
	return false;
}

// Retail bug: the bonus is a percentage, and the division drops the fraction. The legs,
// torso, arms and head of Legion give 50, which counts as 0. So the computer sees no worth in
// the growth that they bring. Only the whole statue with its 100 counts. No player sees it:
// these artifacts were cut.
VA(0x0051c4b0, 0x50)
bool t_artifact_value_visitor::visit_growth(t_artifact_prop::t_creature_growth& effect)
{
	for (int level = 0; level < t_artifact_prop::t_creature_growth::k_level_count; level++)
	{
		int bonus = effect.get_bonus(level);

		if (bonus != 0)
			m_value += m_player->get_weekly_creature_growth(level) * (bonus / 100);
	}
	return false;
}

// Retail bug: this counts what the player has, not what the artifact brings in.
VA(0x0051c500, 0x48)
bool t_artifact_value_visitor::visit_income(t_artifact_prop::t_income& effect)
{
	// Dead in retail (never read): bonus.
	t_material_array const& bonus = effect.get_bonus();
	t_material_array        funds = m_player->get_valued_funds(m_player->get_funds());

	m_value += funds.get_sum();
	return false;
}

// Retail bug: the share is not multiplied by what the army is worth, as it is for Pathfinding. So
// the Boots of Speed count at most 0.25.
//
// Retail bug: nothing sets at_sea if the artifact helps at sea only, as the compass and the logbook
// do. It is false then, so the computer weighs them by how much land the map has, and not by how
// much water.
//
// Evidence: the function reads the low byte of `value` for it, at [esp+0xc]. Both artifacts give
// 50, that is 0.25, and the low byte of this float is 0.
VA(0x0051c550, 0x6e)
bool t_artifact_value_visitor::visit_movement(t_artifact_prop::t_movement& effect)
{
	float value = effect.get_amount() / 200.0f;
	bool  at_sea;

	if (!effect.affects_land() || !(at_sea = effect.affects_sea()))
	{
		float coverage = m_army->get_map()->get_ai().get_land_coverage();

		if (at_sea)
			coverage = 1.0f - coverage;
		value *= coverage;
	}
	m_value += value;
	return false;
}

// Retail bug: `+ 1` leads past the tables for a grandmaster of Life, Nature or Death. The first two
// get the 1.045 of k_combat_values, the third the 0.15 of k_charm_values.
VA(0x0051c5c0, 0x15d)
bool t_artifact_value_visitor::visit_skill(t_artifact_prop::t_skill_effect& effect)
{
	t_hero const* hero = m_stack->get_const_hero();

	if (hero == NULL)
		return false;

	t_artifact_target target = effect.get_target(); // Dead in retail (never read)

	switch (effect.get_effect())
	{
	case k_artifact_effect_skill:
	{
		t_skill_mastery mastery;

		switch (effect.get_skill())
		{
		case k_skill_resurrection:
			mastery = hero->get_skill(k_skill_life);
			if (mastery != k_mastery_none)
				m_value += k_resurrection_values[hero->get_skill(k_skill_life) + 1] * (effect.get_amount() * 0.01f)
				         * m_army->ai_value();
			break;
		case k_skill_charm:
			// Retail bug: these are the values of Resurrection and not k_charm_values.
			mastery = hero->get_skill(k_skill_nature);
			if (mastery != k_mastery_none)
				m_value += k_resurrection_values[hero->get_skill(k_skill_nature) + 1] * (effect.get_amount() * 0.01f)
				         * m_army->ai_value();
			break;
		case k_skill_necromancy:
			mastery = hero->get_skill(k_skill_death);
			if (mastery != k_mastery_none)
				m_value += k_necromancy_values[hero->get_skill(k_skill_death) + 1] * (effect.get_amount() * 0.01f)
				         * m_army->ai_value();
			break;
		}
		break;
	}
	case k_artifact_effect_skill_level:
	{
		t_skill_mastery mastery = hero->get_skill(effect.get_skill());

		if (mastery == k_mastery_grandmaster)
			return false;

		t_skill skill(effect.get_skill(), enum_add(mastery, 1));

		m_value += ai_value_of_skill_increase(hero, skill, m_army, true);
		break;
	}
	}
	return false;
}

VA(0x0051c720, 0x309)
bool t_artifact_value_visitor::visit_spell(t_artifact_prop::t_single_spell& effect)
{
	t_hero const* hero = m_stack->get_const_hero();

	if (hero == NULL)
		return false;

	float value = ai_value_of_spell(hero, effect.get_spell(), m_army, true);

	if (value > 0 && effect.get_effect() == k_artifact_effect_spell)
		value *= 0.2f;
	m_value += value;
	return false;
}

// Here, too, nothing uses in the end whether the hero shoots.
VA(0x0051ca30, 0xf0)
bool t_artifact_value_visitor::visit_spell_attack(t_artifact_prop::t_spell_with_attack_base& effect)
{
	t_hero const* hero = m_stack->get_const_hero();

	if (hero == NULL)
		return false;

	float damage = ai_get_spell_damage(effect.get_spell(), hero);
	bool  ranged = effect.affects_ranged();

	if (effect.affects_melee() && ranged)
		ranged = ai_is_hero_ranged(hero);
	m_value += ai_value_of_additional_damage(hero, damage);
	return false;
}

VA(0x0051cb20, 0x355)
bool t_artifact_value_visitor::visit_spell_charges(t_artifact_prop::t_spell_charges_base& effect)
{
	t_hero const* hero = m_stack->get_const_hero();

	if (hero == NULL)
		return false;
	m_value += ai_value_of_spell(hero, effect.get_spell(), m_army, true);
	return false;
}

bool t_artifact_value_visitor::visit_spell_cost(t_artifact_prop::t_spell_cost_base& effect)
{
	return false;
}

// Retail bug: the share of the spells that an artifact protects against is a division of whole
// numbers. No artifact protects against all of them, so the share is always 0, and the computer
// sees no worth in any protection from spells.
//
// Chosen for the match, not proven: the sets are const, and the iterators get their value behind
// the declarations.
//
// Evidence: Complete, the Chinese edition, 1.0 and 1.1 have the code of this text. The debug build
// has another one: sets that are not const and iterators that begin with their value, and it adds
// something to m_value behind the last loop. With its loops the compiler of the Chinese edition
// would write out the copy of the last set, and the program has a call there.
VA(0x0051ce80, 0x48c)
bool t_artifact_value_visitor::visit_spell_list(t_artifact_prop::t_spell_list_effect& effect)
{
	t_hero const* hero = m_stack->get_const_hero();

	if (hero == NULL)
		return false;
	switch (effect.get_effect())
	{
	case k_artifact_effect_immunity:
	{
		std::set<t_spell> const           spells = effect.get_spells();
		std::set<t_spell>::const_iterator spell;
		int                               levels = 0;

		spell = spells.begin();
		while (spell != spells.end())
		{
			t_spell         current = *spell++;
			t_ai_spell_type type = get_ai_spell_type(current);

			if (type == k_ai_spell_blessing || type == k_ai_spell_summoning || type == k_ai_spell_healing)
				continue;
			levels += get_spell_level(current);
		}

		int   total = m_army->get_map()->get_ai().get_spell_immunity_levels();
		float value;

		if (effect.get_target() == k_artifact_target_owner)
			value = hero->ai_value();
		else
			value = m_army->ai_value();
		m_value += levels / total * value * 0.3f;
		break;
	}
	case k_artifact_effect_spell_book:
	{
		std::set<t_spell> const           spells = effect.get_spells();
		std::set<t_spell>::const_iterator spell;
		float                             best = 0;

		spell = spells.begin();
		while (spell != spells.end())
		{
			t_spell current = *spell++;
			float   value = ai_value_of_spell(hero, current, m_army, false);

			if (value > best)
				best = value;
		}
		m_value += best;
		break;
	}
	case k_artifact_effect_spell_power:
	{
		std::set<t_spell> const           spells = effect.get_spells();
		std::set<t_spell>::const_iterator spell;
		float                             best = 0;

		// Retail bug: the best value is not added.
		spell = spells.begin();
		while (spell != spells.end())
		{
			t_spell current = *spell++;
			float   value = ai_value_of_spell(hero, current, m_army, false);

			if (value > best)
				best = value;
		}
		break;
	}
	}
	return false;
}

// Retail bug: what the hero wears on the head, neck, torso, shoulders and feet, in one hand or as a
// bow is not looked at. So the new artifact is never rejected there, also if the old one is better,
// and as the place is taken it goes into the backpack.
VA(0x0051d400, 0x4dc)
float ai_value_of_artifact(t_artifact_value_query& query)
{
	t_hero const* hero = query.stack->get_const_hero();

	if (hero == NULL)
		return 0;

	t_artifact_value_visitor visitor(query.stack, query.army);

	query.artifact.accept(visitor);

	float value = visitor.get_value();

	visitor.clear_value();

	float replaced_value = 0;

	t_artifact_slot slot = query.artifact.get_slot();

	switch (slot)
	{
	case k_artifact_slot_both_hands:
	{
		t_artifact const& right = query.stack->get_artifact(k_artifact_slot_right_hand);
		t_artifact const& left = query.stack->get_artifact(k_artifact_slot_left_hand);

		if (right.get_icon() != k_artifact_none)
		{
			right.accept(visitor);
			query.slots.push_back(k_artifact_slot_right_hand);
		}
		if (left.get_icon() != k_artifact_none)
		{
			left.accept(visitor);
			query.slots.push_back(k_artifact_slot_left_hand);
		}
		replaced_value = visitor.get_value();
		break;
	}
	case k_artifact_slot_miscellaneous:
	{
		int  i;
		bool has_place = false;

		for (i = 0; i < 4; i++)
		{
			if (query.stack->get_artifact(enum_add(k_artifact_slot_misc_1, i)).get_icon() == k_artifact_none)
			{
				has_place = true;
				break;
			}
		}
		if (!has_place)
		{
			float           lowest = 0;
			t_artifact_slot lowest_slot = k_artifact_slot_none;

			for (slot = k_artifact_slot_misc_1; slot <= k_artifact_slot_misc_4; enum_incr(slot))
			{
				t_artifact const& artifact = query.stack->get_artifact(slot);

				artifact.accept(visitor);

				float current = visitor.get_value();

				if (slot == k_artifact_slot_misc_1 || lowest > current)
				{
					lowest = current;
					lowest_slot = slot;
				}
				visitor.clear_value();
			}
			replaced_value = lowest;
			query.slots.push_back(lowest_slot);
		}
		break;
	}
	case k_artifact_slot_ring:
	{
		t_artifact const& right = query.stack->get_artifact(k_artifact_slot_right_ring);
		t_artifact const& left = query.stack->get_artifact(k_artifact_slot_left_ring);

		if (right.get_icon() == k_artifact_none || left.get_icon() == k_artifact_none)
			break;
		right.accept(visitor);

		float right_value = visitor.get_value();

		visitor.clear_value();
		left.accept(visitor);
		if (right_value > visitor.get_value())
		{
			query.slots.push_back(k_artifact_slot_left_ring);
			replaced_value = visitor.get_value();
		}
		else
		{
			query.slots.push_back(k_artifact_slot_right_ring);
			replaced_value = right_value;
		}
		break;
	}
	case k_artifact_slot_potion:
	{
		int count = hero->get_backpack_count();

		for (int i = 0; i < count; i++)
		{
			if (hero->get_backpack_slot(i).get_icon() == query.artifact.get_icon())
			{
				value = 0;
				break;
			}
		}
		break;
	}
	}
	query.replaced_value = replaced_value;
	if (replaced_value >= value)
	{
		query.is_rejected = true;
		query.slots.clear();
	}
	query.value = value;
	return query.get_value();
}

VA(0x0051d8e0, 0x303)
float ai_value_of_artifact_simple(t_creature_array const& army, t_artifact_type type)
{
	float best = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_const_hero();

		if (hero == NULL)
			continue;

		t_artifact_value_query artifact_query(&army, hero, type);
		float                  value = ai_value_of_artifact(artifact_query);

		if (value > best)
			best = value;
	}
	return best;
}

// Retail bug: the exchange of an artifact for a better one does not work. The function that should
// take the old one off is that for creatures, and a hero has none. So there is no room for the new
// one, and it goes into the backpack. The next round has the old one in hand, but it is always the
// first artifact that goes into the backpack, so the new one is there twice. If a second hero has
// room for the old one, that one is doubled instead.
//
// Evidence: the call goes through place 0xe0 of the table of virtual functions. In that of t_hero
// (0x00989310) 0x0040f610 stands there, an empty function with one parameter.
VA(0x0051dbf0, 0x5c9)
float ai_give_artifact_to_army(t_creature_array& army, t_artifact const& artifact)
{
	float                   result = 0;
	int                     count = 0;
	int                     loop_count = 0; // Dead in retail (never used)
	std::vector<t_artifact> artifacts;

	artifacts.push_back(artifact);
	while (!artifacts.empty() && count < 4)
	{
		count++;

		t_artifact next_artifact(artifacts.back());

		artifacts.pop_back();

		float                  best_value = 0;
		t_creature_stack*      best_stack = NULL;
		t_artifact_value_query best_query;

		for (int i = 0; i < t_creature_array::k_size; i++)
		{
			t_creature_stack& stack = army[i];

			if (stack.get_number() == 0)
				continue;

			t_artifact_value_query query(&army, &stack, next_artifact.get_icon());
			float                  value = ai_value_of_artifact(query);

			if (best_value < value || best_stack == NULL)
			{
				best_stack = &stack;
				best_query = query;
				best_value = value;
			}
		}
		result += best_query.get_value();

		int num_slots = best_query.slots.size();

		for (i = 0; i < num_slots; i++)
		{
			artifacts.push_back(best_stack->get_artifact(best_query.slots[i]));
			// This takes away creatures, not the artifact.
			best_stack->remove(best_query.slots[i]);
		}

		t_hero* hero = best_stack->get_hero();

		// It is always the first artifact that goes into the backpack.
		if (hero != NULL && next_artifact.get_slot() != k_artifact_slot_none
		    && next_artifact.get_slot() != k_artifact_slot_potion && !best_query.is_rejected)
		{
			if (!hero->equip(next_artifact))
				best_stack->add_to_backpack(artifact, k_front_of_backpack);
		}
		else
			best_stack->add_to_backpack(artifact, k_front_of_backpack);
	}

	t_creature_stack* strongest = NULL;

	while (!artifacts.empty())
	{
		if (strongest == NULL)
		{
			float best_value = 0;

			for (int i = 0; i < t_creature_array::k_size; i++)
			{
				float value = army[i].ai_value();

				if (value > best_value)
				{
					best_value = value;
					strongest = &army[i];
				}
			}
			if (strongest == NULL)
				return result;
		}
		strongest->add_to_backpack(artifacts.back(), k_front_of_backpack);
		artifacts.pop_back();
	}
	return result;
}

// Dead in retail (never called): what the army gains if its heroes exchange their artifacts, too.
//
// Evidence: equal to the debug build in size and in all 5 calls. Of all its files only this one has
// the operator* of std::auto_ptr<t_creature_array>, and nothing else here needs it. Which of the
// three copies it makes is ours: only this one leaves the heroes of the army alone.
float ai_value_of_artifact_complex(t_creature_array const& army, t_artifact const& artifact)
{
	std::auto_ptr<t_creature_array> copy = ai_deep_copy_of_creature_array(army);

	return ai_give_artifact_to_army(*copy, artifact);
}
