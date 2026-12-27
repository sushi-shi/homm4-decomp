// The colors of the grid that the player can lay over the battlefield, for each terrain.
#ifndef COMBAT_GRID_COLORS_H
#define COMBAT_GRID_COLORS_H

#include "fixed_ints.h"
#include "terrain_type.h"

struct t_combat_grid_color
{
	bool           is_transparent;
	u16 color;
};

struct t_combat_grid_colors
{
	i32                 alpha; // 0 to 15
	t_combat_grid_color colors[2]; // of the odd and of the even cells, like a chessboard
};

t_combat_grid_colors const& get_combat_grid_colors(t_terrain_type terrain, bool on_bridge);

#endif
