#include "precompiled.h"

#include "material_icons.h"

#include "bitmap_layer_cache.h"
#include "material_keywords.h"

#include <vector>

char const* k_material_keyword[] = { "gold", "wood", "ore", "crystal", "sulfur", "mercury", "gems" };

t_bitmap_group_cache g_material_icons("materials");

namespace
{
	class t_material_cache
	{
	public:
		t_material_cache();

		t_bitmap_layer_cache const& operator[](t_material material) const
		{
			return m_icons[material];
		}

	private:
		std::vector<t_bitmap_layer_cache> m_icons;
	};

	t_material_cache::t_material_cache()
	{
		for (int i = 0; i < k_material_count; i++)
			m_icons.push_back(t_bitmap_layer_cache(g_material_icons, k_material_keyword[i]));
	}
}

t_cached_ptr<t_bitmap_layer> get_material_icon(t_material material)
{
	static t_material_cache const s_icons;

	return s_icons[material].get();
}
