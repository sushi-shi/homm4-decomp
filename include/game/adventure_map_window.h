// The window that shows the adventure map.
//
// Evidence: only the members that the units matched so far use are described; the bases, t_window and t_map_renderer, are
// missing. What the header of t_map_renderer includes stands here: the initializers of script_creature_action, which sees
// this window but not the adventure map, are those of the size of a tile and of abstract_tile.h.
#ifndef ADVENTURE_MAP_WINDOW_H
#define ADVENTURE_MAP_WINDOW_H

#include "abstract_tile.h"
#include "tile_size.h"

class t_adventure_frame;

class t_adventure_map_window_base
{
public:
	t_adventure_frame* get_frame() const
	{
		return m_frame;
	}

private:
	char               m_unknown_0[0xdc];
	t_adventure_frame* m_frame;
};

class t_adventure_map_window : public t_adventure_map_window_base
{
public:
	bool halt_movement();
};

#endif
