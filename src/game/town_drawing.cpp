#include "precompiled.h"
#include "town_drawing.h"

#include "va.h"

namespace
{
// Pairs: a building and the one that it replaces, with all that that one replaces.
DATA(0x00a85d08)
t_town_building k_replacement_list[] = {
	k_building_citadel,      k_building_fort,         k_building_castle,       k_building_citadel,
	k_building_town_hall,    k_building_village_hall, k_building_city_hall,    k_building_town_hall,
	k_building_mage_guild_2, k_building_mage_guild_1, k_building_mage_guild_3, k_building_mage_guild_2,
	k_building_mage_guild_4, k_building_mage_guild_3, k_building_mage_guild_5, k_building_mage_guild_4};

unsigned int const k_replacement_count = sizeof(k_replacement_list) / sizeof(k_replacement_list[0]);

class t_replacement_array
{
public:
	t_replacement_array();

	std::bitset<k_town_building_count> const& operator[](t_town_building building) const
	{
		return m_replaced[building];
	}

private:
	std::bitset<k_town_building_count> m_replaced[k_town_building_count];
};
} // namespace

VA(0x008a31f0, 0xb7)
t_replacement_array::t_replacement_array()
{
	int i;

	for (i = 0; i < k_town_building_count; i++)
		m_replaced[i].reset();
	i = 0;
	while (i < k_replacement_count)
	{
		t_town_building building = k_replacement_list[i++];

		if (i >= k_replacement_count)
			break;
		m_replaced[building][k_replacement_list[i]] = true;
		m_replaced[building] |= m_replaced[k_replacement_list[i++]];
	}
}

DATA(0x009961d8)
static t_town_building const k_haven_order[] = {
	k_building_village_hall, k_building_town_hall, k_building_city_hall, k_building_grail, k_building_fort,
	k_building_citadel, k_building_castle, k_building_caravan, k_building_prison, k_building_dwelling_3,
	k_building_dwelling_4, k_building_dwelling_5, k_building_dwelling_6, k_building_dwelling_7, k_building_dwelling_8,
	k_building_blacksmith, k_building_stables, k_building_abbey, k_building_seminary, k_building_mage_guild_1,
	k_building_mage_guild_2, k_building_mage_guild_3, k_building_mage_guild_4, k_building_mage_guild_5,
	k_building_library_1, k_building_library_2, k_building_dwelling_1, k_building_dwelling_2, k_building_shipyard,
	k_building_tavern};
DATA(0x00996250)
static t_town_building const k_academy_order[] = {
	k_building_fort, k_building_citadel, k_building_castle, k_building_village_hall, k_building_town_hall,
	k_building_city_hall, k_building_grail, k_building_prison, k_building_caravan, k_building_dwelling_7,
	k_building_dwelling_8, k_building_dwelling_5, k_building_dwelling_6, k_building_dwelling_3, k_building_dwelling_4,
	k_building_treasury, k_building_blacksmith, k_building_mage_guild_1, k_building_mage_guild_2,
	k_building_mage_guild_3, k_building_mage_guild_4, k_building_mage_guild_5, k_building_library_1,
	k_building_library_2, k_building_tavern, k_building_university, k_building_dwelling_1, k_building_dwelling_2,
	k_building_shipyard};
DATA(0x009962c4)
static t_town_building const k_necropolis_order[] = {
	k_building_village_hall, k_building_town_hall, k_building_city_hall, k_building_fort, k_building_citadel,
	k_building_castle, k_building_caravan, k_building_prison, k_building_grail, k_building_dwelling_3,
	k_building_dwelling_4, k_building_dwelling_5, k_building_dwelling_6, k_building_dwelling_7, k_building_dwelling_8,
	k_building_blacksmith, k_building_mage_guild_1, k_building_mage_guild_2, k_building_mage_guild_3,
	k_building_mage_guild_4, k_building_mage_guild_5, k_building_library_1, k_building_library_2,
	k_building_dwelling_1, k_building_dwelling_2, k_building_skeleton_transformer, k_building_necromancy_amplifier,
	k_building_tavern, k_building_shipyard};
DATA(0x00996338)
static t_town_building const k_asylum_order[] = {
	k_building_grail, k_building_village_hall, k_building_town_hall, k_building_city_hall, k_building_fort,
	k_building_citadel, k_building_castle, k_building_dwelling_3, k_building_dwelling_4, k_building_dwelling_5,
	k_building_dwelling_6, k_building_dwelling_7, k_building_dwelling_8, k_building_caravan, k_building_prison,
	k_building_dwelling_2, k_building_training_grounds, k_building_blacksmith, k_building_library_2,
	k_building_mage_guild_1, k_building_mage_guild_2, k_building_mage_guild_3, k_building_mage_guild_4,
	k_building_mage_guild_5, k_building_library_1, k_building_academy, k_building_dwelling_1, k_building_tavern,
	k_building_shipyard, k_building_mana_vortex};
DATA(0x009963b0)
static t_town_building const k_preserve_order[] = {
	k_building_village_hall, k_building_town_hall, k_building_city_hall, k_building_fort, k_building_citadel,
	k_building_castle, k_building_shipyard, k_building_caravan, k_building_prison, k_building_blacksmith,
	k_building_grail, k_building_rainbow, k_building_dwelling_6, k_building_dwelling_5, k_building_dwelling_8,
	k_building_dwelling_7, k_building_dwelling_4, k_building_dwelling_3, k_building_mage_guild_1,
	k_building_mage_guild_2, k_building_mage_guild_3, k_building_mage_guild_4, k_building_mage_guild_5,
	k_building_library_1, k_building_library_2, k_building_grove, k_building_dwelling_1, k_building_dwelling_2,
	k_building_tavern, k_building_creature_portal};
DATA(0x00996428)
static t_town_building const k_stronghold_order[] = {
	k_building_grail, k_building_village_hall, k_building_town_hall, k_building_city_hall, k_building_fort,
	k_building_citadel, k_building_castle, k_building_shipyard, k_building_caravan, k_building_prison,
	k_building_dwelling_7, k_building_dwelling_8, k_building_dwelling_5, k_building_dwelling_6, k_building_dwelling_3,
	k_building_dwelling_4, k_building_breeding_pit, k_building_training_grounds, k_building_arena,
	k_building_dwelling_1, k_building_dwelling_2, k_building_blacksmith, k_building_magic_dampener, k_building_tavern};

DATA(0x00996488)
static t_town_drawing_order const k_drawing_orders[k_town_type_count] = {
	{k_haven_order, sizeof(k_haven_order) / sizeof(k_haven_order[0])},
	{k_academy_order, sizeof(k_academy_order) / sizeof(k_academy_order[0])},
	{k_necropolis_order, sizeof(k_necropolis_order) / sizeof(k_necropolis_order[0])},
	{k_asylum_order, sizeof(k_asylum_order) / sizeof(k_asylum_order[0])},
	{k_preserve_order, sizeof(k_preserve_order) / sizeof(k_preserve_order[0])},
	{k_stronghold_order, sizeof(k_stronghold_order) / sizeof(k_stronghold_order[0])}};

VA(0x008a32b0, 0xc)
t_town_drawing_order const& get_drawing_order(t_town_type type)
{
	return k_drawing_orders[type];
}

VA(0x008a32c0, 0x45)
std::bitset<k_town_building_count> const& get_replaced_buildings(t_town_building building)
{
	static t_replacement_array const replacements;

	return replacements[building];
}
