// Sizes on the battlefield.
//
// Evidence: 84 units of the battlefield store these five pairs one after the other, behind k_tile_size. All
// names are ours, and what the last four measure is not known yet.
#ifndef BATTLEFIELD_SIZE_H
#define BATTLEFIELD_SIZE_H

#include "screen_point.h"
#include "tile_size.h"

static t_screen_point const k_battlefield_size(1180, 1024);
static t_screen_point const k_unknown_battlefield_size_1(64, 32);
static t_screen_point const k_unknown_battlefield_size_2(32, 16);
static t_screen_point const k_unknown_battlefield_size_3(8, 8);
static t_screen_point const k_unknown_battlefield_size_4(2, 1);

#endif
