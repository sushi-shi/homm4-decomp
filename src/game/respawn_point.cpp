#include "precompiled.h"

#include "respawn_point.h"

#include <math.h>

#include "abstract_adventure_map.h"
#include "adventure_map.h"
#include "army.h"
#include "army_array.h"
#include "creature_traits.h"
#include "player.h"
#include "random_monster.h"
#include "streambuf_operators.h"
#include "va.h"

namespace
{
	int const k_maximum_experience = 700;
	int const k_free_distance = 2;
	int const k_version = 0;

	DATA(0x00ac1a40)
	double const k_daily_growth = pow(1.1, 1.0 / 7);
	DATA(0x00ac1a38)
	double const k_growth_rate = k_daily_growth - 1.0; // not used
}

VA(0x00802ce0, 0x87)
t_respawn_point::t_respawn_point(t_town_type alignment, int creature_experience, int growth, int hero_experience,
                                 bool on_water, unsigned char patrol_radius, t_patrol_type patrol_type,
                                 t_adv_map_point location)
	: m_alignment(alignment), m_creature_experience(creature_experience), m_growth(growth),
	  m_hero_experience(hero_experience), m_on_water(on_water), m_patrol_radius(patrol_radius),
	  m_patrol_type(patrol_type), m_location(location)
{
	if (m_creature_experience > k_maximum_experience)
	{
		m_creature_experience = k_maximum_experience;
		m_hero_experience = 0;
	}
	else if (m_creature_experience + m_hero_experience > k_maximum_experience)
		m_hero_experience = k_maximum_experience - m_creature_experience;
}

VA(0x00802d70, 0x280)
t_respawn_point::t_respawn_point(std::streambuf& stream, unsigned short version)
{
	if (version > k_version)
		throw t_streambuf_read_failure();
	m_alignment = static_cast<t_town_type>(get<unsigned char>(stream));
	m_creature_experience = get<int>(stream);
	m_growth = get<int>(stream);
	m_hero_experience = get<int>(stream);
	m_on_water = get<unsigned char>(stream) != 0;
	m_patrol_radius = get<unsigned char>(stream);
	m_patrol_type = static_cast<t_patrol_type>(get<unsigned char>(stream));
	m_location.row = get<unsigned int>(stream);
	m_location.column = get<unsigned int>(stream);
	m_location.level = get<unsigned int>(stream);
	m_location.on_bridge = get<bool>(stream);
}

// The day does not matter any more, the experience does not grow.
VA(0x00803030, 0x1a)
int t_respawn_point::get_current_xp(int day) const
{
	return static_cast<int>(m_creature_experience + 0.5) + m_hero_experience;
}

VA(0x00803050, 0x4)
unsigned short t_respawn_point::get_version()
{
	return k_version;
}

// False if an army is near or stands on the place.
VA(0x00803060, 0x358)
bool t_respawn_point::respawn(t_adventure_map& map)
{
	std::vector<t_counted_ptr<t_player> > const&          players = map.get_players();
	std::vector<t_counted_ptr<t_player> >::const_iterator i;

	for (i = players.begin(); i != players.end(); ++i)
	{
		t_player*              player = *i;
		t_army_array*          armies = player->get_armies();
		t_army_array::iterator other;

		for (other = armies->begin(); other != armies->end(); ++other)
		{
			t_level_map_point_2d distance = m_location - (*other)->get_position();

			if (distance.level == 0 && abs(distance.row) <= k_free_distance && abs(distance.column) <= k_free_distance)
				return false;
		}
	}

	t_creature_type creature = map.get_next_month_creature();
	bool            in_water = !map.is_land(m_location);
	int             experience = get_current_xp(map.get_day());
	int             creature_experience;

	if (in_water)
		creature_experience = experience;
	else
		creature_experience = experience * 2 / 3;

	int count = creature_experience / get_traits(creature).experience;

	if (count < 1)
		count = 1;
	experience -= get_traits(creature).experience * count;

	t_counted_ptr<t_army> army = new t_army(creature, count, m_creature_experience, m_growth, m_hero_experience,
	                                        m_patrol_type, m_patrol_radius, m_location);
	int player_number = 0;

	while (army->preplacement(map, player_number))
		player_number++;
	if (map.get_adv_tile(m_location).blocks_army(*army, map, m_location.on_bridge, k_path_search_visible))
		return false;
	army->place(map, m_location);
	if (experience > 0)
		add_random_helpers(army, in_water, experience, map.get_expansion_version());
	army->trigger_events();
	return true;
}

VA(0x008033c0, 0x212)
bool t_respawn_point::write(std::streambuf& stream) const
{
	put<unsigned char>(stream, m_alignment);
	put<int>(stream, m_creature_experience);
	put<int>(stream, m_growth);
	put<int>(stream, m_hero_experience);
	put<unsigned char>(stream, m_on_water);
	put<unsigned char>(stream, m_patrol_radius);
	put<unsigned char>(stream, m_patrol_type);
	put<unsigned int>(stream, m_location.row);
	put<unsigned int>(stream, m_location.column);
	put<unsigned int>(stream, m_location.level);
	put<bool>(stream, m_location.on_bridge);
	return true;
}
