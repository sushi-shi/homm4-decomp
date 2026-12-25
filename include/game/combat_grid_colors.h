// The colors of the grid that the player can lay over the battlefield, for each terrain.
#ifndef COMBAT_GRID_COLORS_H
#define COMBAT_GRID_COLORS_H

#include "terrain_type.h"

struct t_combat_grid_color
{
	bool           is_transparent;
	unsigned short color;
};

struct t_combat_grid_colors
{
	int                 alpha;
	t_combat_grid_color colors[2]; // the cells take them in turn, like a chessboard
};

t_combat_grid_colors const& get_combat_grid_colors(t_terrain_type terrain, bool on_bridge);

#endif
