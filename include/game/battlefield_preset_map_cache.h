// A battlefield that was drawn as a whole, as long as something uses it.
#ifndef BATTLEFIELD_PRESET_MAP_CACHE_H
#define BATTLEFIELD_PRESET_MAP_CACHE_H

#include <string>

#include "abstract_resource_cache.h"
#include "cached_ptr.h"
#include "battlefield_preset_map_in_game.h"

class t_battlefield_preset_map_cache : public t_abstract_cache<t_battlefield_preset_map_in_game>
{
public:
	// Dead in retail (never called).
	//
	// Evidence: only with a constructor in the class does the compiler write its virtual members in
	// front of those of the data, as the executable and the debug build have them;
	// t_combat_object_model_cache has the same.
	t_battlefield_preset_map_cache()
	{
	}
	t_battlefield_preset_map_cache(std::string const& name);
};

// Evidence: its name is a global one. The classes of the caches that a source keeps for itself
// stand in its unnamed namespace.
class t_battlefield_preset_map_cache_data : public t_abstract_resource_cache_data<t_battlefield_preset_map_in_game>
{
public:
	t_battlefield_preset_map_cache_data(std::string const& name)
		: t_abstract_resource_cache_data<t_battlefield_preset_map_in_game>(name)
	{
	}

protected:
	virtual t_battlefield_preset_map_in_game* do_read(std::streambuf& stream, t_progress_handler* handler);
	virtual char const*                       get_prefix() const;
}; // SIZE(t_battlefield_preset_map_cache_data, 0x48)

#endif
