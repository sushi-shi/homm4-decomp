#include "precompiled.h"

#include "combat_obstacle_placer.h"

#include <assert.h>
#include <math.h>
#include <string.h>

#include <algorithm>
#include <list>

#include "battlefield.h"
#include "battlefield_size.h"
#include "combat_context.h"
#include "combat_header_table.h"
#include "combat_obstruction_finder.h"
#include "combat_side.h"
#include "combat_start_position.h"
#include "combat_window.h"
#include "compound_object_model.h"
#include "elements_of.h"
#include "enum_map.h"
#include "format_string.h"
#include "pointer_cache.h"
#include "profile.h"
#include "stationary_combat_object.h"
#include "string_vector.h"
#include "table.h"
#include "terrain.h"
#include "platform/runtime.h"

i32 const k_start_distance = 3;    // around the places where the armies stand
i32 const k_obstacle_distance = 3; // how far an obstacle reaches to change the weights of others
i32 const k_never = -5000;        // so low that all the others together do not make up for it
i32 const k_narrow_path_size = 4;
i32 const k_wide_path_size = 7; // for the largest creatures

// The chance of an obstacle, in thousandths.
i32 const k_chance = 20;
i32 const k_chance_beside_others = 200;

namespace
{

// The columns of the table of the weights in front of those for the kinds of obstacles: the
// section, which only its first row names, and the terrain or the obstacle that the row is for.
enum t_weight_column : i32
{
	k_column_section,
	k_column_type
};

enum t_frequency_type : i32
{
	k_frequency_none = -1,
	k_frequency_never,
	k_frequency_rare,
	k_frequency_seldom,
	k_frequency_common,
	k_frequency_usually,
	k_frequency_count
};

t_char_ptr_pair const k_frequency_keywords[] = {
	{k_frequency_never, "never"},   {k_frequency_rare, "rare"},       {k_frequency_seldom, "seldom"},
	{k_frequency_common, "common"}, {k_frequency_usually, "usually"},
};

t_enum_map<t_frequency_type> k_frequency_keyword_map(
	k_frequency_keywords, k_frequency_keywords + ELEMENTS_OF(k_frequency_keywords), k_frequency_count,
	k_frequency_none);

} // namespace

static char const* k_section_keywords[] = {"terrain", "adjacent", "overlap"};
static i32 const k_terrain_weights[k_frequency_count] = {0, 5, 10, 20, 30};
static i32 const k_adjacent_weights[k_frequency_count] = {k_never, 0, 10, 30, 100};
static i32 const k_overlap_weights[k_frequency_count] = {k_never, 0, 10, 30, 30};

enum t_weight_section : i32
{
	k_section_terrain,
	k_section_adjacent,
	k_section_overlap,
	k_section_count
};

t_obstacle_placer_data::t_obstacle_placer_data()
{
	unknown_1 = false;
	is_queued = false;
	allows_obstacles = true;
	chance = k_chance;
	memset(adjacent, 0, sizeof(adjacent));
	memset(overlap, 0, sizeof(overlap));
}

std::vector<t_combat_header_obstacle_data> const& get_obstacle_data()
{
	static std::vector<t_combat_header_obstacle_data> s_obstacles;
	static bool                                       s_is_read = false;

	if (!s_is_read)
	{
#line 113
		static t_profile_marker                s_browse_marker("Browse resource file", format_string("%s(%d)", __FILE__, __LINE__));
		t_profile_timer                        timer(s_browse_marker, true);
		t_pointer_cache<t_combat_header_table> cache;
		t_cached_ptr<t_combat_header_table>    table;

		cache = t_pointer_cache<t_combat_header_table>(k_combat_header_table_resource_name);
		table = cache.get();
		table->fill_obstacle_array(s_obstacles);
		s_is_read = true;
	}
	return s_obstacles;
}

namespace
{

inline t_frequency_type get_frequency(std::string const& keyword)
{
	return k_frequency_keyword_map[keyword];
}

} // namespace

static void read_terrain_weights(t_string_vector const& row, t_obstacle_weighting* weights, i32 const* columns)
{
	t_terrain_type terrain = get_terrain_type(row[k_column_type]);

	if (terrain == k_terrain_count)
		return;
	for (i32 i = 0; i < k_obstacle_type_count; i++)
	{
		if (columns[i] < 0)
			continue;

		t_frequency_type frequency = get_frequency(row[columns[i]]);

		if (frequency == k_frequency_none)
			continue;
		weights[i].terrain[terrain] = k_terrain_weights[frequency];
	}
}

static void read_adjacent_weights(t_string_vector const& row, t_obstacle_weighting* weights, i32 const* columns)
{
	t_obstacle_type type = get_obstacle_type(row[k_column_type]);

	if (type == k_obstacle_none)
		return;
	for (i32 i = 0; i < k_obstacle_type_count; i++)
	{
		if (columns[i] < 0)
			continue;

		t_frequency_type frequency = get_frequency(row[columns[i]]);

		if (frequency == k_frequency_none)
			continue;
		weights[i].adjacent[type] = k_adjacent_weights[frequency];
	}
}

static void read_overlap_weights(t_string_vector const& row, t_obstacle_weighting* weights, i32 const* columns)
{
	t_obstacle_type type = get_obstacle_type(row[k_column_type]);

	if (type == k_obstacle_none)
		return;
	for (i32 i = 0; i < k_obstacle_type_count; i++)
	{
		if (columns[i] < 0)
			continue;

		t_frequency_type frequency = get_frequency(row[columns[i]]);

		if (frequency == k_frequency_none)
			continue;
		weights[i].overlap[type] = k_overlap_weights[frequency];
	}
}

// Retail bug: the table spells some kinds otherwise than the list of keywords does, and a column or
// a row with an unknown name is left out without a word. One of them is the column of the snow
// logs. Their weights stay 0, so that none of the 25 logs and trunks for snow ever stands on a
// battlefield. The rows of burnt logs, swamp logs and swamp shrubs in the last section are others.
// They forbid these three to overlap with anything, so that they can now grow into what stands
// there already, if it is a kind that they may stand beside.
static void read_weights(t_obstacle_weighting* weights)
{
	t_pointer_cache<t_table> cache("combat_obstacles");
	t_cached_ptr<t_table>    table = cache.get();
	t_table::iterator        row = table->begin();
	std::string              keyword;
	i32                      section = k_section_terrain; // Redundant: set again below
	i32                      i;
	t_obstacle_type          type;
	i32                      type_columns[k_obstacle_type_count];

	for (i = 0; i < k_obstacle_type_count; i++)
		type_columns[i] = -1;
	for (i = 0; i < row->size(); i++)
	{
		keyword = (*row)[i];
		type = get_obstacle_type(keyword);
		if (type == k_obstacle_none)
			continue;
		type_columns[type] = i;
	}
	section = k_section_terrain;
	row++;
	while (row != table->end())
	{
		if (!(*row)[k_column_section].empty())
		{
			for (i = 0; i < k_section_count; i++)
			{
				if (platform::stricmp((*row)[k_column_section].c_str(), k_section_keywords[i]) == 0)
				{
					section = i;
					break;
				}
			}
		}
		switch (section)
		{
			case k_section_terrain:
				read_terrain_weights(*row, weights, type_columns);
				break;
			case k_section_adjacent:
				read_adjacent_weights(*row, weights, type_columns);
				break;
			case k_section_overlap:
				read_overlap_weights(*row, weights, type_columns);
				break;
		}
		row++;
	}
}

t_obstacle_weighting const& get_weighting(t_obstacle_type type)
{
	static t_obstacle_weighting s_weights[k_obstacle_type_count];
	static bool                 s_weights_read = false;

	if (!s_weights_read)
	{
		memset(s_weights, 0, sizeof(s_weights));
		read_weights(s_weights);
		s_weights_read = true;
	}
	return s_weights[type];
}

t_combat_obstacle_placer::t_combat_obstacle_placer(t_battlefield& battlefield, bool is_siege, i32 castle_row)
	: m_battlefield(battlefield), m_map(battlefield.get_size(), k_combat_tile_height, k_battlefield_size, t_obstacle_placer_data())
{
	m_is_siege = is_siege;
	m_castle_row = castle_row;
}

void t_combat_obstacle_placer::clear_rect(t_map_rect_2d const& rect)
{
	t_map_point_2d point;

	for (point.row = rect.top(); point.row < rect.bottom(); point.row++)
	{
		for (point.column = rect.left(); point.column < rect.right(); point.column++)
		{
			if (!m_map.is_valid(point))
				continue;

			t_obstacle_placer_data& data = m_map.get(point);

			data.allows_obstacles = false;

			t_battlefield_cell const&            cell = m_battlefield.get_cell(point);
			t_combat_object_list const&          objects = cell.get_objects();
			t_combat_object_list::const_iterator place = objects.begin();
			t_combat_object_list::const_iterator current;

			while (place != objects.end())
			{
				current = place;

				t_stationary_combat_object* object = dynamic_cast<t_stationary_combat_object*>(current->get());

				place++;
				if (object->blocks_movement() && object->get_obstacle_type() < k_obstacle_castle_gate)
					m_battlefield.remove_object(*current);
			}
		}
	}
}

// Takes away what stands where the armies will stand. That is for each side the front row and the
// back row of the loose formation, step by step what lies between the two, and the last place of
// the square formation, which is farther behind. In a siege the defender stands in the castle, but
// the ground in front of the gate has to be free.
//
// The side of the attacker, with the map turned so that the rows run across and the enemy is above.
// The numbers are the first and the last row and column that are cleared:
//
//     column  48  52       61    67       76   81
//     row 73  +--------------------------------+
//             |         places 0 2 4 6         |
//         79  +--------------------------------+
//              \                              /     one column less on each side
//               \                            /      with every row
//         82     +--------------------------+
//                 |      places 1 3 5     |
//         88      +-----------------------+
//                          |  6  |                  the last place of the square formation
//         94               +-----+
void t_combat_obstacle_placer::clear_start_positions()
{
	t_map_rect_2d rect;
	t_map_rect_2d inner_rect;
	t_map_rect_2d step_rect;
	t_map_rect_2d end;

	for (i32 side = 0; side < k_combat_side_count; side++)
	{
		if (m_is_siege && side == k_combat_side_defender)
			continue;

		rect.top_left.row = k_combat_start_position[k_formation_loose][side][0].row - k_start_distance;
		rect.top_left.column = k_combat_start_position[k_formation_loose][side][0].column - k_start_distance;
		rect.bottom_right.row = k_combat_start_position[k_formation_loose][side][6].row + k_start_distance + 1;
		rect.bottom_right.column = k_combat_start_position[k_formation_loose][side][6].column + k_start_distance + 1;
		clear_rect(rect);

		inner_rect.top_left.row = k_combat_start_position[k_formation_loose][side][1].row - k_start_distance;
		inner_rect.top_left.column = k_combat_start_position[k_formation_loose][side][1].column - k_start_distance;
		inner_rect.bottom_right.row = k_combat_start_position[k_formation_loose][side][5].row + k_start_distance + 1;
		inner_rect.bottom_right.column = k_combat_start_position[k_formation_loose][side][5].column + k_start_distance + 1;
		clear_rect(inner_rect);

		if (inner_rect.top_left.row > rect.top_left.row)
			std::swap(inner_rect, rect);

		i32 left_step;
		i32 right_step;

		step_rect = inner_rect;
		step_rect.top_left.row = step_rect.bottom_right.row - 1;
		end = rect;
		end.bottom_right.row = end.top_left.row + 1;
		left_step = sign_of(end.top_left.column - step_rect.top_left.column);
		right_step = sign_of(end.bottom_right.column - step_rect.bottom_right.column);
		while (step_rect.top_left.row <= end.top_left.row)
		{
			clear_rect(step_rect);
			step_rect.top_left.row++;
			step_rect.bottom_right.row++;
			step_rect.top_left.column += left_step;
			step_rect.bottom_right.column += right_step;
		}

		inner_rect.top_left = k_combat_start_position[k_formation_square][side][6];
		inner_rect.top_left -= t_map_point_2d(k_start_distance, k_start_distance);
		inner_rect.bottom_right = inner_rect.top_left;
		inner_rect.bottom_right += t_map_point_2d(k_start_distance * 2 + 1, k_start_distance * 2 + 1);
		clear_rect(inner_rect);
	}
	if (m_is_siege)
	{
		t_map_rect_2d gate_rect;

		gate_rect.top_left.column = m_battlefield.get_gate_position().column;
		gate_rect.top_left.row = m_castle_row;
		gate_rect.bottom_right.row = gate_rect.top_left.row + k_wide_path_size;
		gate_rect.bottom_right.column = gate_rect.top_left.column + k_wide_path_size;
		clear_rect(gate_rect);
	}
}

// The way bends at random.
// The middle of the line from the point to the next goes to one side, by up to a quarter of the
// length of the line. Then each half does the same, until its ends lie beside each other:
//
//                  m
//                / : \              m  the middle after the move
//              /   :   \            :  at most a quarter of the line
//     point  - - - - - - -  next
void t_combat_obstacle_placer::cut_path(t_map_point_2d const& start, t_map_point_2d const& end, i32 width)
{
	t_map_point_2d      point = start;
	t_map_point_2d      next;
	t_map_point_2d      distance;
	t_map_point_2d      offset;
	t_map_point_2d      middle;
	t_map_point_2d_list points;
	t_map_point_2d      half_size((width - 1) / 2, (width - 1) / 2);

	points.push_back(end);
	while (!points.empty())
	{
		next = points.back();
		distance = next - point;
		if (abs(distance.column) < 2 && abs(distance.row) < 2)
		{
			t_map_rect_2d rect;

			rect.top_left = point - half_size;
			rect.bottom_right = rect.top_left + t_map_point_2d(width, width);
			clear_rect(rect);
			point = next;
			points.pop_back();
			continue;
		}
		offset = distance / 2;

		i32 length = sqrt(offset.row * offset.row + offset.column * offset.column);
		i32 bend = length / 2;

		if (bend > 0)
			bend = m_battlefield.get_random()(-bend, bend, 0, 0, k_combat_random_path_bend);
		if (bend != 0)
		{
			middle.row = -(offset.column * bend / length);
			middle.column = offset.row * bend / length;
			offset += middle;
		}
		middle = point + offset;
		points.push_back(middle);
	}
}

// From a place of the attacker to one of the defender, or to the wall of a castle.
void t_combat_obstacle_placer::cut_path(i32 width)
{
	t_map_point_2d start;
	t_map_point_2d end;

	start.row = k_combat_start_position[k_formation_loose][k_combat_side_attacker][0].row;
	start.column = m_battlefield.get_random()(k_combat_start_position[k_formation_loose][k_combat_side_attacker][0].column,
                                           k_combat_start_position[k_formation_loose][k_combat_side_attacker][6].column, 0, 0,
                                           k_combat_random_path_start);
	end.row = k_combat_start_position[k_formation_loose][k_combat_side_defender][0].row;
	if (m_is_siege)
		end.row = m_castle_row + 4;
	end.column = m_battlefield.get_random()(k_combat_start_position[k_formation_loose][k_combat_side_defender][0].column,
                                         k_combat_start_position[k_formation_loose][k_combat_side_defender][6].column, 0, 0,
                                         k_combat_random_path_end);
	cut_path(start, end, width);
}

void t_combat_obstacle_placer::cut_paths()
{
	cut_path(k_narrow_path_size);
	cut_path(k_narrow_path_size);
	if (m_is_siege)
	{
		t_map_point_2d start;
		t_map_point_2d end;

		start.row = k_combat_start_position[k_formation_loose][k_combat_side_attacker][0].row;
		start.column = m_battlefield.get_random()(k_combat_start_position[k_formation_loose][k_combat_side_attacker][0].column,
                                            k_combat_start_position[k_formation_loose][k_combat_side_attacker][6].column, 0, 0,
                                            k_combat_random_gate_path_start);
		end.row = m_castle_row + k_wide_path_size / 2;
		end.column = m_battlefield.get_gate_position().column + k_wide_path_size / 2;
		cut_path(start, end, k_wide_path_size);
	}
	else
		cut_path(k_wide_path_size);
}

void t_combat_obstacle_placer::push_points(t_map_rect_2d const& rect, i32 distance)
{
	t_map_rect_2d  area(rect.top() - distance, rect.left() - distance, rect.bottom() + distance, rect.right() + distance);
	t_map_point_2d point;

	for (point.row = area.top(); point.row < area.bottom(); point.row++)
	{
		for (point.column = area.left(); point.column < area.right(); point.column++)
		{
			if (!m_map.is_valid(point))
				continue;
			if (m_map.get(point).is_queued)
				continue;
			m_points.push_back(point);
			m_map.get(point).is_queued = true;
		}
	}
}

void t_combat_obstacle_placer::push_points(t_map_point_2d const& point, i32 distance)
{
	t_map_rect_2d rect(point.row, point.column, point.row + 1, point.column + 1);

	push_points(rect, distance);
}

// How well the obstacle suits the place, 0 if it cannot stand there.
i32 t_combat_obstacle_placer::get_weight(t_combat_object_model_base const& model, t_map_point_2d const& position) const
{
	t_map_point_2d              start = position;
	t_map_point_2d              offset;
	t_map_point_2d              point;
	t_map_point_2d              size = model.get_footprint_size();
	i32                         terrain_weight = 100;
	i32                         result = 5;
	t_obstacle_type             type = model.get_type();
	t_obstacle_weighting const& weighting = get_weighting(type);

	start.row -= (size.row - 1) / 2;
	start.column -= (size.column - 1) / 2;
	for (offset.row = 0; offset.row < size.row; offset.row++)
	{
		for (offset.column = 0; offset.column < size.column; offset.column++)
		{
			point = start + offset;
			if (!m_map.is_valid(point))
				return 0;

			t_obstacle_placer_data const& data = m_map.get(point);

			if (model.blocks_movement() && !data.allows_obstacles)
				return 0;

			t_battlefield_cell const& cell = m_battlefield.get_cell(point);
			t_terrain_type            terrain = cell.get_terrain_type();

			if (terrain == k_terrain_river)
				return 0;
			if (!cell.is_obstacle_allowed())
				return 0;
			if (m_battlefield.is_sea_battle())
				terrain = k_terrain_water;
			if (m_is_siege && point.row < m_castle_row)
				return 0;

			i32 weight = weighting.terrain[get_basic_terrain(terrain)];

			if (weight <= 0)
				return 0;
			if (weight < terrain_weight)
				terrain_weight = weight;

			i32 adjacent = data.adjacent[type];
			i32 overlap = data.overlap[type];

			result += adjacent + overlap;
			if (result <= k_never)
				return 0;
		}
	}
	return result * terrain_weight;
}

// What changes around a new obstacle, here one of 4 x 4 cells:
//
//     a a a a a a a a a a     #  its cells: the overlap weights are added
//     a c c c c c c c c a     a  and everything inside: the adjacent weights are added
//     a c c c c c c c c a     c  and #: the chance of another obstacle rises from 20 to 200 in a
//     a c c # # # # c c a        thousand
//     a c c # # # # c c a
//     a c c # # # # c c a     a goes 3 cells beyond the obstacle, c (rows + columns - 2) / 3 cells,
//     a c c # # # # c c a     here 2. The cells that are examined next always go 2 beyond it.
//     a c c c c c c c c a
//     a c c c c c c c c a
//     a a a a a a a a a a
void t_combat_obstacle_placer::place_obstacle(std::string const& name, t_map_point_2d const& position)
{
	double                                scale = m_battlefield.get_model_scale();
	t_combat_object_model_cache           cache = get_combat_object_model_cache(name, scale);
	t_cached_ptr<t_compound_object_model> model = cache.get();
	t_map_point_2d                        start = position;
	t_map_point_2d                        size = model->get_footprint_size();
	t_map_point_2d                        offset;
	t_map_point_2d                        point;
	t_obstacle_type                       type = model->get_type();
	t_obstacle_weighting const&           weighting = get_weighting(type);
	t_map_rect_2d                         rect;
	t_obstacle_placer_data*               data;
	i32                                   i;

	start.row -= (size.row - 1) / 2;
	start.column -= (size.column - 1) / 2;
	m_battlefield.place_obstacle(cache, start << k_subcell_shift);
	rect.top_left = start;
	rect.bottom_right = start + size;
	push_points(rect, 2);
	for (offset.row = 0; offset.row < size.row; offset.row++)
	{
		for (offset.column = 0; offset.column < size.column; offset.column++)
		{
			point = start + offset;
			if (!m_map.is_valid(point))
				continue;

			data = &m_map.get(point);

			for (i = 0; i < k_obstacle_type_count; i++)
				data->overlap[i] += weighting.overlap[i];
		}
	}

	i32 distance = k_obstacle_distance;

	for (offset.row = -distance; offset.row < size.row + distance; offset.row++)
	{
		for (offset.column = -distance; offset.column < size.column + distance; offset.column++)
		{
			point = start + offset;
			if (!m_map.is_valid(point))
				continue;

			data = &m_map.get(point);

			for (i = 0; i < k_obstacle_type_count; i++)
				data->adjacent[i] += weighting.adjacent[i];
		}
	}

	// Obstacles come in groups, the larger ones in larger groups.
	distance = (size.row + size.column - 2) / 3;

	if (distance <= 0)
		return;
	for (offset.row = -distance; offset.row < size.row + distance; offset.row++)
	{
		for (offset.column = -distance; offset.column < size.column + distance; offset.column++)
		{
			point = start + offset;
			if (!m_map.is_valid(point))
				continue;

			data = &m_map.get(point);

			// Redundant: the loop sets the same number each time.
			for (i = 0; i < k_obstacle_type_count; i++)
				data->chance = k_chance_beside_others;
		}
	}
}

// Lets chance decide whether an obstacle stands here, and which. The cells around it are next.
void t_combat_obstacle_placer::examine(t_map_point_2d const& point)
{
	t_obstacle_placer_data& data = m_map.get(point);
	i32                     roll = m_battlefield.get_random()(1000, point.row, point.column, k_combat_random_obstacle_chance);

	if (roll >= data.chance || !data.allows_obstacles)
	{
		push_points(point, 1);
		return;
	}

	std::vector<t_combat_header_obstacle_data> const& obstacles = get_obstacle_data();
	std::list<t_obstacle_weight>                      choices;
	t_obstacle_weight                                 choice;
	i32                                               counts[k_obstacle_type_count];
	i32                                               total = 0;
	i32                                               i;

	memset(counts, 0, sizeof(counts));
	for (i = 0; i < obstacles.size(); i++)
	{
		choice.data = &obstacles[i];
		choice.weight = get_weight(choice.data->model, point);
		if (choice.weight <= 0)
			continue;
		counts[choice.data->model.get_type()]++;
		choices.push_back(choice);
	}

	std::list<t_obstacle_weight>::iterator stop = choices.end();
	std::list<t_obstacle_weight>::iterator place = choices.begin();
	i32                                    max_count = 0;

	for (i = 0; i < k_obstacle_type_count; i++)
	{
		if (counts[i] > max_count)
			max_count = counts[i];
	}

	t_obstacle_weight* entry;

	// A kind with few obstacles comes as often as one with many.
	for (; place != stop; ++place)
	{
		entry = &*place;
		entry->weight = entry->weight * max_count / counts[entry->data->model.get_type()];
		if (entry->weight < 1)
			entry->weight = 1;
		total += entry->weight;
	}
	if (total == 0)
	{
		push_points(point, 1);
		return;
	}

	// Retail bug: the roll begins at 0, and an obstacle is taken at 0 too. So the first of the list
	// comes one time in `total` too often and the last one too seldom.
	i32 number = m_battlefield.get_random()(total, point.row, point.column, k_combat_random_obstacle);

	for (place = choices.begin(); place != stop; place++)
	{
		choice = *place;
		number -= choice.weight;
		if (number <= 0)
			break;
	}
	place_obstacle(choice.data->name, point);
}

// Clears the ground for the armies and cuts ways from one to the other. Then it goes from the
// lowest corner to one cell after the other. If obstacles still shut in a place that a large
// creature cannot reach, a way is cleared to it.
void t_combat_obstacle_placer::execute()
{
	t_map_point_2d point;
#line 760
	static t_profile_marker s_place_marker("Place obstacles", format_string("%s(%d)", __FILE__, __LINE__));
	t_profile_timer         timer(s_place_marker, true);

	clear_start_positions();

	t_combat_window*  window = m_battlefield.get_combat_window();
	t_combat_context* context = window->get_context();
	t_adv_map_point   location = context->get_location();

	if (!location.on_bridge)
		cut_paths();
	point.row = m_map.get_size() - 1;
	point.column = m_map.get_row_start(point.row);
	m_points.push_back(point);
	m_map.get(point).is_queued = true;
	while (!m_points.empty())
	{
		point = m_points.front();
		m_points.pop_front();
		examine(point);
	}
	if (location.on_bridge)
		return;

	t_combat_obstruction_finder finder(m_battlefield, m_is_siege);
	// Unused: offset and old_offset.
	t_map_point_2d              offset;
	t_map_point_2d              old_point(-1, -1);
	t_map_point_2d              old_offset(-1, -1);

	while (finder.find_obstruction(point))
	{
		t_combat_path path;

		assert(point != old_point);
		if (point == old_point)
			break;
		old_point = point;
		finder.get_path(point, path);
		if (path.empty())
			return;
		for (u32 i = 0; i < path.size(); i++)
		{
			t_map_rect_2d rect;

			rect.top_left = path[i];
			rect.bottom_right = rect.top_left + t_map_point_2d(k_wide_path_size, k_wide_path_size);
			clear_rect(rect);
		}
		finder.seed(path.back());
	}
}
