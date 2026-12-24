// The way of an army over the adventure map.
//
// Evidence: the functions of the unit adventure_path_finder that read and write a path, and the vftables 0x00978E00 and
// 0x00978E68. t_adventure_path_data has only the members that the units matched so far use.
#ifndef ADVENTURE_PATH_H
#define ADVENTURE_PATH_H

#include <streambuf>
#include <string.h>
#include <vector>

#include "adv_map_point.h"

// What is known about the way to one cell of the map.
struct t_adventure_path_data
{
	t_adventure_path_data()
	{
		memset(this, 0, sizeof(*this));
	}

	unsigned             visited : 1; // the search has found a way to it
	unsigned             unknown_1 : 5;
	unsigned             blocked_by_enemy : 1;
	unsigned             unknown_7 : 1;
	unsigned             enemy_near : 1; // an army that comes here can be attacked
	unsigned             unknown_9 : 23;
	char                 m_unknown_4[0x14];
	t_level_map_point_2d m_unknown_18;
	char                 m_unknown_24[4];
	unsigned int         move_cost; // from the start to this cell
	int                  unknown_2c;
	int                  unknown_30; // a ship can only be boarded where it is 0
	char                 m_unknown_34[8];
};

struct t_adventure_path_point : public t_adventure_path_data, public t_adv_map_point
{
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
