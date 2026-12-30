// A tile of the adventure map with what the objects on it do to an army that wants to pass.
//
// Evidence: the functions of the units adventure_map and army that the compiler expanded; the debug
// map has the names. The constructor is inline: the debug build has it in a section of its own, and
// t_adventure_map::initialize holds its copy.
#ifndef ADVENTURE_TILE_H
#define ADVENTURE_TILE_H

#include <string.h>

#include <algorithm>
#include <vector>

#include "abstract_adventure_map.h"

class t_adventure_map;
class t_creature_array;

enum t_path_search_type;

// A corner of the tiles.
class t_adventure_tile_vertex : public t_abstract_adventure_tile_vertex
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
}; // SIZE(t_adventure_tile_vertex, 0x6)

class t_adventure_tile : public t_abstract_adventure_tile
{
public:
	t_adventure_tile()
	{
		m_block_count = 0;
		m_bridge_count = 0;
		m_is_dangerous[0] = false;
		m_is_dangerous[1] = false;
		m_left_trigger_counts[0] = 0;
		m_left_trigger_counts[1] = 0;
		m_ramp_count = 0;
		m_right_trigger_counts[0] = 0;
		m_right_trigger_counts[1] = 0;
		m_ai_can_build_ship = false;
		m_ai_shipyard_id = k_no_object;
		memset(m_edge_block_counts, 0, sizeof(m_edge_block_counts));
		memset(m_ramp_open_counts, 0, sizeof(m_ramp_open_counts));
	}

	bool ai_can_build_ship() const // a player's town or shipyard can put a ship here
	{
		return m_ai_can_build_ship;
	}
	int ai_get_shipyard_id() const // the number of the town or shipyard
	{
		return m_ai_shipyard_id;
	}
	void ai_set_can_build_ship(bool can_build_ship, int shipyard_id)
	{
		m_ai_can_build_ship = can_build_ship;
		m_ai_shipyard_id = shipyard_id;
	}
	bool blocks_army(t_creature_array const& army, t_adventure_map const& map, bool on_bridge, t_path_search_type search_type) const;
	// Evidence: the `else` makes no code, but this function costs 49 with it and 45 without it, and
	// get_point_indices of the computer player has 47 left for it. In all six games, from 1.0 to
	// Complete, it stands where a call from there puts it (0x0047dca0 here). Without the `else`,
	// or with braces round the return or `has_bridge() == false` in its place, the call becomes a
	// copy and the function stands elsewhere, whatever braces get_point_indices has.
	//
	// Its code and that of its callers fit all of these, but `? :` and `m_block_count != 0` in
	// none of the games.
	bool is_blocked(bool on_bridge) const
	{
		if (on_bridge)
			return !has_bridge();
		else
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
	bool is_dangerous(bool on_bridge) const // an enemy of the selected army reaches it
	{
		return m_is_dangerous[on_bridge];
	}
	bool is_edge_blocked(bool is_second_edge, bool on_bridge) const
	{
		return m_edge_block_counts[is_second_edge][on_bridge] > 0;
	}
	bool is_ramp_open(bool is_second_edge) const // an army gets over this edge onto the ramp
	{
		return m_ramp_open_counts[is_second_edge] > 0;
	}
	bool left_is_trigger(bool on_bridge) const
	{
		return m_left_trigger_counts[on_bridge] > 0;
	}
	bool right_is_trigger(bool on_bridge) const
	{
		return m_right_trigger_counts[on_bridge] > 0;
	}
	void change_bridge_count(int change)
	{
		m_bridge_count += change;
	}
	void change_ramp_count(int change)
	{
		m_ramp_count += change;
	}
	void change_ramp_open_count(bool is_second_edge, int change)
	{
		m_ramp_open_counts[is_second_edge] += change;
	}
	void add_trigger(int object_id, bool on_bridge)
	{
		m_triggers[on_bridge].push_back(object_id);
	}
	void change_edge_block_count(bool is_second_edge, bool on_bridge, int change)
	{
		m_edge_block_counts[is_second_edge][on_bridge] += change;
	}
	void increment_left_trigger(bool on_bridge)
	{
		m_left_trigger_counts[on_bridge]++;
	}
	void increment_right_trigger(bool on_bridge)
	{
		m_right_trigger_counts[on_bridge]++;
	}
	void remove_trigger(int object_id, bool on_bridge)
	{
		std::vector<int>::iterator i = std::find(m_triggers[on_bridge].begin(), m_triggers[on_bridge].end(), object_id);

		m_triggers[on_bridge].erase(i);
	}
	void increment_block()
	{
		m_block_count++;
	}
	void decrement_block()
	{
		m_block_count--;
	}
	void decrement_left_trigger(bool on_bridge)
	{
		m_left_trigger_counts[on_bridge]--;
	}
	void decrement_right_trigger(bool on_bridge)
	{
		m_right_trigger_counts[on_bridge]--;
	}
	void set_dangerous(bool on_bridge, bool is_dangerous)
	{
		m_is_dangerous[on_bridge] = is_dangerous;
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
	bool             m_ai_can_build_ship;
	bool             m_is_dangerous[2]; // on the ground and on a bridge
	int              m_ai_shipyard_id;
	unsigned char    m_block_count;
	unsigned char    m_bridge_count;
	// Two tiles share an edge, and only one of them counts what is on it: each tile has its two
	// upper edges. [0] and left_ are the edge to the tile in the column before, [1] and right_ the
	// one to the tile in the row before. Its two lower edges are upper ones of the next tiles:
	//
	//     column - 1    /\    row - 1
	//              [0] /  \ [1]
	//                 /    \
	//                 \    /
	//       its [1] in \  / its [0] in
	//          row + 1  \/  column + 1
	unsigned char    m_edge_block_counts[2][2]; // by edge, on the ground and on a bridge
	unsigned char    m_left_trigger_counts[2]; // objects that are set off over this edge, on the ground and on a bridge
	unsigned char    m_ramp_count;
	unsigned char    m_ramp_open_counts[2]; // by edge
	unsigned char    m_right_trigger_counts[2];
	std::vector<int> m_triggers[2]; // on the ground and on a bridge
}; // SIZE(t_adventure_tile, 0x44)

#endif
