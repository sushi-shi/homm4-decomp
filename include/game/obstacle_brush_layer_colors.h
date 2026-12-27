// Colors for the numbers of a t_obstacle_brush_layer_map.
#ifndef OBSTACLE_BRUSH_LAYER_COLORS_H
#define OBSTACLE_BRUSH_LAYER_COLORS_H

#include <vector>

#include "fixed_ints.h"

// Makes one color for each layer, from a dark blue green to a light one.
void build_obstacle_brush_layer_colors(i32 count, std::vector<u16>& colors);

#endif
