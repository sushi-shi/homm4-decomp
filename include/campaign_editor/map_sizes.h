#ifndef MAP_SIZES_H
#define MAP_SIZES_H

#include "map_size.h"

// The tiles on a side of a map.
//
// Evidence: the object holds the table and this function; campaign_doc makes a new map with it.
// The names are ours.
int get_map_size(t_map_size type);

#endif
