// The models of what stands on the battlefield.
//
// Evidence: only the functions that the units matched so far use are declared.
#ifndef COMBAT_ACTOR_MODEL_CACHE_H
#define COMBAT_ACTOR_MODEL_CACHE_H

#include <string>

#include "cached_ptr.h"
#include "creature_type.h"
#include "town_type.h"

class t_combat_actor_model;

t_cached_ptr<t_combat_actor_model> get_combat_actor_model(t_creature_type type, double scale);
t_cached_ptr<t_combat_actor_model> get_combat_actor_model(t_town_type alignment, bool is_male, bool is_ranged,
                                                          bool is_spellcaster, double scale); // of a hero
t_cached_ptr<t_combat_actor_model> get_combat_actor_model(std::string const& name, double scale);

#endif
