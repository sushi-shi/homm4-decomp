// What a creature of a certain size would stand on, for every cell of the battlefield.
//
// Evidence: the constructor 0x006252d0 and t_terrain_bit_cost_array::compute (0x006257a0)
// give the layouts; the names of the classes and functions are those of the debug build, the
// names of the bits are ours.
#ifndef COMBAT_TERRAIN_MAP_H
#define COMBAT_TERRAIN_MAP_H

#include <vector>

#include "isometric_map.h"
#include "map_rect_2d.h"

class t_battlefield;
class t_combat_creature;

// The kinds of terrain under a creature follow each other, first the bare ones,
// then those with brush.
enum t_terrain_bit
{
	k_terrain_bit_water          = 0x1,
	k_terrain_bit_grass          = 0x2,
	k_terrain_bit_rough          = 0x4,
	k_terrain_bit_swamp          = 0x8,
	k_terrain_bit_volcanic       = 0x10,
	k_terrain_bit_snow           = 0x20,
	k_terrain_bit_sand           = 0x40,
	k_terrain_bit_dirt           = 0x80,
	k_terrain_bit_subterranean   = 0x100,
	k_terrain_bit_unused         = 0x200, // costs a creature a quarter of its movement, but no cell has it
	k_terrain_bit_quicksand      = 0x400,
	k_terrain_brush_grass        = 0x800,
	k_terrain_brush_rough        = 0x1000,
	k_terrain_brush_swamp        = 0x2000,
	k_terrain_brush_volcanic     = 0x4000,
	k_terrain_brush_snow         = 0x8000,
	k_terrain_brush_sand         = 0x10000,
	k_terrain_brush_dirt         = 0x20000,
	k_terrain_brush_subterranean = 0x40000
};

class t_combat_terrain_map : public t_isometric_map<unsigned long>
{
public:
	t_combat_terrain_map(int footprint_size, t_battlefield& battlefield);

	void refresh(t_combat_creature const* creature); // where the creature stands
	void refresh(t_map_rect_2d const& rect, t_combat_creature const* creature);

protected:
	void set_points(t_map_rect_2d const& rect, t_combat_creature const* creature);

	int            m_footprint_size;
	t_battlefield& m_battlefield;
};

struct t_terrain_bit_cost
{
	t_terrain_bit_cost(unsigned long new_bits = 0, int new_cost = 100)
		: bits(new_bits), cost(new_cost)
	{
	}

	unsigned long bits;
	int           cost; // of a step, 100 on good ground
};

inline bool operator<(t_terrain_bit_cost const& left, t_terrain_bit_cost const& right)
{
	return left.cost < right.cost;
}

// The terrain that slows a creature down, the best first.
class t_terrain_bit_cost_array : public std::vector<t_terrain_bit_cost>
{
public:
	t_terrain_bit_cost_array()
	{
	}

	void compute(t_combat_creature const& creature);
};

#endif
