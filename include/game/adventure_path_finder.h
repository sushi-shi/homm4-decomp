// Finds the ways of an army over the adventure map.
//
// Evidence: only what the towns use is described. The debug map has the names of the class and of push. The places of the
// army and of the kind of search are those that t_town::pathing_destination_query (0x0089d990) reads; the names of the
// members are ours.
#ifndef ADVENTURE_PATH_FINDER_H
#define ADVENTURE_PATH_FINDER_H

#include "adventure_path.h"
#include "path_search_type.h"

class t_creature_array;

// How an army comes to a cell. The names of the constants are missing.
enum t_army_path_state
{
	k_army_path_state_0,
	k_army_path_state_1,
	k_army_path_state_2 // it goes on board of a ship there
};

class t_adventure_path_finder
{
public:
	t_creature_array const* get_army() const
	{
		return m_army;
	}
	t_path_search_type get_search_type() const
	{
		return m_search_type;
	}
	// The place can be reached from the point.
	bool push(t_adv_map_point const& place, t_adventure_path_point const& point, unsigned int unknown_1,
	          unsigned int unknown_2, float danger, t_army_path_state state);

private:
	t_creature_array const* m_army;
	char               m_unknown_4[0x24];
	t_path_search_type m_search_type;
};

#endif
