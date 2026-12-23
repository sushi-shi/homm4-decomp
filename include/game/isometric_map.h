// A map of values for the tiles of the adventure map, or for the cells of a battlefield, whose rows
// run diagonally.
//
// Evidence: only what the units matched so far need is described. The debug map has the names; the
// name of k_tile_size is ours. Each of the 366 units whose initializers store 64 and 32 has it from
// a header.
#ifndef ISOMETRIC_MAP_H
#define ISOMETRIC_MAP_H

#include <vector>

#include "screen_point.h"

static t_screen_point const k_tile_size(64, 32);

class t_isometric_map_base_base
{
protected:
	t_isometric_map_base_base();

	char           m_unknown_0[0xc];
	t_screen_point m_unknown_c;
	int            m_unknown_14;
};

class t_isometric_tile_map_base : public t_isometric_map_base_base
{
};

template <class t_base, class t_type>
class t_basic_isometric_map : public t_base
{
protected:
	t_basic_isometric_map(int size, int unknown, int level_count, t_type const& value);

private:
	int                 m_level_count;
	std::vector<t_type> m_values;
};

template <class t_type>
class t_isometric_map : public t_basic_isometric_map<t_isometric_tile_map_base, t_type>
{
public:
	t_isometric_map(int size, int unknown, int level_count, t_type const& value);
};

#endif
