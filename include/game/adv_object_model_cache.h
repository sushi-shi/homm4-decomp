// The models of the objects of the adventure map, each loaded once.
#ifndef ADV_OBJECT_MODEL_CACHE_H
#define ADV_OBJECT_MODEL_CACHE_H

#include <string>

#include "abstract_resource_cache.h"

class t_adv_object_model;

t_resource_cache<t_adv_object_model> get_adv_object_model_cache(std::string const& name);

#endif
