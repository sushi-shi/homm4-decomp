// The size of a tile of the adventure map in pixels.
//
// Evidence: the names of the file and the constant are ours. 365 units store 64 and 32 in an
// initializer of their own, units of the adventure map and of the battlefield alike, so the
// constant stands in a common header.
#ifndef TILE_SIZE_H
#define TILE_SIZE_H

#include "screen_point.h"

int const k_adventure_tile_width = 64;
int const k_adventure_tile_height = 32;

static t_screen_point const k_tile_size(k_adventure_tile_width, k_adventure_tile_height);

#endif
