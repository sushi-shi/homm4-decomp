#include "precompiled.h"

#include "battlefield_preset_map_cache.h"

#include "battlefield_preset_map.h"
#include "resource_traits.h"

char const* t_battlefield_preset_map_cache_data::get_prefix() const
{
	return t_resource_traits<t_battlefield_preset_map>::prefix;
}

t_battlefield_preset_map_in_game* t_battlefield_preset_map_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
{
	t_battlefield_preset_map_in_game* result = NULL;
	t_battlefield_preset_map          map;

	if (map.read(stream))
		result = new t_battlefield_preset_map_in_game(map);
	return result;
}

t_battlefield_preset_map_cache::t_battlefield_preset_map_cache(std::string const& name)
	: t_abstract_cache<t_battlefield_preset_map_in_game>(NULL)
{
	set(new t_battlefield_preset_map_cache_data(name));
}
