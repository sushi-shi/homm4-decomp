// The way of a creature over the battlefield.
#ifndef COMBAT_PATH_H
#define COMBAT_PATH_H

#include <vector>

#include "direction.h"
#include "map_point_2d.h"

int const k_step_cost = 100;             // of a step on good ground; a diagonal one costs half more
int const k_first_strike_distance = 4;   // who has come no farther, not one step, is not struck first

// What a creature would find if it stood on a cell.
struct t_combat_path_data
{
	unsigned short move_cost;    // of a step onto the cell
	unsigned short blocked_cost; // since the last cell on which the creature could stop
	unsigned int   cost;         // since the start

	//     31          18 17     13 12      8  7  6  5  4  3  2  1  0
	//    +--------------+---------+---------+--+--+--+--+--+--+--+--+
	//    |    unused    |direction|distance |at|wa|to|of|bl|ob|la|re|
	//    +--------------+---------+---------+--+--+--+--+--+--+--+--+
	//
	// re is_reached, la can_land, ob is_obstacle, bl is_blocked, of is_off_map, to is_tower,
	// wa is_wall, at is_in_attack_reach.
	unsigned int is_reached      : 1;
	unsigned int can_land        : 1; // the creature covers the cell if it stops at landing_point
	unsigned int is_obstacle     : 1; // others stand there, so that the creature cannot stop
	unsigned int is_blocked      : 1;
	unsigned int is_off_map      : 1;
	unsigned int is_tower        : 1;
	unsigned int is_wall         : 1;
	unsigned int is_in_attack_reach : 1; // near enough for an attack of the turn, whether or not the creature can stop there
	unsigned int attack_distance : 5; // in halves of a cell, from the last one that is_reached
	t_direction  direction       : 5; // of the last step

	t_map_point_2d last_point; // from which the way leads here, -1 at the start
	t_map_point_2d landing_point;
};

inline bool operator>(t_combat_path_data const& left, t_combat_path_data const& right)
{
	return left.cost > right.cost;
}

struct t_combat_path_point : public t_combat_path_data, public t_map_point_2d
{
	t_combat_path_point()
	{
	}
	t_combat_path_point(t_map_point_2d const& point)
		: t_map_point_2d(point)
	{
	}
	t_combat_path_point(t_map_point_2d const& point, t_combat_path_data const& data)
		: t_combat_path_data(data), t_map_point_2d(point)
	{
	}
};

// The last step comes first.
class t_combat_path : public std::vector<t_combat_path_point>
{
};

#endif
