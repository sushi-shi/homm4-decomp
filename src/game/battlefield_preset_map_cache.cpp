#include "precompiled.h"

#include "battlefield_preset_map_cache.h"

#include "battlefield_preset_map.h"
#include "resource_traits.h"

VA(0x00584fc0, 0x6)
char const* t_battlefield_preset_map_cache_data::get_prefix() const
{
	return t_resource_traits<t_battlefield_preset_map>::prefix;
}

VA(0x00584fd0, 0x88)
t_battlefield_preset_map_in_game* t_battlefield_preset_map_cache_data::do_read(std::streambuf& stream, t_progress_handler* handler)
{
	t_battlefield_preset_map_in_game* result = NULL;
	t_battlefield_preset_map          map;

	if (map.read(stream))
		result = new t_battlefield_preset_map_in_game(map);
	return result;
}

VA(0x00585060, 0xc4)
t_battlefield_preset_map_cache::t_battlefield_preset_map_cache(std::string const& name)
	: t_abstract_cache<t_battlefield_preset_map_in_game>(NULL)
{
	set(new t_battlefield_preset_map_cache_data(name));
}
