// Colors for the numbers of a t_obstacle_brush_layer_map.
#ifndef OBSTACLE_BRUSH_LAYER_COLORS_H
#define OBSTACLE_BRUSH_LAYER_COLORS_H

#include <vector>

// Makes one color for each layer, from a dark blue green to a light one.
void build_obstacle_brush_layer_colors(int count, std::vector<unsigned short>& colors);

#endif
