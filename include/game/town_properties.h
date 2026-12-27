// What the game knows about each kind of town.
#ifndef TOWN_PROPERTIES_H
#define TOWN_PROPERTIES_H

#include <string>

#include "fixed_ints.h"
#include "cached_ptr.h"
#include "town_type.h"

class t_bitmap_group;

// The name of the alignment, "Life" for the towns of Life.
std::string get_alignment_name(t_town_type type);

// The name of the kind of town, "Haven" for the towns of Life.
std::string get_town_type_name(t_town_type type);

// A picture for a list with rows of this height. -1 is a random town.
t_cached_ptr<t_bitmap_group> get_town_thumbnail(t_town_type type, i32 size);

#endif
