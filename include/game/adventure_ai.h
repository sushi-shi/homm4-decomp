// The computer player on the adventure map. This header has only what the units matched so far use.
#ifndef ADVENTURE_AI_H
#define ADVENTURE_AI_H

#include <memory>

#include "creature_array.h"
#include "material_array.h"
#include "town_type.h"

class t_adventure_frame;
class t_adventure_path;
class t_adventure_ai;
class t_adventure_map;
class t_player;
class t_town;

// What the computer player has worked out about armies and stacks.
class t_adv_ai_data_cache
{
public:
	int   get_alignment_modifier(t_creature_array const* army, t_town_type alignment);
	float value_lost_in_combat(t_creature_array const& attacker, t_creature_array const& defender, bool unknown);
	float value_of_creature_swap(t_adventure_ai const& ai, t_creature_array const& left, t_creature_array const& right);
};

class t_adventure_ai
{
public:
	t_material_array const& get_boat_cost() const
	{
		return m_boat_cost;
	}
	t_adventure_path const& get_current_path() const; // of the army that it moves
	t_adv_ai_data_cache& get_cache() const
	{
		return m_cache;
	}
	float get_land_coverage() const;  // the part of the map that is land
	float get_rough_coverage() const; // the part of the map where an army moves slowly
	int   get_spell_immunity_levels() const;
	float get_ship_construction_barrier() const;
	void  do_turn(t_adventure_frame* frame);
	void  halt_movement();
	bool  ignore_pathing_danger() const;
	bool  impending_defeat() const;
	bool  moving_last_army() const
	{
		return m_moving_last_army;
	}
	void  reset_danger();
	void  start_game();
	void  visit_town(t_town& town, t_creature_array& army);
	float scale_for_aggression(t_player const* player, t_player const* victim) const; // 0 for an ally
	float scale_for_combat_aggression(t_player const* attacker, t_player const* defender) const;

private:
	char                        m_unknown_0[0x1c];
	t_material_array            m_boat_cost;
	char                        m_unknown_38[0x64];
	mutable t_adv_ai_data_cache m_cache;
	char                        m_unknown_9d[0x20b];
	bool                        m_moving_last_army;
};

// An army that only the computer thinks of: it is of a player, but does not stand on the map.
class t_ai_army : public t_creature_array
{
public:
	t_ai_army(t_adventure_map* map, t_player* player);

	virtual t_adventure_ai const* get_ai() const;
	virtual t_adventure_map*      get_map() const;
	virtual int                   get_owner_number() const;

private:
	t_adventure_map* m_map;
	t_player*        m_player;
};

// The place of a cell in the maps of the computer player, such as t_danger_map.
int get_map_index(t_adventure_map& map, t_adv_map_point const& point);
// The computer player tries changes on a copy.
std::auto_ptr<t_creature_array> ai_copy_of_creature_array(t_creature_array const& army);
// Gives the best creatures to one of the two armies; true if it can be done. The flag tells if anything has changed.
bool  shuffle_armies(t_adventure_ai const& ai, t_creature_array& left, t_creature_array& right, bool& changed, bool unknown);
// What the second army is worth for the town if the first one is there too.
float value_of_reinforcement(t_town const* town, t_creature_array const& army, t_creature_array const& other);
float value_of_combat(t_creature_array const* attacker, t_creature_array const* defender);
float value_lost_in_combat(t_creature_array const* attacker, t_creature_array const* defender, bool unknown);

// Asks the other players to pass the computer to this one.
void request_player(t_adventure_map& map, t_player const* player, bool unknown);

#endif
