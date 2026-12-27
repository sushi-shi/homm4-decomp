// The actions of a creature or hero on the battlefield.
#ifndef COMBAT_ACTOR_ACTION_H
#define COMBAT_ACTOR_ACTION_H

#include <string>

#include "fixed_ints.h"

enum t_combat_actor_action_id : i32
{
	k_combat_actor_action_block,
	k_combat_actor_action_cast_spell,
	k_combat_actor_action_die,
	k_combat_actor_action_fidget,
	k_combat_actor_action_flinch,
	k_combat_actor_action_melee,
	k_combat_actor_action_melee_down,
	k_combat_actor_action_melee_up,
	k_combat_actor_action_postwalk,
	k_combat_actor_action_prewalk,
	k_combat_actor_action_walk,
	k_combat_actor_action_full_walk,
	k_combat_actor_action_ranged,
	k_combat_actor_action_base_frame,
	k_combat_actor_action_wait,
	k_combat_actor_action_wait_and_base,

	k_combat_actor_action_count
};

// "stand" is another name of base_frame. k_combat_actor_action_count for an unknown name.
t_combat_actor_action_id get_combat_action(std::string const& name);
std::string              get_combat_actor_action_name(t_combat_actor_action_id action);

#endif
