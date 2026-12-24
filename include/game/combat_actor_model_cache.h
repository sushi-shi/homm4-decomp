// The models of what stands on the battlefield.
//
// Evidence: only the functions that the units matched so far use are declared.
#ifndef COMBAT_ACTOR_MODEL_CACHE_H
#define COMBAT_ACTOR_MODEL_CACHE_H

#include "cached_ptr.h"
#include "creature_type.h"

class t_combat_actor_model;

t_cached_ptr<t_combat_actor_model> get_combat_actor_model(t_creature_type type, double scale);

#endif
