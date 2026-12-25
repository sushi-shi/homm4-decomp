// What the file of a model for the battlefield says: the names of its pictures, its height, the
// lengths of its walk and where its missiles start.
#ifndef COMBAT_ACTOR_MODEL_DEFINITION_H
#define COMBAT_ACTOR_MODEL_DEFINITION_H

#include <string.h>
#include <streambuf>

#include "actor_model_definition.h"
#include "battlefield_size.h"
#include "combat_actor_action.h"
#include "map_point_3d.h"
#include "resource_traits.h"

// Evidence: the 100 for the largest footprint is our guess. The size of the test in the debug build
// shows only that the limit is not above 127.
struct t_combat_actor_model_definition_traits
{
	typedef t_combat_actor_action_id t_action_id;

	enum
	{
		k_action_count = k_combat_actor_action_count,
		k_min_footprint_size = 0,
		k_max_footprint_size = 100,
		k_cell_height = 16 // in pixels
	};
};

class t_combat_actor_model_definition : public t_actor_model_definition<t_combat_actor_model_definition_traits>
{
public:
	// Evidence: the debug build compares with both limits, the upper one is above 127. The file
	// has a byte for the height.
	enum
	{
		k_min_height = 0,
		k_max_height = 255
	};

	// Files of old versions have no lengths.
	enum
	{
		k_default_prewalk_length = 16,
		k_default_walk_length = 64,
		k_default_postwalk_length = 16
	};

	t_combat_actor_model_definition()
		: m_height(k_min_height)
	{
		set_prewalk_length(k_default_prewalk_length);
		set_walk_length(k_default_walk_length);
		set_postwalk_length(k_default_postwalk_length);
		memset(m_key_frames, 0, sizeof(m_key_frames));
	}

	int get_height() const
	{
		return m_height;
	}
	int get_key_frame(t_combat_actor_action_id action_id) const
	{
		return m_key_frames[action_id];
	}
	t_map_point_3d const& get_missile_origin(t_direction direction) const
	{
		return m_missile_origins[direction];
	}

	void set_height(int new_height)
	{
		assert(new_height >= k_min_height && new_height <= k_max_height);
		m_height = new_height;
	}
	void set_key_frame(t_combat_actor_action_id action_id, int frame)
	{
		m_key_frames[action_id] = frame;
	}
	void set_missile_origin(t_direction direction, t_map_point_3d const& origin)
	{
		m_missile_origins[direction] = origin;
	}

private:
	int            m_height;
	int            m_key_frames[k_combat_actor_action_count]; // the frame in which a blow or shot takes effect
	t_map_point_3d m_missile_origins[k_direction_count];
}; // SIZE(t_combat_actor_model_definition, 0x900)

template <>
class t_resource_traits<t_combat_actor_model_definition>
{
public:
	static char const prefix[];
	static char const extension[];
};

bool read(std::streambuf& stream, t_combat_actor_model_definition& definition);
bool write(std::streambuf& stream, t_combat_actor_model_definition const& definition);

#endif
