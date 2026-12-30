#include "stdafx.h"

#include "obstacle_paint_brush.h"

#include <math.h>

#include "streambuf_operators.h"

namespace
{
	unsigned short const k_version = 0;

	// Count a step even if rounding puts it just below one.
	double const k_first_tile_distance = 0.99999;

	// Stop updating a distance when the change is this small.
	double const k_distance_tolerance = 0.000001;
	double const k_diagonal_distance = pow(2.0, 0.5);
}

VA(0x00609c00, 0xf5)
void t_obstacle_paint_brush::add_layer(t_layer_list::iterator position)
{
	m_layers.insert(position, t_obstacle_paint_brush_layer());
}

// A tile's distance to the nearest tile outside the area determines its layer.
// Count a side step as one and a diagonal as the square root of two.
//
//     00000   Two layers one tile wide surround a third
//     01110   that fills the rest of the area.
//     01210
//     01110
//     00000
VA(0x00609d00, 0x623)
t_counted_ptr<t_obstacle_brush_layer_map>
t_obstacle_paint_brush::create_layer_map(t_editor_adventure_map const& adventure_map, bool is_current) const
{
	bool                    has_tiles = false;
	int                     size = adventure_map.get_size();
	int                     levels = adventure_map.get_num_levels();
	t_isometric_map<double> distances(size, levels, 1, 0.0);
	t_level_map_point_2d    point;
	bool (t_editor_adventure_map::*is_in_area)(t_level_map_point_2d const&) const
		= is_current ? &t_editor_adventure_map::is_in_obstacle_area : &t_editor_adventure_map::is_previous_obstacle_area;

	for (point.level = 0; point.level < levels; ++point.level)
	{
		for (point.row = 0; point.row < size; ++point.row)
		{
			int row_start = adventure_map.get_row_start(point.row);
			int row_end = adventure_map.get_row_end(point.row);

			for (point.column = row_start; point.column < row_end; ++point.column)
			{
				if ((adventure_map.*is_in_area)(point))
				{
					distances.get(point) = 1.0;
					has_tiles = true;
				}
			}
		}
	}
	if (!has_tiles)
		return t_counted_ptr<t_obstacle_brush_layer_map>(NULL);

	// Behind the other layers everything belongs to the last one.
	int                          total_width = 1;
	t_layer_list::const_iterator layer;
	t_layer_list::const_iterator last_layer = --m_layers.end();

	for (layer = m_layers.begin(); layer != last_layer; ++layer)
		total_width += layer->get_width();

	bool is_changed;

	do
	{
		is_changed = false;
		for (point.level = 0; point.level < levels; ++point.level)
		{
			for (point.row = 0; point.row < size; ++point.row)
			{
				int row_start = adventure_map.get_row_start(point.row);
				int row_end = adventure_map.get_row_end(point.row);

				for (point.column = row_start; point.column < row_end; ++point.column)
				{
					if (distances.get(point) <= 0.0)
						continue;

					if (total_width <= distances.get(point))
						continue;

					double         shortest = total_width;
					t_map_point_2d offset;

					for (offset.row = -1; offset.row <= 1; ++offset.row)
					{
						for (offset.column = -1; offset.column <= 1; ++offset.column)
						{
							if (offset.row == 0 && offset.column == 0)
								continue;

							t_level_map_point_2d neighbor = point + offset;

							if (!distances.is_valid(neighbor))
								continue;

							double distance = distances.get(neighbor);

							if (offset.row != 0 && offset.column != 0)
								distance += k_diagonal_distance;
							else
								distance += 1.0;
							if (distance < shortest)
								shortest = distance;
						}
					}
					if (shortest - k_distance_tolerance > distances.get(point))
					{
						distances.get(point) = shortest;
						is_changed = true;
					}
				}
			}
		}
	} while (is_changed);

	t_counted_ptr<t_obstacle_brush_layer_map> result
		= new t_obstacle_brush_layer_map(size, levels, m_layers.size() - 1);

	for (point.level = 0; point.level < levels; ++point.level)
	{
		for (point.row = 0; point.row < size; ++point.row)
		{
			int row_start = adventure_map.get_row_start(point.row);
			int row_end = adventure_map.get_row_end(point.row);

			for (point.column = row_start; point.column < row_end; ++point.column)
			{
				double distance = distances.get(point);
				int    layer_number = t_obstacle_brush_layer_map::k_no_layer;

				layer = m_layers.begin();
				while (distance > k_first_tile_distance)
				{
					distance -= layer->get_width();
					++layer;
					++layer_number;
				}
				result->set_layer(point, layer_number);
			}
		}
	}
	return result;
}

VA(0x0060a370, 0x34)
void t_obstacle_paint_brush::erase_layer(t_layer_list::iterator position)
{
	m_layers.erase(position);
}

VA(0x0060a3b0, 0x4)
unsigned short t_obstacle_paint_brush::get_version()
{
	return k_version;
}

VA(0x0060a3c0, 0xa3)
void t_obstacle_paint_brush::move_layer(int from, int to)
{
	if (from == to)
		return;

	t_layer_list::iterator layer = m_layers.begin();

	std::advance(layer, from);
	if (to > from)
		++to;

	t_layer_list::iterator next = m_layers.begin();

	std::advance(next, to);
	m_layers.splice(next, m_layers, layer);
}

VA(0x0060a470, 0x291)
bool t_obstacle_paint_brush::paint(t_map_window& window, t_editor_adventure_map& adventure_map,
                                   t_vector_set<int>& object_ids, std::vector<t_vector_set<t_map_point_2d> >& points,
                                   std::map<int, int>& height_changes,
                                   t_handler_1<t_place_object_callback_params&> place_object) const
{
	bool        result = true;
	CWaitCursor wait_cursor;

	object_ids.clear();
	points.clear();
	height_changes.clear();
	points.resize(adventure_map.get_num_levels());

	t_counted_ptr<t_obstacle_brush_layer_map> layer_map = create_layer_map(adventure_map, false);

	if (layer_map == NULL)
		return false;

	t_isometric_map<bool>                occupied_tiles(adventure_map.get_size(), adventure_map.get_num_levels(), 1, false);
	int                                  layer_number = m_layers.size();
	t_layer_list::const_reverse_iterator layer;

	for (layer = m_layers.rbegin(); layer != m_layers.rend(); ++layer)
	{
		--layer_number;
		if (!layer->paint(window, adventure_map, object_ids, points, height_changes, *layer_map, layer_number,
		                  occupied_tiles, place_object))
			result = false;
	}
	adventure_map.record_obstacles(object_ids);
	return result;
}

VA(0x0060a710, 0x206)
bool t_obstacle_paint_brush::read(std::streambuf& stream, unsigned short version, unsigned short layer_version,
                                  unsigned short entry_version, int object_version, t_adv_object_source source,
                                  t_adv_object_type_change_set& accepted_changes)
{
	if (version > k_version)
		return false;
	if (!read_string16(stream, m_name) || !read_string16(stream, m_description))
		return false;
	m_layers.clear();

	for (unsigned short count = get<unsigned short>(stream); count != 0; --count)
	{
		m_layers.push_back(t_obstacle_paint_brush_layer());
		if (!m_layers.back().read(stream, layer_version, entry_version, object_version, source, accepted_changes))
		{
			m_layers.clear();
			return false;
		}
	}
	return true;
}

VA(0x0060a920, 0x10d)
bool t_obstacle_paint_brush::write(std::streambuf& stream) const
{
	if (!write_string16(stream, m_name) || !write_string16(stream, m_description))
		return false;
	put<unsigned short>(stream, m_layers.size());
	for (t_layer_list::const_iterator layer = m_layers.begin(); layer != m_layers.end(); ++layer)
	{
		if (!layer->write(stream))
			return false;
	}
	return true;
}
