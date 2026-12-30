// The faces of the heroes.
#ifndef HERO_PORTRAIT_H
#define HERO_PORTRAIT_H

#include "fixed_ints.h"
#include "cached_ptr.h"

#include <string>

class t_bitmap_layer;
class t_external_string;

// The text "gathering_storm_required_error".
extern t_external_string const k_text_gathering_storm_required_error;

t_cached_ptr<t_bitmap_layer> get_dead_portrait(i32 size); // the stone that stands for every dead hero
t_cached_ptr<t_bitmap_layer> get_hero_portrait(i32 portrait_id, i32 size);
i32                          find_hero_portrait(std::string const& keyword); // -1 if there is none
i32                          get_hero_portrait_count();
bool                         is_hero_portrait_available(i32 portrait_id); // not if its addition is not installed

#endif
