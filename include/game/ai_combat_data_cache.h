// What the computer player computed about the present state of a combat.
//
// Evidence: partial, only what t_combat_creature asks for. t_battlefield holds it at 0xe8.
#ifndef AI_COMBAT_DATA_CACHE_H
#define AI_COMBAT_DATA_CACHE_H

class t_attack_angle_list;
class t_attackable_object;
class t_combat_creature;

class t_ai_combat_data_cache
{
public:
	void                       clear_paths();
	// How many creatures the enemy can kill in a turn.
	int                        get_approximate_losses(t_combat_creature const& creature);
	t_attack_angle_list const& get_attack_angles(t_combat_creature const& creature, t_attackable_object const& target,
	                                             bool unknown);
	// False if the creature cannot reach the target. The time is in turns.
	bool                       get_attack_time(t_combat_creature const& creature, t_combat_creature const& target, int& time);
};

#endif
