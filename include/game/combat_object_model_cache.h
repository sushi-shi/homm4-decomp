// The model of an obstacle or a shadow on the battlefield, read when it is needed.
//
// Evidence: the debug map has the class and get_combat_object_model_cache (0x00607360), which calls the copy constructor
// and set of t_resource_cache.
#ifndef COMBAT_OBJECT_MODEL_CACHE_H
#define COMBAT_OBJECT_MODEL_CACHE_H

#include <string>

#include "abstract_resource_cache.h"

class t_compound_object_model;

class t_combat_object_model_cache : public t_resource_cache<t_compound_object_model>
{
};

t_combat_object_model_cache get_combat_object_model_cache(std::string const& name, double scale);

#endif
