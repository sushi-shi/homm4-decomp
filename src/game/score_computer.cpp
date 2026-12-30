#include "precompiled.h"

#include "score_computer.h"

#include <algorithm>
#include <assert.h>
#include <functional>
#include <vector>

#include "adventure_frame.h"
#include "adventure_map.h"
#include "army.h"
#include "army_array.h"
#include "artifact.h"
#include "caravan_set.h"
#include "creature_array.h"
#include "creature_stack.h"
#include "creature_traits.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "hero.h"
#include "installed_expansion.h"
#include "map_size.h"
#include "material_array.h"
#include "ownable_garrisonable_adv_object.h"
#include "player.h"
#include "sanctuary.h"
#include "town.h"
#include "town_list.h"

#include <iostream>

// By the size of the map and the difficulty that the player chose.
DATA_AT(0x009910c0)
static int const k_player_difficulty_percent[k_map_size_count][k_difficulty_count] =
{
	{  50, 100, 200, 400, 750 },
	{  75, 125, 225, 420, 700 },
	{  90, 150, 250, 440, 650 },
	{ 100, 200, 300, 450, 600 }
};

namespace
{
	DATA_AT(0x00a7a2a8)
	int k_map_difficulty_score_percentages[k_difficulty_count] = { 50, 75, 100, 125, 150 };
}

DATA_AT(0x00991110)
static int const k_maximum_town_score = 120;
DATA_AT(0x00991114)
static int const k_points_per_town[k_map_size_count] = { 30, 15, 10, 10 };

DATA_AT(0x00991124)
static int const k_maximum_quest_score = 96;
DATA_AT(0x00991128)
static int const k_points_per_quest[k_map_size_count] = { 48, 24, 12, 8 };

DATA_AT(0x00991138)
static int const k_maximum_artifact_score = 76;

enum t_artifact_points_column
{
	k_points_treasure,
	k_points_minor,
	k_points_major,
	k_points_relic,
	k_points_divine,
	k_points_column_count
};

DATA_AT(0x0099113c)
static int const k_artifact_points[k_map_size_count][k_points_column_count] =
{
	{ 10, 20, 40, 76, 76 },
	{  5, 10, 20, 45, 45 },
	{  1,  5, 10, 45, 45 },
	{  0,  3,  8, 30, 30 }
};

// For the level of the strongest hero. A map of the largest size with an underground
// counts as one size more.
DATA_AT(0x0099118c)
static int const k_maximum_hero_score = 76;
DATA_AT(0x00991190)
static int const k_free_hero_levels[k_map_size_count + 1] = { 3, 4, 5, 6, 7 };
DATA_AT(0x009911a4)
static int const k_points_per_hero_level[k_map_size_count + 1] = { 10, 6, 5, 3, 2 };

DATA_AT(0x009911b8)
static int const k_maximum_battle_score = 72;

DATA_AT(0x009911bc)
static int const k_maximum_wealth_score = 48;
DATA_AT(0x009911c0)
static float const k_points_per_gold[k_map_size_count] = { 0.002f, 0.001f, 0.0005f, 0.00025f };

DATA_AT(0x009911d0)
static int const k_maximum_army_score = 24;
DATA_AT(0x009911d4)
static float const k_points_per_army_value[k_map_size_count] = { 0.001f, 0.0005f, 0.00025f, 0.000125f };

// For the first periods of time; the length of a period in weeks depends on the size of the map.
DATA_AT(0x009911e4)
static int const k_time_bonus[] = { 250, 100, 50 };
DATA_AT(0x009911f0)
static unsigned int const k_weeks_per_period[k_map_size_count] = { 1, 2, 4, 6 };

static int get_artifact_value(t_artifact const& artifact, t_map_size map_size)
{
	int value = 0;

	if (artifact.get_icon() != k_artifact_none)
	{
		switch (artifact.get_level())
		{
		case k_artifact_treasure:
			value = k_artifact_points[map_size][k_points_treasure];
			break;
		case k_artifact_minor:
			value = k_artifact_points[map_size][k_points_minor];
			break;
		case k_artifact_major:
			value = k_artifact_points[map_size][k_points_major];
			break;
		case k_artifact_relic:
			value = k_artifact_points[map_size][k_points_relic];
			break;
		case k_artifact_divine:
			value = k_artifact_points[map_size][k_points_divine];
			break;
		default:
			value = 0;
		}
	}
	return value;
}

VA(0x0081b2f0, 0x270)
static void tally_army(t_creature_array const& army, t_player& player, t_map_size map_size, t_final_scores& scores)
{
	t_hero const* hero = army.get_strongest_hero();

	if (hero != NULL)
	{
		if (scores.strongest_hero == NULL || hero->get_level() > scores.strongest_hero->get_level())
		{
			scores.strongest_hero = hero;
			if (!player.is_computer())
				scores.human_player = &player;
		}
		scores.hero_name = scores.strongest_hero->get_name(false);
	}

	for (int i = 0; i < t_creature_array::k_size; i++)
	{
		t_creature_stack const& stack = army[i];

		if (stack.get_number() <= 0)
			continue;
		if (stack.get_const_hero() == NULL)
			scores.total_army_value += stack.get_number() * get_traits(stack.get_creature_type()).cost[k_gold];

		int j;
		int value;

		for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			value = get_artifact_value(stack.get_artifact(slot), map_size);
			if (value > 0)
			{
				scores.artifact_count++;
				scores.artifact_score += value;
			}
		}
		for (j = 0; j < stack.get_backpack_count(); j++)
		{
			value = get_artifact_value(stack.get_backpack_slot(j), map_size);
			if (value > 0)
			{
				scores.artifact_count++;
				scores.artifact_score += value;
			}
		}
	}
}

static void tally_player_armies(t_player& player, t_final_scores& scores, t_map_size map_size)
{
	t_army_array*          armies = player.get_armies();
	t_army_array::iterator army;

	assert(armies != NULL);
	for (army = armies->begin(); army != armies->end(); army++)
		tally_army(*army->get(), player, map_size, scores);

	t_town_list const*          towns = player.get_towns();
	t_town_list::const_iterator town;

	assert(towns != NULL);
	for (town = towns->begin(); town != towns->end(); town++)
		tally_army(*town->get(), player, map_size, scores);

	t_player::t_garrison_list const&          garrisons = player.get_garrisons();
	t_player::t_garrison_list::const_iterator garrison;

	for (garrison = garrisons.begin(); garrison != garrisons.end(); garrison++)
		tally_army(*garrison->get(), player, map_size, scores);

	t_player::t_sanctuary_list const&          sanctuaries = player.get_sanctuary_list();
	t_player::t_sanctuary_list::const_iterator sanctuary;

	for (sanctuary = sanctuaries.begin(); sanctuary != sanctuaries.end(); sanctuary++)
		tally_army(*sanctuary->get(), player, map_size, scores);

	t_caravan_set const&          caravans = player.get_caravans();
	t_caravan_set::const_iterator caravan;

	for (caravan = caravans.begin(); caravan != caravans.end(); caravan++)
		tally_army(*caravan->get(), player, map_size, scores);

	scores.town_count += player.get_towns()->size();
	scores.quests_completed += player.get_quests_completed_count();
	scores.battles_won += player.get_battles_won();
	scores.battle_score += player.get_battle_score();
}

// Evidence: the score of the towns is one expression, its product stands in a temporary in the
// game. The debug build has 6 bytes more there, one value that is stored and read again: the
// count in a variable (the points in one, or the product as a long, give the same). With the
// compiler of the Chinese edition one product, time_score * percent, still has its operands the
// other way round.
VA(0x0081ad30, 0x5b7)
void calculate_scores(t_adventure_map const& map, int team, t_final_scores& scores)
{
	t_map_size       map_size = map.get_map_size_type();
	t_difficulty     map_difficulty = map.get_map_difficulty();
	t_difficulty     player_difficulty = map.get_player_difficulty();
	t_material_array funds;
	int              i;

	scores.army_score = 0;
	scores.artifact_score = 0;
	scores.artifact_count = 0;
	scores.battles_won = 0;
	scores.battle_score = 0;
	scores.rank_creature = k_creature_none;
	scores.exploration_score = 0;
	scores.total_score = 0;
	scores.human_player = NULL;
	scores.hero_score = 0;
	scores.quest_score = 0;
	scores.quests_completed = 0;
	scores.resource_value = 0;
	scores.strongest_hero = NULL;
	scores.time_score = 0;
	scores.total_army_value = 0;
	scores.town_count = 0;
	scores.town_score = 0;
	scores.wealth_score = 0;
	scores.days = map.get_day();
	funds -= get_initial_budget(player_difficulty);

	for (i = 0; i < map.get_player_count(); i++)
	{
		t_player& player = map.get_player(i);

		if (!player.is_computer())
			scores.human_player = &player;
		if (player.get_team() == team)
		{
			tally_player_armies(player, scores, map_size);
			funds += player.get_funds();
		}
	}

	scores.player_difficulty_percent = k_player_difficulty_percent[map_size][player_difficulty];

	int town_count = scores.town_count;

	scores.town_score = std::_cpp_min(town_count * k_points_per_town[map_size], k_maximum_town_score);
	scores.army_score = scores.total_army_value * k_points_per_army_value[map_size];
	scores.army_score = std::_cpp_min(scores.army_score, k_maximum_army_score);
	scores.quest_score = std::_cpp_min(scores.quests_completed * k_points_per_quest[map_size], k_maximum_quest_score);
	scores.artifact_score = std::_cpp_min(scores.artifact_score, k_maximum_artifact_score);
	if (scores.strongest_hero != NULL)
	{
		int size;

		if (map_size == k_map_size_extra_large && map.get_num_levels() > 1)
			size = map_size + 1;
		else
			size = map_size;

		int levels = scores.strongest_hero->get_level() - k_free_hero_levels[size];

		if (levels > 0)
			scores.hero_score = std::_cpp_min(levels * k_points_per_hero_level[size], k_maximum_hero_score);
	}
	scores.battle_score = std::_cpp_min(scores.battle_score, k_maximum_battle_score);

	int value = 0;

	value += funds[k_gold];
	for (i = 1; i < k_material_count; i++)
		value += funds[i] * k_material_value[i] / 2;
	if (value < 0)
		value = 0;
	scores.resource_value = value;
	scores.wealth_score = std::_cpp_min(int(value * k_points_per_gold[map_size]), k_maximum_wealth_score);
	scores.percent_explored = map.get_percent_explored(team);
	scores.exploration_score = scores.percent_explored * 12.0f;
	scores.map_difficulty_percent = k_map_difficulty_score_percentages[map_difficulty];

	// The points for the time begin with the percent of the player's difficulty. The first periods
	// add to them, the late ones take a part away. Then comes the percent of the map's difficulty.
	//
	//      period     0      1      2    3 .. 7    8     9    10   ..   20    21 and later
	//              +------+------+-----+--------+-----+-----+-----+----+-----+-------------
	//      points  | +250 | +100 | +50 |  same  | 95% | 90% | 85% | .. | 35% | 30%
	//              +------+------+-----+--------+-----+-----+-----+----+-----+-------------
	//
	// A period has 1, 2, 4 or 6 weeks by the size of the map.
	int          weeks = map.get_day() / k_days_in_week;
	unsigned int period = weeks / k_weeks_per_period[map_size];

	scores.time_score = scores.player_difficulty_percent;
	if (period < ELEMENTS_OF(k_time_bonus))
		scores.time_score += k_time_bonus[period];
	else if (period + 1 > 8)
	{
		// Each period after the eighth takes 5 percent away, until 30 are left.
		int percent = 100 - (period + 1 - 8) * 5;

		if (percent < 30)
			percent = 30;
		scores.time_score = scores.time_score * percent / 100;
	}
	scores.time_score = scores.time_score * scores.map_difficulty_percent / 100;
	scores.total_score = scores.time_score;
	scores.total_score += scores.battle_score;
	scores.total_score += scores.quest_score;
	scores.total_score += scores.wealth_score;
	scores.total_score += scores.exploration_score;
	scores.total_score += scores.army_score;
	scores.total_score += scores.artifact_score;
	scores.total_score += scores.hero_score;
	scores.total_score += scores.town_score;
	if (scores.total_score < 0)
		scores.total_score = 0;
	scores.rank_creature = get_rank_creature(scores.total_score, k_max_scenario_score);
	// Retail bug: the rank stays, so a cheater has no points and the creature of
	// the score without them.
	if (map.is_cheater())
	{
		scores.army_score = 0;
		scores.artifact_score = 0;
		scores.battle_score = 0;
		scores.exploration_score = 0;
		scores.total_score = 0;
		scores.hero_score = 0;
		scores.quest_score = 0;
		scores.time_score = 0;
		scores.town_score = 0;
		scores.wealth_score = 0;
	}
}

namespace
{

	struct t_compare_creature_values
	{
		VA(0x0081b930, 0x42)
		bool operator()(t_creature_type left, t_creature_type right) const
		{
			t_creature_traits const& left_traits = get_traits(left);
			t_creature_traits const& right_traits = get_traits(right);

			int left_value = left_traits.experience;
			int right_value = right_traits.experience;

			if (left_value != right_value)
				return left_value < right_value;
			return left < right;
		}
	};

}

VA(0x0081b560, 0x1da)
t_creature_type get_rank_creature(int score, int max_score)
{
	static std::vector<t_creature_type> creatures;
	static bool                         is_sorted = false;

	if (!is_sorted)
	{
		int expansion = get_installed_expansion();

		creatures.reserve(k_creature_count);
		for (t_creature_type type = t_creature_type(0); type < k_creature_count; enum_incr(type))
		{
			if (get_traits(type).expansion <= expansion)
				creatures.push_back(type);
		}
		std::sort(creatures.begin(), creatures.end(), t_compare_creature_values());
		is_sorted = true;
	}

	int index = ((creatures.size() - 1) * score + (max_score >> 1)) / max_score;

	if (index >= creatures.size())
		index = creatures.size() - 1;
	if (index < 0)
		index = 0;
	return creatures[index];
}
