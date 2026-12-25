// The actions of a creature or hero on the adventure map.
#ifndef ADV_ACTOR_ACTION_H
#define ADV_ACTOR_ACTION_H

#include <string>

// Evidence: the debug build of 2002 has none of the last three.
enum t_adv_actor_action_id
{
	k_adv_actor_action_wait,
	k_adv_actor_action_wait_and_base,
	k_adv_actor_action_fidget,
	k_adv_actor_action_prewalk,
	k_adv_actor_action_walk,
	k_adv_actor_action_postwalk,
	k_adv_actor_action_full_walk,
	k_adv_actor_action_base_frame,
	k_adv_actor_action_attack,

	k_adv_actor_action_count
};

// "stand" is another name of wait. k_adv_actor_action_count for an unknown name.
t_adv_actor_action_id get_adv_action(std::string const& name);
std::string const&    get_adv_action_name(t_adv_actor_action_id action);

#endif
