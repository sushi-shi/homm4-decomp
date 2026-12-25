#include "precompiled.h"

#include "adv_actor_action.h"

#include <assert.h>
#include <string.h>

#include "enum_operators.h"
#include "va.h"

namespace
{
	struct t_adv_actor_action_properties
	{
		t_adv_actor_action_properties(std::string const& new_name)
			: name(new_name)
		{
		}

		std::string name;
	}; // SIZE(t_adv_actor_action_properties, 0x10)

	VA(0x004283d0, 0x365)
	inline t_adv_actor_action_properties const& get_adv_actor_action_properties(t_adv_actor_action_id action_id)
	{
		assert(action_id >= 0 && action_id < k_adv_actor_action_count);

		DATA(0x00a8dae8)
		static t_adv_actor_action_properties const k_adv_actor_action_properties_array[k_adv_actor_action_count] = {
			t_adv_actor_action_properties("wait"),
			t_adv_actor_action_properties("wait_and_base"),
			t_adv_actor_action_properties("fidget"),
			t_adv_actor_action_properties("prewalk"),
			t_adv_actor_action_properties("walk"),
			t_adv_actor_action_properties("postwalk"),
			t_adv_actor_action_properties("full_walk"),
			t_adv_actor_action_properties("base_frame"),
			t_adv_actor_action_properties("attack"),
		};

		return k_adv_actor_action_properties_array[action_id];
	}
}

// Dead in retail (never called).
std::string const& get_adv_action_name(t_adv_actor_action_id action)
{
	return get_adv_actor_action_properties(action).name;
}

VA(0x00428880, 0x6b)
t_adv_actor_action_id get_adv_action(std::string const& name)
{
	t_adv_actor_action_id action;

	if (stricmp(name.c_str(), "stand") == 0)
		return k_adv_actor_action_wait;
	for (action = t_adv_actor_action_id(0); action < k_adv_actor_action_count; enum_incr(action))
	{
		if (stricmp(name.c_str(), get_adv_action_name(action).c_str()) == 0)
			return action;
	}
	return k_adv_actor_action_count;
}
