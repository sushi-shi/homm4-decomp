#include "stdafx.h"

#include "random_town_building_traits.h"

#include "campaign_editor_strings.h"
#include "external_string.h"

namespace
{
	std::string const k_no_name;

	// Evidence: the first 22 named buildings are initialized in place at 0x618be0. The last five
	// call the constructor at 0x618fe0. Making the members mutable changes that boundary.
	struct t_random_town_building_traits
	{
		VA(0x00618fc0, 0x16)
		t_random_town_building_traits()
			: m_name(&k_no_name), m_exists(false), m_base_building(k_building_none), m_alternative_building(k_building_none)
		{
		}
		VA(0x00618fe0, 0x20)
		t_random_town_building_traits(std::string const& name, bool exists, t_town_building base_building,
		                              t_town_building alternative_building)
			: m_name(&name), m_exists(exists), m_base_building(base_building), m_alternative_building(alternative_building)
		{
		}

		std::string const* const m_name;
		bool const               m_exists;
		t_town_building const    m_base_building;
		t_town_building const    m_alternative_building;
	}; // SIZE(t_random_town_building_traits, 0x10)

	VA(0x00618be0, 0x3dd)
	t_random_town_building_traits const& get_traits(t_town_building building)
	{
		static t_random_town_building_traits const k_traits[k_town_building_count] = {
			t_random_town_building_traits(k_random_town_village_hall_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_hall_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_city_hall_str, true, k_building_town_hall, k_building_none),
			t_random_town_building_traits(k_random_town_fort_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_citadel_str, true, k_building_fort, k_building_none),
			t_random_town_building_traits(k_random_town_castle_str, true, k_building_citadel, k_building_none),
			t_random_town_building_traits(k_random_town_shipyard_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_caravan_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_prison_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_tavern_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_blacksmith_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_grail_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_dwelling_1_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_dwelling_2_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_dwelling_3_str, true, k_building_none, k_building_dwelling_4),
			t_random_town_building_traits(k_random_town_dwelling_4_str, true, k_building_none, k_building_dwelling_3),
			t_random_town_building_traits(k_random_town_dwelling_5_str, true, k_building_none, k_building_dwelling_6),
			t_random_town_building_traits(k_random_town_dwelling_6_str, true, k_building_none, k_building_dwelling_5),
			t_random_town_building_traits(k_random_town_dwelling_7_str, true, k_building_none, k_building_dwelling_8),
			t_random_town_building_traits(k_random_town_dwelling_8_str, true, k_building_none, k_building_dwelling_7),
			t_random_town_building_traits(k_random_town_mage_guild_1_str, true, k_building_none, k_building_none),
			t_random_town_building_traits(k_random_town_mage_guild_2_str, true, k_building_mage_guild_1, k_building_none),
			t_random_town_building_traits(k_random_town_mage_guild_3_str, true, k_building_mage_guild_2, k_building_none),
			t_random_town_building_traits(k_random_town_mage_guild_4_str, true, k_building_mage_guild_3, k_building_none),
			t_random_town_building_traits(k_random_town_mage_guild_5_str, true, k_building_mage_guild_4, k_building_none),
			t_random_town_building_traits(k_random_town_library_1_str, true, k_building_mage_guild_1, k_building_none),
			t_random_town_building_traits(k_random_town_library_2_str, true, k_building_mage_guild_1, k_building_none),
		};

		return k_traits[building];
	}
}

VA(0x00619010, 0x8)
std::string const& get_random_town_building_name(t_town_building building)
{
	return *get_traits(building).m_name;
}

VA(0x00619020, 0x9)
t_town_building get_random_town_base_building(t_town_building building)
{
	return get_traits(building).m_base_building;
}

VA(0x00619030, 0x9)
t_town_building get_random_town_alternative_building(t_town_building building)
{
	return get_traits(building).m_alternative_building;
}

VA(0x00619040, 0x9)
bool random_town_has_building(t_town_building building)
{
	return get_traits(building).m_exists;
}
