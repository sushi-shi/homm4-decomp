#include "precompiled.h"

#include "direction.h"

#include <assert.h>

#include "enum_operators.h"
#include "map_point_2d.h"

namespace
{
	struct t_direction_properties
	{
		t_direction_properties(std::string const& new_name, t_map_point_2d const& new_offset)
			: name(new_name), offset(new_offset)
		{
		}

		std::string    name;
		t_map_point_2d offset;
	};

	inline t_direction_properties const& get_direction_properties(t_direction direction)
	{
		assert(direction >= 0 && direction < k_direction_count);

		static t_direction_properties const k_direction_properties_array[k_direction_count] =
		{
			t_direction_properties("northeast", t_map_point_2d(-1, 0)),
			t_direction_properties("east", t_map_point_2d(-1, 1)),
			t_direction_properties("southeast", t_map_point_2d(0, 1)),
			t_direction_properties("south", t_map_point_2d(1, 1)),
			t_direction_properties("southwest", t_map_point_2d(1, 0)),
			t_direction_properties("west", t_map_point_2d(1, -1)),
			t_direction_properties("northwest", t_map_point_2d(0, -1)),
			t_direction_properties("north", t_map_point_2d(-1, -1)),
		};

		return k_direction_properties_array[direction];
	}
}

std::string const& get_direction_name(t_direction direction)
{
	return get_direction_properties(direction).name;
}

t_map_point_2d const& get_direction_offset(t_direction direction)
{
	return get_direction_properties(direction).offset;
}

t_map_point_2d const* get_direction_offsets()
{
	static t_map_point_2d offsets[k_direction_count];
	static bool           initialized = false;

	if (!initialized)
	{
		initialized = true;
		for (t_direction direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
			offsets[direction] = get_direction_offset(direction);
	}
	return offsets;
}
