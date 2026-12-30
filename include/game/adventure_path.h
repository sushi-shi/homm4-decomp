// The way of an army over the adventure map.
//
// Evidence: the functions of the unit adventure_path_finder that read and write a path, and the
// vftables 0x00978e00 and 0x00978e68. write_path_data() (0x004fd680) has the bit fields of
// t_adventure_path_data; adventure_enemy_marker shows what those about the enemies mean.
#ifndef ADVENTURE_PATH_H
#define ADVENTURE_PATH_H

#include <streambuf>
#include <vector>

#include "adv_map_point.h"
#include "direction.h"

class t_creature_array;

// How an army comes to a cell.
//
// Evidence: the names of the constants are ours.
enum t_army_path_state
{
	k_army_path_on_land,    // over land
	k_army_path_unknown_1,
	k_army_path_at_sea,     // on a ship; it goes on board there
	k_army_path_unknown_3,
	k_army_path_keep_state, // for push(): as before; it comes out of a gateway there
	k_army_path_by_terrain  // for push(): over land or on a ship, by the terrain
};

// What is known about the way to one cell of the map. The two sets of members about the enemies are
// for all enemies and for those that the player sees.
//
// The bit fields fill one word and the lowest bit of a second, which is visible_enemy_can_attack.
// The first word:
//
//      31     27 26     22 21 20 19 18     14 13      9  8  7  6 5        1  0
//     +---------+---------+--+--+--+---------+---------+--+--+--+---------+--+
//     |  vdist  |  vdir   |vn|da|ca|  dist   |   dir   |ne|wv|bl|direction|re|
//     +---------+---------+--+--+--+---------+---------+--+--+--+---------+--+
//
// re is_reached, bl blocked_by_enemy, wv was_visited, da is_dangerous. ne, dir, dist and ca are
// enemy_near, enemy_direction, enemy_distance and enemy_can_attack; vn, vdir and vdist are the same
// for the visible enemy.
struct t_adventure_path_data
{
	unsigned          is_reached : 1;
	t_direction       direction : 5;        // of the last step
	unsigned          blocked_by_enemy : 1; // the way leads through the reach of an enemy
	unsigned          was_visited : 1;      // it stays if is_reached is taken back
	unsigned          enemy_near : 1;      // an army that comes here can be attacked
	t_direction       enemy_direction : 5; // the last step of the enemy
	unsigned          enemy_distance : 5;
	unsigned          enemy_can_attack : 1; // nothing stands at the corners of its last step
	unsigned          is_dangerous : 1;     // by the danger map of the computer player
	unsigned          visible_enemy_near : 1;
	t_direction       visible_enemy_direction : 5;
	unsigned          visible_enemy_distance : 5;
	unsigned          visible_enemy_can_attack : 1;
	unsigned int      adjusted_move_cost;   // with what barriers and dangers add for the computer player
	float             barrier;              // for each ship to summon (1000) or to build, for the computer player
	t_creature_array* enemy;                // that has to be fought here, for the computer player
	float             danger;               // the part of the army's value that the way costs; from 1 on it is not taken
	t_adv_map_point   previous;
	unsigned int      move_cost;            // from the start to this cell
	unsigned int      movement_left;        // the movement that is left when the army comes here
	t_army_path_state state;                // a ship can only be boarded where it is k_army_path_on_land
	unsigned short    step_count;
	float             value;                // what the cell is worth for the computer player
}; // SIZE(t_adventure_path_data, 0x3c)

struct t_adventure_path_point : public t_adventure_path_data, public t_adv_map_point
{
	t_adventure_path_point()
	{
	}
	t_adventure_path_point(t_adv_map_point const& point)
		: t_adv_map_point(point)
	{
	}
	t_adventure_path_point(t_adv_map_point const& point, t_adventure_path_data const& data)
		: t_adventure_path_data(data), t_adv_map_point(point)
	{
	}

	virtual bool read(std::streambuf& stream);
	virtual bool write(std::streambuf& stream) const;
}; // SIZE(t_adventure_path_point, 0x50)

// The version of a path that a saved game keeps without one, in the old order of its members. The
// name is ours.
int const k_unversioned_path = -1;

// The cells from the destination back to the next step.
class t_adventure_path : public std::vector<t_adventure_path_point>
{
public:
	virtual bool read(std::streambuf& stream);
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;
}; // SIZE(t_adventure_path, 0x14)

#endif
