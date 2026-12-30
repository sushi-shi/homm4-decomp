#include "precompiled.h"
#include "combat_terrain_map.h"

#include <algorithm>
#include <memory.h>

#include "battlefield.h"
#include "battlefield_cell.h"
#include "battlefield_size.h"
#include "combat_creature.h"
#include "combat_footprint.h"
#include "elements_of.h"
#include "enum_operators.h"
#include "hero.h"
#include "terrain.h"

struct t_terrain_bit_data
{
	t_terrain_type terrain;
	int            bit;
};

static int get_terrain_bit(t_terrain_type terrain)
{
	DATA_AT(0x00984158)
	static t_terrain_bit_data const k_bits[] = {
		{k_terrain_water, k_terrain_bit_water},
		{k_terrain_grass, k_terrain_bit_grass},
		{k_terrain_rough, k_terrain_bit_rough},
		{k_terrain_swamp, k_terrain_bit_swamp},
		{k_terrain_volcanic, k_terrain_bit_volcanic},
		{k_terrain_snow, k_terrain_bit_snow},
		{k_terrain_sand, k_terrain_bit_sand},
		{k_terrain_dirt, k_terrain_bit_dirt},
		{k_terrain_subterranean, k_terrain_bit_subterranean},
	};
	static int                      bits[k_terrain_count];
	static bool                     is_initialized = false;

	if (!is_initialized)
	{
		int            i;
		t_terrain_type type;

		memset(bits, 0, sizeof(bits));
		for (i = 0; i < ELEMENTS_OF(k_bits); i++)
			bits[k_bits[i].terrain] = k_bits[i].bit;
		for (type = k_terrain_river; type < k_terrain_count; enum_incr(type))
			bits[type] = bits[get_basic_terrain(type)];
		is_initialized = true;
	}
	return bits[terrain];
}

static int get_brush_terrain_bit(t_terrain_type terrain)
{
	DATA_AT(0x009841a0)
	static t_terrain_bit_data const k_brush_bits[] = {
		{k_terrain_grass, k_terrain_brush_grass},
		{k_terrain_rough, k_terrain_brush_rough},
		{k_terrain_swamp, k_terrain_brush_swamp},
		{k_terrain_volcanic, k_terrain_brush_volcanic},
		{k_terrain_snow, k_terrain_brush_snow},
		{k_terrain_sand, k_terrain_brush_sand},
		{k_terrain_dirt, k_terrain_brush_dirt},
		{k_terrain_subterranean, k_terrain_brush_subterranean},
	};
	static int                      bits[k_terrain_count];
	static bool                     is_initialized = false;

	if (!is_initialized)
	{
		int            i;
		t_terrain_type type;

		memset(bits, 0, sizeof(bits));
		for (i = 0; i < ELEMENTS_OF(k_brush_bits); i++)
			bits[k_brush_bits[i].terrain] = k_brush_bits[i].bit;
		for (type = k_terrain_river; type < k_terrain_count; enum_incr(type))
			bits[type] = bits[get_basic_terrain(type)];
		is_initialized = true;
	}
	return bits[terrain];
}

VA(0x006253e0, 0x20a)
static unsigned long get_terrain_flags(t_battlefield& battlefield, t_map_point_2d const& position,
                                       t_combat_footprint const& footprint, t_combat_creature const* creature)
{
	int            size = footprint.get_size();
	t_map_point_2d offset;
	t_map_point_2d point;
	bool const*    cells = footprint.get();
	unsigned long  result = 0;

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cells++)
				continue;
			point = position + offset;
			if (!battlefield.is_valid(point))
				continue;

			t_battlefield_cell const& cell = battlefield.get_cell(point);
			t_terrain_type            terrain = cell.get_terrain_type();

			if (cell.has_gate())
				terrain = k_terrain_grass;
			else if (creature == NULL || cell.get_creature() != creature)
			{
				if (terrain == k_terrain_river)
					result |= k_terrain_bit_water;
				if (cell.is_quicksand())
					result |= k_terrain_bit_quicksand;
			}
			if (cell.has_brush())
				result |= get_brush_terrain_bit(terrain);
			else
				result |= get_terrain_bit(terrain);
		}
	}
	return result;
}

VA(0x006252d0, 0x109)
t_combat_terrain_map::t_combat_terrain_map(int footprint_size, t_battlefield& battlefield)
	: t_isometric_map<unsigned long>(battlefield.get_size(), k_combat_tile_height, k_battlefield_size, 0),
	  m_battlefield(battlefield)
{
	t_combat_footprint const& footprint = get_combat_footprint(footprint_size);
	t_map_point_2d            point;

	m_footprint_size = footprint_size;
	point.row = get_size();
	while (point.row--)
	{
		int            end;
		unsigned long* flags;

		point.column = get_row_start(point.row);
		end = get_row_end(point.row);
		flags = &get(point);
		while (point.column < end)
		{
			*flags = get_terrain_flags(battlefield, point, footprint, NULL);
			flags++;
			point.column++;
		}
	}
}

VA(0x006255f0, 0xe4)
void t_combat_terrain_map::set_points(t_map_rect_2d const& rect, t_combat_creature const* creature)
{
	t_combat_footprint const& footprint = get_combat_footprint(m_footprint_size);
	t_map_point_2d            point;
	int                       bottom;

	point.row = rect.top();
	if (point.row < 0)
		point.row = 0;
	bottom = rect.bottom();
	if (bottom > get_size())
		bottom = get_size();
	for (; point.row < bottom; point.row++)
	{
		int            start = get_row_start(point.row);
		int            end = get_row_end(point.row);
		unsigned long* flags;

		point.column = rect.left();
		if (point.column < start)
			point.column = start;
		if (end > rect.right())
			end = rect.right();
		flags = &get(point);
		while (point.column < end)
		{
			*flags = get_terrain_flags(m_battlefield, point, footprint, creature);
			flags++;
			point.column++;
		}
	}
}

// The map is always one for creatures of this size.
VA(0x006256e0, 0x63)
void t_combat_terrain_map::refresh(t_combat_creature const* creature)
{
	t_map_rect_2d rect;
	int           size = creature->get_footprint_size(); // Dead in retail (never read)

	rect.top_left = creature->get_cell_position();
	rect.bottom_right.column = rect.top_left.column + m_footprint_size;
	rect.bottom_right.row = rect.top_left.row + m_footprint_size;
	refresh(rect, creature);
}

VA(0x00625750, 0x42)
void t_combat_terrain_map::refresh(t_map_rect_2d const& rect, t_combat_creature const* creature)
{
	t_map_rect_2d area;

	area.top_left.column = rect.top_left.column - m_footprint_size + 1;
	area.top_left.row = rect.top_left.row - m_footprint_size + 1;
	area.bottom_right = rect.bottom_right;
	set_points(area, creature);
}

// Of a step, by the type of the terrain.
//
//             water grass rough swamp volcanic snow sand dirt subterranean
//     bare     100   100   125   150    125    150  150  100      100
//     brush     -    150   175   200    175    200  200  150      150
//
// Both rows are 25 lower for a creature on its native ground, and 25 lower for a hero with basic or
// advanced pathfinding. What is above 100 then goes into the list; an expert has none of it.
DATA_AT(0x009841e0)
static int const k_terrain_costs[] = {100, 100, 125, 150, 125, 150, 150, 100, 100};

VA(0x006257a0, 0x3a1)
void t_terrain_bit_cost_array::compute(t_combat_creature const& creature)
{
	assert(size() == 0);

	if (creature.is_active(k_spell_terrain_walk))
		return;

	t_skill_mastery pathfinding = k_mastery_none;
	t_hero const*   hero = creature.get_hero();
	int             movement;

	if (hero != NULL)
		pathfinding = hero->get_skill(k_skill_pathfinding);
	movement = creature.get_combat_movement();
	// Half of a turn, but never less than a step on good ground.
	if (movement > 2 * k_step_cost)
		push_back(t_terrain_bit_cost(k_terrain_bit_quicksand, movement >> 1));
	if (movement > 4 * k_step_cost)
		push_back(t_terrain_bit_cost(k_terrain_bit_unused, movement >> 2));
	if (pathfinding < k_mastery_expert)
	{
		t_terrain_bit_cost bare;
		t_terrain_bit_cost brush;
		t_terrain_type     terrain;

		for (terrain = k_terrain_grass; terrain < k_terrain_river; enum_incr(terrain))
		{
			bare.bits = get_terrain_bit(terrain);
			bare.cost = k_terrain_costs[terrain];
			brush.bits = get_brush_terrain_bit(terrain);
			brush.cost = bare.cost + 50;
			if (creature.is_native_terrain(terrain))
			{
				bare.cost -= 25;
				brush.cost -= 25;
			}
			// Retail bug: the second case is never reached, so that advanced pathfinding is
			// worth no more than basic.
			if (pathfinding >= k_mastery_basic)
			{
				bare.cost -= 25;
				brush.cost -= 25;
			}
			else if (pathfinding >= k_mastery_advanced)
			{
				bare.cost -= 50;
				brush.cost -= 50;
			}
			if (bare.cost > k_step_cost)
				push_back(bare);
			if (brush.cost > k_step_cost)
				push_back(brush);
		}
	}
	std::sort(begin(), end());
}
