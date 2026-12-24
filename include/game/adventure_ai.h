// The computer player on the adventure map. This header has only what the units matched so far use.
#ifndef ADVENTURE_AI_H
#define ADVENTURE_AI_H

#include <memory>

#include "creature_array.h"
#include "town_type.h"

class t_adventure_ai;
class t_adventure_map;
class t_player;

// What the computer player has worked out about armies and stacks.
class t_adv_ai_data_cache
{
public:
	int   get_alignment_modifier(t_creature_array const* army, t_town_type alignment);
	float value_of_creature_swap(t_adventure_ai const& ai, t_creature_array const& left, t_creature_array const& right);
};

class t_adventure_ai
{
public:
	t_adv_ai_data_cache& get_cache() const
	{
		return m_cache;
	}
	float get_land_coverage() const;  // the part of the map that is land
	float get_rough_coverage() const; // the part of the map where an army moves slowly
	int   get_spell_immunity_levels() const;
	void  halt_movement();
	bool  moving_last_army() const
	{
		return m_moving_last_army;
	}
	void  reset_danger();
	float scale_for_aggression(t_player const* player, t_player const* victim) const; // 0 for an ally
	float scale_for_combat_aggression(t_player const* attacker, t_player const* defender) const;

private:
	char                        m_unknown_0[0x9c];
	mutable t_adv_ai_data_cache m_cache;
	char                        m_unknown_9d[0x20b];
	bool                        m_moving_last_army;
};

// The computer player tries changes on a copy.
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

std::auto_ptr<t_creature_array> ai_copy_of_creature_array(t_creature_array const& army);
// Gives the best creatures to one of the two armies; true if it can be done. The flag tells if anything has changed.
bool  shuffle_armies(t_adventure_ai const& ai, t_creature_array& left, t_creature_array& right, bool& changed, bool unknown);
float value_of_combat(t_creature_array const* attacker, t_creature_array const* defender);
float value_lost_in_combat(t_creature_array const* attacker, t_creature_array const* defender, bool unknown);

#endif
