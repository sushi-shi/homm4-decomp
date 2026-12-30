// What the computer player computed about the present state of a combat.
//
// Evidence: the constructor 0x0050b1b0, clear_paths (0x0050bbc0) and new_action (0x0050bc10)
// have all members. The debug map has the names of the functions and of the types of the maps,
// after which m_best_damages and m_turns_to_combat are named. Nothing in Complete reads these two
// or the members without a name, and no function of the debug build speaks of them.
#ifndef AI_COMBAT_DATA_CACHE_H
#define AI_COMBAT_DATA_CACHE_H

#include <assert.h>
#include <map>
#include <set>

#include "area_effect_point.h"
#include "attack_angle.h"
#include "combat_creature_list.h"
#include "combat_path_finder_base.h"
#include "combat_side.h"
#include "combat_terrain_map.h"
#include "isometric_map.h"
#include "owned_ptr.h"
#include "uncopyable.h"

class t_attackable_object;
class t_battlefield;
class t_combat_creature;
class t_combat_path_finder;
struct t_map_point_2d;

class t_ai_combat_data_cache : private t_uncopyable
{
public:
	t_ai_combat_data_cache();

	void                          clear_paths();
	void                          clear_terrain_maps()
	{
		m_terrain_maps.clear();
	}
	int                           get_approximate_battle_length() // in turns
	{
		if (m_approximate_battle_length == -1)
			calculate_approximate_battle_length();
		return m_approximate_battle_length;
	}
	int                           get_approximate_first_casualty_time(t_combat_creature const& creature);
	int                           get_approximate_lifespan(t_combat_creature const& creature);
	// How many of the creatures die until the end of the predicted combat.
	int                           get_approximate_losses(t_combat_creature const& creature);
	t_attack_angle_list const&    get_attack_angles(t_combat_creature const& creature, t_attackable_object const& target,
	                                                bool ignores_targets);
	// False if the creature cannot reach the target. The time is in turns.
	bool                           get_attack_time(t_combat_creature const& creature, t_combat_creature const& target, int& time);
	t_area_effect_point_set const& get_base_area_effect_point_set(t_area_effect_shape shape, bool is_fire)
	{
		assert(shape >= 0);
		assert(shape < k_num_area_effect_shapes);
		if (m_area_effect_points[shape][is_fire].empty())
			generate_base_area_effect_point_set(shape, is_fire, m_area_effect_points[shape][is_fire]);
		return m_area_effect_points[shape][is_fire];
	}
	// The enemies that the creature keeps from shooting.
	t_combat_creature_list const& get_creature_interferes_with_list(t_combat_creature const& creature);
	double                        get_influence_weight(t_map_point_2d const& point); // 0 or less
	// The enemies that keep the creature from shooting.
	t_combat_creature_list const& get_interferes_with_creature_list(t_combat_creature const& creature);
	t_combat_path_map const&      get_obstacle_map(int footprint_size);
	double                        get_retaliation_weight_reduction(t_combat_creature const& creature, bool ranged);
	t_combat_terrain_map const&   get_terrain_map(int footprint_size);
	double                        get_total_combat_value(bool defender)
	{
		if (m_total_combat_values[k_combat_side_attacker] < 0.0)
			generate_total_combat_values();
		return m_total_combat_values[defender];
	}
	void                          initialize(t_battlefield& battlefield);
	void                          new_action();
	bool                          spellcasting_is_worthwhile(bool defender);

private:
	struct t_attacker_defender_key
	{
		bool operator<(t_attacker_defender_key const& other) const
		{
			if (defender < other.defender)
				return true;
			if (defender > other.defender)
				return false;
			if (attacker < other.attacker)
				return true;
			// Retail bug: two attackers of the same target are each smaller than the other.
			if (attacker > other.attacker)
				return true;
			return ignores_targets < other.ignores_targets;
		}

		t_combat_creature const*   attacker;
		t_attackable_object const* defender;
		bool                       ignores_targets;
	};

	// The maps that would keep them stay empty, so that nothing shows what the numbers were.
	struct t_best_damage_data
	{
		int unknown_0; // Dead in retail (never used)
		int unknown_4; // Dead in retail (never used)
	};

	struct t_creature_effect_key
	{
		t_combat_creature const* creature;
		int                      effect;
	};

	struct t_creature_effect_predicate
	{
		bool operator()(t_creature_effect_key const& left, t_creature_effect_key const& right) const;
	};

	struct t_turns_to_combat_key
	{
		t_combat_creature const* creature;
		t_combat_creature const* target;
	};

	struct t_turns_to_combat_predicate
	{
		bool operator()(t_turns_to_combat_key const& left, t_turns_to_combat_key const& right) const;
	};

	typedef std::map<t_attacker_defender_key, t_attack_angle_list>          t_attack_angle_map;
	typedef std::map<t_combat_creature const*, t_best_damage_data>          t_best_damage_map;
	typedef std::map<t_creature_effect_key, t_best_damage_data, t_creature_effect_predicate> t_creature_effect_map;
	typedef std::map<t_combat_creature const* const, int>                   t_creature_number_map;
	typedef std::map<t_combat_creature const*, t_combat_creature_list>      t_interference_map;
	typedef std::map<int, t_combat_path_map>                                t_obstacle_map_map;
	typedef std::map<int, t_combat_terrain_map>                             t_terrain_map_map;
	typedef std::map<t_turns_to_combat_key, int, t_turns_to_combat_predicate> t_turns_to_combat_map;

	void calculate_approximate_battle_length();
	void compute_retaliation_weight_reductions(bool defender, bool ranged);
	void create_influence_map();
	void generate_attack_angles(t_combat_creature const& creature, t_attackable_object const& target,
	                            t_combat_path_finder& path_finder, t_attack_angle_list& result);
	void generate_base_area_effect_point_set(t_area_effect_shape shape, bool is_fire, t_area_effect_point_set& result);
	void generate_total_combat_values();

	// Evidence: that it is a long is a guess, but an int is too cheap: the getter then
	// lacks 2 to 11 tuples in t_summoning_spell::generate_combat_ai_action_list
	// 0x0087c750, which has other calls.
	long                                    m_approximate_battle_length; // -1 if it is not known
	t_area_effect_point_set                 m_area_effect_points[k_num_area_effect_shapes][2];
	t_attack_angle_map                      m_attack_angles;
	double                                  m_unknown_0f8[2]; // Dead in retail (never read): new_action sets them to -1
	t_battlefield*                          m_battlefield;
	t_best_damage_map                       m_best_damages; // Dead in retail (never read): new_action clears these three
	t_creature_effect_map                   m_unknown_11c; // Dead in retail (never read)
	t_creature_effect_map                   m_unknown_12c; // Dead in retail (never read)
	int                                     m_unknown_13c[2]; // Dead in retail (never read): new_action sets these four to -1
	int                                     m_unknown_144[2]; // Dead in retail (never read)
	int                                     m_losses_without_spells[k_combat_side_count]; // the dead of both sides if this side casts no spells and the other does
	t_interference_map                      m_creature_interferes_with;
	t_isometric_map<double>                 m_influence_map;
	bool                                    m_influence_map_is_valid;
	t_interference_map                      m_interferes_with_creature;
	t_owned_ptr<t_combat_path_blockage_map> m_blockage_map;
	t_creature_number_map                   m_unknown_1a8; // Dead in retail (never read): new_action clears it
	t_obstacle_map_map                      m_obstacle_maps; // by the size of the footprint
	bool                                    m_retaliation_weight_reductions_are_valid[k_combat_side_count][2]; // for each side, melee and ranged
	t_terrain_map_map                       m_terrain_maps;
	double                                  m_total_combat_values[k_combat_side_count];
	t_turns_to_combat_map                   m_turns_to_combat; // Dead in retail (never read): new_action clears it
}; // SIZE(t_ai_combat_data_cache, 0x200)

#endif
