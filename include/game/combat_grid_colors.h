// The colors of the grid that the player can lay over the battlefield, for each terrain.
//
// Evidence: new in Complete; all names are ours. 0x005fee40 reads them from a table of the resource
// files, and show_combat_grid (0x00588b60) uses them.
#ifndef COMBAT_GRID_COLORS_H
#define COMBAT_GRID_COLORS_H

#include "terrain_type.h"

// The two kinds of squares, like those of a chessboard.
enum t_grid_square_kind
{
	k_odd_squares,
	k_even_squares,
	k_square_kind_count
};

struct t_combat_grid_color
{
	bool           is_transparent;
	unsigned short color;
};

struct t_combat_grid_colors
{
	int                 alpha; // 0 to 15
	t_combat_grid_color colors[k_square_kind_count];
};

t_combat_grid_colors const& get_combat_grid_colors(t_terrain_type terrain, bool on_bridge);

#endif
