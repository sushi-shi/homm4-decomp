// The way of an army over the adventure map.
//
// Evidence: the functions of the unit adventure_path_finder that read and write a path, and the vftables 0x00978E00 and
// 0x00978E68. write_path_data() (0x004FD680) has the bit fields of t_adventure_path_data; adventure_enemy_marker shows
// what those about the enemies mean.
#ifndef ADVENTURE_PATH_H
#define ADVENTURE_PATH_H

#include <streambuf>
#include <string.h>
#include <vector>

#include "adv_map_point.h"
#include "direction.h"

// What is known about the way to one cell of the map. The two sets of members about the enemies are for all enemies and
// for those that the player sees.
struct t_adventure_path_data
{
	t_adventure_path_data()
	{
		memset(this, 0, sizeof(*this));
	}

	unsigned        is_reached : 1;
	t_direction     direction : 5; // of the last step
	unsigned        blocked_by_enemy : 1;
	unsigned        unknown_7 : 1;
	unsigned        enemy_near : 1;      // an army that comes here can be attacked
	t_direction     enemy_direction : 5; // the last step of the enemy
	unsigned        enemy_distance : 5;
	unsigned        enemy_can_attack : 1; // nothing stands at the corners of its last step
	unsigned        unknown_20 : 1;
	unsigned        visible_enemy_near : 1;
	t_direction     visible_enemy_direction : 5;
	unsigned        visible_enemy_distance : 5;
	unsigned        visible_enemy_can_attack : 1;
	int             unknown_8;
	int             unknown_c;
	char            m_unknown_10[4];
	int             unknown_14;
	t_adv_map_point previous;
	unsigned int    move_cost; // from the start to this cell
	int             unknown_2c;
	int             unknown_30; // a ship can only be boarded where it is 0
	unsigned short  unknown_34;
	int             unknown_38;
};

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
};

// The cells from the destination back to the next step.
class t_adventure_path : public std::vector<t_adventure_path_point>
{
public:
	virtual bool read(std::streambuf& stream);
	virtual bool read(std::streambuf& stream, int version);
	virtual bool write(std::streambuf& stream) const;
};

#endif
