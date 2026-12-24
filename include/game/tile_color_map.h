// A number for each tile of the adventure map. The map renderer draws each number in a color of its own over the map.
//
// Evidence: new in Complete; the debug build does not have it. The names are proposals.
#ifndef TILE_COLOR_MAP_H
#define TILE_COLOR_MAP_H

#include <vector>

#include "counted_object.h"
#include "isometric_map.h"

// A negative number stands for no color.
class t_tile_color_map : public t_counted_object, public t_isometric_map<int>
{
public:
	int get_max_color() const
	{
		return m_max_color;
	}

private:
	int m_max_color;
};

// Makes so many colors that are easy to tell apart.
void build_tile_color_table(int count, std::vector<unsigned short>& colors);

#endif
