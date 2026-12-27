// What the picture of a creature or hero can do: the speed of each action and its image
// sequences for the eight directions. The adventure map and the battlefield have actions and
// further values of their own.
#ifndef ACTOR_MODEL_DEFINITION_H
#define ACTOR_MODEL_DEFINITION_H

#include <assert.h>
#include <string>

#include "fixed_ints.h"
#include "direction.h"
#include "screen_point.h"
#include "static_vector.h"

class t_actor_action_definition
{
public:
	t_actor_action_definition()
		: m_frames_per_second(10)
	{
	}

	i32 get_frames_per_second() const
	{
		return m_frames_per_second;
	}
	std::string const& get_sequence_name(t_direction direction) const
	{
		assert(direction >= 0 && direction < k_direction_count);
		return m_sequence_names[direction];
	}

	void set_frames_per_second(i32 new_frames_per_second)
	{
		assert(new_frames_per_second >= 1 && new_frames_per_second <= 50);
		m_frames_per_second = new_frames_per_second;
	}
	void set_sequence_name(t_direction direction, std::string const& name)
	{
		assert(direction >= 0 && direction < k_direction_count);
		m_sequence_names[direction] = name;
	}

private:
	i32                                             m_frames_per_second;
	t_static_vector<std::string, k_direction_count> m_sequence_names;
};

class t_actor_model_definition_base
{
public:
	t_actor_model_definition_base()
		: m_offset(0, 0)
	{
	}
	virtual ~t_actor_model_definition_base();

	t_screen_point const& get_offset() const
	{
		return m_offset;
	}
	i32 get_postwalk_length() const
	{
		return m_postwalk_length;
	}
	i32 get_prewalk_length() const
	{
		return m_prewalk_length;
	}
	i32 get_walk_length() const
	{
		return m_walk_length;
	}

	void set_offset(t_screen_point const& offset)
	{
		m_offset = offset;
	}
	void set_postwalk_length(i32 length)
	{
		m_postwalk_length = length;
	}
	void set_prewalk_length(i32 length)
	{
		m_prewalk_length = length;
	}
	void set_walk_length(i32 length)
	{
		m_walk_length = length;
	}

private:
	t_screen_point m_offset;
	i32            m_prewalk_length;
	i32            m_walk_length;
	i32            m_postwalk_length;
};

inline t_actor_model_definition_base::~t_actor_model_definition_base()
{
}

template <class t_traits>
class t_actor_model_definition : public t_actor_model_definition_base
{
public:
	typedef typename t_traits::t_action_id t_action_id;

	enum
	{
		k_action_count = t_traits::k_action_count,
		k_min_footprint_size = t_traits::k_min_footprint_size,
		k_max_footprint_size = t_traits::k_max_footprint_size,
		k_cell_height = t_traits::k_cell_height
	};

	t_actor_model_definition();
	virtual ~t_actor_model_definition();

	i32 get_footprint_size() const
	{
		return m_footprint_size;
	}
	i32 get_frames_per_second(t_action_id action_id) const
	{
		assert(action_id >= 0 && action_id < k_action_count);
		return m_actions[action_id].get_frames_per_second();
	}
	std::string const& get_sequence_name(t_action_id action_id, t_direction direction) const
	{
		assert(action_id >= 0 && action_id < k_action_count);
		return m_actions[action_id].get_sequence_name(direction);
	}

	void set_footprint_size(i32 new_footprint_size)
	{
		assert(new_footprint_size >= k_min_footprint_size && new_footprint_size <= k_max_footprint_size);
		m_footprint_size = new_footprint_size;
	}
	void set_frames_per_second(t_action_id action_id, i32 frames_per_second)
	{
		assert(action_id >= 0 && action_id < k_action_count);
		m_actions[action_id].set_frames_per_second(frames_per_second);
	}
	void set_sequence_name(t_action_id action_id, t_direction direction, std::string const& name)
	{
		assert(action_id >= 0 && action_id < k_action_count);
		m_actions[action_id].set_sequence_name(direction, name);
	}

private:
	i32                                                        m_footprint_size;
	t_static_vector<t_actor_action_definition, k_action_count> m_actions;
};

template <class t_traits>
t_actor_model_definition<t_traits>::t_actor_model_definition()
	: m_footprint_size(k_min_footprint_size)
{
}

template <class t_traits>
t_actor_model_definition<t_traits>::~t_actor_model_definition()
{
}

#endif
