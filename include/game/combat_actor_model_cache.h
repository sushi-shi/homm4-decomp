// The models of what stands on the battlefield, by their size.
#ifndef COMBAT_ACTOR_MODEL_CACHE_H
#define COMBAT_ACTOR_MODEL_CACHE_H

#include <string>
#include <vector>

#include "cached_ptr.h"
#include "creature_type.h"
#include "missile_type.h"
#include "town_type.h"

class t_combat_actor_model;

class t_combat_actor_model_cache : public t_abstract_cache<t_combat_actor_model>
{
public:
	t_combat_actor_model_cache();
	t_combat_actor_model_cache(std::string const& name, double scale);
};

// One model in all the sizes that have been asked for.
class t_combat_actor_model_cache_set
{
public:
	t_combat_actor_model_cache_set(std::string const& name);

	t_cached_ptr<t_combat_actor_model> get(double scale);

private:
	std::string                             m_name;
	std::vector<t_combat_actor_model_cache> m_caches; // one for each of the scales
	std::vector<double>                     m_scales;
};

t_cached_ptr<t_combat_actor_model> get_adam_model(double scale);
t_cached_ptr<t_combat_actor_model> get_combat_actor_model(t_creature_type type, double scale);
t_cached_ptr<t_combat_actor_model> get_combat_actor_model(t_town_type alignment, bool is_male, bool is_ranged,
                                                          bool is_spellcaster, double scale); // of a hero
t_cached_ptr<t_combat_actor_model> get_combat_actor_model(std::string const& name, double scale);
t_cached_ptr<t_combat_actor_model> get_combat_actor_model(t_missile_type type, double scale);
t_cached_ptr<t_combat_actor_model> get_jack_model(double scale);

// One model in all the sizes that have been asked for.
class t_combat_actor_model_cache : public t_abstract_cache<t_combat_actor_model>
{
public:
	t_combat_actor_model_cache();
	t_combat_actor_model_cache(std::string const& name, double scale);
};

class t_combat_actor_model_cache_set
{
public:
	t_combat_actor_model_cache_set(std::string const& name);

	t_cached_ptr<t_combat_actor_model> get(double scale);

private:
	std::string                             m_name;
	std::vector<t_combat_actor_model_cache> m_caches; // one for each of the scales
	std::vector<double>                     m_scales;
};

#endif
