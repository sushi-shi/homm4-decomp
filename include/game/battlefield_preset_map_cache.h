// A battlefield that was drawn as a whole, as long as something uses it.
#ifndef BATTLEFIELD_PRESET_MAP_CACHE_H
#define BATTLEFIELD_PRESET_MAP_CACHE_H

#include <string>

#include "cached_ptr.h"
#include "battlefield_preset_map_in_game.h"

class t_battlefield_preset_map_cache : public t_abstract_cache<t_battlefield_preset_map_in_game>
{
public:
	// Never called.
	t_battlefield_preset_map_cache()
	{
	}
	t_battlefield_preset_map_cache(std::string const& name);
};

#endif
