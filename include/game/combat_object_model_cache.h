// The models of the obstacles and other objects of the battlefield, scaled, by name.
//
// Evidence: the class is a t_resource_cache<t_compound_object_model> in the debug build;
// t_compound_object::read (0x00638360) shows its virtual table and get_name.
#ifndef COMBAT_OBJECT_MODEL_CACHE_H
#define COMBAT_OBJECT_MODEL_CACHE_H

#include <string>

#include "abstract_resource_cache.h"

class t_compound_object_model;

class t_combat_object_model_cache : public t_resource_cache<t_compound_object_model>
{
public:
	t_combat_object_model_cache()
	{
	}
	t_combat_object_model_cache(std::string const& name, double scale);
}; // SIZE(t_combat_object_model_cache, 0xc)

t_combat_object_model_cache get_combat_object_model_cache(std::string const& name, double scale);

#endif
