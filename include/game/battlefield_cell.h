// A cell of the place where a combat happens.
//
// Evidence: partial. The constructor 0x00583880 sets the bits. update_obstacles (0x00583A40) sets has_brush for an object that
// hinders the movement, is_quicksand and is_obscured, and is_blocked (0x00583D30) asks for is_forbidden first. has_gate is what
// is left. The names of the functions are those of the debug map. get_cell (0x00562C50) multiplies by the size.
#ifndef BATTLEFIELD_CELL_H
#define BATTLEFIELD_CELL_H

#include "obstacle_type.h"
#include "terrain_type.h"

class t_stationary_combat_object;

class t_battlefield_cell
{
public:
	t_stationary_combat_object* get_obstacle() const;
	t_stationary_combat_object* get_obstacle(t_obstacle_type type) const;
	t_terrain_type get_terrain_type() const
	{
		return t_terrain_type(m_terrain_type);
	}
	bool has_brush() const
	{
		return m_has_brush;
	}
	bool has_gate() const
	{
		return m_has_gate;
	}
	bool is_quicksand() const
	{
		return m_is_quicksand;
	}

private:
	unsigned char m_terrain_type        : 5;
	unsigned char m_terrain_subtype     : 3;
	bool          m_has_brush           : 1;
	bool          m_is_quicksand        : 1;
	bool          m_is_forbidden        : 1;
	bool          m_has_gate            : 1;
	bool          m_is_obstacle_allowed : 1;
	bool          m_is_obscured         : 1;
	unsigned      m_unknown_04[6]; // the lists of objects and of threats
};

#endif
