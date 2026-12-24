// Finds the ways of an army over the adventure map.
//
// Evidence: only what the towns and the adventure objects use is described. The debug map has the names of the class and of push. The places of the
// army and of the kind of search are those that t_town::pathing_destination_query (0x0089d990) reads; the names of the
// members are ours.
#ifndef ADVENTURE_PATH_FINDER_H
#define ADVENTURE_PATH_FINDER_H

#include <list>
#include <vector>

#include "adventure_enemy_marker.h"
#include "adventure_path.h"
#include "counted_ptr.h"
#include "danger_map.h"
#include "handler.h"
#include "path_search_type.h"
#include "vector_set.h"

class t_adventure_map;
class t_adventure_object;
class t_army;
class t_creature_array;

enum t_direction;

// How an army comes to a cell. The names of the constants are missing.
enum t_army_path_state
{
	k_army_path_state_0,
	k_army_path_state_1,
	k_army_path_state_2, // it goes on board of a ship there
	k_army_path_state_3,
	k_army_path_state_4 // it comes out of a gateway there
};

class t_adventure_path_finder : public t_adventure_enemy_marker
{
public:
	t_adventure_path_finder(t_adventure_map& map);

	bool                         can_summon_boat();
	t_adventure_path_data const& get_data(t_adv_map_point const& point);
	// The path is empty if there is none.
	bool                         get_path(t_adv_map_point point, t_adventure_path& path, unsigned int unknown = -1);
	t_path_search_type           get_search_type() const
	{
		return m_path_type;
	}
	t_adventure_path_data const& get_data(t_adv_map_point const& point);
	// Calls the handler for each cell, the nearest first, until it says that this is enough.
	void handler_based_search(t_handler_2<t_adventure_path_point const&, bool&> handler);
	void initialize();
	// The place can be reached from the point.
	bool push(t_adv_map_point const& place, t_adventure_path_point const& point, unsigned int unknown_1,
	          unsigned int unknown_2, float danger, t_army_path_state state);
	void seed_position(std::list<t_adv_map_point>& points, unsigned int unknown);
	void set_danger_map(t_counted_ptr<t_danger_map> map);

private:
	char                        m_unknown_2c[4];
	t_counted_ptr<t_danger_map> m_danger_map;
	char                        m_unknown_34[8];
	t_vector_set<int>           m_unknown_3c;
	char                        m_unknown_4c[0x24];
};

// The first enemy army that guards the point; its direction from there comes into *direction.
t_army* find_enemy(t_adventure_map& map, t_adventure_enemy_marker const& marker, t_adv_map_point point,
                   t_creature_array const& army, t_direction* direction);
// The same if the army has to fight it before it can go on.
t_army* find_restrictive_enemy(t_adventure_map& map, t_adventure_enemy_marker const& marker, t_adv_map_point point,
                               t_creature_array const& army, t_direction* direction);

// Starts a search from the cells next to the object; the handler puts the army on each of them first.
bool start_object_adjacent_pathfind(t_adventure_path_finder& finder, t_adventure_object const& object, t_creature_array& army,
                                    t_path_search_type search_type, t_handler_1<t_adv_map_point const&> place_army);

#endif
