// Writes a picture of a whole level of the map to a file.
#ifndef DUMP_ENTIRE_MAP_IMAGE_H
#define DUMP_ENTIRE_MAP_IMAGE_H

#include "fixed_ints.h"

class t_abstract_adventure_map;

void dump_entire_map_image(t_abstract_adventure_map const& map, i32 level);

#endif
