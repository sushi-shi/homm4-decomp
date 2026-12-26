#include "precompiled.h"

#include "adv_object_model_cache.h"

#include <map>

// Chosen for the match, not proven: these two lines stand the other way round than the alphabet.
// In its order the type information calls t_conversion_cache_data<t_adv_object_model_24,
// t_adv_object_model> ambiguous and not its base, and no table of the link can put that right.
#include "string_insensitive_compare.h"
#include "adv_object_model.h"

namespace
{
	typedef std::map<std::string, t_conversion_cache<t_adv_object_model_24, t_adv_object_model>, t_string_insensitive_less>
	    t_cache_map;

	t_cache_map& get_cache_map()
	{
		DATA_AT(0x00a8f510)
		static t_cache_map cache_map;

		return cache_map;
	}
}

// The files of several objects may be links to one model, so the cache stands in
// the map under both names.
VA(0x0044e2d0, 0x434)
t_resource_cache<t_adv_object_model> get_adv_object_model_cache(std::string const& name)
{
	static std::string const prefix = t_resource_traits<t_adv_object_model_24>::prefix;
	static std::string const extension = ".h4d";

	t_cache_map&          cache_map = get_cache_map();
	std::string           key;
	t_cache_map::iterator position;

	key = prefix;
	key += '.';
	key += name;
	key += extension;
	position = cache_map.find(key);
	if (position == cache_map.end())
	{
		t_conversion_cache<t_adv_object_model_24, t_adv_object_model> cache(name);
		std::string                                                   real_name = cache.get_name();

		if (string_insensitive_compare(key, real_name) == 0)
			key = real_name;
		else
		{
			position = cache_map.find(real_name);
			if (position == cache_map.end())
				position = cache_map.insert(std::make_pair(real_name, cache)).first;
			else
				cache = position->second;
		}
		position = cache_map.insert(std::make_pair(key, cache)).first;
	}
	return position->second;
}
