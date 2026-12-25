#include "precompiled.h"

#include "combat_actor_action.h"

#include "elements_of.h"
#include "enum_map.h"
#include "va.h"

namespace
{
	DATA(0x00a5e990)
	t_char_ptr_pair k_definitions[] = {
		{ k_combat_actor_action_block, "block" },
		{ k_combat_actor_action_cast_spell, "cast_spell" },
		{ k_combat_actor_action_die, "die" },
		{ k_combat_actor_action_fidget, "fidget" },
		{ k_combat_actor_action_flinch, "flinch" },
		{ k_combat_actor_action_melee, "melee" },
		{ k_combat_actor_action_melee_down, "melee_down" },
		{ k_combat_actor_action_melee_up, "melee_up" },
		{ k_combat_actor_action_postwalk, "postwalk" },
		{ k_combat_actor_action_prewalk, "prewalk" },
		{ k_combat_actor_action_walk, "walk" },
		{ k_combat_actor_action_full_walk, "full_walk" },
		{ k_combat_actor_action_ranged, "ranged" },
		{ k_combat_actor_action_base_frame, "base_frame" },
		{ k_combat_actor_action_wait, "wait" },
		{ k_combat_actor_action_wait_and_base, "wait_and_base" },
	};
	int const       k_definition_count = ELEMENTS_OF(k_definitions);

	t_enum_map<t_combat_actor_action_id> k_map(k_definitions, k_definitions + k_definition_count,
	                                           k_combat_actor_action_count, k_combat_actor_action_count);
}

VA(0x005d6150, 0x23)
std::string get_combat_actor_action_name(t_combat_actor_action_id action)
{
	return k_map[action];
}

VA(0x005d6180, 0x15e)
t_combat_actor_action_id get_combat_action(std::string const& name)
{
	if (stricmp(name.c_str(), "stand") == 0)
		return k_combat_actor_action_base_frame;
	return k_map[name];
}
