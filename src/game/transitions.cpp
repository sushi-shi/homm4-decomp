#include "precompiled.h"

#include "transitions.h"

#include <string.h>

#include "abstract_tile.h"
#include "elements_of.h"
#include "pointer_cache.h"
#include "tile_size.h"
#include "transition_mask.h"
#include "platform/runtime.h"

// The set of masks for each number. Some numbers share a set.
static char const* k_names[] = {
	"water_to_land 1", "water_to_land 1", "water_to_land 2", "water_to_land 2", "water_to_land 3",
	"land_to_water 1", "land_to_water 1", "land_to_water 2", "land_to_water 2", "land_to_water 3",
	"road 1",          "road 1",          "road 2",          "road 2",          "road 2",
	"land 1",          "land 2",          "land 2",          "land 3",          "land 3",
};
i32 const          k_transition_set_count = ELEMENTS_OF(k_names);

namespace
{
	t_transition_set transition_masks[k_transition_set_count];
	bool g_initialized = false;
}

t_transition_set_group g_transition_masks;

static t_pointer_cache<t_transition_set_array> g_transitions("transitions");

t_transition_set_group::t_transition_set_group()
{
	g_initialized = false;
}

void t_transition_set_group::initialize() const
{
	t_cached_ptr<t_transition_set_array> sets = g_transitions.get();

	for (i32 i = 0; i < k_transition_set_count; i++)
	{
		for (i32 j = 0; j < sets->size(); j++)
		{
			t_transition_set const& set = (*sets)[j];

			if (platform::stricmp(k_names[i], set.get_name().c_str()) == 0)
				transition_masks[i] = set;
		}
	}
	g_initialized = true;
}

t_transition_set const& t_transition_set_group::operator[](i32 index) const
{
	if (!g_initialized)
		initialize();
	return transition_masks[index];
}
