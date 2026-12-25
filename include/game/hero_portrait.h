// The faces of the heroes.
#ifndef HERO_PORTRAIT_H
#define HERO_PORTRAIT_H

#include "cached_ptr.h"

#include <string>

class t_bitmap_layer;
class t_external_string;

// Evidence: our name for the text "gathering_storm_required_error"
extern t_external_string const k_map_needs_addition;

t_cached_ptr<t_bitmap_layer> get_dead_portrait(int size); // the stone that stands for every dead hero
t_cached_ptr<t_bitmap_layer> get_hero_portrait(int portrait_id, int size);
int                          find_hero_portrait(std::string const& keyword); // -1 if there is none
int                          get_hero_portrait_count();
bool                         is_hero_portrait_available(int portrait_id); // not if its addition is not installed

#endif
