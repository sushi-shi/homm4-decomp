#include "precompiled.h"

#include "elevation.h"

#include <cmath>
#include <utility>
#include <vector>

#include "direction.h"
#include "document.h"
#include "editor_adv_object.h"
#include "enum_operators.h"
#include "footprint.h"
#include "isometric_map.h"
#include "map_renderer.h"
#include "map_window.h"
#include "mini_map_renderer.h"
#include "tile_size.h"
#include "vector_set.h"

namespace
{
	using editor::t_height_map;
	using t_point_set = t_vector_set<t_map_point_2d>;

	double const k_e = 2.7182818;

	i32 const k_elevation_brush_sizes[] = {2, 4, 8, 16};
	double const k_tile_side = k_adventure_tile_width / sqrt(2.0);
	double const k_max_slope = 16.0 / k_tile_side;
	// How much higher one corner of a tile may be than the next, and than the one across.
	i32 const k_max_side_rise = static_cast<i32>(k_tile_side * k_max_slope);
	i32 const k_max_diagonal_rise = static_cast<i32>(k_max_slope * k_adventure_tile_width);
	i32 const k_unlimited_elevation_distance = 4; // stands behind the numbers of the distances

	// A corner of a tile while the ground is changed. The values count only for the change that the
	// two stamps name, so a new change does not have to clear the whole map.
	struct t_cell
	{
		t_cell()
			: stamp(-1)
		{
		}

		i32    stamp;
		i32    change_stamp = -1;
		i32    original_height = 0;
		i32    height = 0;
		i32    new_height = 0;
		i32    minimum = 0;
		i32    maximum = 255;
		double distance = 0; // from the center of the change
		i32    heap_index = -1; // -1 if it is not in the heap
		bool   is_open = true; // its height is not final
	};

	typedef t_isometric_vertex_map<t_cell> t_cell_map;

	// A heap whose values know where they stand in it, so that a value can move up when it changes.
	// t_functor tells which value comes first and keeps the index of each.
	template <class t_type, class t_functor>
	class t_indexed_heap
	{
	public:
		t_indexed_heap(t_functor& functor)
			: m_functor(functor)
		{
		}

		bool empty() const
		{
			return m_values.empty();
		}

		t_type const& top() const
		{
			return m_values.front();
		}

		void pop();
		void push(t_type const& value);
		void sift_up(u32 index);
		void update(t_type const& value) // it comes earlier than before
		{
			sift_up(m_functor.get_index(value));
		}

	private:
		void sift_down(u32 index);

		t_functor&          m_functor;
		std::vector<t_type> m_values;
	};

	template <class t_type, class t_functor>
	void t_indexed_heap<t_type, t_functor>::pop()
	{
		m_functor.set_index(m_values.front(), -1);
		m_values.front() = m_values.back();
		m_values.pop_back();
		if (m_values.size() > 0)
		{
			m_functor.set_index(m_values.front(), 0);
			sift_down(0);
		}
	}

	template <class t_type, class t_functor>
	void t_indexed_heap<t_type, t_functor>::push(t_type const& value)
	{
		u32 index = m_values.size();

		m_values.push_back(value);
		m_functor.set_index(value, index);
		sift_up(index);
	}

	template <class t_type, class t_functor>
	void t_indexed_heap<t_type, t_functor>::sift_down(u32 index)
	{
		t_type value = m_values[index];

		while (true)
		{
			u32 child = index * 2 + 1;

			if (child >= m_values.size())
				break;

			u32 right = child + 1;

			if (right < m_values.size())
			{
				if (m_functor(value, m_values[child]) && m_functor(value, m_values[right]))
					break;

				u32 next = m_functor(m_values[right], m_values[child]) ? right : child;

				m_values[index] = m_values[next];
				m_functor.set_index(m_values[index], index);
				index = next;
			}
			else
			{
				if (m_functor(value, m_values[child]))
					break;
				m_values[index] = m_values[child];
				m_functor.set_index(m_values[index], index);
				index = child;
			}
		}
		m_values[index] = value;
		m_functor.set_index(value, index);
	}

	template <class t_type, class t_functor>
	void t_indexed_heap<t_type, t_functor>::sift_up(u32 index)
	{
		t_type value = m_values[index];

		while (index > 0)
		{
			u32 parent = (index + 1) / 2 - 1;

			if (!m_functor(value, m_values[parent]))
				break;
			m_values[index] = m_values[parent];
			m_functor.set_index(m_values[index], index);
			index = parent;
		}
		m_values[index] = value;
		m_functor.set_index(value, index);
	}

	class t_cell_functor
	{
	public:
		t_cell_functor(t_cell_map& cells)
			: m_cells(cells)
		{
		}

		i32 get_index(t_map_point_2d const& point) const
		{
			return m_cells.get(t_level_map_point_2d(point, 0)).heap_index;
		}
		void set_index(t_map_point_2d const& point, i32 index)
		{
			m_cells.get(t_level_map_point_2d(point, 0)).heap_index = index;
		}

	protected:
		t_cell_map& m_cells;
	};

	inline i32 absolute_value(i32 value)
	{
		return value < 0 ? -value : value;
	}

	// The corner whose height is the nearest to the wanted one comes first.
	class t_nearest_height_functor : public t_cell_functor
	{
	public:
		t_nearest_height_functor(t_cell_map& cells, i32 height)
			: t_cell_functor(cells), m_height(height)
		{
		}

		bool operator()(t_map_point_2d const& left, t_map_point_2d const& right) const
		{
			i32 left_height = m_cells.get(t_level_map_point_2d(left, 0)).new_height;
			i32 right_height = m_cells.get(t_level_map_point_2d(right, 0)).new_height;

			i32 left_distance = left_height - m_height;
			left_distance = absolute_value(left_distance);

			i32 right_distance = right_height - m_height;
			right_distance = absolute_value(right_distance);

			return left_distance < right_distance;
		}

	private:
		i32 m_height;
	};

	// The highest corner comes first when the ground rises, the lowest one when it sinks.
	class t_elevation_functor : public t_cell_functor
	{
	public:
		t_elevation_functor(t_cell_map& cells, bool rises)
			: t_cell_functor(cells), m_rises(rises)
		{
		}

		bool operator()(t_map_point_2d const& left, t_map_point_2d const& right) const
		{
			i32 left_height = m_cells.get(t_level_map_point_2d(left, 0)).new_height;
			i32 right_height = m_cells.get(t_level_map_point_2d(right, 0)).new_height;

			if (m_rises)
				return left_height > right_height;
			return left_height < right_height;
		}

	private:
		bool m_rises;
	};

	// How much of a change of the height arrives at a corner, by its distance from the center.
	double get_gauss_weight(i32 brush_size, t_map_point_2d const& offset)
	{
		i32 const     k_table_size = 17;
		static double table[k_table_size][k_table_size];
		static bool   is_empty = true;

		if (is_empty)
		{
			t_map_point_2d point;

			for (; point.column < k_table_size; ++point.column)
			{
				for (point.row = 0; point.row < k_table_size; ++point.row)
				{
					double d = distance(point) / 4.0;

					table[point.column][point.row] = pow(k_e, -(d * d / 2.0));
				}
			}
			is_empty = false;
		}

		t_map_point_2d point;

		point.column = absolute_value(offset.column);
		point.row = absolute_value(offset.row);
		point <<= 3 - brush_size;
		return table[point.column][point.row];
	}

	double get_distance(t_map_point_2d const& offset)
	{
		i32 const     k_table_size = 66;
		static double table[k_table_size][k_table_size];
		static bool   is_empty = true;

		if (is_empty)
		{
			t_map_point_2d point;

			for (point.column = 0; point.column < k_table_size; ++point.column)
			{
				for (point.row = 0; point.row < k_table_size; ++point.row)
				{
					table[point.column][point.row] = distance(point);
				}
			}
			is_empty = false;
		}
		t_map_point_2d point;

		point.column = absolute_value(offset.column);
		point.row = absolute_value(offset.row);
		return table[point.column][point.row];
	}

	// One of the two tiles beside an edge has an object on it. The ground has to stay flat there.
	bool is_blocked_beside(t_editor_adventure_map const& adventure_map, t_level_map_point_2d const& point, i32 direction)
	{
		if (direction & 1)
			return false;

		typedef std::pair<t_map_point_2d, t_map_point_2d> t_tile_pair;

		static t_tile_pair const k_offsets[] = {
			t_tile_pair(t_map_point_2d(-1, -1), t_map_point_2d(-1, 0)),
			t_tile_pair(t_map_point_2d(-1, 0), t_map_point_2d(0, 0)),
			t_tile_pair(t_map_point_2d(0, 0), t_map_point_2d(0, -1)),
			t_tile_pair(t_map_point_2d(0, -1), t_map_point_2d(-1, -1)),
		};
		t_level_map_point_2d tile;

		direction >>= 1;
		tile = point + k_offsets[direction].first;
		if (adventure_map.is_valid(t_map_point_2d(tile)) && adventure_map.get_const_tile(tile).is_blocked())
			return true;
		tile = point + k_offsets[direction].second;
		if (!adventure_map.is_valid(t_map_point_2d(tile)))
			return false;
		return adventure_map.get_const_tile(tile).is_blocked();
	}

	// The corners of all tiles that have to be flat below the object.
	t_point_set get_footprint_vertices(t_editor_adventure_map const& adventure_map, t_editor_adv_object const& object,
	                                   t_map_point_2d const& pos)
	{
		t_footprint const& footprint = object.get_footprint();
		t_map_point_2d     size = footprint.get_size();
		t_point_set        result;
		t_map_point_2d     offset;

		for (offset.column = 0; offset.column < size.column; offset.column++)
		{
			for (offset.row = 0; offset.row < size.row; offset.row++)
			{
				if (!footprint.is_cell_flat(offset))
					continue;

				t_map_point_2d point = pos + offset;

				if (!adventure_map.is_valid(point))
					continue;
				result.insert(point);
				result.insert(point + t_map_point_2d(0, 1));
				result.insert(point + t_map_point_2d(1, 0));
				result.insert(point + t_map_point_2d(1, 1));
			}
		}
		return result;
	}

	inline i32 get_max_rise(t_editor_adventure_map const& adventure_map, t_level_map_point_2d const& point, i32 direction)
	{
		if (is_blocked_beside(adventure_map, point, direction))
			return 0;
		if (direction & 1)
			return k_max_diagonal_rise;
		return k_max_side_rise;
	}
	// How far a corner may go in one direction, so that the ground outside of the reach of the tool
	// can stay as it is.
	struct t_limit
	{
		t_limit(i32 new_height);

		i32  heap_index; // -1 if it is not in the heap
		i32  height;
		bool is_open; // the height is not final
	};

	struct t_limits
	{
		t_limits()
			: minimum(0), maximum(255)
		{
		}

		t_limit minimum;
		t_limit maximum;
	};

	// Those of all corners in a square.
	class t_limit_map
	{
	public:
		t_limit_map(t_map_point_2d start, i32 width)
			: m_start(start)
			, m_width(width)
			, m_limits(width * width)
		{
		}

		t_limits& get(t_map_point_2d const& point)
		{
			return m_limits[get_index(point)];
		}

		t_limit& get_maximum(t_map_point_2d const& point)
		{
			return get(point).maximum;
		}

		t_limit& get_minimum(t_map_point_2d const& point)
		{
			return get(point).minimum;
		}

	private:
		i32 get_index(t_map_point_2d const& point) const;

		t_map_point_2d        m_start;
		i32                   m_width;
		std::vector<t_limits> m_limits;
	};

	class t_maximum_functor
	{
	public:
		t_maximum_functor(t_limit_map& limits)
			: m_limits(limits)
		{
		}

		i32 get_index(t_map_point_2d const& point) const
		{
			return m_limits.get_maximum(point).heap_index;
		}
		void set_index(t_map_point_2d const& point, i32 index)
		{
			m_limits.get_maximum(point).heap_index = index;
		}
		bool operator()(t_map_point_2d const& left, t_map_point_2d const& right) const
		{
			return m_limits.get_maximum(left).height < m_limits.get_maximum(right).height;
		}

	private:
		t_limit_map& m_limits;
	};

	class t_minimum_functor
	{
	public:
		t_minimum_functor(t_limit_map& limits)
			: m_limits(limits)
		{
		}

		i32 get_index(t_map_point_2d const& point) const
		{
			return m_limits.get_minimum(point).heap_index;
		}
		void set_index(t_map_point_2d const& point, i32 index)
		{
			m_limits.get_minimum(point).heap_index = index;
		}
		bool operator()(t_map_point_2d const& left, t_map_point_2d const& right) const
		{
			return m_limits.get_minimum(left).height > m_limits.get_minimum(right).height;
		}

	private:
		t_limit_map& m_limits;
	};

	t_limit::t_limit(i32 new_height)
		: heap_index(-1), height(new_height), is_open(true)
	{
	}

	i32 t_limit_map::get_index(t_map_point_2d const& point) const
	{
		t_map_point_2d offset(point - m_start);

		return offset.column * m_width + offset.row;
	}

	class t_ground
	{
	public:
		explicit t_ground(t_editor_adventure_map const& map) : m_adventure_map(map)
		{
			m_cells.initialize(map.get_size(), 1, k_adventure_tile_height, t_cell());
		}

		t_height_map ground_for(t_editor_adv_object const& object, t_level_map_point_2d const& pos, i32 moving)
		{
			i32 height = find_best_height(m_adventure_map, object, pos);

			if (moving != -1 && m_adventure_map.get_object_pos(moving).level == pos.level)
			{
				// The ground below its old position is free to follow the new slope.
				t_editor_adventure_map lifted(m_adventure_map);

				lifted.float_object(moving);
				return get_height_changes(lifted, object, pos, height);
			}
			return get_height_changes(m_adventure_map, object, pos, height);
		}

		void begin(t_level_map_point_2d const& center, i32 y, editor::t_elevation_options options);
		t_height_map drag_elevation(i32 y);

	private:
		t_cell& get_cell(t_editor_adventure_map const& map, t_level_map_point_2d const& point);
		t_cell& get_elevation_cell(t_map_point_2d const& point);
		i32 compute_height_change(t_editor_adventure_map const& map, t_editor_adv_object const& object,
		                          t_level_map_point_2d const& pos, i32 height);
		i32 find_best_height(t_editor_adventure_map const& map, t_editor_adv_object const& object,
		                     t_level_map_point_2d const& pos);
		t_height_map get_height_changes(t_editor_adventure_map const& map, t_editor_adv_object const& object,
		                                t_level_map_point_2d const& pos, i32 height);
		i32 get_max_elevation_distance_value() const
		{
			static constexpr i32 distances[] = { 8, 16, 32, 64, 64 };

			return distances[m_max_distance];
		}

		t_editor_adventure_map const& m_adventure_map;
		t_cell_map m_cells;
		i32 m_stamp = 0;
		i32 m_change_stamp = 0;
		t_map_point_2d m_elevation_center;
		i32 m_elevation_start_y = 0;
		i32 m_height_change = 0;
		i32 m_level = 0;
		i32 m_brush_size = 0;
		i32 m_max_distance = 0;
	};
}

inline t_cell& t_ground::get_cell(t_editor_adventure_map const& adventure_map, t_level_map_point_2d const& point)
{
	t_cell& cell = m_cells.get(t_level_map_point_2d(point, 0));

	if (cell.stamp != m_stamp)
	{
		cell.stamp = m_stamp;
		cell.original_height = adventure_map.get_tile_vertex(point).get_height();
		cell.height = cell.original_height;
		cell.new_height = cell.original_height;
		cell.heap_index = -1;
		cell.is_open = true;
	}
	return cell;
}

// How much ground has to be moved until the object stands level at the height. What goes up counts
// against what goes down.
i32 t_ground::compute_height_change(t_editor_adventure_map const& adventure_map, t_editor_adv_object const& object,
                                                t_level_map_point_2d const& pos, i32 height)
{
	t_nearest_height_functor                                 functor(m_cells, height);
	t_indexed_heap<t_map_point_2d, t_nearest_height_functor> heap(functor);

	{
		t_point_set           points;
		t_point_set::iterator point;

		get_footprint_vertices(adventure_map, object, pos).swap(points);
		for (point = points.begin(); point != points.end(); ++point)
		{
			t_map_point_2d       vertex(*point);
			t_level_map_point_2d start(vertex, pos.level);
			t_cell&              cell = get_cell(adventure_map, start);

			cell.new_height = height;
			heap.push(vertex);
		}
	}

	i32 result = 0;

	while (!heap.empty())
	{
		t_map_point_2d point = heap.top();

		heap.pop();

		t_level_map_point_2d location(point, pos.level);
		t_cell&              cell = get_cell(adventure_map, location);

		if (cell.new_height > cell.height)
			result += 8;
		else if (cell.new_height < cell.height)
			result -= 8;

		result += cell.new_height - cell.height;
		cell.height = cell.new_height;
		cell.is_open = false;

		for (i32 direction = 0; direction < k_direction_count; direction++)
		{
			t_map_point_2d const& offset = get_direction_offset(t_direction(direction));
			t_map_point_2d        neighbor(point + offset);

			if (!adventure_map.is_vertex_valid(neighbor))
				continue;

			t_level_map_point_2d next(neighbor, pos.level);
			t_cell&              neighbor_cell = get_cell(adventure_map, next);

			if (!neighbor_cell.is_open)
				continue;

			i32 max_rise = get_max_rise(adventure_map, t_level_map_point_2d(point, pos.level), direction);

			if (neighbor_cell.new_height < cell.height - max_rise || neighbor_cell.new_height > cell.height + max_rise)
			{
				if (neighbor_cell.new_height < cell.height)
					neighbor_cell.new_height = cell.height - max_rise;
				else
					neighbor_cell.new_height = cell.height + max_rise;

				if (neighbor_cell.heap_index == -1)
					heap.push(neighbor);
				else
					heap.update(neighbor);
			}
		}
	}
	m_stamp++;
	return result;
}

t_height_map t_ground::get_height_changes(t_editor_adventure_map const& adventure_map,
                                                      t_editor_adv_object const& object, t_level_map_point_2d const& pos,
                                                      i32 height)
{
	t_nearest_height_functor                                 functor(m_cells, height);
	t_indexed_heap<t_map_point_2d, t_nearest_height_functor> heap(functor);

	{
		t_point_set           points;
		t_point_set::iterator point;

		get_footprint_vertices(adventure_map, object, pos).swap(points);
		for (point = points.begin(); point != points.end(); ++point)
		{
			t_map_point_2d vertex = *point;
			t_cell&        cell = get_cell(adventure_map, t_level_map_point_2d(vertex, pos.level));

			cell.new_height = height;
			heap.push(vertex);
		}
	}

	t_height_map result;

	while (!heap.empty())
	{
		t_map_point_2d point = heap.top();

		heap.pop();

		t_cell& cell = get_cell(adventure_map, t_level_map_point_2d(point, pos.level));

		if (cell.new_height != cell.height)
		{
			result.insert(t_height_map::value_type(point, cell.new_height));
			cell.height = cell.new_height;
		}
		cell.is_open = false;

		for (i32 direction = 0; direction < k_direction_count; direction++)
		{
			t_map_point_2d const& offset = get_direction_offset(t_direction(direction));
			t_map_point_2d        neighbor(point + offset);

			if (!adventure_map.is_vertex_valid(neighbor))
				continue;

			t_cell& neighbor_cell = get_cell(adventure_map, t_level_map_point_2d(neighbor, pos.level));

			if (!neighbor_cell.is_open)
				continue;

			i32 max_rise = get_max_rise(adventure_map, t_level_map_point_2d(point, pos.level), direction);

			if (neighbor_cell.new_height < cell.height - max_rise || neighbor_cell.new_height > cell.height + max_rise)
			{
				if (neighbor_cell.new_height < cell.height)
					neighbor_cell.new_height = cell.height - max_rise;
				else
					neighbor_cell.new_height = cell.height + max_rise;

				if (neighbor_cell.heap_index == -1)
					heap.push(neighbor);
				else
					heap.update(neighbor);
			}
		}
	}
	m_stamp++;
	return result;
}

// The height for the object where the least ground has to be moved.
i32 t_ground::find_best_height(t_editor_adventure_map const& adventure_map, t_editor_adv_object const& object,
                                           t_level_map_point_2d const& pos)
{
	i32 height = adventure_map.compute_height(object, pos);

	if (!object.get_footprint().are_any_cells_flat())
		return height;

	i32 maximum = 0;
	i32 minimum = 0;

	{
		t_point_set points;

		get_footprint_vertices(adventure_map, object, pos).swap(points);

		t_point_set::iterator point = points.begin();

		if (!points.empty())
		{
			maximum = adventure_map.get_const_tile_vertex(t_level_map_point_2d(*point, pos.level)).get_height();
			minimum = maximum;
			for (++point; point != points.end(); ++point)
			{
				i32 vertex_height = adventure_map.get_const_tile_vertex(t_level_map_point_2d(*point, pos.level)).get_height();

				if (vertex_height > maximum)
					maximum = vertex_height;
				else if (vertex_height < minimum)
					minimum = vertex_height;
			}
		}
	}
	if (maximum == minimum)
		return maximum;

	i32 best_height;
	i32 best_change;
	i32 up = compute_height_change(adventure_map, object, pos, maximum);
	i32 down = -compute_height_change(adventure_map, object, pos, minimum);

	if (up < down)
	{
		best_change = up;
		best_height = maximum;
	}
	else
	{
		best_change = down;
		best_height = minimum;
	}
	while (maximum - minimum > 1)
	{
		i32 middle = (maximum + minimum) / 2;
		i32 change = compute_height_change(adventure_map, object, pos, middle);
		i32 size = change;

		if (size < 0)
			size = -size;

		if (size < best_change)
		{
			best_change = size;
			best_height = middle;
		}
		else if (size == best_change)
		{
			i32 distance = middle - height;
			distance = absolute_value(distance);

			i32 best_distance = best_height - height;
			best_distance = absolute_value(best_distance);

			if (distance < best_distance)
				best_height = middle;
		}

		if (change > 0)
			maximum = middle;
		else if (change < 0)
			minimum = middle;
		else
			break;
	}
	return best_height;
}

t_cell& t_ground::get_elevation_cell(t_map_point_2d const& point)
{
	t_cell& cell = m_cells.get(t_level_map_point_2d(point, 0));

	if (cell.stamp != m_stamp)
	{
		cell.stamp = m_stamp;
		cell.change_stamp = -1;
		cell.original_height
			= m_adventure_map.get_tile_vertex(t_level_map_point_2d(point, m_level)).get_height();
		cell.distance = distance(point - m_elevation_center);
	}
	if (cell.change_stamp != m_change_stamp)
	{
		cell.change_stamp = m_change_stamp;
		cell.height
			= m_adventure_map.get_tile_vertex(t_level_map_point_2d(point, m_level)).get_height();
		cell.new_height = cell.original_height;
		cell.heap_index = -1;
		cell.is_open = true;
	}
	return cell;
}

// Find the upper and lower bounds on each corner before moving the ground.
void t_ground::begin(t_level_map_point_2d const& center, i32 y, editor::t_elevation_options options)
{
	i32 level = center.level;

	m_level = level;
	m_brush_size = options.size;
	m_max_distance = options.distance;
	m_elevation_center = center;
	m_elevation_start_y = y;
	if (m_max_distance == k_unlimited_elevation_distance)
		return;

	i32         max_distance = get_max_elevation_distance_value();
	t_limit_map limit_map(m_elevation_center - t_map_point_2d(max_distance, max_distance),
	                      max_distance * 2 + 1);

	t_maximum_functor                                 maximum_functor(limit_map);
	t_indexed_heap<t_map_point_2d, t_maximum_functor> maximum_heap(maximum_functor);
	t_minimum_functor                                 minimum_functor(limit_map);
	t_indexed_heap<t_map_point_2d, t_minimum_functor> minimum_heap(minimum_functor);
	t_map_point_2d                                    offset;
	t_direction                                       direction;

	// The corners at the edge are bound to the ground outside.
	for (offset.column = -max_distance; offset.column <= max_distance; offset.column++)
	{
		for (offset.row = -max_distance; offset.row <= max_distance; offset.row++)
		{
			t_map_point_2d vertex(m_elevation_center + offset);

			if (!m_adventure_map.is_vertex_valid(vertex))
				continue;

			double distance = get_distance(offset);

			if (distance > max_distance || distance <= max_distance - 1.5)
				continue;

			bool edge = false;

			for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
			{
				t_map_point_2d direction_offset = get_direction_offset(direction);
				t_map_point_2d neighbor(vertex + direction_offset);

				if (m_adventure_map.is_vertex_valid(neighbor)
				    && get_distance(offset + direction_offset) > max_distance)
				{
					edge = true;
					break;
				}
			}
			if (!edge)
				continue;

			i32 maximum = 255;
			i32 minimum = 0;

			for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
			{
				t_map_point_2d direction_offset = get_direction_offset(direction);
				t_map_point_2d neighbor = vertex + direction_offset;

				if (!m_adventure_map.is_vertex_valid(neighbor)
				    || get_distance(offset + direction_offset) <= max_distance)
					continue;

				t_level_map_point_2d neighbor_location(neighbor, level);
				i32                  height = m_adventure_map.get_const_tile_vertex(neighbor_location).get_height();
				t_level_map_point_2d location(vertex, level);
				i32                  max_rise = get_max_rise(m_adventure_map, location, direction);

				if (maximum > height + max_rise)
					maximum = height + max_rise;
				if (minimum < height - max_rise)
					minimum = height - max_rise;
			}

			t_limits& limits = limit_map.get(vertex);

			limits.maximum.height = maximum;
			limits.minimum.height = minimum;
			maximum_heap.push(vertex);
			minimum_heap.push(vertex);
		}
	}
	if (maximum_heap.empty())
	{
		i32            size = m_adventure_map.get_size();
		i32            center = size / 2;
		t_map_point_2d vertex(center, center);

		maximum_heap.push(vertex);
		minimum_heap.push(vertex);
	}
	do
	{
		t_map_point_2d vertex = maximum_heap.top();

		maximum_heap.pop();

		t_limit& limit = limit_map.get_maximum(vertex);
		t_cell&  cell = m_cells.get(t_level_map_point_2d(vertex, 0));

		cell.maximum = limit.height;
		limit.is_open = false;
		for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			t_map_point_2d direction_offset = get_direction_offset(direction);
			t_map_point_2d neighbor(vertex + direction_offset);

			if (!m_adventure_map.is_vertex_valid(neighbor))
				continue;

			t_map_point_2d neighbor_offset = neighbor - m_elevation_center;
			double         distance = get_distance(neighbor_offset);

			if (distance > max_distance)
				continue;

			t_limit& neighbor_limit = limit_map.get_maximum(neighbor);

			if (!neighbor_limit.is_open)
				continue;

			t_level_map_point_2d location(vertex, level);
			i32                  max_rise = get_max_rise(m_adventure_map, location, direction);

			if (neighbor_limit.height > limit.height + max_rise)
			{
				neighbor_limit.height = limit.height + max_rise;
				if (neighbor_limit.heap_index == -1)
					maximum_heap.push(neighbor);
				else
					maximum_heap.update(neighbor);
			}
			else if (neighbor_limit.heap_index == -1)
				maximum_heap.push(neighbor);
		}
	} while (!maximum_heap.empty());
	do
	{
		t_map_point_2d vertex = minimum_heap.top();

		minimum_heap.pop();

		t_limit& limit = limit_map.get_minimum(vertex);
		t_cell&  cell = m_cells.get(t_level_map_point_2d(vertex, 0));

		cell.minimum = limit.height;
		limit.is_open = false;
		for (direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			t_map_point_2d direction_offset = get_direction_offset(direction);
			t_map_point_2d neighbor(vertex + direction_offset);

			if (m_adventure_map.is_vertex_valid(neighbor)
			    && get_distance(neighbor - m_elevation_center) <= max_distance)
			{
				t_limit& neighbor_limit = limit_map.get_minimum(neighbor);

				if (!neighbor_limit.is_open)
					continue;

				t_level_map_point_2d location(vertex, level);
				i32                  max_rise = get_max_rise(m_adventure_map, location, direction);
				i32                  height = limit.height - max_rise;

				if (neighbor_limit.height < height)
				{
					neighbor_limit.height = height;
					if (neighbor_limit.heap_index == -1)
						minimum_heap.push(neighbor);
					else
						minimum_heap.update(neighbor);
				}
				else if (neighbor_limit.heap_index == -1)
					minimum_heap.push(neighbor);
			}
		}
	} while (!minimum_heap.empty());
}

// Raises or lowers the ground below the brush by as much as the mouse has moved since the button
// went down. What lies around it follows where it would become too steep.
t_height_map t_ground::drag_elevation(i32 y)
{
	i32 height_change = m_elevation_start_y - y;

	if (height_change == m_height_change)
		return {};
	m_height_change = height_change;

	i32                                                 level = m_level;
	i32                                                 max_distance = get_max_elevation_distance_value();
	t_elevation_functor                                 functor(m_cells, m_height_change >= 0);
	t_indexed_heap<t_map_point_2d, t_elevation_functor> heap(functor);
	t_map_point_2d                                      offset;
	i32                                                 size = k_elevation_brush_sizes[m_brush_size];

	for (offset.column = -size; offset.column <= size; offset.column++)
	{
		for (offset.row = -size; offset.row <= size; offset.row++)
		{
			t_map_point_2d point(m_elevation_center + offset);

			if (!m_adventure_map.is_vertex_valid(point))
				continue;

			t_cell& cell = get_elevation_cell(point);
			i32     minimum;
			i32     maximum;

			if (m_max_distance == k_unlimited_elevation_distance)
			{
				minimum = 0;
				maximum = 255;
			}
			else
			{
				if (get_distance(offset) > max_distance)
					continue;
				minimum = cell.minimum;
				maximum = cell.maximum;
			}
			cell.new_height = i32(get_gauss_weight(m_brush_size, offset) * m_height_change + cell.original_height);
			if (cell.new_height < minimum)
				cell.new_height = minimum;
			else if (cell.new_height > maximum)
				cell.new_height = maximum;
			heap.push(point);
		}
	}

	t_height_map height_map;

	while (!heap.empty())
	{
		t_map_point_2d point = heap.top();

		heap.pop();

		t_cell& cell = get_elevation_cell(point);

		if (cell.new_height != cell.height)
		{
			t_height_map::value_type change(point, cell.new_height);

			height_map.insert(change);
			cell.height = cell.new_height;
		}
		cell.is_open = false;

		i32 height = cell.height;

		if (m_height_change < 0)
			height = -height;
		for (t_direction direction = k_direction_northeast; direction < k_direction_count; enum_incr(direction))
		{
			t_map_point_2d const& direction_offset = get_direction_offset(direction);
			t_map_point_2d        neighbor(point + direction_offset);

			if (!m_adventure_map.is_vertex_valid(neighbor))
				continue;

			t_cell& neighbor_cell = get_elevation_cell(neighbor);

			if (!neighbor_cell.is_open)
				continue;

			i32 neighbor_height = neighbor_cell.new_height;

			if (m_height_change < 0)
				neighbor_height = -neighbor_height;

			t_level_map_point_2d location(point, level);
			i32                  max_rise = get_max_rise(m_adventure_map, location, direction);

			if (height - neighbor_height <= max_rise)
			{
				if (neighbor_cell.heap_index == -1 && neighbor_cell.height != neighbor_cell.new_height)
					heap.push(neighbor);
			}
			else
			{
				neighbor_height = height - max_rise;
				neighbor_cell.new_height = m_height_change < 0 ? -neighbor_height : neighbor_height;
				if (neighbor_cell.heap_index == -1)
					heap.push(neighbor);
				else
					heap.update(neighbor);
			}
		}
	}
	m_change_stamp++;
	return height_map;
}

namespace editor
{
	t_ground_changes apply_ground(t_editor_adventure_map& map, i32 level, t_height_map const& heights)
	{
		t_ground_changes changes;

		if (heights.empty())
			return changes;
		auto result = map.apply_height_map(level, heights);

		// A corner belongs to as many as four tiles.
		for (auto const& point : result.points)
			for (i32 row : { -1, 0 })
				for (i32 column : { -1, 0 })
				{
					auto tile = point + t_map_point_2d(row, column);

					if (map.is_valid(tile))
						changes.tiles.insert(tile);
				}
		changes.objects.swap(result.height_changes);
		return changes;
	}

	class t_elevation::t_impl
	{
	public:
		t_impl(t_document& document, t_level_map_point_2d const& center, i32 y, t_elevation_options options)
			: m_document(document), m_ground(document.map()), m_level(center.level)
		{
			m_ground.begin(center, y, options);
		}

		void drag(i32 y)
		{
			auto heights = m_ground.drag_elevation(y);

			if (heights.empty())
				return;
			if (!m_changed)
			{
				m_document.remember();
				m_changed = true;
			}
			auto& map = m_document.map();
			auto changes = apply_ground(map, m_level, heights);

			t_map_renderer::on_terrain_changed(map, m_level, changes.tiles, changes.objects);
			t_mini_map_renderer::on_terrain_changed(map, m_level, changes.tiles);
		}

	private:
		t_document& m_document;
		t_ground m_ground;
		i32 m_level;
		bool m_changed = false;
	};

	t_elevation::t_elevation(t_document& document, t_level_map_point_2d const& center, i32 y, t_elevation_options options)
		: m_impl(std::make_unique<t_impl>(document, center, y, options))
	{
	}

	t_elevation::~t_elevation() = default;

	void t_elevation::drag(i32 y)
	{
		m_impl->drag(y);
	}

	t_height_map ground_for(t_editor_adventure_map const& map, t_editor_adv_object const& object,
	                        t_level_map_point_2d const& pos, i32 moving)
	{
		if (!object.get_footprint().are_any_cells_flat())
			return {};
		return t_ground(map).ground_for(object, pos, moving);
	}
}

std::map<t_map_point_2d, i32> t_map_window::get_height_changes(t_editor_adventure_map const& map, t_editor_adv_object const& object,
                                                               t_level_map_point_2d const& pos) const
{
	return editor::ground_for(map, object, pos);
}
