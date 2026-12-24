// Draws the ground: the terrains, the roads and the transitions between them.
#ifndef DRAW_TERRAIN_H
#define DRAW_TERRAIN_H

#include "abstract_bitmap.h"
#include "abstract_tile.h"
#include "draw_adventure_tile.h"
#include "quad.h"
#include "screen_point.h"
#include "screen_rect.h"

namespace draw_terrain_details
{
	void draw_grid(t_quad<int> const& elevations, t_abstract_bitmap<unsigned short>& dest, t_screen_point const& pos,
	               t_screen_rect const& draw_rect);
}

#endif
