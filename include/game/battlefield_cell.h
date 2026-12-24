// A cell of the place where a combat happens.
//
// Evidence: partial. set_influence (0x005F1CC0) reads the bits, get_cell (0x00562C50) multiplies by the size.
#ifndef BATTLEFIELD_CELL_H
#define BATTLEFIELD_CELL_H

#include "terrain_type.h"

class t_stationary_combat_object;

class t_battlefield_cell
{
public:
	t_stationary_combat_object* get_obstacle() const;
	t_terrain_type              get_terrain_type() const
	{
		return t_terrain_type(m_terrain_type);
	}
	bool has_brush() const
	{
		return m_has_brush;
	}
	bool is_quicksand() const
	{
		return m_is_quicksand;
	}

private:
	unsigned      m_terrain_type : 5;
	unsigned      m_unknown_bits : 3;
	unsigned      m_has_brush    : 1;
	unsigned      m_is_quicksand : 1;
	unsigned char m_unknown_04[0x18];
};

#endif
