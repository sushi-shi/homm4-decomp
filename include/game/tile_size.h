// The size of a tile of the adventure map in pixels.
#ifndef TILE_SIZE_H
#define TILE_SIZE_H

#include "screen_point.h"

int const k_adventure_tile_width = 64;
int const k_adventure_tile_height = 32;

static t_screen_point const k_tile_size(k_adventure_tile_width, k_adventure_tile_height);

#endif
