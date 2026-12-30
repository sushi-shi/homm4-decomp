#include "precompiled.h"
#include "combat_grid_colors.h"

#include <iostream>
#include <memory.h>
#include <stdlib.h>
#include <string>

#include "convert_16_bit.h"
#include "elements_of.h"
#include "string_insensitive_compare.h"
#include "pointer_cache.h"
#include "table.h"
#include "terrain.h"

int const k_terrain_colors_count = k_terrain_subterranean + 1;

namespace
{
	// What the table has for the squares of each kind.
	enum t_square_column
	{
		k_transparent_column,
		k_red_column,
		k_green_column,
		k_blue_column,
		k_square_column_count
	};

	// The columns of the table.
	enum t_grid_color_column
	{
		k_terrain_column,
		k_alpha_column,
		k_odd_squares_column,
		k_even_squares_column = k_odd_squares_column + k_square_column_count
	};
}

DATA_AT(0x00aa6f50)
static t_combat_grid_colors g_bridge_colors;
DATA_AT(0x00aa6ee0)
static t_combat_grid_colors g_terrain_colors[k_terrain_colors_count];

DATA_AT(0x00aa6ed8)
static t_pointer_cache<t_table> g_colors_table("combat_grid_colors");

DATA_AT(0x00aa6ec8)
static std::string const k_bridge_keyword = "bridge";
DATA_AT(0x00aa6eb8)
static std::string const k_yes_keyword = "yes";
// Dead in retail (never used).
DATA_AT(0x00aa6ea8)
static std::string const k_no_keyword = "no";

DATA_AT(0x00aa6f5e)
static bool g_colors_read = false;

VA(0x005fee40, 0x2dd)
void read_combat_grid_colors()
{
	g_colors_read = true;
	memset(&g_bridge_colors, 0, sizeof(g_bridge_colors));
	memset(g_terrain_colors, 0, sizeof(g_terrain_colors));

	t_cached_ptr<t_table> table = g_colors_table.get();
	t_table::iterator     row = table->begin();

	// Two rows of headings.
	row++;
	row++;
	while (row != table->end())
	{
		std::string keyword = (*row)[k_terrain_column];

		if (keyword.empty())
		{
			row++;
			continue;
		}

		t_combat_grid_colors* colors = NULL;

		if (string_insensitive_compare(keyword, k_bridge_keyword) == 0)
			colors = &g_bridge_colors;
		else
		{
			t_terrain_type terrain = get_terrain_type(keyword);

			if (terrain < k_terrain_colors_count && terrain >= 0)
				colors = &g_terrain_colors[terrain];
		}
		if (colors == NULL)
		{
			row++;
			continue;
		}
		colors->alpha = atoi((*row)[k_alpha_column].c_str());
		for (unsigned int i = 0; i < k_square_kind_count; i++)
		{
			t_combat_grid_color& color = colors->colors[i];
			int                  column = i == k_odd_squares ? k_odd_squares_column : k_even_squares_column;

			color.is_transparent = string_insensitive_compare((*row)[column + k_transparent_column], k_yes_keyword) == 0;

			int red = atoi((*row)[column + k_red_column].c_str());
			int green = atoi((*row)[column + k_green_column].c_str());
			int blue = atoi((*row)[column + k_blue_column].c_str());

			color.color = convert_to_16_bit(red, green, blue);
		}
		row++;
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
	if (terrain < 0 || terrain >= ELEMENTS_OF(g_terrain_colors))
		return g_terrain_colors[k_terrain_water];
	return g_terrain_colors[terrain];
}
