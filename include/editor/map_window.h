// What a brush for obstacles asks of the window that it paints in. On the engine branch this file is the map window of the
// original editor; here only the player who is to own the objects and the ground beneath an object are left of it.
#ifndef EDITOR_MAP_WINDOW_H
#define EDITOR_MAP_WINDOW_H

#include <map>

#include "adv_map_point.h"
#include "player_color.h"

class t_editor_adv_object;
class t_editor_adventure_map;

class t_map_window
{
public:
	explicit t_map_window(t_player_color player)
		: m_player(player)
	{
	}

	t_player_color get_player() const
	{
		return m_player;
	}
	// The vertices that change their height for an object that is placed there, with the new heights.
	std::map<t_map_point_2d, i32> get_height_changes(t_editor_adventure_map const& map, t_editor_adv_object const& object,
	                                                 t_level_map_point_2d const& pos) const;

private:
	t_player_color m_player;
};

#endif
