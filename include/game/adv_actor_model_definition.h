// The picture of a creature or hero on the adventure map.
#ifndef ADV_ACTOR_MODEL_DEFINITION_H
#define ADV_ACTOR_MODEL_DEFINITION_H

#include <streambuf>

#include "actor_model_definition.h"
#include "adv_actor_action.h"
#include "resource_traits.h"
#include "tile_size.h"

// Evidence: the 10 is our guess. The size of the test in the debug build shows only that the limit
// is not above 127.
struct t_adv_actor_model_definition_traits
{
	typedef t_adv_actor_action_id t_action_id;

	enum
	{
		k_action_count = k_adv_actor_action_count,
		k_min_footprint_size = 1,
		k_max_footprint_size = 10,
		k_cell_height = 32 // in pixels
	};
};

class t_adv_actor_model_definition : public t_actor_model_definition<t_adv_actor_model_definition_traits>
{
public:
	// Files of old versions have no lengths.
	enum
	{
		k_default_prewalk_length = 16,
		k_default_walk_length = 32,
		k_default_postwalk_length = 16
	};

	t_adv_actor_model_definition()
		: m_flag_offset(0, 0)
	{
		set_prewalk_length(k_default_prewalk_length);
		set_walk_length(k_default_walk_length);
		set_postwalk_length(k_default_postwalk_length);
	}

	t_screen_point const& get_flag_offset() const
	{
		return m_flag_offset;
	}
	void set_flag_offset(t_screen_point const& offset)
	{
		m_flag_offset = offset;
	}

private:
	t_screen_point m_flag_offset;
}; // SIZE(t_adv_actor_model_definition, 0x4c8)

template <>
class t_resource_traits<t_adv_actor_model_definition>
{
public:
	static char const prefix[];
	static char const extension[];
};

bool read(std::streambuf& stream, t_adv_actor_model_definition& definition);
bool write(std::streambuf& stream, t_adv_actor_model_definition const& definition);

#endif
