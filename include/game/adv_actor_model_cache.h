// The models of what walks over the adventure map.
//
// Evidence: only the functions that the units matched so far use are declared.
#ifndef ADV_ACTOR_MODEL_CACHE_H
#define ADV_ACTOR_MODEL_CACHE_H

#include <string>

#include "cached_ptr.h"
#include "creature_type.h"
#include "town_type.h"

class t_adv_actor_model;

namespace adv_actor_model_cache_details
{
	// Each source that includes this header constructs one, so the cache exists before anything uses it.
	class t_initializer
	{
	public:
		t_initializer();
	};

	static t_initializer s_initializer;
}

t_abstract_cache<t_adv_actor_model>& get_adv_actor_model_cache(std::string const& name);
t_cached_ptr<t_adv_actor_model>      get_adv_model(t_creature_type type);
t_cached_ptr<t_adv_actor_model>      get_adv_model(t_town_type alignment, bool is_male, bool is_spellcaster); // of a hero

// The names of these models.
std::string get_adv_model_name(t_creature_type type);
std::string get_adv_model_name(t_town_type alignment, bool is_male, bool is_spellcaster);

std::string map_adv_actor_model_name(std::string const& name);

#endif
