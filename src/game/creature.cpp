#include "precompiled.h"

#include "creature.h"

#include <assert.h>

#include "abstract_grail_data_source.h"
#include "adv_actor_model_cache.h"
#include "adventure_map.h"
#include "artifact_effect_type.h"
#include "bitmap_layer.h"
#include "combat_actor_model_cache.h"
#include "combat_path.h"
#include "creature_array.h"
#include "get_artifact_damage_modifier.h"
#include "hero.h"
#include "player.h"
#include "random_monster_experience.h"
#include "spell_properties.h"
#include "streambuf_operators.h"
#include "terrain_type.h"

int const k_map_version = 1;

VA(0x0063cf80, 0xf4)
t_creature::t_creature()
{
	m_number = 0;
	m_fraction = 0;
	m_creature_type = k_creature_none;
}

VA(0x0063d200, 0xf8)
t_creature::t_creature(t_creature_type type, int number)
{
	m_creature_type = type;
	m_number = number;
	m_fraction = 0;
}

// The joined stack has the worse of both: the shorter way that is left today, and only the spells
// and bonuses that both stacks have, for the shorter time.
// Retail bug: a malus is meant to stay. That of this stack does, that of the other stack is lost.
VA(0x0063d300, 0x2f2)
void t_creature::add(t_creature const& other)
{
	assert(m_creature_type == other.m_creature_type);

	int i;

	if (get_raw_adventure_movement_left() > other.get_raw_adventure_movement_left())
		set_raw_adventure_movement(other.get_raw_adventure_movement_left());
	m_number += other.m_number;
	for (i = 0; i < other.m_backpack.size(); i++)
		m_backpack.push_back(other.m_backpack[i]);
	m_active_spells &= other.m_active_spells;

	i = m_temporary_bonuses.size();
	while (i--)
	{
		t_temporary_bonus& bonus = m_temporary_bonuses[i];

		if (bonus.amount < 0)
			continue;

		int j = other.m_temporary_bonuses.size();

		while (j--)
		{
			t_temporary_bonus const& other_bonus = other.m_temporary_bonuses[j];

			if (other_bonus.amount == bonus.amount && other_bonus.source == bonus.source && other_bonus.stat == bonus.stat)
				break;
		}
		if (j < 0)
		{
			m_bonuses[bonus.stat] -= bonus.amount;
			m_temporary_bonuses.erase(m_temporary_bonuses.begin() + i);
		}
	}

	i = m_timed_bonuses.size();
	while (i--)
	{
		t_timed_bonus& bonus = m_timed_bonuses[i];

		if (bonus.amount < 0)
			continue;

		int j = other.m_timed_bonuses.size();

		while (j--)
		{
			t_timed_bonus const& other_bonus = other.m_timed_bonuses[j];

			if (other_bonus.amount == bonus.amount && other_bonus.source == bonus.source && other_bonus.stat == bonus.stat)
			{
				if (other_bonus.time < bonus.time)
					bonus.time = other_bonus.time;
				break;
			}
		}
		if (j < 0)
		{
			m_bonuses[bonus.stat] -= bonus.amount;
			m_timed_bonuses.erase(m_timed_bonuses.begin() + i);
		}
	}
}

VA(0x0063d600, 0x16)
bool t_creature::can_add(t_creature_type type) const
{
	return type == m_creature_type;
}

VA(0x0063d620, 0x3e)
bool t_creature::can_add(t_creature_stack const& stack) const
{
	if (stack.get_creature() == NULL)
		return false;
	return m_creature_type == stack.get_creature()->get_creature_type();
}

VA(0x0063d660, 0x13)
int t_creature::get_damage_high() const
{
	return get_traits().damage_high;
}

VA(0x0063d680, 0x54)
float t_creature::get_offense(bool ranged) const
{
	float result = get_traits().offense;

	if (!ranged && has_ability(k_ability_ranged) && !has_ability(k_ability_normal_melee))
		return result * 0.5;
	return result;
}

// Retail bug: a dead hero counts, too, here and in the defense, the speed, the luck and the morale
// of an army. The windows show these numbers; in a combat the dead hero is missing, and the bonus
// with it. t_creature_array::get_most_powerful_skill() leaves the dead out.
VA(0x0063d6e0, 0xa6)
float t_creature::get_offense(bool ranged, t_creature_array const& army) const
{
	int best_bonus = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_hero();

		if (hero == NULL)
			continue;

		int bonus = get_artifact_creature_attack_bonus(*hero) + hero->get_tactics_offense_bonus(army.is_boat());

		if (best_bonus < bonus)
			best_bonus = bonus;
	}
	return get_offense(ranged) * (best_bonus + 100) * 0.01;
}

VA(0x0063d790, 0x12)
float t_creature::get_defense_basic(bool ranged) const
{
	return get_traits().defense;
}

VA(0x0063d7b0, 0x52)
float t_creature::get_defense_bonus(bool ranged) const
{
	float result = 1.0f;

	if (has_ability(k_ability_insubstantial))
		result *= 2;
	if (ranged && has_ability(k_ability_skeletal))
		result *= 2;
	return result;
}

VA(0x0063d810, 0xd3)
float t_creature::get_defense(bool ranged, t_creature_array const& army) const
{
	int best_bonus = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_hero();

		if (hero == NULL)
			continue;

		int bonus = get_artifact_creature_defense_bonus(*hero, ranged) + hero->get_tactics_defense_bonus(army.is_boat());

		if (best_bonus < bonus)
			best_bonus = bonus;
	}
	return get_defense_bonus(ranged) * get_defense_basic(ranged) * (best_bonus + 100) * 0.01;
}

VA(0x0063d8f0, 0x9)
float t_creature::get_defense_reduction(bool ranged) const
{
	return 1.0f;
}

VA(0x0063d900, 0x13)
int t_creature::get_damage_low() const
{
	return get_traits().damage_low;
}

VA(0x0063d920, 0x28)
int t_creature::get_experience_value(int count) const
{
	if (count < 0)
		count = m_number;
	return get_traits().experience * count;
}

t_creature const* t_creature::get_const_creature() const
{
	return this;
}

VA(0x0063d950, 0x13)
int t_creature::get_hit_points() const
{
	return get_traits().hit_points;
}

VA(0x0063d970, 0x3a)
int t_creature::get_morale(t_creature_array const& army) const
{
	if (has_ability(k_ability_undead) || has_ability(k_ability_mechanical))
		return 0;
	return t_creature_stack::get_morale(army);
}

VA(0x0063d9b0, 0x1c)
int t_creature::get_morale_bonus(t_hero const& hero) const
{
	return t_creature_stack::get_morale_bonus(hero) + hero.get_leadership_morale_bonus();
}

VA(0x0063d9d0, 0x1c)
int t_creature::get_luck_bonus(t_hero const& hero) const
{
	return t_creature_stack::get_luck_bonus(hero) + hero.get_leadership_luck_bonus();
}

VA(0x0063d9f0, 0x38)
int t_creature::get_move_cost(t_terrain_type terrain) const
{
	int result = t_creature_stack::get_move_cost(terrain);

	if (is_native_terrain(terrain) && result > k_basic_terrain_cost)
	{
		result -= 50;
		if (result < k_basic_terrain_cost)
			result = k_basic_terrain_cost;
	}
	return result;
}

VA(0x0063da30, 0x48)
bool t_creature::has_ability(t_creature_ability ability) const
{
	return ::has_ability(m_creature_type, ability);
}

bool t_creature::is_active() const
{
	return true;
}

VA(0x0063da80, 0x1c)
int t_creature::get_combat_movement() const
{
	return get_traits().combat_movement * k_step_cost;
}

VA(0x0063daa0, 0x11a)
std::string t_creature::get_army_name() const
{
	return get_army_size_name(m_number, k_article_indefinite) + " " + get_creature_name(m_creature_type, 2, false, false);
}

VA(0x0063dbc0, 0x3b)
std::string t_creature::get_name(bool with_article, int count) const
{
	if (count < 0)
		count = m_number;
	return get_creature_name(m_creature_type, count, with_article, false);
}

VA(0x0063dc00, 0x7)
int t_creature::get_number() const
{
	return m_number;
}

VA(0x0063dc10, 0x2a)
t_cached_ptr<t_bitmap_layer> t_creature::get_portrait(int size, bool as_living) const
{
	return get_creature_portrait(m_creature_type, size);
}

VA(0x0063dc40, 0x13)
int t_creature::get_shots() const
{
	return get_traits().shots;
}

VA(0x0063dc60, 0x13)
int t_creature::get_speed() const
{
	return get_traits().speed;
}

VA(0x0063dc80, 0x94)
int t_creature::get_speed(t_creature_array const& army) const
{
	int best_bonus = 0;

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_hero();

		if (hero == NULL)
			continue;

		int bonus = get_artifact_speed_modifier(*hero, k_artifact_target_friendly_creatures)
		            + hero->get_tactics_speed_bonus(army.is_boat());

		if (best_bonus < bonus)
			best_bonus = bonus;
	}
	return get_speed() + best_bonus;
}

VA(0x0063dd20, 0x13)
int t_creature::get_maximum_spell_points() const
{
	return get_traits().spell_points;
}

int t_creature::get_spell_points() const
{
	return get_traits().spell_points;
}

VA(0x0063dd40, 0x15)
void t_creature::remove(int count)
{
	m_number -= count;
	assert(m_number >= 0);
}

VA(0x0063dd60, 0x10)
t_creature_traits const& t_creature::get_traits() const
{
	return ::get_traits(m_creature_type);
}

VA(0x0063dd70, 0x17)
bool t_creature::knows_spell(t_spell spell) const
{
	return ::knows_spell(m_creature_type, spell);
}

VA(0x0063dd90, 0xbc)
int t_creature::get_spell_power(t_spell spell, t_abstract_grail_data_source const& grail_data, int number) const
{
	if (number < 0)
		number = m_number;

	int percentage = grail_data.get_grail_spell_bonus(get_spell_alignment(spell)) + 100;

	if (spell == k_spell_rebirth)
		return get_basic_spell_power(spell, 0, m_number * percentage);
	if (spell_is(spell, k_spell_property_damage | k_spell_property_summoning) || spell == k_spell_resurrection)
		return get_basic_spell_power(spell, 0, get_traits().spell_power * percentage * number / 100);
	return get_basic_spell_power(spell, 0, percentage);
}

VA(0x0063de50, 0x13)
t_town_type t_creature::get_alignment() const
{
	return ::get_traits(m_creature_type).alignment;
}

VA(0x0063de70, 0x4d)
bool t_creature::is_native_terrain(t_terrain_type terrain) const
{
	// That of life, order, death, chaos, nature and might.
	DATA_AT(0x009845e8)
	static t_terrain_type const k_native_terrains[] = { k_terrain_grass,    k_terrain_snow,  k_terrain_volcanic,
		                                                k_terrain_swamp, k_terrain_grass, k_terrain_rough };

	if (terrain >= k_terrain_river)
		return false;
	if (has_terrain_mastery(terrain))
		return true;
	return terrain == k_native_terrains[::get_traits(m_creature_type).alignment];
}

VA(0x0063dec0, 0x1e)
bool t_creature::is_undead() const
{
	return ::has_ability(m_creature_type, k_ability_undead);
}

VA(0x0063dee0, 0x2f)
t_cached_ptr<t_combat_actor_model> t_creature::get_combat_model(double scale) const
{
	return get_combat_actor_model(m_creature_type, scale);
}

VA(0x0063df10, 0x25)
t_cached_ptr<t_adv_actor_model> t_creature::get_adv_model() const
{
	return ::get_adv_model(m_creature_type);
}

VA(0x0063df40, 0x10)
t_missile_type t_creature::get_missile_type() const
{
	return ::get_missile_type(m_creature_type);
}

VA(0x0063df50, 0xab)
bool t_creature::write(std::streambuf& stream) const
{
	write_header(stream);
	put<t_creature_type>(stream, m_creature_type);
	put<int>(stream, m_number);
	put<unsigned short>(stream, m_fraction);
	return true;
}

VA(0x0063e000, 0xe2)
bool t_creature::read(std::streambuf& stream)
{
	int version;

	read_header(stream, version);
	m_creature_type = get<t_creature_type>(stream);
	m_number = get<int>(stream);
	if (version < 2)
		m_fraction = 0;
	else
		m_fraction = get<unsigned short>(stream);
	return true;
}

VA(0x0063e0f0, 0x14d)
bool t_creature::read_from_map(std::streambuf& stream)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;

	t_creature_type type = t_creature_type(get<short>(stream));

	if (type != k_creature_none && (type < 0 || type >= k_creature_count))
		return false;

	int number = get<short>(stream);

	m_fraction = 0;
	if (number == 0)
	{
		t_creature_traits const& traits = ::get_traits(type);

		number = get_random_monster_experience(traits.level) << 8;
		number /= traits.experience;
		if (number < k_creature_unit)
			number = k_creature_unit;
		m_fraction = number & 0xff;
		number >>= 8;
	}
	if (version >= 1 && !t_stack_with_backpack::read_from_map(stream))
		return false;
	m_creature_type = type;
	m_number = number;
	return true;
}

// Retail bug: this does not ask for the pass. A hero without a portrait makes his army wait for the
// second pass (t_hero::preplacement), and that calls the creatures beside him once more. So their
// number is adjusted to the difficulty twice: nine times as many for a champion, 44% for a novice.
VA(0x0063e240, 0x80)
bool t_creature::preplacement(t_adventure_map& map, int pass, t_player* player)
{
	if (t_creature_stack::preplacement(map, pass, player))
		return true;
	if (player != NULL)
		return false;

	int number = (m_number << 8) + m_fraction;

	number = number * get_monster_difficulty(map.get_player_difficulty());
	if (number < k_creature_unit)
		number = k_creature_unit;
	m_number = number >> 8;
	m_fraction = number & 0xff;
	return false;
}

VA(0x0063e2c0, 0x18)
void t_creature::get_income(int day, t_material_array& result) const
{
	if (m_creature_type == k_creature_peasant)
		result[k_gold] += m_number;
}

VA(0x0063e2e0, 0xbf)
void t_creature::process_new_day(t_player* player, bool creatures_grow, t_creature_array* army, int day)
{
	t_creature_stack::process_new_day(player, creatures_grow, army, day);
	if (m_creature_type == k_creature_peasant && player != NULL)
		player->gain(k_gold, get_number());
	if (player != NULL || !creatures_grow)
		return;

	// Without an owner a stack grows by a tenth in a week, but not by more than a dwelling gives.
	// Counted in 1/256 of a creature.
	int growth = (m_number << 8) / 10;
	int maximum = get_traits().growth << 8;

	if (growth > maximum)
		growth = maximum;
	m_fraction += growth / k_days_in_week;
	m_number += m_fraction >> 8;
	m_fraction &= 0xff;
}

VA(0x0063e3a0, 0x1a)
int t_creature::get_stoning_chance() const
{
	DATA_AT(0x00984600)
	static int const k_chances[] = { 250, 100, 50, 20 };

	int level = get_traits().level;

	assert(level >= 1 && level <= 4);
	return k_chances[level - 1];
}

int t_creature::compute_scouting_range() const
{
	return 9;
}

VA(0x0063e3c0, 0x160)
t_counted_ptr<t_creature_stack> t_creature::clone() const
{
	t_creature* result = new t_creature(*this);

	return result;
}

VA(0x0063e700, 0xa5)
int t_creature::get_magic_resistance(int percentage, t_spell spell) const
{
	if (::has_ability(m_creature_type, k_ability_magic_immunity))
		return 100;
	switch (m_creature_type)
	{
	case k_creature_gold_golem:
		return 75;
	case k_creature_dwarf:
	case k_creature_earth_elemental:
	case k_creature_goblin_knight:
	case k_creature_mega_dragon:
		return 50;
	}
	return 0;
}

VA(0x0063e7b0, 0x16)
t_skill_mastery t_creature::get_anti_stealth_level() const
{
	return t_skill_mastery(get_traits().level - 2);
}

VA(0x0063e7d0, 0x22)
t_skill_mastery t_creature::get_stealth_level() const
{
	if (get_traits().has_ability(k_ability_stealth))
		return k_mastery_advanced;
	return k_mastery_none;
}

VA(0x0063e800, 0x13b)
std::string t_creature::get_right_click_text() const
{
	return get_traits().help_text;
}
