#include "precompiled.h"

#include "random_town.h"

#include "adventure_map.h"
#include "building_traits.h"
#include "map_version.h"
#include "object_registration.h"
#include "player.h"
#include "random.h"
#include "streambuf_operators.h"
#include "tile_size.h"
#include "town.h"

namespace
{
	int const k_map_version = k_random_town_map_version_with_link;

	t_object_registration<t_random_town> k_registration(k_adv_object_random_town);
}

VA(0x007f5080, 0x131)
t_random_town::t_random_town(std::string const& model_name)
	: t_abstract_town(model_name), m_linkage_data(false)
{
}

VA(0x007f52b0, 0xe4)
bool t_random_town::read_from_map(std::streambuf& stream, t_progress_handler* handler)
{
	int version = get<unsigned short>(stream);

	if (version < 0 || version > k_map_version)
		return false;
	if (version >= k_random_town_map_version_with_link)
	{
		if (!m_linkage_data.read_from_map(stream)
		    || !read_map_data(stream, handler, m_has_custom_garrison, m_has_custom_buildings, m_has_custom_school_skills,
		                      m_potential_skills, m_required_skills))
			return false;
	}
	else
	{
		m_linkage_data.reset();
		if (!read_map_data(stream, handler, m_has_custom_garrison, m_has_custom_buildings, m_has_custom_school_skills,
		                   m_potential_skills, m_required_skills, version))
			return false;
	}
	return true;
}

VA(0x007f53a0, 0x2ad)
bool t_random_town::preplacement(t_adventure_map& map, int pass)
{
	if (pass == k_first_preplacement_pass)
	{
		t_linkage_data::t_link_alignment alignment = m_linkage_data.get_link_alignment(map, pass);

		if (alignment != t_linkage_data::k_link_random && alignment != t_linkage_data::k_link_not_ready)
			m_type = t_linkage_data::link_alignment_to_town_type(alignment);
		else if (get_player_color() == k_player_gray)
			m_type = random(k_town_type_count);
		else
		{
			int player_number = map.get_player_number(get_player_color());

			m_type = map.get_player(player_number).get_alignment();
		}

		t_town_image_level level = get_castle_level();
		t_two_way_facing   facing = static_cast<t_two_way_facing>(get_major_subtype());
		char const*        name = get_town_model_name(m_type, level, facing);

		set_model(name);
		m_town = new t_town(this);
		m_town->create_spells(k_town_default_required_spells, k_town_default_potential_spells, map);
		if (!m_has_custom_buildings)
			m_town->set_start_buildings();
		if (!m_has_custom_garrison)
			m_town->set_start_creatures();
		m_town->set_start_population();
		if (!m_has_custom_school_skills)
		{
			m_potential_skills.set();
			m_required_skills.reset();
		}
		m_town->setup_school_skills(m_potential_skills, m_required_skills, map.get_allowed_skills());
	}
	return m_town->preplacement(map, pass);
}

VA(0x007f5650, 0x1c)
void t_random_town::place(t_adventure_map& map, t_adv_map_point const& point)
{
	if (m_town.get() != NULL)
		m_town->place(map, point);
}
