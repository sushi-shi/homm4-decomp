#include "precompiled.h"

#include "random_monster.h"

#include <algorithm>

#include "adventure_map.h"
#include "creature_stack.h"
#include "creature_traits.h"
#include "enum_operators.h"
#include "map_version.h"
#include "object_registration.h"
#include "patrol_radius.h"
#include "random.h"
#include "random_monster_experience.h"
#include "streambuf_operators.h"

namespace
{
	int const k_map_version = k_random_monster_map_version_with_strength;
	int const k_level_limit = 5; // more than the level of any creature

	t_object_registration<t_random_random_monster> k_registration(k_adv_object_random_random_monster);
	t_object_registration<t_random_monster>        k_level_registration(k_adv_object_random_monster);
}

// One of those that fit, each with the same chance; k_creature_none if there is none.
//
// The leader of the army may be chosen again, but nothing else that is worth exactly the maximum.
static t_creature_type choose_creature(t_town_type alignment, bool in_water, int maximum_experience, t_creature_type leader,
                                       int minimum_level, int maximum_level, int expansion)
{
	int             count = 0;
	t_creature_type result = k_creature_none;

	for (t_creature_type type = t_creature_type(0); type < k_creature_count; enum_incr(type))
	{
		t_creature_traits const& traits = get_traits(type);

		if (traits.expansion > expansion)
			continue;
		if (traits.experience > maximum_experience)
			continue;
		if (leader != k_creature_none && type != leader && traits.experience == maximum_experience)
			continue;
		if ((type == k_creature_mermaid || type == k_creature_sea_monster || type == k_creature_pirate) != in_water)
			continue;
		if (traits.level < minimum_level || traits.level > maximum_level)
			continue;
		if (alignment != k_town_none && traits.alignment != alignment)
			continue;
		if (random(++count) == 0)
			result = type;
	}
	return result;
}

void add_random_helpers(t_army* army, bool in_water, int experience, int expansion)
{
	t_creature_stack& leader = army->get_leader();
	t_creature_type   leader_type = leader.get_creature_type();
	int               maximum_experience;
	int               minimum_level;
	int               maximum_level;

	if (leader_type != k_creature_none)
	{
		int level = get_traits(leader_type).level;

		minimum_level = level - 1;
		maximum_level = level;
		maximum_experience = std::_cpp_min(experience, get_traits(leader_type).experience);
	}
	else
	{
		maximum_experience = experience;
		minimum_level = 0;
		maximum_level = k_level_limit;
	}

	t_creature_type type = choose_creature(leader.get_alignment(), in_water, maximum_experience, leader_type, minimum_level,
	                                       maximum_level, expansion);

	if (type != k_creature_none)
	{
		t_creature_traits const& traits = get_traits(type);
		int                      count = experience / traits.experience;

		if (count > 0)
			army->get_creatures().add(type, count);
	}
}

t_random_monster_base::t_random_monster_base(std::string const& model_name)
	: t_stationary_adventure_object(model_name), m_linkage_data(true), m_maximum_strength(0), m_minimum_strength(0),
	  m_patrol_type(k_patrol_none), m_patrol_radius(k_unlimited_patrol_radius)
{
}

bool t_random_monster_base::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	if (version >= k_random_monster_map_version_with_patrol && get<signed char>(stream))
	{
		m_patrol_type = static_cast<t_patrol_type>(get<signed char>(stream) + 1);
		m_patrol_radius = get<signed char>(stream);
	}
	else
		m_patrol_type = k_patrol_guard;
	if (m_patrol_type == k_patrol_guard)
		m_patrol_radius = k_guard_radius;
	if (version >= k_random_monster_map_version_with_events && !m_events.read_from_map(stream, 0))
		return false;
	if (version >= k_random_monster_map_version_with_link)
	{
		if (!m_linkage_data.read_from_map(stream))
			return false;
	}
	else
		m_linkage_data.reset();
	if (version >= k_random_monster_map_version_with_strength)
	{
		m_minimum_strength = get<unsigned long>(stream);
		if (m_minimum_strength < 0)
			return false;
		m_maximum_strength = get<unsigned long>(stream);
		if (m_maximum_strength < m_minimum_strength || (m_minimum_strength > 0) != (m_maximum_strength > 0))
			return false;
	}
	return true;
}

void t_random_monster_base::place(t_adventure_map& map, t_adv_map_point const& point)
{
	int minimum_experience;
	int maximum_experience;

	if (m_minimum_strength > 0)
	{
		assert(m_minimum_strength <= m_maximum_strength);

		static int const peasant_experience = get_traits(k_creature_peasant).experience;

		minimum_experience = m_minimum_strength * peasant_experience;
		maximum_experience = m_maximum_strength * peasant_experience;
	}
	else
		get_default_experience_range(minimum_experience, maximum_experience);

	int minimum_level;
	int maximum_level;

	get_valid_creatue_levels(minimum_level, maximum_level);

	int experience = random(minimum_experience, maximum_experience) * get_monster_difficulty(map.get_player_difficulty());
	t_creature_type type = choose_creature(m_alignment, map.is_ocean(point), experience, k_creature_none, minimum_level,
	                                       maximum_level, map.get_expansion_version());

	if (type == k_creature_none)
		return;

	int                   creature_experience = get_traits(type).experience;
	t_counted_ptr<t_army> army;
	int                   count;

	// Two thirds of the experience go to the leading creatures, the rest to their company.
	if (type != k_creature_sea_monster && type != k_creature_mermaid)
		count = (2 * experience + 3 * creature_experience - 1) / (3 * creature_experience);
	else
		count = experience / creature_experience;
	if (count < 1)
		count = 1;
	if (map.is_ocean(point) && type != k_creature_sea_monster && type != k_creature_mermaid)
		army = new t_army(m_alignment);
	else
		army = new t_army;
	army->get_creatures().add(type, count);
	experience -= count * creature_experience;
	if (experience > 0 && type != k_creature_sea_monster && type != k_creature_mermaid)
		add_random_helpers(army.get(), map.is_ocean(point), experience, map.get_expansion_version());
	army->take_events(m_events);
	army->set_patrol_type(m_patrol_type);
	army->set_patrol_radius(m_patrol_radius);
	army->place(map, point);
}

bool t_random_monster_base::preplacement(t_adventure_map& map, int pass)
{
	t_linkage_data::t_link_alignment alignment = m_linkage_data.get_link_alignment(map, pass);

	if (alignment == t_linkage_data::k_link_not_ready)
		return true;
	if (!map.guards_can_move() && m_patrol_type == k_patrol_guard)
		m_patrol_radius = k_guard_radius_in_place;
	m_alignment = t_linkage_data::link_alignment_to_town_type(alignment);
	return false;
}

void t_random_random_monster::get_default_experience_range(int& minimum, int& maximum) const
{
	get_random_monster_experience_range(k_random_monster_level, minimum, maximum);
}

void t_random_random_monster::get_valid_creatue_levels(int& minimum, int& maximum) const
{
	minimum = 0;
	maximum = k_level_limit;
}

void t_random_monster::get_default_experience_range(int& minimum, int& maximum) const
{
	get_random_monster_experience_range(get_creature_level(), minimum, maximum);
}

void t_random_monster::get_valid_creatue_levels(int& minimum, int& maximum) const
{
	minimum = get_creature_level();
	maximum = get_creature_level();
}
