// Finds the ways of an army over the adventure map.
//
// Evidence: the debug map has the names of the class and of its functions. The places of the army
// and of the kind of search are those that t_town::pathing_destination_query (0x0089d990) reads;
// the names of the members are ours.
//
// Evidence: something is missing among the includes: the debug build has two more numbers in its
// counter for initializers here, as one std::map or std::set takes. It cannot be
// ai_town_data_cache.h, whose map Complete and the debug build have much later in adventure_ai. A
// guess: a map whose values are std::list<t_creature_array*>, for the debug build completes that
// list between adventure_enemy_marker.h and danger_map.h.
#ifndef ADVENTURE_PATH_FINDER_H
#define ADVENTURE_PATH_FINDER_H

#include <limits>
#include <list>
#include <queue>
#include <vector>

#include "adventure_enemy_marker.h"
#include "adventure_path.h"
#include "counted_ptr.h"
#include "danger_map.h"
#include "handler.h"
#include "path_search_type.h"

class t_adventure_map;
class t_adventure_object;
class t_army;
class t_creature_array;

enum t_direction;

struct t_path_step;

// Whether the first point comes after the second one.
class t_compare_adjusted_move_cost
{
public:
	bool operator()(t_adventure_path_point const& left, t_adventure_path_point const& right) const
	{
		return left.adjusted_move_cost > right.adjusted_move_cost;
	}
};

// The points from which the search goes on, the nearest first.
class t_adventure_path_queue
	: public std::priority_queue<t_adventure_path_point, std::vector<t_adventure_path_point>, t_compare_adjusted_move_cost>
{
}; // SIZE(t_adventure_path_queue, 0x14)

class t_adventure_path_finder : public t_adventure_enemy_marker
{
public:
	t_adventure_path_finder(t_adventure_map& map);

	bool                         can_summon_boat();
	t_adventure_path_data const& get_data(t_adv_map_point const& point);
	// The path is empty if there is none.
	bool                         get_path(t_adv_map_point point, t_adventure_path& path,
	                                      unsigned int limit = std::numeric_limits<unsigned int>::max());
	// Calls the handler for each cell, the nearest first, until it says that this is enough.
	void handler_based_search(t_handler_2<t_adventure_path_point const&, bool&> handler);
	void initialize();
	// The place can be reached from the point.
	bool push(t_adv_map_point const& place, t_adventure_path_point const& point, unsigned int move_cost,
	          unsigned int penalty, float barrier, t_army_path_state state);
	// Puts the points that the search comes to, up to the limit of movement, behind the others in
	// the list. The kind of search tells which of them.
	void seed_position(std::list<t_adv_map_point>& points, unsigned int limit);
	void set_danger_map(t_counted_ptr<t_danger_map> map)
	{
		m_danger_map = map;
	}

protected:
	bool                check_danger(t_path_step& step) const;
	t_adventure_object* check_trigger(t_path_step& step) const;
	bool                validate_water_step(t_path_step const& step) const;
	bool                check_water(t_path_step& step);
	bool                enter_blocked_tile(t_path_step& step);
	bool                push(t_path_step& step);
	// Until the destination is reached, the limit of movement is passed or the handler
	// says that this is enough.
	void                search_to(t_adv_map_point const* destination, unsigned int limit,
	                              t_handler_2<t_adventure_path_point const&, bool&> handler =
	                                  t_handler_2<t_adventure_path_point const&, bool&>());
	bool                validate_danger(t_adventure_path_point const& point);
	bool                validate_point(t_adventure_path_point const& point);

	bool                        m_can_summon_boat;
	t_counted_ptr<t_danger_map> m_danger_map;
	int                         m_max_movement[2]; // on land and at sea
	t_adventure_path_queue      m_queue;
	int                         m_area_size;   // the patrol keeps to a square around the start
	int                         m_area_radius;
	t_adv_map_point             m_start;
	bool                        m_boat_checked;
	std::list<t_adv_map_point>* m_seeds;
}; // SIZE(t_adventure_path_finder, 0x70)

// The first enemy army that guards the point; its direction from there comes into *direction.
t_army* find_enemy(t_adventure_map& map, t_adventure_enemy_marker const& marker, t_adv_map_point point,
                   t_creature_array const& army, t_direction* direction);
// The same if the army has to fight it before it can go on.
t_army* find_restrictive_enemy(t_adventure_map& map, t_adventure_enemy_marker const& marker, t_adv_map_point point,
                               t_creature_array const& army, t_direction* direction);

// Starts a search from the cells next to the object; the handler puts the army
// on each of them first.
bool start_object_adjacent_pathfind(t_adventure_path_finder& finder, t_adventure_object const& object, t_creature_array& army,
                                    t_path_search_type search_type, t_handler_1<t_adv_map_point const&> place_army);

#endif
