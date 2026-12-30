#include "precompiled.h"

#include "creature_stack.h"

#include <algorithm>
#include <assert.h>

#include "abstract_grail_data_source.h"
#include "adventure_ai.h"
#include "ai_value.h"
#include "bitmap_layer.h"
#include "combat_sounds.h"
#include "creature_ability.h"
#include "creature_array.h"
#include "default_artifacts.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "get_artifact_damage_modifier.h"
#include "hero.h"
#include "missile_type.h"
#include "skill_type.h"
#include "spell_properties.h"
#include "spell_set.h"
#include "streambuf_operators.h"
#include "terrain_type.h"
#include <string.h>

// The versions of a stack in a saved game, for creatures and heroes alike, by what came with them.
// hero.cpp has those of a hero.
i32 const k_version_with_timed_bonuses = 6;
i32 const k_version_with_more_bonuses = 7; // before, only the first ones of t_stat_type
i32 const k_version_with_active_spells = 13;
i32 const k_version_with_exact_movement = 18; // before, a whole number
i32 const k_version = 23;
i32 const k_old_bonus_count = 8; // before k_version_with_more_bonuses

struct t_terrain_mastery
{
	t_terrain_type terrain;
	t_stat_type    stat;
};

static t_terrain_mastery k_terrain_masteries[] = {
	{ k_terrain_grass, k_stat_grass_mastery },
	{ k_terrain_rough, k_stat_rough_mastery },
	{ k_terrain_swamp, k_stat_swamp_mastery },
	{ k_terrain_volcanic, k_stat_volcanic_mastery },
	{ k_terrain_snow, k_stat_snow_mastery },
	{ k_terrain_sand, k_stat_sand_mastery },
	{ k_terrain_dirt, k_stat_dirt_mastery }
};

size_t const k_terrain_mastery_count = ELEMENTS_OF(k_terrain_masteries);

// Never called.
//
// Retail bug: the table has a place for each terrain, not for each statistic.
t_terrain_type get_terrain_type(t_stat_type stat)
{
#if HOMM4_FIX_BUGS
	static t_terrain_type s_terrains[k_stat_type_count];
#else
	static t_terrain_type s_terrains[k_terrain_count];
#endif
	static bool           s_terrains_initialized = false;

	if (!s_terrains_initialized)
	{
		i32 i;

#if HOMM4_FIX_BUGS
		for (i = 0; i < k_stat_type_count; i++)
#else
		for (i = 0; i < k_terrain_count; i++)
#endif
			s_terrains[i] = k_terrain_count;
		for (i = 0; i < k_terrain_mastery_count; i++)
			s_terrains[k_terrain_masteries[i].stat] = k_terrain_masteries[i].terrain;
		s_terrains_initialized = true;
	}
	return s_terrains[stat];
}

// Retail bug: the table has a place for each statistic, not for each terrain. For the last three
// terrains the game reads behind it and finds 0, the statistic of luck.
t_stat_type get_stat_type(t_terrain_type terrain)
{
#if HOMM4_FIX_BUGS
	static t_stat_type s_stats[k_terrain_count];
#else
	static t_stat_type s_stats[k_stat_type_count];
#endif
	static bool        s_stats_initialized = false;

	if (!s_stats_initialized)
	{
		i32 i;

#if HOMM4_FIX_BUGS
		for (i = 0; i < k_terrain_count; i++)
#else
		for (i = 0; i < k_stat_type_count; i++)
#endif
			s_stats[i] = k_stat_type_count;
		for (i = 0; i < k_terrain_mastery_count; i++)
			s_stats[k_terrain_masteries[i].terrain] = k_terrain_masteries[i].stat;
		s_stats_initialized = true;
	}
	return s_stats[terrain];
}

t_has_defense::~t_has_defense()
{
}

t_abstract_creature::~t_abstract_creature()
{
}

// In cells: from here on a shot has half of its effect.
static i32 const k_far_range = 40;
static i32 const k_far_short_range = 20; // of a creature with short range, which has a quarter from k_far_range on

i32 t_abstract_creature::get_range_effect(i32 range, bool is_obscured) const
{
	i32 result;

	if (has_ability(k_ability_long_range))
		result = 1;
	else if (has_ability(k_ability_short_range))
	{
		if (range >= k_far_range)
			result = 4;
		else if (range >= k_far_short_range)
			result = 2;
		else
			result = 1;
	}
	else if (range >= k_far_range)
		result = 2;
	else
		result = 1;
	if (is_obscured && !has_ability(k_ability_siege_machine))
		result <<= 1;
	return result;
}

// A reduction divides the defense, but not to less than 1. The factor lies between a twentieth and
// twenty.
float t_abstract_creature::get_damage_modifier(t_has_defense const& defender, bool ranged, float attack_factor) const
{
	float defense = defender.get_defense_basic(ranged);
	float reduction = get_defense_reduction(ranged);

	if (reduction > defense)
	{
		if (defense > 1.0f)
			defense = 1.0f;
	}
	else
		attack_factor *= reduction;

	defense *= defender.get_defense_bonus(ranged);

	float result = attack_factor / defense;

	if (result < 0.05f)
		result = 0.05f;
	if (result > 20.0f)
		result = 20.0f;
	return result;
}

bool t_abstract_creature::can_cast_spells() const
{
	if (get_spell_points() > 0)
		return true;
	if (get_hero() == NULL)
		return false;
	for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
	{
		if (get_artifact(slot).has_effect(k_artifact_effect_spell_charges))
			return true;
	}

	i32 i = get_backpack_count();

	while (i--)
	{
		if (get_backpack_slot(i).is_potion())
			return true;
	}
	return false;
}

bool t_abstract_creature::is_native_terrain(t_terrain_type terrain) const
{
	return false;
}

t_creature_stack::t_creature_stack()
{
	m_raw_adventure_movement_left = 0;
	memset(m_bonuses, 0, sizeof(m_bonuses));
}

t_creature_stack::~t_creature_stack()
{
}

void t_creature_stack::process_new_day(t_player* player, bool creatures_grow, t_creature_array* army, i32 day)
{
	i32 i = m_timed_bonuses.size();

	while (i--)
	{
		t_timed_bonus& bonus = m_timed_bonuses[i];

		if (--bonus.time == 0)
		{
			m_bonuses[bonus.stat] -= bonus.amount;
			m_timed_bonuses.erase(m_timed_bonuses.begin() + i);
		}
	}
	m_raw_adventure_movement_left = get_raw_adventure_movement();
}

t_creature_type t_creature_stack::get_creature_type() const
{
	return k_creature_none;
}

void t_creature_stack::get_income(i32 day, t_material_array& result) const
{
}

i32 t_creature_stack::get_army_move_bonus(bool at_sea) const
{
	if (at_sea)
		return 1500;
	return 0;
}

float t_creature_stack::get_army_move_multiplier(bool at_sea) const
{
	return 1.0f;
}

void t_creature_stack::read_postplacement(t_adventure_map& map)
{
}

// 1200, and 44 more for each cell that it walks in a combat, up to 3000.
i32 t_creature_stack::get_raw_adventure_movement() const
{
	i32 result = get_combat_movement() * 11 / 25 + 1200;

	if (result > 3000)
		result = 3000;
	result += m_bonuses[k_stat_adventure_movement];
	return result;
}

float t_creature_stack::get_adventure_movement_modifier(float bonus, float multiplier, float hero_movement) const
{
	float movement = get_raw_adventure_movement();

	if (get_hero() != NULL && movement < hero_movement)
		multiplier *= hero_movement / movement;
	return multiplier + bonus / movement;
}

struct t_terrain_cost
{
	t_terrain_type terrain;
	i32            cost;
};

static t_terrain_cost const k_terrain_costs[] = {
	{ k_terrain_rough, 125 },
	{ k_terrain_swamp, 200 },
	{ k_terrain_volcanic, 125 },
	{ k_terrain_snow, 175 },
	{ k_terrain_sand, 150 },
	{ k_terrain_river, 150 },
	{ k_terrain_ice, 150 },
	{ k_terrain_special_death, 125 },
	{ k_terrain_special_chaos, 125 },
	{ k_terrain_special_combat, 125 }
};

size_t const k_terrain_cost_count = ELEMENTS_OF(k_terrain_costs);

i32 get_terrain_cost(t_terrain_type terrain)
{
	static bool s_costs_initialized = false;
	static i32  s_costs[k_terrain_count];

	if (!s_costs_initialized)
	{
		i32 i;

		for (i = 0; i < k_terrain_count; i++)
			s_costs[i] = k_basic_terrain_cost;
		s_costs_initialized = true;
		for (i = 0; i < k_terrain_cost_count; i++)
			s_costs[k_terrain_costs[i].terrain] = k_terrain_costs[i].cost;
	}
	return s_costs[terrain];
}

i32 t_creature_stack::get_army_move_cost(t_terrain_type terrain) const
{
	return get_terrain_cost(terrain);
}

i32 t_creature_stack::get_move_cost(t_terrain_type terrain) const
{
	return get_terrain_cost(terrain);
}

bool t_creature_stack::add(t_artifact const& artifact, bool equip_it)
{
	return false;
}

bool t_creature_stack::add_to_backpack(t_artifact const& artifact, i32 index)
{
	return false;
}

static t_artifact const k_no_artifact;

t_artifact const& t_creature_stack::get_artifact(t_artifact_slot slot) const
{
	return k_no_artifact;
}

i32 t_creature_stack::get_backpack_count() const
{
	return 0;
}

t_artifact const& t_creature_stack::get_backpack_slot(i32 index) const
{
	return k_no_artifact;
}

t_artifact t_creature_stack::remove_backpack(i32 index)
{
	return t_artifact();
}

bool t_creature_stack::has_ability(t_creature_ability ability) const
{
	return false;
}

bool t_creature_stack::can_add(t_creature_type type) const
{
	return true;
}

bool t_creature_stack::can_add(t_creature_stack const& stack) const
{
	return true;
}

t_creature const* t_creature_stack::get_const_creature() const
{
	return NULL;
}

bool t_creature_stack::can_cast(t_spell spell) const
{
	return false;
}

i32 t_creature_stack::get_bonus(t_stat_type stat) const
{
	return m_bonuses[stat];
}

i32 t_creature_stack::get_damage_high() const
{
	return 0;
}

i32 t_creature_stack::get_damage_low() const
{
	return 0;
}

float t_creature_stack::get_defense(bool ranged, t_creature_array const& army) const
{
	return get_defense_basic(ranged) * get_defense_bonus(ranged);
}

float t_creature_stack::get_defense_basic(bool ranged) const
{
	return 1.0f;
}

float t_creature_stack::get_defense_bonus(bool ranged) const
{
	return 1.0f;
}

float t_creature_stack::get_defense_reduction(bool ranged) const
{
	return 1.0f;
}

float t_creature_stack::get_offense(bool ranged) const
{
	return 1.0f;
}

float t_creature_stack::get_offense(bool ranged, t_creature_array const& army) const
{
	return get_offense(ranged);
}

i32 t_creature_stack::ai_get_total_offense(bool ranged) const
{
	return (get_damage_low() + get_damage_high()) * get_offense(ranged) * get_number();
}

i32 t_creature_stack::ai_get_total_offense() const
{
	i32   damage = get_damage_low() + get_damage_high();
	float ranged_offense = get_offense(true);
	float melee_offense = get_offense(false);

	return damage * std::max(ranged_offense, melee_offense) * get_number();
}

i32 t_creature_stack::ai_get_total_defense(bool ranged) const
{
	return get_hit_points() * get_defense_basic(ranged) * get_defense_bonus(ranged) * get_number();
}

i32 t_creature_stack::ai_get_total_defense() const
{
	return (ai_get_total_defense(true) + ai_get_total_defense(false)) / 2;
}

float t_creature_stack::ai_get_average_defense() const
{
	return (get_defense_basic(true) * get_defense_bonus(true) + get_defense_basic(false) * get_defense_bonus(false)) / 2;
}

t_hero const* t_creature_stack::get_const_hero() const
{
	return NULL;
}

i32 t_creature_stack::get_hit_points() const
{
	return 0;
}

i32 t_creature_stack::get_combat_movement() const
{
	return 0;
}

t_missile_type t_creature_stack::get_missile_type() const
{
	return k_missile_none;
}

std::string t_creature_stack::get_name(bool with_article, i32 count) const
{
	return "";
}

std::string t_creature_stack::get_army_name() const
{
	return get_name(false);
}

i32 t_creature_stack::get_number() const
{
	return 0;
}

bool t_creature_stack::knows_spell(t_spell spell) const
{
	return false;
}

bool t_creature_stack::read(std::streambuf& stream)
{
	return true;
}

bool t_creature_stack::write(std::streambuf& stream) const
{
	return true;
}

bool t_creature_stack::read_from_map(std::streambuf& stream)
{
	return true;
}

t_skill_mastery t_creature_stack::get_skill(t_skill_type skill) const
{
	return k_mastery_none;
}

i32 t_creature_stack::get_tactics_defense_bonus(bool at_sea) const
{
	return 0;
}

i32 t_creature_stack::get_tactics_offense_bonus(bool at_sea) const
{
	return 0;
}

i32 t_creature_stack::get_tactics_speed_bonus(bool at_sea) const
{
	return 0;
}

i32 t_creature_stack::get_leadership_luck_bonus() const
{
	return 0;
}

i32 t_creature_stack::get_leadership_morale_bonus() const
{
	return 0;
}

i32 t_creature_stack::get_tactics_move_bonus(bool at_sea) const
{
	return 0;
}

i32 t_creature_stack::get_spell_cost(t_spell spell) const
{
	return ::get_spell_cost(spell);
}

i32 t_creature_stack::get_spell_power(t_spell spell, t_abstract_grail_data_source const& grail_data, i32 number) const
{
	i32 percentage = 100 + grail_data.get_grail_spell_bonus(get_spell_alignment(spell));

	return get_basic_spell_power(spell, 0, percentage);
}

t_cached_ptr<t_bitmap_layer> t_creature_stack::get_portrait(i32 size, bool as_living) const
{
	return t_cached_ptr<t_bitmap_layer>();
}

i32 t_creature_stack::get_shots() const
{
	return 0;
}

i32 t_creature_stack::get_speed(t_creature_array const& army) const
{
	return get_speed();
}

i32 t_creature_stack::get_speed() const
{
	return 0;
}

i32 t_creature_stack::get_maximum_spell_points() const
{
	return 0;
}

i32 t_creature_stack::get_spell_points() const
{
	return 0;
}

void t_creature_stack::learn_spells(t_town const* town)
{
}

void t_creature_stack::remove(i32 count)
{
	assert(false);
}

t_town_type t_creature_stack::get_alignment() const
{
	return k_town_none;
}

i32 t_creature_stack::get_experience_value(i32 count) const
{
	return 0;
}

i32 t_creature_stack::get_luck() const
{
	i32 result = m_bonuses[k_stat_luck];

	if (is_spell_active(k_spell_luck))
		result += 5;
	return result;
}

i32 t_creature_stack::get_luck(t_creature_array const& army) const
{
	i32 best_bonus = 0;

	for (i32 i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_hero();

		if (hero == NULL)
			continue;

		i32 bonus = get_luck_bonus(*hero);

		if (best_bonus < bonus)
			best_bonus = bonus;
	}
	return get_luck() + best_bonus;
}

i32 t_creature_stack::get_luck_bonus(t_hero const& hero) const
{
	return get_artifact_luck(hero);
}

i32 t_creature_stack::get_morale(t_creature_array const& army) const
{
	i32 best_bonus = 0;

	for (i32 i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_hero();

		if (hero == NULL)
			continue;

		i32 bonus = get_morale_bonus(*hero);

		if (best_bonus < bonus)
			best_bonus = bonus;
	}
	return army.get_morale(get_alignment()) + get_morale() + best_bonus;
}

i32 t_creature_stack::get_morale_bonus(t_hero const& hero) const
{
	return get_artifact_morale(hero);
}

std::string t_creature_stack::get_right_click_text() const
{
	return "";
}

i32 t_creature_stack::get_morale() const
{
	i32 result = m_bonuses[k_stat_morale];

	if (is_spell_active(k_spell_morale))
		result += 5;
	return result;
}

void t_creature_stack::add_bonus(t_stat_type stat, i32 amount, t_qualified_adv_object_type const& source)
{
	t_temporary_bonus bonus;

	bonus.amount = amount;
	bonus.stat = stat;
	bonus.source = source;
	m_temporary_bonuses.push_back(bonus);
	m_bonuses[stat] += amount;
}

void t_creature_stack::add_temp_bonus(t_stat_type stat, i32 amount)
{
	t_qualified_adv_object_type source(k_adv_object_nothing);

	add_bonus(stat, amount, source);
}

i32 t_creature_stack::get_bonus_time(t_qualified_adv_object_type const& source) const
{
	i32 i = m_timed_bonuses.size();

	while (i--)
	{
		if (m_timed_bonuses[i].source == source)
			return m_timed_bonuses[i].time;
	}
	return 0;
}

bool t_creature_stack::add_timed_bonus(t_stat_type stat, i32 amount, t_qualified_adv_object_type const& source, i32 time)
{
	t_timed_bonus bonus;
	i32           i;

	for (i = 0; i < m_timed_bonuses.size(); i++)
	{
		if (m_timed_bonuses[i].source == source && m_timed_bonuses[i].stat == stat)
			break;
	}
	if (i < m_timed_bonuses.size())
	{
		if (m_timed_bonuses[i].time >= time)
			return false;
		m_timed_bonuses[i].time = time;
		return true;
	}
	bonus.amount = amount;
	bonus.stat = stat;
	bonus.source = source;
	bonus.time = time;
	m_timed_bonuses.push_back(bonus);
	m_bonuses[stat] += amount;
	return true;
}

void t_creature_stack::clear_temporary_bonuses()
{
	for (i32 i = 0; i < m_temporary_bonuses.size(); i++)
		m_bonuses[m_temporary_bonuses[i].stat] -= m_temporary_bonuses[i].amount;
	m_temporary_bonuses.clear();
}

bool t_creature_stack::has_temporary_bonus(t_qualified_adv_object_type const& source) const
{
	for (i32 i = 0; i < m_temporary_bonuses.size(); i++)
	{
		if (m_temporary_bonuses[i].source == source)
			return true;
	}
	return false;
}

bool t_creature_stack::has_timed_bonus(t_qualified_adv_object_type const& source) const
{
	for (i32 i = 0; i < m_timed_bonuses.size(); i++)
	{
		if (m_timed_bonuses[i].source == source)
			return true;
	}
	return false;
}

i32 t_creature_stack::get_wounds() const
{
	return 0;
}

bool t_creature_stack::is_active() const
{
	return false;
}

bool t_creature_stack::is_spell_active(t_spell spell) const
{
	assert(spell >= 0 && spell < k_spell_count);
	return false;
}

bool t_creature_stack::is_dead() const
{
	return false;
}

bool t_creature_stack::is_undead() const
{
	return false;
}

i32 t_creature_stack::compute_scouting_range() const
{
	return 0;
}

t_cached_ptr<t_combat_actor_model> t_creature_stack::get_combat_model(double scale) const
{
	return t_cached_ptr<t_combat_actor_model>();
}

t_cached_ptr<t_adv_actor_model> t_creature_stack::get_adv_model() const
{
	return t_cached_ptr<t_adv_actor_model>();
}

t_cached_ptr<t_sound> t_creature_stack::get_sound(t_adv_actor_action_id action)
{
	return get_combat_sound(*this, action);
}

bool t_creature_stack::preplacement(t_adventure_map& map, i32 pass, t_player* player)
{
	m_raw_adventure_movement_left = get_raw_adventure_movement();
	return false;
}

i32 t_creature_stack::get_stoning_chance() const
{
	return 0;
}

float t_creature_stack::ai_value() const
{
	float modifier = 1;

	if (m_bonuses[k_stat_luck] != 0)
		modifier += ai_bonus_for_luck(m_bonuses[k_stat_luck]);
	if (m_bonuses[k_stat_morale] != 0)
		modifier += ai_bonus_for_morale(m_bonuses[k_stat_morale]);
	return get_experience_value(get_number()) * k_ai_creature_value_modifier * modifier;
}

// Retail bug: the mixture of alignments in the army counts only if the creature has a bonus to its
// morale already. So the computer players do not see that a mixed army loses morale. For heroes it
// always counts (t_hero::ai_value).
float t_creature_stack::ai_value(t_creature_array const* army) const
{
	float modifier = 1;

	if (m_bonuses[k_stat_luck] != 0)
		modifier += ai_bonus_for_luck(m_bonuses[k_stat_luck]);
	if (m_bonuses[k_stat_morale] != 0)
		modifier += ai_bonus_for_morale(m_bonuses[k_stat_morale]
                                  + army->get_ai()->get_cache().get_alignment_modifier(army, get_alignment()));
	return get_experience_value(get_number()) * k_ai_creature_value_modifier * modifier;
}

t_counted_ptr<t_creature_stack> t_creature_stack::clone() const
{
	t_creature_stack* result = new t_creature_stack(*this);

	return result;
}

// Never called.
std::vector<t_temporary_bonus> const& t_creature_stack::get_bonus_array() const
{
	return m_temporary_bonuses;
}

bool t_creature_stack::set_spell(t_spell spell, bool active)
{
	assert(spell >= 0 && spell < k_spell_count);
	return false;
}

i32 t_creature_stack::get_magic_resistance(i32 percentage, t_spell spell) const
{
	return 0;
}

void t_creature_stack::on_begin_turn(t_player* player, t_creature_array* army)
{
}

void t_creature_stack::on_end_turn(t_player* player, t_creature_array* army)
{
}

void t_creature_stack::redistribute_artifacts(t_creature_array& army, t_artifact_list& artifacts)
{
}

// The active spells are not copied. A part of a stack that is under Endurance can get it again.
void t_creature_stack::copy_bonuses(t_creature_stack const& other)
{
	for (i32 i = 0; i < k_stat_type_count; i++)
		m_bonuses[i] = other.m_bonuses[i];
	m_temporary_bonuses = other.m_temporary_bonuses;
	m_timed_bonuses = other.m_timed_bonuses;
}

t_skill_mastery t_creature_stack::get_anti_stealth_level() const
{
	return k_mastery_none;
}

t_skill_mastery t_creature_stack::get_stealth_level() const
{
	return k_mastery_none;
}

bool t_stack_with_backpack::add(t_artifact const& artifact, bool equip_it)
{
	m_backpack.insert(m_backpack.begin(), artifact);
	return true;
}

bool t_stack_with_backpack::add_to_backpack(t_artifact const& artifact, i32 index)
{
	if (index >= m_backpack.size() || index < 0)
		m_backpack.insert(m_backpack.begin(), artifact);
	else
		m_backpack.insert(m_backpack.begin() + index, artifact);
	return true;
}

t_artifact t_stack_with_backpack::remove_backpack(i32 index)
{
	t_artifact result;

	if (index < m_backpack.size() && index >= 0)
	{
		result = m_backpack[index];
		m_backpack.erase(m_backpack.begin() + index);
	}
	return result;
}

bool t_stack_with_backpack::is_spell_active(t_spell spell) const
{
	assert(spell >= 0 && spell < k_spell_count);
	return m_active_spells.test(spell);
}

bool t_stack_with_backpack::set_spell(t_spell spell, bool active)
{
	assert(spell >= 0 && spell < k_spell_count);
	m_active_spells.set(spell, active);
	return true;
}

bool t_stack_with_backpack::read_header(std::streambuf& stream, i32& version)
{
	t_temporary_bonus bonus;

	version = get<u16>(stream);
	if (version > k_version)
		return false;
	if (version >= k_version_with_more_bonuses)
		::read(stream, m_bonuses, sizeof(m_bonuses));
	else
	{
		memset(m_bonuses, 0, sizeof(m_bonuses));
		::read(stream, m_bonuses, k_old_bonus_count * sizeof(i32));
	}
	if (version < k_version_with_exact_movement)
		set_raw_adventure_movement(get<i32>(stream));
	else
		set_raw_adventure_movement(get<float>(stream));

	i32 count = get<u16>(stream);

	m_temporary_bonuses.clear();
	while (count--)
	{
		bonus.amount = get<i32>(stream);
		bonus.stat = get<t_stat_type>(stream);
		::read(stream, bonus.source);
		m_temporary_bonuses.push_back(bonus);
	}
	m_timed_bonuses.clear();
	if (version >= k_version_with_timed_bonuses)
	{
		t_timed_bonus timed_bonus;

		count = get<u16>(stream);
		while (count--)
		{
			timed_bonus.amount = get<i32>(stream);
			timed_bonus.stat = t_stat_type(get<u8>(stream));
			::read(stream, timed_bonus.source);
			timed_bonus.time = get<u16>(stream);
			m_timed_bonuses.push_back(timed_bonus);
		}
	}
	count = get<u16>(stream);
	while (count--)
	{
		m_backpack.push_back(t_artifact());
		if (!m_backpack.back().read(stream))
			return false;
	}
	if (version >= k_version_with_active_spells && !::read(stream, m_active_spells))
		return false;
	return true;
}

bool t_stack_with_backpack::write_header(std::streambuf& stream) const
{
	i32 i;

	put<u16>(stream, k_version);
	::write(stream, m_bonuses, sizeof(m_bonuses));
	put<float>(stream, get_raw_adventure_movement_left());
	put<u16>(stream, m_temporary_bonuses.size());
	for (i = 0; i < m_temporary_bonuses.size(); i++)
	{
		t_temporary_bonus const& bonus = m_temporary_bonuses[i];

		put(stream, bonus.amount);
		put(stream, bonus.stat);
		::write(stream, bonus.source);
	}
	put<u16>(stream, m_timed_bonuses.size());
	for (i = 0; i < m_timed_bonuses.size(); i++)
	{
		t_timed_bonus const& bonus = m_timed_bonuses[i];

		put(stream, bonus.amount);
		put<u8>(stream, bonus.stat);
		::write(stream, bonus.source);
		put<u16>(stream, bonus.time);
	}
	put<u16>(stream, m_backpack.size());
	for (i = 0; i < m_backpack.size(); i++)
		m_backpack[i].write(stream);
	return ::write(stream, m_active_spells);
}

bool t_stack_with_backpack::read_from_map(std::streambuf& stream)
{
	i32             count = get<u16>(stream);
	t_artifact_list artifacts;

	artifacts.reserve(count);
	while (count > 0)
	{
		artifacts.push_back(t_artifact());
		if (!::read_from_map(stream, artifacts.back()))
			return false;
		count--;
	}
	if (!t_creature_stack::read_from_map(stream))
		return false;
	m_backpack.swap(artifacts);
	return true;
}

bool t_stack_with_backpack::has_terrain_mastery(t_terrain_type terrain) const
{
	t_stat_type stat = get_stat_type(terrain);

	if (stat == k_stat_type_count)
		return false;
	return m_bonuses[stat] > 0;
}

void t_stack_with_backpack::on_begin_turn(t_player* player, t_creature_array* army)
{
	t_creature_stack::on_begin_turn(player, army);
	if (is_spell_active(k_spell_mire))
	{
		set_raw_adventure_movement(get_raw_adventure_movement() * 0.5f);
		set_spell(k_spell_mire, false);
	}
}

void t_stack_with_backpack::on_end_turn(t_player* player, t_creature_array* army)
{
	set_spell(k_spell_endurance, false);
	set_spell(k_spell_pathfinding, false);
	set_spell(k_spell_visions, false);
	t_creature_stack::on_end_turn(player, army);
}

i32 t_stack_with_backpack::get_army_move_cost(t_terrain_type terrain) const
{
	assert(terrain >= 0 && terrain < k_terrain_count);
	if (is_spell_active(k_spell_pathfinding))
		return k_basic_terrain_cost;
	return t_creature_stack::get_army_move_cost(terrain);
}

// Gives the backpack to a hero of the army, if there is none to a dead one, or else to creatures.
// What nobody takes goes to the list.
void t_stack_with_backpack::redistribute_artifacts(t_creature_array& army, t_artifact_list& artifacts)
{
	t_creature_stack* target = NULL;
	t_creature_stack* creatures = NULL;
	t_hero*           dead_hero = NULL;

	for (i32 i = 0; i < t_creature_array::k_size && target == NULL; i++)
	{
		if (&army[i] == this)
			continue;

		t_hero* hero = army[i].get_hero();

		if (hero != NULL)
		{
			if (hero->is_dead())
				dead_hero = hero;
			else
				target = hero;
		}
		else if (army[i].get_number() > 0)
			creatures = &army[i];
	}
	if (target == NULL)
	{
		if (dead_hero == NULL)
			target = creatures;
		else
			target = dead_hero;
	}
	while (get_backpack_count() > 0)
	{
		t_artifact artifact = remove_backpack(0);

		assert(artifact.get_icon() != k_artifact_none);
		if (target == NULL || !target->add(artifact, true))
			artifacts.push_back(artifact);
	}
}
