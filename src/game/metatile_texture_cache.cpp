#include "precompiled.h"

#include "metatile_texture_cache.h"

#include <assert.h>
#include <vector>

#include "abstract_resource_cache.h"
#include "enum_operators.h"
#include "metatile_texture.h"
#include "va.h"

typedef t_abstract_cache<t_metatile_texture>                         t_texture_cache;
typedef t_conversion_cache<t_metatile_texture_24, t_metatile_texture> t_texture_file_cache;
typedef std::vector<t_cached_ptr<t_metatile_texture> >               t_texture_ptr_vector;

namespace
{
	struct t_texture_info
	{
		int                           count;
		t_texture_cache const* const* caches;
	};

	typedef t_texture_info const* const t_terrain_texture_info_array[k_terrain_count];
	typedef t_texture_info const        t_road_texture_info_array[k_road_type_count - 1];
	typedef t_texture_ptr_vector*       t_terrain_texture_ptr_array[k_terrain_count];
	typedef t_texture_ptr_vector        t_road_texture_ptr_array[k_road_type_count - 1];

	VA(0x00797650, 0x1fc1)
	t_terrain_texture_info_array& get_terrain_texture_info_array()
	{
		DATA(0x00abfe60) static t_texture_file_cache water_1_1("water.1.1");
		DATA(0x00abfe50) static t_texture_file_cache water_1_2("water.1.2");
		DATA(0x00abfe40) static t_texture_file_cache water_2_1("water.2.1");
		DATA(0x00abfe30) static t_texture_file_cache water_2_2("water.2.2");
		DATA(0x00abfe20) static t_texture_file_cache grass_1_1("grass.1.1");
		DATA(0x00abfe10) static t_texture_file_cache grass_1_2("grass.1.2");
		DATA(0x00abfe00) static t_texture_file_cache grass_2_1("grass.2.1");
		DATA(0x00abfdf0) static t_texture_file_cache grass_2_2("grass.2.2");
		DATA(0x00abfde0) static t_texture_file_cache rough_1_1("rough.1.1");
		DATA(0x00abfdd0) static t_texture_file_cache rough_1_2("rough.1.2");
		DATA(0x00abfdc0) static t_texture_file_cache rough_2_1("rough.2.1");
		DATA(0x00abfdb0) static t_texture_file_cache rough_2_2("rough.2.2");
		DATA(0x00abfda0) static t_texture_file_cache swamp_1_1("swamp.1.1");
		DATA(0x00abfd90) static t_texture_file_cache swamp_1_2("swamp.1.2");
		DATA(0x00abfd80) static t_texture_file_cache swamp_2_1("swamp.2.1");
		DATA(0x00abfd70) static t_texture_file_cache swamp_2_2("swamp.2.2");
		DATA(0x00abfd60) static t_texture_file_cache lava_1_1("lava.1.1");
		DATA(0x00abfd50) static t_texture_file_cache lava_1_2("lava.1.2");
		DATA(0x00abfd40) static t_texture_file_cache lava_2_1("lava.2.1");
		DATA(0x00abfd30) static t_texture_file_cache lava_2_2("lava.2.2");
		DATA(0x00abfd20) static t_texture_file_cache snow_1_1("snow.1.1");
		DATA(0x00abfd10) static t_texture_file_cache snow_1_2("snow.1.2");
		DATA(0x00abfd00) static t_texture_file_cache snow_2_1("snow.2.1");
		DATA(0x00abfcf0) static t_texture_file_cache snow_2_2("snow.2.2");
		DATA(0x00abfce0) static t_texture_file_cache dirt_1_1("dirt.1.1");
		DATA(0x00abfcd0) static t_texture_file_cache dirt_1_2("dirt.1.2");
		DATA(0x00abfcc0) static t_texture_file_cache dirt_2_1("dirt.2.1");
		DATA(0x00abfcb0) static t_texture_file_cache dirt_2_2("dirt.2.2");
		DATA(0x00abfca0) static t_texture_file_cache subterranean_1_1("subterranean.1.1");
		DATA(0x00abfc90) static t_texture_file_cache subterranean_1_2("subterranean.1.2");
		DATA(0x00abfc80) static t_texture_file_cache subterranean_2_1("subterranean.2.1");
		DATA(0x00abfc70) static t_texture_file_cache subterranean_2_2("subterranean.2.2");
		DATA(0x00abfc60) static t_texture_file_cache water_river_1("river.water.1");
		DATA(0x00abfc50) static t_texture_file_cache water_river_2("river.water.2");
		DATA(0x00abfc40) static t_texture_file_cache lava_river_1("river.lava.1");
		DATA(0x00abfc30) static t_texture_file_cache lava_river_2("river.lava.2");
		DATA(0x00abfc20) static t_texture_file_cache ice_river_1("river.ice.1");
		DATA(0x00abfc10) static t_texture_file_cache ice_river_2("river.ice.2");
		DATA(0x00abfc00) static t_texture_file_cache sand_1_1("sand.1.1");
		DATA(0x00abfbf0) static t_texture_file_cache sand_1_2("sand.1.2");
		DATA(0x00abfbe0) static t_texture_file_cache sand_2_1("sand.2.1");
		DATA(0x00abfbd0) static t_texture_file_cache sand_2_2("sand.2.2");
		DATA(0x00abfbc0) static t_texture_file_cache magic_all("magic.all");
		DATA(0x00abfbb0) static t_texture_file_cache magic_life("magic.life");
		DATA(0x00abfba0) static t_texture_file_cache magic_order("magic.order");
		DATA(0x00abfb90) static t_texture_file_cache magic_death_1("magic.death.1");
		DATA(0x00abfb80) static t_texture_file_cache magic_death_2("magic.death.2");
		DATA(0x00abfb70) static t_texture_file_cache magic_chaos_1("magic.chaos.1");
		DATA(0x00abfb60) static t_texture_file_cache magic_chaos_2("magic.chaos.2");
		DATA(0x00abfb50) static t_texture_file_cache magic_nature_1("magic.nature.1");
		DATA(0x00abfb40) static t_texture_file_cache magic_nature_2("magic.nature.2");
		DATA(0x00abfb30) static t_texture_file_cache personal_combat_1("special.personal_combat.1");
		DATA(0x00abfb20) static t_texture_file_cache personal_combat_2("special.personal_combat.2");

		DATA(0x0098c848) static t_texture_cache const* const water_1_caches[] = { &water_1_1, &water_1_2 };
		DATA(0x0098c850) static t_texture_cache const* const water_2_caches[] = { &water_2_1, &water_2_2 };
		DATA(0x0098c858) static t_texture_cache const* const grass_1_caches[] = { &grass_1_1, &grass_1_2 };
		DATA(0x0098c860) static t_texture_cache const* const grass_2_caches[] = { &grass_2_1, &grass_2_2 };
		DATA(0x0098c868) static t_texture_cache const* const rough_1_caches[] = { &rough_1_1, &rough_1_2 };
		DATA(0x0098c870) static t_texture_cache const* const rough_2_caches[] = { &rough_2_1, &rough_2_2 };
		DATA(0x0098c878) static t_texture_cache const* const swamp_1_caches[] = { &swamp_1_1, &swamp_1_2 };
		DATA(0x0098c880) static t_texture_cache const* const swamp_2_caches[] = { &swamp_2_1, &swamp_2_2 };
		DATA(0x0098c888) static t_texture_cache const* const lava_1_caches[] = { &lava_1_1, &lava_1_2 };
		DATA(0x0098c890) static t_texture_cache const* const lava_2_caches[] = { &lava_2_1, &lava_2_2 };
		DATA(0x0098c898) static t_texture_cache const* const snow_1_caches[] = { &snow_1_1, &snow_1_2 };
		DATA(0x0098c8a0) static t_texture_cache const* const snow_2_caches[] = { &snow_2_1, &snow_2_2 };
		DATA(0x0098c8a8) static t_texture_cache const* const sand_1_caches[] = { &sand_1_1, &sand_1_2 };
		DATA(0x0098c8b0) static t_texture_cache const* const sand_2_caches[] = { &sand_2_1, &sand_2_2 };
		DATA(0x0098c8b8) static t_texture_cache const* const dirt_1_caches[] = { &dirt_1_1, &dirt_1_2 };
		DATA(0x0098c8c0) static t_texture_cache const* const dirt_2_caches[] = { &dirt_2_1, &dirt_2_2 };
		DATA(0x0098c8c8) static t_texture_cache const* const subterranean_1_caches[] = { &subterranean_1_1, &subterranean_1_2 };
		DATA(0x0098c8d0) static t_texture_cache const* const subterranean_2_caches[] = { &subterranean_2_1, &subterranean_2_2 };
		DATA(0x0098c8d8) static t_texture_cache const* const water_river_caches[] = { &water_river_1, &water_river_2 };
		DATA(0x0098c8e0) static t_texture_cache const* const lava_river_caches[] = { &lava_river_1, &lava_river_2 };
		DATA(0x0098c8e8) static t_texture_cache const* const ice_river_caches[] = { &ice_river_1, &ice_river_2 };
		DATA(0x0098c8f0) static t_texture_cache const* const magic_all_caches[] = { &magic_all };
		DATA(0x0098c8f4) static t_texture_cache const* const magic_life_caches[] = { &magic_life };
		DATA(0x0098c8f8) static t_texture_cache const* const magic_order_caches[] = { &magic_order };
		DATA(0x0098c8fc) static t_texture_cache const* const magic_death_caches[] = { &magic_death_1, &magic_death_2 };
		DATA(0x0098c904) static t_texture_cache const* const magic_chaos_caches[] = { &magic_chaos_1, &magic_chaos_2 };
		DATA(0x0098c90c) static t_texture_cache const* const magic_nature_caches[] = { &magic_nature_1, &magic_nature_2 };
		DATA(0x0098c914) static t_texture_cache const* const personal_combat_caches[] = { &personal_combat_1, &personal_combat_2 };

		DATA(0x0098c920) static t_texture_info const water_info[] = { { 2, water_1_caches }, { 2, water_2_caches } };
		DATA(0x0098c930) static t_texture_info const grass_info[] = { { 2, grass_1_caches }, { 2, grass_2_caches } };
		DATA(0x0098c940) static t_texture_info const rough_info[] = { { 2, rough_1_caches }, { 2, rough_2_caches } };
		DATA(0x0098c950) static t_texture_info const swamp_info[] = { { 2, swamp_1_caches }, { 2, swamp_2_caches } };
		DATA(0x0098c960) static t_texture_info const lava_info[] = { { 2, lava_1_caches }, { 2, lava_2_caches } };
		DATA(0x0098c970) static t_texture_info const snow_info[] = { { 2, snow_1_caches }, { 2, snow_2_caches } };
		DATA(0x0098c980) static t_texture_info const sand_info[] = { { 2, sand_1_caches }, { 2, sand_2_caches } };
		DATA(0x0098c990) static t_texture_info const dirt_info[] = { { 2, dirt_1_caches }, { 2, dirt_2_caches } };
		DATA(0x0098c9a0) static t_texture_info const subterranean_info[] = { { 2, subterranean_1_caches }, { 2, subterranean_2_caches } };
		DATA(0x0098c9b0) static t_texture_info const water_river_info[] = { { 2, water_river_caches } };
		DATA(0x0098c9b8) static t_texture_info const lava_river_info[] = { { 2, lava_river_caches } };
		DATA(0x0098c9c0) static t_texture_info const ice_river_info[] = { { 2, ice_river_caches } };
		DATA(0x0098c9c8) static t_texture_info const magic_all_info[] = { { 1, magic_all_caches } };
		DATA(0x0098c9d0) static t_texture_info const magic_life_info[] = { { 1, magic_life_caches } };
		DATA(0x0098c9d8) static t_texture_info const magic_order_info[] = { { 1, magic_order_caches } };
		DATA(0x0098c9e0) static t_texture_info const magic_death_info[] = { { 2, magic_death_caches } };
		DATA(0x0098c9e8) static t_texture_info const magic_chaos_info[] = { { 2, magic_chaos_caches } };
		DATA(0x0098c9f0) static t_texture_info const magic_nature_info[] = { { 2, magic_nature_caches } };
		DATA(0x0098c9f8) static t_texture_info const personal_combat_info[] = { { 2, personal_combat_caches } };

		DATA(0x0098ca00)
		static t_texture_info const* const terrain_info[k_terrain_count] = {
			water_info,
			grass_info,
			rough_info,
			swamp_info,
			lava_info,
			snow_info,
			sand_info,
			dirt_info,
			subterranean_info,
			water_river_info,
			lava_river_info,
			ice_river_info,
			magic_all_info,
			magic_life_info,
			magic_order_info,
			magic_death_info,
			magic_chaos_info,
			magic_nature_info,
			personal_combat_info,
		};

		return terrain_info;
	}

	VA(0x00799990, 0x44c)
	t_road_texture_info_array& get_road_texture_info_array()
	{
		DATA(0x00abfb10) static t_texture_file_cache gravel_1("road.gravel.1");
		DATA(0x00abfb00) static t_texture_file_cache gravel_2("road.gravel.2");
		DATA(0x00abfaf0) static t_texture_file_cache dirt_1("road.dirt.1");
		DATA(0x00abfae0) static t_texture_file_cache dirt_2("road.dirt.2");
		DATA(0x00abfad0) static t_texture_file_cache cobblestone_1("road.cobblestone.1");
		DATA(0x00abfac0) static t_texture_file_cache cobblestone_2("road.cobblestone.2");

		DATA(0x0098ca4c) static t_texture_cache const* const gravel_caches[] = { &gravel_1, &gravel_2 };
		DATA(0x0098ca54) static t_texture_cache const* const dirt_caches[] = { &dirt_1, &dirt_2 };
		DATA(0x0098ca5c) static t_texture_cache const* const cobblestone_caches[] = { &cobblestone_1, &cobblestone_2 };

		DATA(0x0098ca68)
		static t_texture_info const road_info[k_road_type_count - 1] = {
			{ 2, gravel_caches },
			{ 2, dirt_caches },
			{ 2, cobblestone_caches },
		};

		return road_info;
	}

	t_texture_info const& get_road_texture_info(t_road_type type)
	{
		DATA(0x00abfab4)
		static t_road_texture_info_array& road_info_array = get_road_texture_info_array();

		return road_info_array[type - 1];
	}

	inline t_texture_info const& get_terrain_texture_info(t_terrain_type type, int subtype)
	{
		DATA(0x00ad3e2c)
		static t_terrain_texture_info_array& terrain_info_array = get_terrain_texture_info_array();

		return terrain_info_array[type][subtype];
	}

	VA(0x00799e40, 0x62a)
	t_terrain_texture_ptr_array& get_terrain_texture_ptr_array()
	{
		DATA(0x00abfa90) static t_texture_ptr_vector water_textures[2];
		DATA(0x00abfa70) static t_texture_ptr_vector grass_textures[2];
		DATA(0x00abfa50) static t_texture_ptr_vector rough_textures[2];
		DATA(0x00abfa30) static t_texture_ptr_vector swamp_textures[2];
		DATA(0x00abfa10) static t_texture_ptr_vector lava_textures[2];
		DATA(0x00abf9f0) static t_texture_ptr_vector snow_textures[2];
		DATA(0x00abf9d0) static t_texture_ptr_vector sand_textures[2];
		DATA(0x00abf9b0) static t_texture_ptr_vector dirt_textures[2];
		DATA(0x00abf988) static t_texture_ptr_vector subterranean_textures[2];
		DATA(0x00abf978) static t_texture_ptr_vector water_river_textures[1];
		DATA(0x00abf968) static t_texture_ptr_vector lava_river_textures[1];
		DATA(0x00abf958) static t_texture_ptr_vector ice_river_textures[1];
		DATA(0x00abf948) static t_texture_ptr_vector magic_all_textures[1];
		DATA(0x00abf938) static t_texture_ptr_vector magic_life_textures[1];
		DATA(0x00abf928) static t_texture_ptr_vector magic_order_textures[1];
		DATA(0x00abf918) static t_texture_ptr_vector magic_death_textures[1];
		DATA(0x00abf900) static t_texture_ptr_vector magic_chaos_textures[1];
		DATA(0x00abf8f0) static t_texture_ptr_vector magic_nature_textures[1];
		DATA(0x00abf8e0) static t_texture_ptr_vector personal_combat_textures[1];

		DATA(0x00a732a8)
		static t_texture_ptr_vector* terrain_textures[k_terrain_count] = {
			water_textures,
			grass_textures,
			rough_textures,
			swamp_textures,
			lava_textures,
			snow_textures,
			sand_textures,
			dirt_textures,
			subterranean_textures,
			water_river_textures,
			lava_river_textures,
			ice_river_textures,
			magic_all_textures,
			magic_life_textures,
			magic_order_textures,
			magic_death_textures,
			magic_chaos_textures,
			magic_nature_textures,
			personal_combat_textures,
		};
		DATA(0x00a732f4)
		static bool is_first_terrain_call = true;

		assert(is_first_terrain_call);
		if (is_first_terrain_call)
		{
			for (t_terrain_type type = k_terrain_water; type < k_terrain_count; enum_incr(type))
			{
				int subtype_count = get_terrain_subtype_count(type);

				for (int subtype = 0; subtype < subtype_count; subtype++)
				{
					int texture_count = get_terrain_texture_info(type, subtype).count;

					terrain_textures[type][subtype].resize(texture_count);
				}
			}
			is_first_terrain_call = false;
		}
		return terrain_textures;
	}

	VA(0x0079a6d0, 0x1c9)
	t_road_texture_ptr_array& get_road_texture_ptr_array()
	{
		DATA(0x00abf8a8)
		static t_texture_ptr_vector road_textures[k_road_type_count - 1];
		DATA(0x00a732f5)
		static bool                 is_first_road_call = true;

		assert(is_first_road_call);
		if (is_first_road_call)
		{
			for (t_road_type type = k_road_gravel; type < k_road_type_count; enum_incr(type))
			{
				int texture_count = get_road_texture_info(type).count;

				road_textures[type - 1].resize(texture_count);
			}
			is_first_road_call = false;
		}
		return road_textures;
	}

	inline t_cached_ptr<t_metatile_texture>& get_road_texture_ptr(t_road_type type, int texture_num)
	{
		DATA(0x00ad3e24)
		static t_road_texture_ptr_array& road_ptr_array = get_road_texture_ptr_array();

		return road_ptr_array[type - 1][texture_num];
	}

	inline t_cached_ptr<t_metatile_texture>& get_terrain_texture_ptr(t_terrain_type type, int subtype, int texture_num)
	{
		DATA(0x00ad3e1c)
		static t_terrain_texture_ptr_array& terrain_ptr_array = get_terrain_texture_ptr_array();

		return terrain_ptr_array[type][subtype][texture_num];
	}
}

VA(0x0079a8c0, 0x35)
int get_metatile_texture_count(t_road_type road_type)
{
	assert(road_type >= 0 && road_type < k_road_type_count);
	assert(road_type != k_road_none);
	return get_road_texture_info(road_type).count;
}

VA(0x0079a900, 0x42)
int get_metatile_texture_count(t_terrain_type terrain, int terrain_subtype)
{
	assert(terrain >= 0 && terrain < k_terrain_count);
	assert(terrain_subtype >= 0 && terrain_subtype < get_terrain_subtype_count(terrain));
	return get_terrain_texture_info(terrain, terrain_subtype).count;
}

VA(0x0079a950, 0x18c)
t_cached_ptr<t_metatile_texture> get_metatile_texture(t_road_type road_type, int texture_num)
{
	assert(road_type >= 0 && road_type < k_road_type_count);
	assert(road_type != k_road_none);
	assert(texture_num >= 0 && texture_num < get_road_texture_info(road_type).count);

	t_cached_ptr<t_metatile_texture>& texture = get_road_texture_ptr(road_type, texture_num);

	if (texture.get() == 0)
		texture = get_road_texture_info(road_type).caches[texture_num]->get();
	return texture;
}

VA(0x0079aae0, 0x19e)
t_cached_ptr<t_metatile_texture> get_metatile_texture(t_terrain_type terrain, int terrain_subtype, int texture_num)
{
	assert(terrain >= 0 && terrain < k_terrain_count);
	assert(terrain_subtype >= 0 && terrain_subtype < get_terrain_subtype_count(terrain));
	assert(texture_num >= 0 && texture_num < get_terrain_texture_info(terrain, terrain_subtype).count);

	t_cached_ptr<t_metatile_texture>& texture = get_terrain_texture_ptr(terrain, terrain_subtype, texture_num);

	if (texture.get() == 0)
		texture = get_terrain_texture_info(terrain, terrain_subtype).caches[texture_num]->get();
	return texture;
}
