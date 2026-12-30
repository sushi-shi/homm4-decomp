#include "precompiled.h"

#include "carryover_hero.h"

#include <algorithm>

#include "adventure_map.h"
#include "army.h"
#include "carryover_data.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "hero.h"
#include "hero_events.h"
#include "object_registration.h"
#include "patrol_radius.h"
#include "player.h"
#include "streambuf_operators.h"

namespace
{
	t_object_registration<t_carryover_hero> g_registration(k_adv_object_carryover_hero);

	// Keeps the artifacts that do not come along for a later map.
	void strip_invalid_artifacts(t_hero_carryover_data& hero, t_carryover_data& data, t_artifact_set const& allowed,
                              t_player_color color)
	{
		for (t_artifact_slot slot = t_artifact_slot(0); slot < k_artifact_slot_hero_count; enum_incr(slot))
		{
			t_artifact const& artifact = hero.get_artifact(slot);

			if (artifact.get_icon() >= 0 && !allowed[artifact.get_icon()])
			{
				data.add(artifact, color);
				hero.set_artifact(slot, t_artifact());
			}
		}

		std::vector<t_artifact>                 new_backpack;
		std::vector<t_artifact> const&          backpack = hero.get_backpack();
		std::vector<t_artifact>::const_iterator end = backpack.end();
		std::vector<t_artifact>::const_iterator i = backpack.begin();

		for (; i != end; i++)
		{
			t_artifact const& artifact = *i;

			if (!allowed[artifact.get_icon()])
				data.add(artifact, color);
			else
				new_backpack.push_back(artifact);
		}
		hero.set_backpack(new_backpack);
	}
}

t_carryover_hero::t_carryover_hero(std::string const& model_name)
	: t_stationary_adventure_object(model_name), m_owner_color(k_player_gray),
	  m_patrol_radius(k_unlimited_patrol_radius), m_patrol_type(k_patrol_none)
{
	std::fill_n(m_built_in_events, ELEMENTS_OF(m_built_in_events),
             t_counted_ptr<t_ownable_built_in_event>(new t_ownable_built_in_event));
}

// Without a hero of this name, or without any hero left, the place stays empty and nobody says so.
//
// Retail bug: nobody calls record_hero_usage() for the hero, as initialize() does for those of a
// map. So a hero from a tavern who came along can stand in a tavern of this map once more.
void t_carryover_hero::place(t_adventure_map& map, t_adv_map_point const& point)
{
	t_carryover_data* data = map.build_carry_out_data().get();

	if (data == NULL)
		return;

	i32                                  player_number = map.get_player_number(m_owner_color);
	bool                                 is_human = player_number >= 0 && !map.get_player(player_number).is_computer();
	t_counted_ptr<t_hero_carryover_data> hero_data;

	if (!m_name.empty())
	{
		hero_data = m_carryover_data;
		m_carryover_data = NULL;
	}
	else if (player_number < 0)
		return;
	else if (is_human && (!map.is_multi_scenario() || !map.can_choose_position()))
		hero_data = data->retrieve_most_powerful_hero_for_human();
	else
		hero_data = data->retrieve_most_powerful_hero(m_owner_color);
	if (hero_data.get() == NULL)
		return;
	strip_invalid_artifacts(*hero_data, *data, is_human ? map.get_carry_in_artifacts() : t_artifact_set(),
                         m_owner_color);

	t_counted_ptr<t_army> army;

	if (map.is_ocean(point))
		army = new t_army(hero_data->get_alignment());
	else
		army = new t_army;
	army->set_owner(player_number);
	army->set_patrol_type(m_patrol_type);
	army->set_patrol_radius(m_patrol_radius);

	t_counted_ptr<t_hero> hero = new t_hero(*hero_data);

#if HOMM4_FIX_BUGS
	// The hero counts as used, like those that the map itself has, so no tavern offers the same
	// one again.
	if (hero->get_biography_id() >= 0 && hero->get_portrait_id() >= 0)
		map.record_hero_usage(hero->get_biography_id(), hero->get_portrait_id());
#endif
	if (hero->was_named_by_map())
		map.add_mapped_name(hero->get_name(false), hero);
	hero->set_spell_points(hero->get_maximum_spell_points());
	hero->set_raw_adventure_movement(hero->get_raw_adventure_movement());
	hero->set_built_in_events(m_built_in_events);
	hero->take_timed_events(m_timed_events);
	hero->take_triggerable_events(m_triggerable_events);
	hero->take_continuous_events(m_continuous_events);
	army->add(hero, t_creature_array::k_any_slot);
	army->place(map, point);
}

bool t_carryover_hero::preplacement(t_adventure_map& map, i32 pass)
{
	if (pass > 0)
		return false;
	if (m_name.empty())
		return false;

	t_carryover_data* data = map.build_carry_out_data().get();

	if (data == NULL)
		return false;
	m_carryover_data = data->retrieve_named_hero(m_name);
	return false;
}

bool t_carryover_hero::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	i32 const k_map_version = 2;
	i32       version = get<u16>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	if (version >= 1)
	{
		m_owner_color = static_cast<t_player_color>(get<u8>(stream));
		if (m_owner_color < 0 || m_owner_color >= k_player_color_count)
			return false;
		if (!read_string16(stream, m_name))
			return false;
		if (version >= 2)
		{
			if (get<i8>(stream))
			{
				m_patrol_type = static_cast<t_patrol_type>(get<i8>(stream) + 1);
				m_patrol_radius = get<i8>(stream);
			}
			if (!read_hero_built_in_events_from_map(stream, m_built_in_events)
       || !read_hero_timed_events_from_map(stream, m_timed_events)
       || !read_hero_triggerable_events_from_map(stream, m_triggerable_events)
       || !read_hero_continuous_events_from_map(stream, m_continuous_events))
				return false;
		}
	}
	return true;
}
