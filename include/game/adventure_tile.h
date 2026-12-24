// A tile of the adventure map with what the objects on it do to an army that wants to pass.
//
// Evidence: the functions of the units adventure_map and army that the compiler expanded; the debug map has the names. The
// members that the units matched so far do not use are open.
// The constructor is inline: the debug build has it in a section of its own, and t_adventure_map::initialize holds its copy.
#ifndef ADVENTURE_TILE_H
#define ADVENTURE_TILE_H

#include <string.h>
#include <vector>

#include "abstract_adventure_tile.h"

class t_adventure_map;
class t_creature_array;

enum t_path_search_type;

class t_adventure_tile : public t_abstract_adventure_tile
{
public:
	t_adventure_tile()
	{
		m_block_count = 0;
		m_bridge_count = 0;
		m_unknown_d = 0;
		m_unknown_e = 0;
		m_unknown_1a = 0;
		m_unknown_1b = 0;
		m_ramp_count = 0;
		m_unknown_1f = 0;
		m_unknown_20 = 0;
		m_can_build_ship = false;
		m_shipyard_id = -1;
		memset(m_edge_block_counts, 0, sizeof(m_edge_block_counts));
		memset(m_unknown_1d, 0, sizeof(m_unknown_1d));
	}

	bool ai_can_build_ship() const // a player's town or shipyard can put a ship here
	{
		return m_can_build_ship;
	}
	int ai_get_shipyard_id() const // the number of the town or shipyard
	{
		return m_shipyard_id;
	}
	void ai_set_can_build_ship(bool can_build_ship, int shipyard_id)
	{
		m_can_build_ship = can_build_ship;
		m_shipyard_id = shipyard_id;
	}
	bool blocks_army(t_creature_array const& army, t_adventure_map const& map, bool on_bridge, t_path_search_type search_type) const;
	bool is_blocked(bool on_bridge) const
	{
		if (on_bridge)
			return !has_bridge();
		return m_block_count > 0;
	}
	bool has_bridge() const
	{
		return m_bridge_count > 0;
	}
	bool has_ramp() const // the way up to a bridge
	{
		return m_ramp_count > 0;
	}
	bool is_trigger(bool on_bridge) const
	{
		return m_triggers[on_bridge].size() > 0;
	}
	void change_edge_block_count(bool is_second_edge, bool on_bridge, int change)
	{
		m_edge_block_counts[is_second_edge][on_bridge] += change;
	}
	void increment_block()
	{
		m_block_count++;
	}
	int const* triggers_begin(bool on_bridge) const // the numbers of the objects that an army here sets off
	{
		return m_triggers[on_bridge].begin();
	}
	int const* triggers_end(bool on_bridge) const
	{
		return m_triggers[on_bridge].end();
	}

private:
	bool             m_can_build_ship;
	char             m_unknown_d;
	char             m_unknown_e;
	int              m_shipyard_id;
	unsigned char    m_block_count;
	unsigned char    m_bridge_count;
	unsigned char    m_edge_block_counts[2][2]; // by edge, on the ground and on a bridge
	char             m_unknown_1a;
	char             m_unknown_1b;
	unsigned char    m_ramp_count;
	char             m_unknown_1d[2];
	char             m_unknown_1f;
	char             m_unknown_20;
	std::vector<int> m_triggers[2]; // on the ground and on a bridge
};

// A corner of the tiles.
class t_adventure_tile_vertex : public t_abstract_tile_vertex
{
public:
	t_adventure_tile_vertex()
		: m_bridge_height(0)
	{
	}

	int get_bridge_height() const
	{
		return m_bridge_height;
	}
	void set_bridge_height(int height)
	{
		m_bridge_height = height;
	}

private:
	unsigned short m_bridge_height; // of the ground where there is no bridge
};

#endif
