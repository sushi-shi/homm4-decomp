#include "precompiled.h"

#include "adv_object_list_image.h"

#include "adv_dwelling.h"
#include "adventure_map.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "creature_traits.h"
#include "creature_type.h"
#include "footprint.h"
#include "map_rect_2d.h"
#include "screen_rect.h"
#include "terrain.h"
#include "town.h"
#include "town_properties.h"
#include "va.h"

namespace
{
	DATA(0x00a8f4c0)
	t_bitmap_group_cache const g_town_graph("town.graph");

	int const k_small_size = 89;
	int const k_large_size = 140;

	t_town_building const k_creature_buildings[] = {
		k_building_dwelling_1, k_building_dwelling_2, k_building_dwelling_3, k_building_dwelling_4,       k_building_dwelling_5,
		k_building_dwelling_6, k_building_dwelling_7, k_building_dwelling_8, k_building_creature_portal,
	};

	t_town_building const k_magic_buildings[] = {
		k_building_mage_guild_1, k_building_mage_guild_2, k_building_mage_guild_3, k_building_mage_guild_4,
		k_building_mage_guild_5, k_building_library_1,    k_building_library_2,
	};

	t_town_building const k_misc_buildings[] = {
		k_building_village_hall,       k_building_town_hall,      k_building_city_hall,
		k_building_caravan,            k_building_prison,         k_building_tavern,
		k_building_blacksmith,         k_building_seminary,       k_building_stables,
		k_building_abbey,              k_building_university,     k_building_treasury,
		k_building_skeleton_transformer, k_building_necromancy_amplifier, k_building_academy,
		k_building_training_grounds,   k_building_mana_vortex,    k_building_creature_portal,
		k_building_rainbow,            k_building_grove,          k_building_breeding_pit,
		k_building_magic_dampener,     k_building_arena,
	};
}

VA(0x0044b9b0, 0x125)
t_adv_object_list_image::t_adv_object_list_image(t_mode mode)
{
	m_bars = g_town_graph.get();
	m_mode = mode;
}

VA(0x0044bae0, 0x15a)
void t_adv_object_list_image::create_renderer(t_adventure_map const& map, int team, t_screen_point const& size,
                                              t_cached_ptr<t_bitmap_layer> frame)
{
	t_adv_map_point const& position = m_object->get_position();
	t_map_point_2d const&  extent = m_object->get_footprint().get_size();

	m_renderer = new t_micro_map_renderer(map, position.level, team, size, frame, t_map_rect_2d(position, extent));
}

VA(0x0044bc40, 0xef)
t_micro_map_renderer& t_adv_object_list_image::get_map_renderer(t_adventure_map const& map, int team,
                                                                t_screen_point const& size, t_cached_ptr<t_bitmap_layer> frame)
{
	if (m_renderer.get() == 0)
		create_renderer(map, team, size, frame);
	return *m_renderer;
}

VA(0x0044bd30, 0x2a2)
void t_adv_object_list_image::draw_bar(std::string area_name, std::string bar_name, t_town* town,
                                       t_town_building const* buildings, int count, int maximum)
{
	t_screen_rect         area = m_thumbnail->find(area_name)->get_rect();
	t_screen_rect         rect = area;
	t_bitmap_layer const* bar = m_bars->find(bar_name);
	t_bitmap_layer const* shadow = m_bars->find(bar_name + " shadow");
	int                   built_count = 0;
	int                   legal_count = 0;
	int                   i;

	for (i = 0; i < count; i++)
	{
		t_town_building building = buildings[i];

		if (town->is_legal(building))
		{
			legal_count++;
			if (town->has(building))
				built_count++;
		}
	}
	if (legal_count > maximum)
		legal_count = maximum;

	rect -= area.top_left();
	if (legal_count == 0)
		rect.right = 0;
	else
		rect.right = (rect.right - 1) * built_count / legal_count;
	rect.bottom--;
	rect += t_screen_point(1, 1);
	shadow->draw_to(rect, *m_bitmap.get_bitmap(), area.top_left() + t_screen_point(1, 1));
	rect -= t_screen_point(1, 1);
	bar->draw_to(rect, *m_bitmap.get_bitmap(), area.top_left());
}

VA(0x0044bfe0, 0x265)
t_image_buffer const& t_adv_object_list_image::get_bitmap()
{
	if (m_bitmap.get_bitmap() == 0)
	{
		t_bitmap_layer const* background = m_thumbnail->find(k_terrain_keyword[m_terrain]);

		m_bitmap = t_image_buffer(background->get_width(), background->get_height());

		t_abstract_bitmap<unsigned short>& bitmap = *m_bitmap.get_bitmap();
		t_bitmap_layer const*              layer;

		background->draw_to(bitmap);
		layer = m_thumbnail->find(m_layer_name);
		if (layer != 0)
			layer->draw_to(bitmap);

		t_town* town = dynamic_cast<t_town*>(m_object.get());

		if (town != 0)
		{
			m_buildings = town->get_buildings();
			draw_bar("misc", "misc", town, k_misc_buildings, sizeof(k_misc_buildings) / sizeof(k_misc_buildings[0]), 100);
			draw_bar("magic", "magic", town, k_magic_buildings, sizeof(k_magic_buildings) / sizeof(k_magic_buildings[0]), 100);
			draw_bar("creatures", "creatures", town, k_creature_buildings,
			         sizeof(k_creature_buildings) / sizeof(k_creature_buildings[0]), 6);
		}
	}
	return m_bitmap;
}

VA(0x0044c250, 0x20f)
void t_adv_object_list_image::set_dwelling(t_adv_dwelling* dwelling)
{
	if (m_object.get() != dwelling)
	{
		m_bitmap = t_image_buffer();
		m_renderer = 0;
		m_object = dwelling;
		m_layer_name = get_keyword(static_cast<t_creature_type>(dwelling->get_major_subtype()));

		t_town_type alignment = get_traits(static_cast<t_creature_type>(dwelling->get_major_subtype())).alignment;

		m_thumbnail = get_town_thumbnail(alignment, m_mode == k_mode_small ? k_small_size : k_large_size);

		t_adv_map_point position;

		if (dwelling->get_trigger_cell(position))
		{
			t_adventure_map const& map = *dwelling->get_map();

			m_terrain = map[position].get_terrain();
		}
		else
			m_terrain = k_terrain_grass;
		m_terrain = get_basic_terrain(m_terrain);
	}
}

VA(0x0044c460, 0x294)
void t_adv_object_list_image::set_town(t_town* town)
{
	if (m_object.get() != town || m_buildings != town->get_buildings())
	{
		m_bitmap = t_image_buffer();
		if (town->has(k_building_castle))
			m_layer_name = "castle";
		else if (town->has(k_building_citadel))
			m_layer_name = "citadel";
		else if (town->has(k_building_fort))
			m_layer_name = "fort";
		else
			m_layer_name = "village";
		if (m_object.get() != town)
		{
			m_renderer = 0;
			m_object = town;
			m_thumbnail = get_town_thumbnail(town->get_type(), m_mode == k_mode_small ? k_small_size : k_large_size);
			m_terrain = get_basic_terrain(town->get_terrain());
		}
	}
}
