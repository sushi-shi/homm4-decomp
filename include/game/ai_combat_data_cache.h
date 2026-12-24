// What the computer player computed about the present state of a combat.
//
// Evidence: partial, only what t_combat_creature asks for. t_battlefield holds it at 0xe8.
#ifndef AI_COMBAT_DATA_CACHE_H
#define AI_COMBAT_DATA_CACHE_H

class t_attack_angle_list;
class t_attackable_object;
class t_combat_creature;
class t_combat_path_map;
class t_combat_terrain_map;

class t_ai_combat_data_cache
{
public:
	void                       clear_paths();
	int                        get_approximate_battle_length() // in turns
	{
		if (m_approximate_battle_length == -1)
			calculate_approximate_battle_length();
		return m_approximate_battle_length;
	}
	// After how many turns the creature will be dead.
	int                        get_approximate_lifespan(t_combat_creature const& creature);
	// How many creatures the enemy can kill in a turn.
	int                        get_approximate_losses(t_combat_creature const& creature);
	t_attack_angle_list const& get_attack_angles(t_combat_creature const& creature, t_attackable_object const& target,
	                                             bool unknown);
	// False if the creature cannot reach the target. The time is in turns.
	bool                       get_attack_time(t_combat_creature const& creature, t_combat_creature const& target, int& time);
	// What stands on the battlefield for the whole combat, and its terrain, for creatures of a size.
	t_combat_path_map const&    get_obstacle_map(int footprint_size);
	t_combat_terrain_map const& get_terrain_map(int footprint_size);
	// What all living creatures of a side are worth.
	double                     get_total_combat_value(bool defender)
	{
		if (m_total_combat_values[0] < 0.0)
			generate_total_combat_values();
		return m_total_combat_values[defender];
	}
	bool                       spellcasting_is_worthwhile(bool defender);

private:
	void calculate_approximate_battle_length();
	void generate_total_combat_values();

	int           m_approximate_battle_length; // -1 if it is not known
	unsigned char m_unknown_004[0x1e0 - 0x004];
	double        m_total_combat_values[2]; // less than zero if they are not known
};

#endif
