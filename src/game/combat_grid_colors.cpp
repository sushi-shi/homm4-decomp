// The colors of the grid that the player can lay over the battlefield, from a table of the resource files.
#include "precompiled.h"
#include "combat_grid_colors.h"

#include <iostream>
#include <memory.h>
#include <stdlib.h>
#include <string>

#include "convert_16_bit.h"
#include "string_insensitive_compare.h"
#include "table.h"
#include "pointer_cache.h"
#include "terrain.h"
#include "va.h"

int const k_terrain_colors_count = 9;

DATA(0x00aa6ed8)
static t_pointer_cache<t_table> g_colors_table("combat_grid_colors");

DATA(0x00aa6ec8)
static std::string const k_bridge_keyword = "bridge";
DATA(0x00aa6eb8)
static std::string const k_yes_keyword = "yes";
// Dead in retail (never used):
DATA(0x00aa6ea8)
static std::string const k_no_keyword = "no";

DATA(0x00aa6ee0)
static t_combat_grid_colors g_terrain_colors[k_terrain_colors_count];
DATA(0x00aa6f50)
static t_combat_grid_colors g_bridge_colors;
DATA(0x00aa6f5e)
static bool                 g_colors_read = false;

// Evidence: 93 %, the last reference to the table is a call in ours: the original has 10 to 73 tuples more somewhere.
VA(0x005fee40, 0x2dd)
static void read_combat_grid_colors()
{
	g_colors_read = true;
	memset(&g_bridge_colors, 0, sizeof(g_bridge_colors));
	memset(g_terrain_colors, 0, sizeof(g_terrain_colors));

	t_cached_ptr<t_table> table = g_colors_table.get();
	t_table::iterator     row = table->begin();

	// Two rows of headings.
	row++;
	row++;
	for (; row != table->end(); row++)
	{
		std::string keyword = (*row)[0];

		if (keyword.empty())
			continue;

		t_combat_grid_colors* colors = 0;

		if (string_insensitive_compare(keyword, k_bridge_keyword) == 0)
			colors = &g_bridge_colors;
		else
		{
			t_terrain_type terrain = get_terrain_type(keyword);

			if (terrain < k_terrain_colors_count && terrain >= 0)
				colors = &g_terrain_colors[terrain];
		}
		if (colors == 0)
			continue;
		colors->alpha = atoi((*row)[1].c_str());
		for (unsigned int i = 0; i < 2; i++)
		{
			t_combat_grid_color& color = colors->colors[i];
			int                  column = i == 0 ? 2 : 6;

			color.is_transparent = string_insensitive_compare((*row)[column], k_yes_keyword) == 0;

			int red = atoi((*row)[column + 1].c_str());
			int green = atoi((*row)[column + 2].c_str());
			int blue = atoi((*row)[column + 3].c_str());

			color.color = convert_to_16_bit(red, green, blue);
		}
	}
}

VA(0x005ff120, 0x43)
t_combat_grid_colors const& get_combat_grid_colors(t_terrain_type terrain, bool on_bridge)
{
	if (!g_colors_read)
		read_combat_grid_colors();
	if (on_bridge)
		return g_bridge_colors;
	terrain = get_basic_terrain(terrain);
	if (terrain < 0 || terrain >= sizeof(g_terrain_colors) / sizeof(g_terrain_colors[0]))
		return g_terrain_colors[0];
	return g_terrain_colors[terrain];
}
