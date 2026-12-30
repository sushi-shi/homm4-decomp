#include "precompiled.h"

#include "player.h"

#include "adv_dwelling.h"
#include "adventure_enemy_marker.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "ai_value.h"
#include "army.h"
#include "army_array.h"
#include "artifact_properties.h"
#include "building_traits.h"
#include "caravan.h"
#include "creature_traits.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "function_handler.h"
#include "handler.h"
#include "hero.h"
#include "material_names.h"
#include "mine.h"
#include "network_manager.h"
#include "network_message.h"
#include "production_option.h"
#include "quest_origin_site.h"
#include "random.h"
#include "replace_keywords.h"
#include "sanctuary.h"
#include "streambuf_bitset.h"
#include "streambuf_operators.h"
#include "town.h"
#include "town_list.h"

#include <algorithm>
#include "debug_message.h"
#include <limits>
#include <string.h>

DATA_AT(0x00ac1400)
extern t_external_string const k_player_income_text("player_income.text");

static int const k_replay_shroud_block_size = 2000;
static int const k_replay_terrain_block_size = 8000;

// The tables of k_initial_budget, in the order of is_computer. The names are ours.
enum
{
	k_human_budget,
	k_computer_budget,
	k_budget_count
};

// What a player starts with.
DATA_AT(0x0098e9e8)
static int const k_initial_budget[k_budget_count][k_difficulty_count][k_material_count] =
{
	{
		{ 20000, 20, 20, 10, 10, 10, 10 },
		{ 15000, 15, 15,  7,  7,  7,  7 },
		{ 10000, 10, 10,  5,  5,  5,  5 },
		{  5000, 10, 10,  5,  5,  5,  5 },
		{     0, 10, 10,  5,  5,  5,  5 }
	},
	{
		{     0, 10, 10,  5,  5,  5,  5 },
		{  5000, 10, 10,  5,  5,  5,  5 },
		{ 10000, 10, 10,  5,  5,  5,  5 },
		{ 15000, 15, 15,  7,  7,  7,  7 },
		{ 20000, 20, 20, 10, 10, 10, 10 }
	}
};

namespace
{
	void add_creature_stacks_to_set(t_creature_array& army, t_player::t_creature_stack_set& stacks)
	{
		int i;

		for (i = 0; i < t_creature_array::k_size; i++)
		{
			if (army[i].get_number() > 0)
				stacks.insert(&army[i]);
		}
	}
}

VA(0x007df600, 0x48)
t_material_array get_initial_budget(t_difficulty difficulty)
{
	t_material_array result;
	int              i;

	for (i = 0; i < k_material_count; i++)
		result[i] = k_initial_budget[k_human_budget][difficulty][i];
	return result;
}

VA(0x007df650, 0x22d)
t_player::t_player(t_adventure_map* map)
	: m_map(map),
	  m_computer(false),
	  m_replay_shroud(k_replay_shroud_block_size),
	  m_replay_terrain(k_replay_terrain_block_size),
	  m_team(0)
{
	common_construct();
}

VA(0x007dfb10, 0x235)
t_player::t_player(t_adventure_map* map, bool is_computer, int team)
	: m_map(map),
	  m_computer(is_computer),
	  m_replay_shroud(k_replay_shroud_block_size),
	  m_replay_terrain(k_replay_terrain_block_size),
	  m_team(team)
{
	common_construct();
}

VA(0x007dfd50, 0x281)
void t_player::common_construct()
{
	int i;

	m_local = true;
	m_lighthouse_count = 0;
	m_network_id = k_no_network_player;
	m_armies = new t_army_array;
	m_graveyards = new t_army_array;
	m_towns = new t_town_list;
	m_alignment = k_town_none;
	m_color = random(k_max_players);
	m_has_max_level = false;
	m_has_password = false;
	m_max_level = std::numeric_limits<unsigned short>::max();
	for (i = 0; i < k_key_count; i++)
		m_keys[i] = false;
	for (i = 0; i < k_obelisk_color_count; i++)
		m_obelisk_counts[i] = 0;
	m_quests_completed = 0;
	m_battle_score = 0;
	m_battles_won = 0;
	m_ai_importance = k_ai_importance_normal;
	m_eliminated = false;
	m_force_elimination = false;
	m_can_be_human = false;
	m_last_event_tick = 0;
}

VA(0x007e00d0, 0x15f)
void t_player::add(t_caravan* caravan)
{
#ifndef NDEBUG
	t_caravan_set::iterator i;

	for (i = m_caravans.begin(); i != m_caravans.end(); i++)
	{
		assert(caravan != *i);
		assert((*i)->get_owner() == this);
	}
	assert(caravan->get_owner() == this);
#endif
	m_caravans.insert(caravan);
}

VA(0x007e0230, 0x158)
void t_player::add(t_adv_dwelling* dwelling)
{
#ifndef NDEBUG
	std::list<t_counted_ptr<t_adv_dwelling> >::iterator j;

	for (j = m_dwellings.begin(); j != m_dwellings.end(); j++)
	{
		assert(dwelling != *j);
		assert((*j)->get_owner() == this);
	}
	assert(dwelling->get_owner() == this);
#endif
	std::list<t_counted_ptr<t_adv_dwelling> >::reverse_iterator i;

	for (i = m_dwellings.rbegin(); i != m_dwellings.rend(); i++)
	{
		if ((*i)->get_global_id() < dwelling->get_global_id())
		{
			m_dwellings.insert(i.base(), dwelling);
			return;
		}
	}
	m_dwellings.push_front(dwelling);
}

VA(0x007e0390, 0x163)
void t_player::add_army(t_army* army)
{
#ifndef NDEBUG
	t_army_array::iterator j;

	assert(!army->is_graveyard());
	for (j = m_armies->begin(); j != m_armies->end(); j++)
	{
		assert(army != *j);
		assert((*j)->get_owner() == this);
	}
	assert(army->get_owner() == this);
#endif
	t_army_array::reverse_iterator i;

	for (i = m_armies->rbegin(); i != m_armies->rend(); i++)
	{
		if ((*i)->get_global_id() < army->get_global_id())
		{
			m_armies->insert(i.base(), army);
			return;
		}
	}
	m_armies->insert(m_armies->begin(), army);
}

VA(0x007e0500, 0x16c)
void t_player::add_graveyard(t_army* graveyard)
{
#ifndef NDEBUG
	t_army_array::iterator j;

	assert(graveyard->is_graveyard());
	for (j = m_graveyards->begin(); j != m_graveyards->end(); j++)
	{
		assert(graveyard != *j);
		assert((*j)->get_owner() == this);
	}
	assert(graveyard->get_owner() == this);
#endif
	t_army_array::reverse_iterator i;

	for (i = m_graveyards->rbegin(); i != m_graveyards->rend(); i++)
	{
		if ((*i)->get_global_id() < graveyard->get_global_id())
		{
			m_graveyards->insert(i.base(), graveyard);
			return;
		}
	}
	m_graveyards->insert(m_graveyards->begin(), graveyard);
}

VA(0x007e0670, 0x158)
void t_player::add(t_sanctuary* sanctuary)
{
	t_sanctuary_list::reverse_iterator i;

	for (i = m_sanctuaries.rbegin(); i != m_sanctuaries.rend(); i++)
	{
		if ((*i)->get_global_id() < sanctuary->get_global_id())
		{
			m_sanctuaries.insert(i.base(), sanctuary);
			return;
		}
	}
	m_sanctuaries.push_front(sanctuary);
}

VA(0x007e07d0, 0x158)
void t_player::add_garrison(t_ownable_garrisonable_adv_object* garrison)
{
#ifndef NDEBUG
	t_garrison_list::iterator j;

	for (j = m_garrisons.begin(); j != m_garrisons.end(); j++)
	{
		assert(garrison != *j);
		assert((*j)->get_owner() == this);
	}
	assert(garrison->get_owner() == this);
#endif
	t_garrison_list::reverse_iterator i;

	for (i = m_garrisons.rbegin(); i != m_garrisons.rend(); i++)
	{
		if ((*i)->get_global_id() < garrison->get_global_id())
		{
			m_garrisons.insert(i.base(), garrison);
			return;
		}
	}
	m_garrisons.push_front(garrison);
}

VA(0x007e0930, 0xef)
void t_player::add(t_quest_origin_site* site)
{
	std::vector<t_counted_ptr<t_quest_origin_site> >::reverse_iterator i;

	for (i = m_quest_origin_sites.rbegin(); i != m_quest_origin_sites.rend(); i++)
	{
		if ((*i)->get_global_id() < site->get_global_id())
		{
			m_quest_origin_sites.insert(i.base(), site);
			return;
		}
	}
	m_quest_origin_sites.insert(m_quest_origin_sites.begin(), site);
}

VA(0x007e0a20, 0xef)
void t_player::add_object(t_adventure_object* object)
{
#ifndef NDEBUG
	std::vector<t_counted_ptr<t_adventure_object> >::iterator j;

	for (j = m_objects.begin(); j != m_objects.end(); j++)
	{
		assert(object != *j);
		assert((*j)->get_owner() == this);
	}
	assert(object->get_owner() == this);
#endif
	std::vector<t_counted_ptr<t_adventure_object> >::reverse_iterator i;

	for (i = m_objects.rbegin(); i != m_objects.rend(); i++)
	{
		if ((*i)->get_global_id() < object->get_global_id())
		{
			m_objects.insert(i.base(), object);
			return;
		}
	}
	m_objects.insert(m_objects.begin(), object);
}

VA(0x007e0b10, 0x14b)
void t_player::add_town(t_town* town)
{
#ifndef NDEBUG
	t_town_list::iterator j;

	for (j = m_towns->begin(); j != m_towns->end(); j++)
	{
		assert(town != *j);
		assert((*j)->get_owner() == this);
	}
	assert(town->get_owner() == this);
#endif
	t_town_list::reverse_iterator i;

	for (i = m_towns->rbegin(); i != m_towns->rend(); i++)
	{
		if ((*i)->get_global_id() < town->get_global_id())
		{
			m_towns->insert(i.base(), town);
			return;
		}
	}
	m_towns->insert(m_towns->begin(), town);
}

VA(0x007e0c60, 0xef)
void t_player::add(t_mine* mine)
{
#ifndef NDEBUG
	std::vector<t_counted_ptr<t_mine> >::iterator j;

	for (j = m_mines.begin(); j != m_mines.end(); j++)
	{
		assert(mine != *j);
		assert((*j)->get_owner() == this);
	}
	assert(mine->get_owner() == this);
#endif
	std::vector<t_counted_ptr<t_mine> >::reverse_iterator i;

	for (i = m_mines.rbegin(); i != m_mines.rend(); i++)
	{
		if ((*i)->get_global_id() < mine->get_global_id())
		{
			m_mines.insert(i.base(), mine);
			return;
		}
	}
	m_mines.insert(m_mines.begin(), mine);
}

// All that belongs to the player, for the choice of those who go on to the next map of a campaign.
//
// Retail bug: the sanctuaries are missing. So a hero who is in one when a map is won does not go
// along to the next.
VA(0x007e0d50, 0x298)
t_player::t_creature_stack_set t_player::build_creature_stack_set() const
{
	t_creature_stack_set   stacks;
	t_army_array::iterator army;
	t_army_array::iterator army_end;
	t_town_list::iterator  town;
	t_town_list::iterator  town_end;

	army_end = m_armies->end();
	for (army = m_armies->begin(); army != army_end; army++)
		add_creature_stacks_to_set(**army, stacks);
	army_end = m_graveyards->end();
	for (army = m_graveyards->begin(); army != army_end; army++)
		add_creature_stacks_to_set(**army, stacks);
	town_end = m_towns->end();
	for (town = m_towns->begin(); town != town_end; town++)
		add_creature_stacks_to_set(**town, stacks);

	t_garrison_list::const_iterator garrison_end = m_garrisons.end();

	for (t_garrison_list::const_iterator garrison = m_garrisons.begin(); garrison != garrison_end; ++garrison)
		add_creature_stacks_to_set(**garrison, stacks);

	t_caravan_set::const_iterator caravan_end = m_caravans.end();

	for (t_caravan_set::const_iterator caravan = m_caravans.begin(); caravan != caravan_end; ++caravan)
		add_creature_stacks_to_set(**caravan, stacks);
	return stacks;
}

VA(0x007e0ff0, 0x11)
void t_player::clear_max_level()
{
	m_has_max_level = false;
	m_max_level = std::numeric_limits<unsigned short>::max();
}

VA(0x007e1010, 0x4)
t_army_array* t_player::get_armies()
{
	return m_armies;
}

t_army_array const* t_player::get_armies() const
{
	return m_armies;
}

VA(0x007e1020, 0x7)
t_town_list* t_player::get_towns()
{
	return m_towns;
}

VA(0x007e1030, 0x4f)
void t_player::initialize(bool is_computer, t_difficulty difficulty)
{
	int i;

	// k_initial_budget: gold, then wood and ore, then each of the other four:
	//
	//                     novice       intermediate  advanced     expert       champion
	//     a player        20000 20 10  15000 15  7   10000 10  5   5000 10  5      0 10  5
	//     the computer        0 10  5   5000 10  5   10000 10  5  15000 15  7  20000 20 10
	for (i = 0; i < k_material_count; i++)
		m_funds[i] = k_initial_budget[is_computer][difficulty][i];
	for (i = 0; i < k_key_count; i++)
		m_keys[i] = false;
}

VA(0x007e1080, 0x17)
void t_player::record_replay_shroud()
{
	m_map->record_replay_shroud(m_replay_terrain, m_replay_shroud);
}

VA(0x007e10a0, 0x12)
void t_player::set_key(int color, bool has_key)
{
	assert(color < k_key_count);
	m_keys[color] = has_key;
}

VA(0x007e10c0, 0xe)
bool t_player::has_key(int color) const
{
	assert(color < k_key_count);
	return m_keys[color];
}

VA(0x007e10d0, 0xe)
int t_player::get_obelisk_count(t_obelisk_color color) const
{
	return m_obelisk_counts[color];
}

VA(0x007e10e0, 0xe)
void t_player::inc_obelisk_count(t_obelisk_color color)
{
	m_obelisk_counts[color]++;
}

static void add_creature_array_income(t_creature_array const& army, t_material_array& income, int day)
{
	int i;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		if (army[i].get_number() == 0)
			continue;
		army[i].get_income(day, income);
	}
}

// Retail bug: this leaves out what the heroes and peasants in towns, caravans and sanctuaries bring
// in, and the interest of a treasury, though the player gets it on each day. So the kingdom window
// shows too little while a hero with Estates governs a town, and the share that a computer player
// gets or loses by the difficulty is worked out without it.
VA(0x007e10f0, 0x163)
t_material_array t_player::get_income(int day) const
{
	t_material_array income;
	int              i;

	for (i = 0; i < k_material_count; i++)
		income[i] = 0;
	for (i = 0; i < m_mines.size(); i++)
		income[m_mines[i]->get_major_subtype()] += m_mines[i]->get_production();

	t_town_list::iterator town;

	for (town = m_towns->begin(); town != m_towns->end(); town++)
		income[k_gold] += (*town)->get_gold_production();
	for (i = 0; i < m_armies->size(); i++)
	{
		t_army*                 army = (*m_armies)[i].get();
		t_creature_array const& creatures = army->get_creatures();

		add_creature_array_income(creatures, income, day);
	}

	t_garrison_list::const_iterator garrison;

	for (garrison = m_garrisons.begin(); garrison != m_garrisons.end(); garrison++)
		add_creature_array_income(**garrison, income, day);
	return income;
}

// The text that the kingdom window shows for a material: what mines, towns, creatures and
// garrisons bring in a day. The creatures and heroes in towns are missing here too.
VA(0x007e1260, 0x7cc)
void t_player::get_income_text(int day, int material, std::string& text)
{
	t_material_array town_income;
	t_material_array creature_income;
	t_material_array garrison_income;
	int              i;

	for (i = 0; i < k_material_count; i++)
	{
		creature_income[i] = 0;
		garrison_income[i] = 0;
	}
	text = replace_keywords(k_player_income_text, "%material", k_material_name[material]);

	int mine_income = 0;

	for (i = 0; i < m_mines.size(); i++)
	{
		if (m_mines[i]->get_major_subtype() == material)
			mine_income += m_mines[i]->get_production();
	}
	text = replace_keywords(text.c_str(), "%mine_income", format_string("%d\n", mine_income));

	t_town_list::iterator town;

	for (town = m_towns->begin(); town != m_towns->end(); town++)
		town_income[k_gold] += (*town)->get_gold_production();
	text = replace_keywords(text.c_str(), "%town_income", format_string("%d\n", town_income[material]));
	for (i = 0; i < m_armies->size(); i++)
	{
		t_army*                 army = (*m_armies)[i].get();
		t_creature_array const& creatures = army->get_creatures();

		add_creature_array_income(creatures, creature_income, day);
	}
	text = replace_keywords(text.c_str(), "%creature_income", format_string("%d\n", creature_income[material]));

	t_garrison_list::const_iterator garrison;

	for (garrison = m_garrisons.begin(); garrison != m_garrisons.end(); garrison++)
		add_creature_array_income(**garrison, garrison_income, day);
	text = replace_keywords(text.c_str(), "%garrison_income", format_string("%d", garrison_income[material]));
}

VA(0x007e1a30, 0x40)
bool t_player::gets_global_grail_effects(t_town_type town_type) const
{
	t_town_list::const_iterator i;

	for (i = m_towns->begin(); i != m_towns->end(); i++)
	{
		if ((*i)->get_type() == town_type && (*i)->has(k_building_grail))
			return true;
	}
	return false;
}

VA(0x007e1a70, 0x27)
bool t_player::can_create_army() const
{
	return m_armies->size() < k_max_army_count;
}

VA(0x007e1aa0, 0x81)
void t_player::remove(t_adv_dwelling* dwelling)
{
	std::list<t_counted_ptr<t_adv_dwelling> >::iterator i = std::find(m_dwellings.begin(), m_dwellings.end(),
	                                                                  t_counted_ptr<t_adv_dwelling>(dwelling));
	if (i == m_dwellings.end())
	{
		assert(false);
		return;
	}
	m_dwellings.erase(i);
}

VA(0x007e1b30, 0xc6)
void t_player::remove_object(t_adventure_object* object)
{
	std::vector<t_counted_ptr<t_adventure_object> >::iterator i;

	i = std::find(m_objects.begin(), m_objects.end(), t_counted_ptr<t_adventure_object>(object));
	if (i == m_objects.end())
	{
		assert(false);
		return;
	}
	m_objects.erase(i);
}

VA(0x007e1c00, 0xda)
void t_player::remove_army(t_army* army)
{
	t_army_array::iterator i;

	i = std::find(m_armies->begin(), m_armies->end(), t_counted_ptr<t_army>(army));
	if (i == m_armies->end())
	{
		assert(false);
		return;
	}
	m_armies->erase(i);
}

VA(0x007e1ce0, 0xe0)
void t_player::remove_graveyard(t_army* graveyard)
{
	t_army_array::iterator i;

	i = std::find(m_graveyards->begin(), m_graveyards->end(), t_counted_ptr<t_army>(graveyard));
	if (i == m_graveyards->end())
	{
		assert(false);
		return;
	}
	m_graveyards->erase(i);
}

VA(0x007e1dc0, 0xe0)
void t_player::remove(t_caravan* caravan)
{
	t_caravan_set::iterator i;

	i = m_caravans.find(caravan);
	while (i != m_caravans.end() && (*i).get() != caravan)
		i++;
	if (i == m_caravans.end())
	{
		assert(false);
		return;
	}
	m_caravans.erase(i);
}

VA(0x007e1ea0, 0xc6)
void t_player::remove(t_mine* mine)
{
	std::vector<t_counted_ptr<t_mine> >::iterator i;

	i = std::find(m_mines.begin(), m_mines.end(), t_counted_ptr<t_mine>(mine));
	if (i == m_mines.end())
	{
		assert(false);
		return;
	}
	m_mines.erase(i);
}

VA(0x007e1f70, 0x81)
void t_player::remove_garrison(t_ownable_garrisonable_adv_object* garrison)
{
	t_garrison_list::iterator i = std::find(m_garrisons.begin(), m_garrisons.end(),
	                                        t_counted_ptr<t_ownable_garrisonable_adv_object>(garrison));
	if (i == m_garrisons.end())
	{
		assert(false);
		return;
	}
	m_garrisons.erase(i);
}

VA(0x007e2000, 0xce)
void t_player::remove_town(t_town* town)
{
	t_town_list::iterator i;

	i = std::find(m_towns->begin(), m_towns->end(), t_counted_ptr<t_town>(town));
	if (i == m_towns->end())
	{
		assert(false);
		return;
	}
	m_towns->erase(i);
}

VA(0x007e20d0, 0xc6)
void t_player::remove(t_quest_origin_site* site)
{
	std::vector<t_counted_ptr<t_quest_origin_site> >::iterator i;

	i = std::find(m_quest_origin_sites.begin(), m_quest_origin_sites.end(), t_counted_ptr<t_quest_origin_site>(site));
	if (i == m_quest_origin_sites.end())
	{
		assert(false);
		return;
	}
	m_quest_origin_sites.erase(i);
}

VA(0x007e21a0, 0x33)
void t_player::mark_visibility(int player_number, t_map_segment_overlay<t_tile_visibility_data>& overlay) const
{
	std::vector<t_counted_ptr<t_adventure_object> >::const_iterator i;
	std::vector<t_counted_ptr<t_adventure_object> >::const_iterator end = m_objects.end();

	for (i = m_objects.begin(); i != end; i++)
		(*i)->mark_visibility(player_number, overlay);
}

// The versions of a player in a saved game, by what came with them.
static int const k_version_with_keys = 3;
static int const k_version_with_obelisks = 4;
static int const k_version_with_max_level = 5;
static int const k_version_with_network_id = 6;
static int const k_version_with_ai_importance = 7;
static int const k_version_with_elimination = 8;
static int const k_version_with_town_boosters = 9;
static int const k_version_with_can_be_human = 10;
static int const k_version_with_replay = 11;
static int const k_version_with_password = 12;
static int const k_version = k_version_with_password;

// Retail bug: the points for battles, the number of battles won and that of quests
// completed are not saved. So the score at the end of a game counts only those that came
// after it was loaded last.
VA(0x007e21e0, 0x41f)
bool t_player::write(std::streambuf& stream) const
{
	put<unsigned short>(stream, k_version);
	write_string16(stream, m_name);
	put<unsigned char>(stream, m_color);
	put<unsigned char>(stream, m_alignment);
	put(stream, m_computer);
	::write(stream, &m_funds, sizeof(m_funds));
	put<unsigned char>(stream, m_team);

	int i;

	for (i = 0; i < k_key_count; i++)
		put(stream, m_keys[i]);
	for (i = 0; i < k_obelisk_color_count; i++)
		put<unsigned char>(stream, m_obelisk_counts[i]);
	put(stream, m_has_max_level);
	if (m_has_max_level)
		put(stream, m_max_level);
	put(stream, m_network_id);
	put<unsigned char>(stream, m_ai_importance);
	put(stream, m_eliminated);
	put(stream, m_force_elimination);
	put_bitset(stream, m_seen_town_boosters);
	put(stream, m_can_be_human);
	put(stream, m_last_event_tick);
	if (!m_replay_shroud.write(stream) || !m_replay_terrain.write(stream))
		return false;
	put(stream, m_has_password);
	if (m_has_password && !write_string16(stream, m_password))
		return false;
	return true;
}

// Evidence: up to version 9 the debug build has the same calls and sizes. The Mac version
// (0x406420) tests in the same order. The `else` in front of the test for the name is chosen,
// not proven. Complete and 2.2 want the function at least 1 dearer than without it, and braces
// round the statements of the tests do that as well; the Chinese edition and the debug build
// fit all three.
VA(0x007e2600, 0x63d)
bool t_player::read(std::streambuf& stream, int map_version)
{
	int version;
	int i;

	if (map_version > 0)
		version = get<unsigned short>(stream);
	else
		version = 0;
	if (version > k_version)
		return false;
	else if (version > 1)
		read_string16(stream, m_name);
	if (version > 0)
	{
		m_color = t_player_color(get<unsigned char>(stream));
		m_alignment = t_town_type(get<unsigned char>(stream));
	}
	else
		m_alignment = get<t_town_type>(stream);
	m_computer = get<bool>(stream);
	m_funds.read(stream);
	m_team = get<unsigned char>(stream);
	if (version < k_version_with_keys)
	{
		for (i = 0; i < k_key_count; i++)
			m_keys[i] = false;
	}
	else
	{
		for (i = 0; i < k_key_count; i++)
			m_keys[i] = get<bool>(stream);
	}
	if (version < k_version_with_obelisks)
	{
		for (i = 0; i < k_obelisk_color_count; i++)
			m_obelisk_counts[i] = 0;
	}
	else
	{
		for (i = 0; i < k_obelisk_color_count; i++)
			m_obelisk_counts[i] = get<unsigned char>(stream);
	}
	if (version < k_version_with_max_level)
	{
		m_has_max_level = false;
		m_max_level = std::numeric_limits<unsigned short>::max();
	}
	else
	{
		m_has_max_level = get<bool>(stream);
		if (m_has_max_level)
			m_max_level = get<unsigned short>(stream);
		else
			m_max_level = std::numeric_limits<unsigned short>::max();
	}
	if (version >= k_version_with_network_id)
		m_network_id = get<unsigned long>(stream);
	if (version < k_version_with_ai_importance)
		m_ai_importance = k_ai_importance_normal;
	else
		m_ai_importance = t_ai_importance(get<unsigned char>(stream));
	if (version < k_version_with_elimination)
	{
		m_eliminated = false;
		m_force_elimination = false;
	}
	else
	{
		m_eliminated = get<bool>(stream);
		m_force_elimination = get<bool>(stream);
	}
	if (version < k_version_with_town_boosters)
		m_seen_town_boosters.reset();
	else
		m_seen_town_boosters = get_bitset<k_town_building_count>(stream);
	if (version < k_version_with_can_be_human)
		m_can_be_human = false;
	else
		m_can_be_human = get<bool>(stream);
	if (version < k_version_with_replay)
	{
		m_last_event_tick = m_map->get_event_tick();
		m_map->record_replay_shroud(m_replay_terrain, m_replay_shroud);
	}
	else
	{
		m_last_event_tick = get<unsigned int>(stream);
		if (!m_replay_shroud.read(stream) || !m_replay_terrain.read(stream))
			return false;
	}
	if (version < k_version_with_password)
	{
		m_has_password = false;
		m_password = "";
	}
	else
	{
		m_has_password = get<bool>(stream);
		if (m_has_password)
		{
			if (!read_string16(stream, m_password))
				return false;
		}
	}
	return true;
}

VA(0x007e2c40, 0xd7)
bool t_player::has_lost() const
{
	if (m_eliminated || m_force_elimination)
		return true;
	if (!m_towns->empty() || !m_caravans.empty())
		return false;

	t_army_array::iterator army;

	for (army = m_armies->begin(); army != m_armies->end(); army++)
	{
		if ((*army)->is_alive())
			return false;
	}

	t_sanctuary_list::const_iterator sanctuary;

	for (sanctuary = m_sanctuaries.begin(); sanctuary != m_sanctuaries.end(); sanctuary++)
	{
		if ((**sanctuary).is_alive())
			return false;
	}

	t_garrison_list::const_iterator garrison;

	for (garrison = m_garrisons.begin(); garrison != m_garrisons.end(); garrison++)
	{
		if ((*garrison)->can_remove_garrison() && (*garrison)->is_alive())
			return false;
	}
	return true;
}

VA(0x007e2d20, 0x7)
bool t_player::is_eliminated() const
{
	return m_eliminated;
}

VA(0x007e2d30, 0x4b)
int t_player::get_magic_dampener_bonus() const
{
	t_town_list::const_iterator i;
	int                         result = 0;

	for (i = m_towns->begin(); i != m_towns->end(); i++)
	{
		if ((*i)->has(k_building_magic_dampener))
			result += (100 - result) / 10;
	}
	return result;
}

VA(0x007e2d80, 0x2d)
int t_player::get_necromancy_amplifier_bonus() const
{
	t_town_list::const_iterator i;
	int                         result = 0;

	for (i = m_towns->begin(); i != m_towns->end(); i++)
	{
		if ((*i)->has(k_building_necromancy_amplifier))
			result += 10;
	}
	return result;
}

VA(0x007e2db0, 0x30)
void t_player::force_garrison_visits()
{
	t_town_list::iterator i;

	for (i = m_towns->begin(); i != m_towns->end(); i++)
		(*i)->visit_town(*i);
}

VA(0x007e2de0, 0xeb)
int t_player::get_total_army_experience() const
{
	int result = 0;
	int i;

	for (i = 0; i < m_armies->size(); i++)
	{
		t_army*                 army = (*m_armies)[i].get();
		t_creature_array const& creatures = army->get_creatures();

		result += creatures.get_experience_value();
	}

	t_town_list::iterator town;

	for (town = m_towns->begin(); town != m_towns->end(); town++)
	{
		t_creature_array const& creatures = (*town)->get_garrison();

		result += creatures.get_experience_value();
	}

	t_garrison_list::const_iterator garrison;

	for (garrison = m_garrisons.begin(); garrison != m_garrisons.end(); garrison++)
		result += (*garrison)->get_experience_value();
	for (i = 0; i < m_objects.size(); i++)
	{
		t_sanctuary* sanctuary = dynamic_cast<t_sanctuary*>(m_objects[i].get());

		if (sanctuary != NULL)
			result += sanctuary->get_experience_value();
	}
	return result;
}

VA(0x007e2ed0, 0x7)
t_player::t_garrison_list const& t_player::get_garrisons() const
{
	return m_garrisons;
}

// For ai_calculate_reserved_funds: the income of no day counts. The name is ours.
static int const k_no_day = -1;

VA(0x007e2ee0, 0x19b)
void t_player::ai_start_turn(t_adventure_map& map)
{
	std::fill(m_weekly_creature_growth, m_weekly_creature_growth + k_creature_level_count, 0);

	int  town_count = m_towns->size();
	bool has_might_grail = gets_global_grail_effects(k_town_might);
	int  i;

	t_town_building building;

	for (i = 0; i < town_count; i++)
	{
		t_town const& town = *(*m_towns)[i];
		t_town_type   type = town.get_type();

		for (building = k_building_dwelling_1; building <= k_building_dwelling_8; enum_incr(building))
		{
			if (town.has(building))
			{
				t_creature_type          creature = get_traits(type, building).creature;
				t_creature_traits const& traits = get_traits(creature);
				// Retail bug: the bonus is at most 50 percent, so the division gives 0 and the
				// computer does not count a noble.
				float                    factor = 1.0f + town.get_nobility_bonus() / 100;

				if (town.has(k_building_breeding_pit))
					factor += 0.5;
				if (town.has(k_building_grail) && town.get_type() == k_town_might)
					factor += 1.0;
				else if (has_might_grail)
					factor += 0.25;
				// Retail bug: the level counts from 1 here, and from 0 where the value is asked
				// for. That of level 4 goes behind the array, into bytes that nothing uses. Nothing
				// comes of it: only the artifacts of Legion ask, and they were cut.
				m_weekly_creature_growth[traits.level] += factor * (traits.growth * traits.experience);
			}
		}
	}
	ai_calculate_artifact_values();
	ai_calculate_resource_demand(map.get_day());
	ai_calculate_reserved_funds(k_no_day);
}

// Evidence: calls and size of the debug build, but for 3 bytes (its new_option lies 4 bytes
// further down in the frame).
VA(0x007e3080, 0x3b9)
void t_player::ai_calculate_resource_demand(int day)
{
	t_material_array                           demand;
	std::vector<t_production_option>           options;
	std::vector<t_production_option>::iterator option;
	t_town_list::iterator                      i = m_towns->begin();
	t_town_list::iterator                      end = m_towns->end();
	t_town_building                            building;
	int                                        material;
	// Chosen for the match, not proven: the debug build has 4 bytes in its frame here that nothing
	// reads; the name is ours.
	int                                        count;

	while (i != end)
	{
		t_counted_ptr<t_town> town = *i++;

		for (building = t_town_building(0); building < k_town_building_count; enum_incr(building))
		{
			if (town->has(building))
			{
				if (building >= k_building_dwelling_1 && building <= k_building_dwelling_8)
				{
					t_building_traits const& traits = get_traits(town->get_type(), building);
					int                      dwelling = building - k_building_dwelling_1;
					int                      count = town->get_population(dwelling);
					t_creature_type          type = traits.creature;

					option = std::find_if(options.begin(), options.end(), t_find_production_type(type));
					if (option == options.end())
					{
						t_creature_traits const& creature = get_traits(type);
						t_production_option      new_option;

						new_option.type = type;
						new_option.count = count;
						new_option.value = creature.experience;
						new_option.total_value = new_option.value * count;
						new_option.cost = creature.cost;
						options.push_back(new_option);
					}
					else
					{
						t_production_option& old_option = *option;

						old_option.count += count;
						old_option.total_value += old_option.value * count;
					}
				}
			}
			else if (town->can_build(building))
			{
				t_building_traits const& traits = get_traits(town->get_type(), building);
				t_material_array const&  cost = traits.cost;

				for (int index = 0; index < k_material_count; index++)
				{
					int old_demand = demand[index];
					int new_demand = cost[index];

					demand[index] = new_demand > old_demand ? new_demand : old_demand;
				}
			}
		}
	}
	if (!options.empty())
	{
		// Retail bug: the least value comes first, so these are the three least worth
		// buying. Creatures that are sold out have the value 0 and take a place too,
		// though they need nothing.
		std::sort(options.begin(), options.end(), t_production_value_order());

		int                                        count = 0;
		std::vector<t_production_option>::iterator best_option = options.begin();
		std::vector<t_production_option>::iterator last = options.end();

		while (best_option != last && ++count <= 3)
		{
			t_production_option& best = *best_option++;

			demand += best.cost * best.count;
		}
	}

	// What is scarce is worth up to three times its usual value, what is
	// plentiful never less than that.
	t_material_array supply = get_funds() + get_income(day) * 2;

	for (material = 0; material < k_material_count; material++)
	{
		float amount = supply[material];

		if (amount == 0.0f)
			amount = 1.0f;
		m_material_values[material] = demand[material] / amount;
		if (m_material_values[material] > 3.0f)
			m_material_values[material] = 3.0f;
		if (m_material_values[material] < 1.0f)
			m_material_values[material] = 1.0f;
		m_material_values[material] *= k_material_value[material];
	}
}

VA(0x007e3440, 0x199)
void t_player::ai_calculate_reserved_funds(int day)
{
	m_ai_reserved_funds.set(0);

	std::vector<t_production_option>           options;
	std::vector<t_production_option>::iterator option;
	std::vector<t_production_option>::iterator end;

	get_production_options(this, options, 2);
	end = options.end();
	option = options.begin();
	while (option != end)
	{
		m_ai_reserved_funds += option->cost * option->count;
		option++;
	}

	t_material_array funds = m_funds;

	if (day != k_no_day)
		funds += get_income(day);
	m_ai_discretionary_funds = funds - m_ai_reserved_funds;

	int i;

	for (i = 0; i < k_material_count; i++)
	{
		if (m_ai_discretionary_funds[i] < 0)
			m_ai_discretionary_funds[i] = 0;
		if (m_ai_discretionary_funds[i] > m_funds[i])
			m_ai_discretionary_funds[i] = m_funds[i];
	}
}

VA(0x007e35e0, 0xfe)
void t_player::ai_calculate_artifact_values()
{
	int                    counts[k_ai_artifact_level_count];
	int                    level;
	t_army_array::iterator army = m_armies->begin();
	t_army_array::iterator army_end = m_armies->end();

	std::fill(m_ai_artifact_values, m_ai_artifact_values + k_ai_artifact_level_count, 0);
	std::fill(counts, counts + k_ai_artifact_level_count, 0);
	while (army != army_end)
	{
		t_creature_array& creatures = (*army++)->get_creatures();

		ai_calculate_artifact_values(creatures, counts);
	}

	t_town_list::iterator town = m_towns->begin();
	t_town_list::iterator town_end = m_towns->end();

	while (town != town_end)
	{
		t_creature_array& creatures = (*town++)->get_garrison();

		ai_calculate_artifact_values(creatures, counts);
	}

	t_garrison_list::const_iterator garrison = m_garrisons.begin();
	t_garrison_list::const_iterator garrison_end = m_garrisons.end();

	while (garrison != garrison_end)
	{
		t_creature_array& creatures = (**garrison++).get_garrison();

		ai_calculate_artifact_values(creatures, counts);
	}
	for (level = 0; level < k_ai_artifact_level_count; level++)
	{
		if (counts[level] != 0)
			m_ai_artifact_values[level] /= counts[level];
	}
}

VA(0x007e36e0, 0x253)
void t_player::ai_calculate_artifact_values(t_creature_array const& army, int* counts)
{
	int             i;
	t_artifact_type artifact;

	for (i = 0; i < t_creature_array::k_size; i++)
	{
		t_hero const* hero = army[i].get_const_hero();

		if (hero == NULL || hero->is_dead())
			continue;
		for (artifact = enum_add(k_artifact_none, 1); artifact < k_artifact_type_count; enum_incr(artifact))
		{
			if (is_cut(artifact))
				continue;

			t_artifact_level level = get_level(artifact);

			if (level >= k_artifact_item && level <= k_artifact_relic)
			{
				t_artifact_value_query query(&army, hero, artifact);

				ai_value_of_artifact(query);

				float value = query.value - query.replaced_value;

				if (value > 0.0f)
				{
					m_ai_artifact_values[level] += value;
					counts[level]++;
				}
			}
		}
	}
}

// Evidence: folded with t_combat_object_base::is_permanent (0x0040f390).
unsigned char t_player::get_building_delay() const
{
	return 1;
}

t_material_array const& t_player::ai_get_discretionary_funds() const
{
	return m_ai_discretionary_funds;
}

// Dead in retail (never called).
void t_player::ai_set_discretionary_amount(int material, int amount)
{
	m_ai_discretionary_funds[material] = amount;
}

VA(0x007e3940, 0x15)
void t_player::ai_set_discretionary_funds(t_material_array const& funds)
{
	m_ai_discretionary_funds = funds;
}

VA(0x007e3960, 0xb)
int t_player::ai_get_discretionary_amount(int material) const
{
	return m_ai_discretionary_funds[material];
}

// Dead in retail (never called).
void t_player::set_material_values(t_material_values const& values)
{
	m_material_values = values;
}

VA(0x007e3970, 0x81)
void t_player::remove(t_sanctuary* sanctuary)
{
	t_sanctuary_list::iterator i;

	i = std::find(m_sanctuaries.begin(), m_sanctuaries.end(), t_counted_ptr<t_sanctuary>(sanctuary));
	if (i == m_sanctuaries.end())
	{
		assert(false);
		return;
	}
	m_sanctuaries.erase(i);
}

VA(0x007e3a00, 0x7)
t_player::t_sanctuary_list const& t_player::get_sanctuary_list() const
{
	return m_sanctuaries;
}

VA(0x007e3a10, 0x7)
t_material_values const& t_player::get_material_values() const
{
	return m_material_values;
}

VA(0x007e3a20, 0x1c)
t_material_array t_player::get_valued_funds(t_material_array const& funds) const
{
	return m_material_values * funds;
}

VA(0x007e3a40, 0xe)
float t_player::get_material_value(int material) const
{
	return m_material_values[material];
}

VA(0x007e3a50, 0xe)
float t_player::get_weekly_creature_growth(int level) const
{
	assert(level >= 0 && level < k_creature_level_count);
	return m_weekly_creature_growth[level];
}

VA(0x007e3a60, 0xb)
float t_player::ai_get_artifact_value(t_artifact_level level) const
{
	assert(level >= 0 && level < k_ai_artifact_level_count);
	return m_ai_artifact_values[level];
}

VA(0x007e3a70, 0x23)
void t_player::on_begin_turn()
{
	std::vector<t_counted_ptr<t_adventure_object> >::iterator i;
	std::vector<t_counted_ptr<t_adventure_object> >::iterator end = m_objects.end();

	for (i = m_objects.begin(); i != end; i++)
		(*i)->on_begin_turn();
}

VA(0x007e3aa0, 0x5b)
void t_player::on_end_turn()
{
	std::vector<t_counted_ptr<t_adventure_object> >::iterator i;
	std::vector<t_counted_ptr<t_adventure_object> >::iterator end = m_objects.end();

	for (i = m_objects.begin(); i != end; i++)
		(*i)->on_end_turn();
	record_replay_shroud();
	m_map->increment_event_tick();
	m_last_event_tick = m_map->get_event_tick();
	m_map->update_event_buffer();
}

VA(0x007e3b00, 0x51)
void t_player::ai_spend_discretionary(t_material_array const& materials)
{
	spend(materials);
	m_ai_discretionary_funds -= materials;
}

VA(0x007e3b60, 0x9)
void t_player::add_lighthouse(t_lighthouse* lighthouse)
{
	m_lighthouse_count++;
}

VA(0x007e3b70, 0x9)
void t_player::remove_lighthouse(t_lighthouse* lighthouse)
{
	m_lighthouse_count--;
}

VA(0x007e3b80, 0x8)
void t_player::clear_map()
{
	m_map = NULL;
}

VA(0x007e3b90, 0x160)
void t_player::net_send_funds()
{
	if (m_map == NULL || m_local || m_computer || m_eliminated || !m_map->get_current_player().is_local())
		return;
	try
	{
		t_counted_ptr<t_network_message> message = new t_network_message(k_message_player_funds);

		::write(*message, &m_funds, sizeof(m_funds));
		get_network_manager()->send(get_network_id(), message);
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

VA(0x007e3cf0, 0x88)
void receive_player_funds(t_adventure_frame* frame, t_network_message* message)
{
	try
	{
		t_player& player = frame->get_map()->get_local_player();

		::read(*message, &player.m_funds, sizeof(player.m_funds));
		frame->update_funds();
	}
	catch (std::exception& error)
	{
		DEBUG_MESSAGE(error.what());
	}
}

VA(0x007e3d80, 0x17)
void t_player::spend(t_material material, int amount)
{
	m_funds[material] -= amount;
	net_send_funds();
}

VA(0x007e3da0, 0x2e)
void t_player::spend(t_material_array const& materials)
{
	m_funds -= materials;
	net_send_funds();
}

VA(0x007e3dd0, 0x2f)
void t_player::gain(t_material material, int amount)
{
	if ((m_funds[material] += amount) < 0)
		m_funds[material] = 0;
	net_send_funds();
}

VA(0x007e3e00, 0x36)
void t_player::gain(t_material_array const& materials)
{
	int i;

	for (i = 0; i < k_material_count; i++)
	{
		if ((m_funds[i] += materials[i]) < 0)
			m_funds[i] = 0;
	}
	net_send_funds();
}

VA(0x007e3e40, 0x21)
void t_player::set_funds(t_material_array const& funds)
{
	m_funds = funds;
	net_send_funds();
}

VA(0x007e3e70, 0x53)
void t_player::fractional_gain(t_material material, int amount)
{
	m_fractional_funds[material] += amount;
	if (m_fractional_funds[material] >= 256)
	{
		m_funds[material] += m_fractional_funds[material] >> 8;
		m_fractional_funds[material] &= 255;
	}
	net_send_funds();
}

VA(0x007e3ed0, 0x7)
unsigned int t_player::get_last_event_tick() const
{
	return m_last_event_tick;
}

VA(0x007e3ee0, 0x7)
t_memory_buffer& t_player::get_replay_shroud_buffer()
{
	return m_replay_shroud;
}

VA(0x007e3ef0, 0x7)
t_memory_buffer& t_player::get_replay_terrain_buffer()
{
	return m_replay_terrain;
}

VA(0x007e3f00, 0xab)
void t_player::clear_password()
{
	m_has_password = false;
	m_password = "";
}

VA(0x007e3fb0, 0x10c)
std::string const& t_player::get_password() const
{
	static std::string const k_no_password = "";

	return m_has_password ? m_password : k_no_password;
}

VA(0x007e4110, 0x7)
bool t_player::has_password() const
{
	return m_has_password;
}

VA(0x007e4120, 0x161)
void t_player::set_password(std::string const& password)
{
	m_password = password;
	m_has_password = true;
}

// Evidence: the debug build sets the flag without a call and has no clear_password here. In
// Complete the call is needed: with a plain assignment the compiler copies _Tidy into
// clear_password, and the original calls it.
VA(0x007e4290, 0xe2)
void t_player::set_to_computer()
{
	clear_password();
	set_local_flag(true);
	m_computer = true;
}

VA(0x007e4380, 0x13)
bool t_material_array::write(std::streambuf& stream) const
{
	::write(stream, m_data, sizeof(m_data));
	return true;
}

VA(0x007e43a0, 0x13)
bool t_material_array::read(std::streambuf& stream)
{
	::read(stream, m_data, sizeof(m_data));
	return true;
}

namespace
{

struct t_enemy_point_filterer_data
{
	t_enemy_point_filterer_data(t_adventure_enemy_marker& new_marker, bool* new_enemy_near)
		: marker(new_marker), enemy_near(new_enemy_near)
	{
	}

	t_adventure_enemy_marker& marker;
	bool*                     enemy_near; // is set if a cell was ruled out
};

VA(0x007e43c0, 0x4e)
void enemy_point_filterer(t_adv_map_point const& point, bool& is_blocked, t_enemy_point_filterer_data& data)
{
	if (data.marker.get_existing_data(point).enemy_near)
	{
		is_blocked = true;
		if (data.enemy_near != NULL)
			*data.enemy_near = true;
	}
}

}

// Evidence: the debug build has two asserts of this size in front of the marker; what they say is
// ours. It is older and does not have the last argument.
VA(0x007e4410, 0x45a)
t_town* find_nearest_town(t_adventure_map* map, t_player* player, t_adv_map_point const& start, t_adv_map_point& destination,
                          t_creature_array* army, t_town const* excluded_town, bool* enemy_near, bool* no_space,
                          bool avoid_enemies, int minimum_distance, bool* too_near)
{
	t_creature_array empty_army;
	t_town*          best_town;
	int              best_distance;
	int              i;

	assert(map != NULL);
	assert(player != NULL);

	t_adventure_enemy_marker marker(*map);

	minimum_distance *= minimum_distance;
	if (army != NULL)
	{
		if (army->is_boat())
			army = &empty_army;
		marker.set_army(army);
		marker.initialize();
	}
	best_town = NULL;
	if (enemy_near != NULL)
		*enemy_near = false;
	if (no_space != NULL)
		*no_space = false;
	if (too_near != NULL)
		*too_near = false;
	for (i = 0; i < map->get_player_count(); i++)
	{
		t_player* owner = &map->get_player(i);

		if (!same_team(owner, player))
			continue;

		t_town_list&         towns = *owner->get_towns();
		t_adv_map_point      town_point;
		t_adv_map_point      space;
		t_level_map_point_2d delta;
		int                  j;

		for (j = 0; j < towns.size(); j++)
		{
			if (towns[j].get() == excluded_town)
				continue;
			towns[j]->get_trigger_cell(town_point);

			delta = start - town_point;

			int distance = delta.row * delta.row + delta.column * delta.column + abs(delta.level << 16);

			if (distance < minimum_distance)
			{
				if (too_near != NULL)
					*too_near = true;
				continue;
			}
			if (best_town != NULL && distance > best_distance)
				continue;
			if (army != NULL)
			{
				bool                                       is_enemy_near = false;
				t_handler_2<t_adv_map_point const&, bool&> filter;
				t_enemy_point_filterer_data                data(marker, &is_enemy_near);

				if (avoid_enemies)
					filter = add_3rd_argument<t_adv_map_point const&, bool&, t_enemy_point_filterer_data&>(
						function_3_handler(enemy_point_filterer), data);
				if (!towns[j]->find_adjacent_space(space, *army, filter))
				{
					if (is_enemy_near)
					{
						if (enemy_near != NULL)
							*enemy_near = true;
					}
					else if (no_space != NULL)
						*no_space = true;
					continue;
				}
			}
			best_town = towns[j].get();
			best_distance = distance;
			destination = space;
		}
	}
	return best_town;
}

VA(0x007e4870, 0x8)
void t_player::force_elimination()
{
	m_force_elimination = true;
}

VA(0x007e4880, 0xb2)
void t_player::eliminate()
{
	m_eliminated = true;
	clear_password();
}

// By the size of the map, and by how strong the winner was: up to a third, a half, two thirds, one
// and one and a half times the loser.
//
//     value of winner / value of loser
//     0        0.333       0.5       0.666        1         1.5
//     +----------+----------+----------+----------+----------+------->
//     | column 0 |    1     |    2     |    3     |    4     | nothing
//
// The value is that of the experience, and each side is counted with what it has lost. A ratio on a
// mark still belongs to the column on its left. The rows are small, medium, large and extra large
// maps.
DATA_AT(0x0098eb00)
static int const k_victory_points[k_map_size_count][5] =
{
	{ 60, 40, 30, 20, 10 },
	{ 45, 30, 25, 15,  8 },
	{ 30, 20, 15, 10,  5 },
	{ 30, 20, 10,  8,  3 }
};

VA(0x007e4940, 0xe4)
int calculate_battle_victory_points(t_creature_array const& winner, t_creature_array const& loser,
                                    t_creature_array const& winner_ally, t_creature_array const& loser_ally,
                                    t_map_size size)
{
	float winner_value = winner.get_experience_value() + winner_ally.get_experience_value();
	float loser_value = loser.get_experience_value() + loser_ally.get_experience_value();

	if (loser_value <= 0.0f)
		return 0;

	float ratio = winner_value / loser_value;
	int   index;

	if (ratio <= 0.333f)
		index = 0;
	else if (ratio <= 0.5f)
		index = 1;
	else if (ratio <= 0.666f)
		index = 2;
	else if (ratio <= 1.0f)
		index = 3;
	else if (ratio <= 1.5f)
		index = 4;
	else
		return 0;
	assert(size < k_map_size_count);
	assert(index < 5);
	return k_victory_points[size][index];
}
