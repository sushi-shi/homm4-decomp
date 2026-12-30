// A cell of the place where a combat happens.
//
// Evidence: the names are those of the debug map, but for has_no_grid: it has no function for the
// bit that files hold from version 1 on. update_obstacles (0x00583a40) sets has_brush for an object
// that hinders the movement, is_quicksand and is_obscured; is_blocked (0x00583d30) asks for
// is_forbidden first; mark_gate (0x00577b00) has the one call of set_gate. The flags are no bool:
// the six getters of the debug build have the size of a comparison. unsigned char, as in the two
// fields before them, fits is_blocked there; unsigned int does not.
#ifndef BATTLEFIELD_CELL_H
#define BATTLEFIELD_CELL_H

#include <streambuf>

#include "abstract_combat_object.h"
#include "combat_creature_list.h"
#include "combat_object_list.h"
#include "obstacle_type.h"
#include "terrain_type.h"

class t_combat_creature;
class t_combat_object_base;
class t_stationary_combat_object;

class t_battlefield_cell
{
public:
	t_battlefield_cell();

	void                        add(t_abstract_combat_object* object);
	void                        add_threat(t_combat_creature* creature);
	t_abstract_combat_object*   get_attackable_object() const;
	t_combat_creature*          get_creature() const;
	t_combat_object_list const& get_objects() const
	{
		return m_objects;
	}
	t_stationary_combat_object*   get_obstacle() const;
	t_stationary_combat_object*   get_obstacle(t_obstacle_type type) const;
	t_terrain_type                get_terrain_type() const
	{
		return t_terrain_type(m_terrain_type);
	}
	t_combat_creature_list const& get_threat_list() const
	{
		return m_threats;
	}
	// Something that hinders the movement lies here.
	bool has_brush() const
	{
		return m_has_brush != 0;
	}
	// An obstacle hides what stands behind it: a shot across the cell does half the damage.
	bool is_obscured() const
	{
		return m_is_obscured != 0;
	}
	// The open gate of a castle lies here, as a bridge over the moat: the cell counts as grass.
	// get_terrain_flags asks.
	bool has_gate() const
	{
		return m_has_gate != 0;
	}
	// The cell lies outside of a ship or a bridge, and the battlefield window leaves the
	// grid out. Ours, see above.
	bool has_no_grid() const
	{
		return m_has_no_grid != 0;
	}
	bool is_blocked(t_combat_object_base const* object) const;
	bool is_blocked(t_combat_object_base const* object, t_combat_object_base const* other_object) const;
	bool is_forbidden() const
	{
		return m_is_forbidden != 0;
	}
	bool is_obstacle_allowed() const
	{
		return m_is_obstacle_allowed != 0;
	}
	bool is_quicksand() const
	{
		return m_is_quicksand != 0;
	}
	static unsigned short get_version(); // of the saved cells
	bool                  read(std::streambuf& stream, unsigned short version);
	void                  remove(t_abstract_combat_object* object);
	void                  remove_threat(t_combat_creature* creature);
	void                  set_forbidden(bool is_forbidden)
	{
		m_is_forbidden = is_forbidden;
	}
	void set_gate(bool has_gate)
	{
		m_has_gate = has_gate;
	}
	void set_no_grid(bool has_no_grid)
	{
		m_has_no_grid = has_no_grid;
	}
	void set_obstacle_allowed(bool is_allowed)
	{
		m_is_obstacle_allowed = is_allowed;
	}
	void set_quicksand(bool is_quicksand)
	{
		m_is_quicksand = is_quicksand;
	}
	void set_terrain_type(t_terrain_type type, int subtype);
	bool write(std::streambuf& stream) const;

private:
	void update_obstacles();

	// The first two bytes of a cell. A saved combat has a byte each for the terrain, the subtype,
	// fo and ng (write). The other five flags are not in the file; br, qu and ob come back when
	// the objects are placed again.
	//
	//      7      5 4            0       7  6  5  4  3  2  1  0
	//     +--------+--------------+     +--+--+--+--+--+--+--+--+
	//     |subtype |   terrain    |     |--|ga|ob|al|ng|fo|qu|br|
	//     +--------+--------------+     +--+--+--+--+--+--+--+--+
	//              byte 0                        byte 1
	//
	// br has_brush, qu quicksand, fo forbidden, ng no grid, al an obstacle is allowed, ob obscured,
	// ga has_gate, -- unused.
	unsigned char          m_terrain_type        : 5;
	unsigned char          m_terrain_subtype     : 3;
	unsigned char          m_has_brush           : 1;
	unsigned char          m_is_quicksand        : 1;
	unsigned char          m_is_forbidden        : 1;
	unsigned char          m_has_no_grid         : 1;
	unsigned char          m_is_obstacle_allowed : 1;
	unsigned char          m_is_obscured         : 1;
	unsigned char          m_has_gate            : 1;
	t_combat_object_list   m_objects;
	t_combat_creature_list m_threats; // the creatures that can strike who stands here
}; // SIZE(t_battlefield_cell, 0x1c)

// A corner of the cells.
class t_battlefield_cell_vertex
{
public:
	t_battlefield_cell_vertex();

	int get_height() const
	{
		return m_height;
	}
	void set_height(int height);

private:
	unsigned char m_height;
};

#endif
