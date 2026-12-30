#include "precompiled.h"
#include "combat_path_finder.h"

#include <assert.h>
#include <memory.h>

#include "angle.h"
#include "battlefield.h"
#include "battlefield_size.h"
#include "combat_creature.h"
#include "combat_footprint.h"
#include "combat_terrain_map.h"
#include "direction.h"
#include "enum_operators.h"
#include "map_rect_2d.h"
#include "stationary_combat_object.h"

int const k_tower_cost = 400;       // to climb onto a tower or down from it
int const k_attack_only_cost = 500; // of a step that only an attack can make
int const k_cost_beside_wall = 200; // what a flier has left in a turn for the cells beside a wall

VA(0x0060c700, 0x7d)
t_combat_path_finder::t_combat_path_finder(t_combat_creature const& creature, bool ignores_targets)
	: t_combat_path_finder_base(creature.get_battlefield().get_size())
{
	m_creature = &creature;
	m_ignores_targets = ignores_targets;
	m_is_initialized = false;
	if (m_creature->has_ability(k_ability_teleport))
		m_is_teleporting = true;
	else
		m_is_teleporting = false;
}

// Dead in retail (never called): whether the creature, standing at `position`, would stand in the
// water of a river. The cells that it covers now and an open gate do not count, and neither does
// any water under the spell. The game marks such cells in a t_combat_terrain_map.
//
// Evidence: size and all calls of both functions are those of the debug build.
// Chosen for the match, not proven: which spell. Its number is above 127, and this is the only
// such spell that the combat asks about the ground, in the programs 1.0 and 1.1 as well.
bool t_combat_path_finder::contains_water(t_map_point_2d const& position) const
{
	if (m_creature->is_active(k_spell_terrain_walk))
		return false;

	t_combat_footprint const& footprint = m_creature->get_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            offset;
	t_map_point_2d            point;
	bool const*               cell = footprint.get();
	t_battlefield const&      battlefield = m_creature->get_battlefield();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;
			point = position + offset;

			t_battlefield_cell const& battlefield_cell = battlefield.get_cell(point);

			if (battlefield_cell.get_creature() == m_creature)
				continue;
			if (battlefield_cell.has_gate())
				continue;
			if (battlefield_cell.get_terrain_type() == k_terrain_river)
				return true;
		}
	}
	return false;
}

// Dead in retail (never called): the same for quicksand.
bool t_combat_path_finder::contains_quicksand(t_map_point_2d const& position) const
{
	if (m_creature->is_active(k_spell_terrain_walk))
		return false;

	t_combat_footprint const& footprint = m_creature->get_footprint();
	int                       size = footprint.get_size();
	t_map_point_2d            offset;
	t_map_point_2d            point;
	bool const*               cell = footprint.get();
	t_battlefield const&      battlefield = m_creature->get_battlefield();

	for (offset.row = 0; offset.row < size; offset.row++)
	{
		for (offset.column = 0; offset.column < size; offset.column++)
		{
			if (!*cell++)
				continue;
			point = position + offset;

			t_battlefield_cell const& battlefield_cell = battlefield.get_cell(point);

			if (battlefield_cell.get_creature() == m_creature || battlefield_cell.has_gate())
				continue;
			if (battlefield_cell.is_quicksand())
				return true;
		}
	}
	return false;
}

VA(0x0060c810, 0x2c3)
void t_combat_path_finder::initialize_tower(t_map_rect_2d const& rect, t_map_point_2d const& step)
{
	t_map_point_2d      point;
	t_map_point_2d      start = m_creature->get_cell_position();
	t_combat_path_data& data = m_map.get(start);

	data.cost = 0;
	data.last_point.row = -1;
	data.last_point.column = -1;
	data.is_reached = true;
	data.can_land = true;
	data.blocked_cost = 0;
	data.landing_point = start;
	data.is_obstacle = false;
	data.is_blocked = false;
	data.is_off_map = false;
	data.is_wall = false;
	data.is_tower = true;
	for (point.row = rect.top_left.row; point.row < rect.bottom_right.row; point.row += step.row)
	{
		for (point.column = rect.top_left.column; point.column < rect.bottom_right.column; point.column += step.column)
		{
			if (!m_map.is_valid(point))
				continue;

			t_combat_path_data& cell = m_map.get(point);

			if (cell.is_obstacle)
				continue;
			if (cell.is_off_map)
				continue;

			t_combat_path_point first(point);

			first.move_cost = k_step_cost;
			first.cost = k_tower_cost;
			first.is_reached = true;
			first.can_land = true;
			first.is_blocked = false;
			first.is_off_map = false;
			first.blocked_cost = 0;
			first.landing_point = first;
			first.is_obstacle = false;
			first.is_tower = false;
			first.is_wall = false;
			first.is_in_attack_reach = false;
			first.last_point = start;
			first.direction = get_direction(start, point);
			m_queue.push(first);
			m_map.get(first) = first;
		}
	}
}

// The cells to which a creature climbs down lie along the four sides, not at the corners. They are
// the upper left cells of its footprint, here for a creature of 2 x 2 cells and a tower of 5 x 5:
//
//     . . o o o o . . .
//     . . . . . . . . .
//     o . # # # # # o .     #  the tower
//     o . # # # # # o .     o  where the creature can stand
//     o . # # # # # o .
//     o . # # # # # o .
//     . . # # # # # . .
//     . . o o o o . . .
//     . . . . . . . . .
//
// Evidence: the places of the two asserts and the lengths of their conditions are those of the
// debug build, the words are ours.
VA(0x0060cae0, 0x120)
void t_combat_path_finder::tower_initialization()
{
	t_map_point_2d position;
	t_battlefield& battlefield = m_creature->get_battlefield(); // Dead in retail (never read).
	int            size = m_creature->get_footprint_size();
	t_map_rect_2d  rect;
	t_map_point_2d step;

	m_queue.clear();

	t_stationary_combat_object* tower = m_creature->get_tower();
	int                         tower_size;

	assert(tower != NULL);
	assert(tower->get_obstacle_type() == k_obstacle_castle_tower);
	position = tower->get_cell_position();
	tower_size = tower->get_footprint_size();

	rect.top_left.column = position.column - size;
	rect.top_left.row = position.row;
	rect.bottom_right.column = position.column + tower_size + 1;
	rect.bottom_right.row = position.row + tower_size - size + 1;
	step.row = 1;
	step.column = tower_size + size;
	initialize_tower(rect, step);

	rect.top_left.column = position.column;
	rect.bottom_right.column = position.column + tower_size - size + 1;
	rect.top_left.row = position.row - size;
	rect.bottom_right.row = position.row + tower_size + 1;
	step.row = tower_size + size;
	step.column = 1;
	initialize_tower(rect, step);
}

// Marks what moves, or can be destroyed.
static void mark_path_map(t_combat_path_map& map, t_combat_creature const* creature, bool ignores_targets)
{
	t_battlefield const&                 battlefield = creature->get_battlefield();
	t_combat_object_list::const_iterator iterator = battlefield.objects_begin();
	t_combat_object_list::const_iterator stop = battlefield.objects_end();
	bool                                 can_pass_gate;
	t_combat_path_blockage               blockage;
	t_combat_path_blockage               tower_blockage;
	t_combat_path_blockage               wall_blockage;
	t_combat_path_blockage               gate_blockage;

	can_pass_gate = ignores_targets || battlefield.gate_is_open()
	                || (creature->controlled_by(true) && !battlefield.gate_is_blocked());
	blockage.is_obstacle = true;
	blockage.is_tower = false;
	blockage.is_wall = false;
	tower_blockage.is_obstacle = false;
	tower_blockage.is_tower = true;
	tower_blockage.is_wall = false;
	wall_blockage.is_obstacle = true;
	wall_blockage.is_tower = false;
	wall_blockage.is_wall = true;
	gate_blockage.is_obstacle = !can_pass_gate;
	gate_blockage.is_tower = false;
	gate_blockage.is_wall = !battlefield.gate_is_open();
	for (; iterator != stop; iterator++)
	{
		t_abstract_combat_object const* object = iterator->get();

		if (!object->blocks_movement())
			continue;
		if (object->is_permanent())
			continue;
		if (object == creature)
			continue;

		t_stationary_combat_object const* stationary_object = dynamic_cast<t_stationary_combat_object const*>(object);

		if (stationary_object != NULL)
		{
			switch (stationary_object->get_obstacle_type())
			{
			case k_obstacle_castle_gate:
				map.mark_obstacle(*object, gate_blockage);
				continue;
			case k_obstacle_castle_wall:
				map.mark_obstacle(*object, wall_blockage);
				continue;
			case k_obstacle_castle_tower:
			{
				t_map_point_2d center;
				t_map_point_2d position;
				int            half_size;

				position = stationary_object->get_cell_position();
				half_size = stationary_object->get_footprint_size() >> 1;
				center.row = position.row + half_size;
				center.column = position.column + half_size;

				t_combat_creature* defender = battlefield.get_creature(center);

				if (defender == NULL
				    || (ignores_targets
				        && (!defender->is_hostile(*creature) || creature->check_cowardice(*defender)
				            || defender->is_active(k_spell_sanctuary))))
					map.mark_obstacle(*object, tower_blockage);
				continue;
			}
			}
		}
		if (ignores_targets)
		{
			t_combat_creature const* target = dynamic_cast<t_combat_creature const*>(object);

			if (target != NULL)
			{
				if (!target->is_hostile(*creature))
					continue;
				if (creature->check_cowardice(*target))
					continue;
				if (target->is_active(k_spell_sanctuary))
					continue;
			}
			else if (object->can_be_attacked())
				continue;
		}
		map.mark_obstacle(*object, blockage);
	}
}

// Fills the map for the paths of the creature, once, when it is first needed: the obstacles
// for its footprint, the start at its cell or at the way out of its tower, and the cost of
// every cell. A cell costs one step and a tower 400; for a creature that walks, ground that
// slows it costs what the last fitting entry of its list of costs says, while one that flies
// or teleports pays a step everywhere. For a walking defender on the castle's side of the
// first row outside, a closed gate counts as open while the ground is looked up.
VA(0x0060cc00, 0x6fe)
void t_combat_path_finder::initialize()
{
	if (m_is_initialized || m_creature == NULL)
		return;
	m_is_initialized = true;

	t_battlefield&          battlefield = m_creature->get_battlefield();
	t_ai_combat_data_cache& cache = battlefield.get_data_cache();
	int                     size = m_creature->get_footprint_size();

	m_map = cache.get_obstacle_map(size);
	mark_path_map(m_map, m_creature, m_ignores_targets);
	if (m_creature->is_in_tower())
		tower_initialization();
	else
		push_first_point(m_creature->get_cell_position());

	t_map_point_2d           point;
	bool                     gate_is_marked = false;
	t_combat_terrain_map     terrain_map = cache.get_terrain_map(size);
	t_terrain_bit_cost_array costs;

	if (!m_is_teleporting && !m_creature->is_flying())
	{
		costs.compute(*m_creature);
		if (battlefield.has_gate() && !battlefield.gate_is_open() && m_creature->controlled_by(true))
		{
			if (m_creature->get_cell_position().row < battlefield.get_castle_row())
			{
				gate_is_marked = true;
				battlefield.mark_gate(true);
				terrain_map.refresh(battlefield.get_gate_rect(), m_creature);
			}
		}
	}
	terrain_map.refresh(m_creature);

	unsigned long all_bits = 0;
	int           i = costs.size();

	while (i--)
		all_bits |= costs[i].bits;
	point.row = m_map.get_size();
	while (point.row--)
	{
		point.column = m_map.get_row_start(point.row);

		int                 end = m_map.get_row_end(point.row);
		t_combat_path_data* data = &m_map.get(point);

		while (point.column < end)
		{
			if (data->is_tower)
				data->move_cost = k_tower_cost;
			else
			{
				data->move_cost = k_step_cost;
				if (!data->is_obstacle)
				{
					unsigned long bits = terrain_map.get(point);

					if (bits & all_bits)
					{
						i = costs.size();
						while (i--)
						{
							if (bits & costs[i].bits)
							{
								data->move_cost = costs[i].cost;
								break;
							}
						}
					}
				}
			}
			data++;
			point.column++;
		}
	}
	if (gate_is_marked)
		battlefield.mark_gate(false);
}

// Goes on from the cheapest cell that is left, until none is. On foot the way leads only over
// cells on which the creature can stand. One that flies or teleports passes over the others too,
// and `blocked_cost` sees to it that it comes down again within a turn. A wall costs a flier the
// best part of a turn, but only on the way into the castle. A creature that stands on a tower has
// to come down, and one that goes over a tower loses a turn there.
//
// Where an obstacle ends the way on foot, the attack reaches farther: these cells are not
// `is_reached` but `is_in_attack_reach`, up to the range of the attack.
//
// The eight steps on the map, and the halves of a cell that each adds to `attack_distance`. Those
// with 3 are the odd directions, which cost half more; those of the upper row lead into the castle:
//
//               column - 1    column    column + 1
//     row - 1    north 3    northeast 2    east 3
//     row        northwest 2     .         southeast 2
//     row + 1    west 3     southwest 2    south 3
VA(0x0060d610, 0x871)
void t_combat_path_finder::generate_paths()
{
	if (m_is_initialized)
		return;
	initialize();

	t_combat_path_point          point;
	int                          maximum_attack_distance = m_creature->get_attack_range() * 2;
	int                          movement = m_creature->get_combat_movement();
	int                          impeded_cost = movement >> 2;
	bool                         can_fly = m_creature->is_flying();
	t_battlefield const&         battlefield = m_creature->get_battlefield();
	static t_map_point_2d const* offsets = get_direction_offsets();

	if (m_queue.empty())
		return;
	if (m_creature->is_active(k_spell_binding))
		m_queue.clear();

	bool is_impeded[k_direction_count];
	int  wall_cost;

	memset(is_impeded, 0, sizeof(is_impeded));
	if (m_is_teleporting)
		wall_cost = k_step_cost;
	else
	{
		wall_cost = (movement - k_cost_beside_wall) / (m_creature->get_footprint_size() + 1);
		if (wall_cost < k_step_cost)
			wall_cost = k_step_cost;
	}
	while (!m_queue.empty())
	{
		point = m_queue.top();
		m_queue.pop();
		if (!m_is_teleporting)
			battlefield.get_impeded_angles(*m_creature, point, is_impeded);

		t_combat_path_data const& old_data = m_map.get(point);

		for (t_direction direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			t_map_point_2d position = point;

			position += offsets[direction];

			if (!m_map.is_valid(position))
				continue;

			t_combat_path_data& data = m_map.get(position);

			if (data.is_off_map)
				continue;
			if (!old_data.is_reached)
			{
				if (data.is_reached)
					continue;
				// Evidence: place and length are those of the debug build, the words are ours.
				assert(old_data.is_in_attack_reach);

				int distance = old_data.attack_distance + (direction & 1) + 2;

				if (distance > maximum_attack_distance)
					continue;
				if (data.is_in_attack_reach && data.attack_distance <= distance)
					continue;
				data.cost = old_data.cost + k_attack_only_cost;
				data.last_point = point;
				data.is_in_attack_reach = true;
				data.direction = direction;
				data.attack_distance = distance;
				m_queue.push(t_combat_path_point(position, data));
				continue;
			}
			if (data.is_reached && data.cost <= old_data.cost)
				continue;
			if (data.is_obstacle && !can_fly && !m_is_teleporting)
			{
				if (old_data.cost > movement)
					continue;
				if (data.is_in_attack_reach && data.attack_distance <= (direction & 1) + 2)
					continue;
				data.cost = old_data.cost + k_attack_only_cost;
				data.last_point = point;
				data.is_in_attack_reach = true;
				data.direction = direction;
				data.attack_distance = (direction & 1) + 2;
				m_queue.push(t_combat_path_point(position, data));
				continue;
			}

			int cost;
			int blocked_cost;

			if (old_data.is_tower)
			{
				if (data.is_tower)
				{
					if (data.is_obstacle)
						cost = k_step_cost;
					else
						cost = 0;
				}
				else if (old_data.cost == 0)
					cost = k_tower_cost;
				else
					cost = movement;
			}
			else if (!can_fly && !m_is_teleporting)
				cost = data.move_cost;
			else if (data.is_wall && (direction <= k_direction_east || direction == k_direction_count - 1))
				cost = wall_cost;
			else
				cost = k_step_cost;
			if (is_impeded[direction])
				cost += impeded_cost;
			if (direction & 1)
				cost += cost >> 1;
			if (old_data.is_obstacle || data.is_obstacle)
			{
				blocked_cost = old_data.blocked_cost + cost;
				if (blocked_cost > movement)
					continue;
			}
			else
				blocked_cost = 0;
			cost += old_data.cost;
			if (data.is_reached && cost >= data.cost)
				continue;
			data.attack_distance = (direction & 1) + 2;
			data.is_in_attack_reach = old_data.cost <= movement;
			data.cost = cost;
			data.blocked_cost = blocked_cost;
			data.is_reached = true;
			data.can_land = !data.is_obstacle;
			data.landing_point = position;
			data.last_point = point;
			data.direction = direction;
			m_queue.push(t_combat_path_point(position, data));
		}
	}
	mark_reachable_points(m_creature->get_footprint());
}
