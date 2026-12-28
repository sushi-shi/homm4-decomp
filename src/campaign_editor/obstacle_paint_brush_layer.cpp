#include "stdafx.h"

#include "obstacle_paint_brush_layer.h"

#include <math.h>

#include "circle_calculator.h"
#include "editor_adventure_map.h"
#include "editor_ownable_adv_object.h"
#include "footprint.h"
#include "map_window.h"
#include "obstacle_brush_layer_map.h"
#include "random.h"
#include "streambuf_operators.h"

namespace
{
	unsigned short const k_version = 0;

	typedef t_vector_set<t_map_point_2d> t_point_set;

	// A tile where the obstacle fits.
	struct t_candidate
	{
		t_candidate(t_map_point_2d const& new_pos, double new_weight)
			: pos(new_pos), weight(new_weight)
		{
		}

		t_map_point_2d pos;
		double         weight; // of its chance
	};

	typedef std::list<t_candidate> t_candidate_list;

	void insert_points(t_point_set& points, t_point_set::iterator first, t_point_set::iterator last)
	{
		while (first != last)
			points.insert(*first++);
	}

	double choose_real(double maximum)
	{
		return random() * (1.0 / 32767.0) * maximum;
	}
}

VA(0x0060b670, 0x7e)
t_obstacle_paint_brush_layer::t_entry_list::iterator
t_obstacle_paint_brush_layer::add_entry(int position, t_obstacle_paint_brush_layer_entry const& entry)
{
	t_entry_list::iterator next;

	if (position >= m_entries.size())
		next = m_entries.end();
	else
	{
		next = m_entries.begin();
		std::advance(next, position);
	}
	return m_entries.insert(next, entry);
}

// Evidence: in the executable this is one with that of the brush, 0x60a3b0.
unsigned short t_obstacle_paint_brush_layer::get_version()
{
	return k_version;
}

VA(0x0060b6f0, 0xa3)
void t_obstacle_paint_brush_layer::move_entry(int from, int to)
{
	if (from == to)
		return;

	t_entry_list::iterator entry = m_entries.begin();

	std::advance(entry, from);
	if (to > from)
		++to;

	t_entry_list::iterator next = m_entries.begin();

	std::advance(next, to);
	m_entries.splice(next, m_entries, entry);
}

// Evidence: the way out for a layer without a usable obstacle has the destructors of the level once
// more and goes on with the next level, which a `break` out of the inner loop does not give.
VA(0x0060b7a0, 0x129d)
bool t_obstacle_paint_brush_layer::paint(t_map_window& window, t_editor_adventure_map& adventure_map,
                                         t_vector_set<int>& object_ids, std::vector<t_vector_set<t_map_point_2d> >& points,
                                         std::map<int, int>& height_changes, t_obstacle_brush_layer_map const& layer_map,
                                         int layer, t_isometric_map<bool>& occupied_tiles,
                                         t_handler_1<t_place_object_callback_params&> place_object) const
{
	t_isometric_map<int> const& layers = layer_map.get_layers();
	bool                        result = true;

	for (int level = 0; level < layers.get_levels(); ++level)
	{
		{
			t_point_set          free_points;
			t_point_set          allowed_points;
			t_level_map_point_2d point;

			point.level = level;
			for (point.row = 0; point.row < layers.get_size(); ++point.row)
			{
				int row_end = layers.get_row_end(point.row);

				for (point.column = layers.get_row_start(point.row); point.column < row_end; ++point.column)
				{
					if (layers.get(point) != layer)
						continue;
					if (!occupied_tiles.get(point))
						free_points.insert(point);
					if (m_outer_extension > 0)
					{
						t_ring_calculator circle(point, 0, m_outer_extension * 2 + 1);
						t_map_point_2d    near_point;

						while (circle.get_next_point(near_point))
						{
							if (adventure_map.is_valid(near_point))
								allowed_points.insert(near_point);
						}
					}
					else
					{
						allowed_points.insert(point);
					}
				}
			}

			std::vector<bool> usable_entries;

			usable_entries.resize(m_entries.size(), true);

			unsigned int stop_size = free_points.size() * (100 - m_fill_factor) / 100;

			while (free_points.size() > stop_size)
			{
				int                          total_frequency = 0;
				int                          entry_number = 0;
				t_entry_list::const_iterator entry;

				for (entry = m_entries.begin(); entry != m_entries.end(); ++entry, ++entry_number)
				{
					if (usable_entries[entry_number])
						total_frequency += entry->get_frequency();
				}
				if (total_frequency == 0)
				{
					if (!m_entries.empty())
						result = false;
					goto next_level;
				}

				int choice = random(total_frequency);

				entry_number = 0;
				for (entry = m_entries.begin(); entry != m_entries.end(); ++entry, ++entry_number)
				{
					if (usable_entries[entry_number])
					{
						choice -= entry->get_frequency();
						if (choice < 0)
							break;
					}
				}
				if (entry == m_entries.end())
					continue;

				t_editor_adv_object const& object = *entry->get_object();
				t_footprint const&         footprint = object.get_footprint();
				t_map_point_2d             size = footprint.get_size();
				bool                       any_cells_impassable = footprint.are_any_cells_impassable();
				int                        cell_count;

				if (any_cells_impassable)
				{
					t_map_point_2d offset;

					cell_count = 0;
					for (offset.row = 0; offset.row < size.row; ++offset.row)
					{
						for (offset.column = 0; offset.column < size.column; ++offset.column)
						{
							if (footprint.is_cell_impassable(offset))
								++cell_count;
						}
					}
				}
				else
				{
					cell_count = size.row * size.column;
				}

				bool             fits_exactly = false;
				t_candidate_list candidates;
				double           total_weight = 0.0;

				for (t_point_set::iterator pos = allowed_points.begin(); pos != allowed_points.end(); ++pos)
				{
					bool           is_blocked = false;
					int            covered_count = 0;
					t_map_point_2d cell;

					for (cell.row = 0; !is_blocked && cell.row < size.row; ++cell.row)
					{
						for (cell.column = 0; !is_blocked && cell.column < size.column; ++cell.column)
						{
							if (any_cells_impassable && !footprint.is_cell_impassable(cell))
								continue;

							t_map_point_2d covered_point = *pos + cell;

							if (allowed_points.find(covered_point) == allowed_points.end())
								is_blocked = true;
							else if (free_points.find(covered_point) == free_points.end())
							{
								if (fits_exactly)
									is_blocked = true;
							}
							else
								++covered_count;
						}
					}
					if (is_blocked || covered_count <= 0)
						continue;
					if (covered_count == cell_count && !fits_exactly)
					{
						fits_exactly = true;
						candidates.clear();
						total_weight = 0.0;
					}

					double weight = pow(2.0, covered_count - cell_count / 2);

					candidates.push_back(t_candidate(*pos, weight));
					total_weight += weight;
				}
				if (candidates.empty())
				{
					usable_entries[entry_number] = false;
				}
				else
				{
					double                     weight_choice = choose_real(total_weight);
					t_candidate_list::iterator candidate;

					for (candidate = candidates.begin(); candidate != candidates.end(); ++candidate)
					{
						weight_choice -= candidate->weight;
						if (weight_choice < 0.0)
							break;
					}
					if (candidate == candidates.end())
						--candidate;

					t_place_object_callback_params params;

					params.object = std::auto_ptr<t_editor_adv_object>(dynamic_cast<t_editor_adv_object*>(object.clone().release()));
					params.pos = t_level_map_point_2d(candidate->pos, level);

					t_editor_ownable_adv_object* ownable = dynamic_cast<t_editor_ownable_adv_object*>(params.object.get());

					if (ownable != 0)
					{
						t_player_color player = window.get_player();

						if (ownable->get_owner() != player)
							ownable->set_owner(player);
					}
					if (footprint.are_any_cells_flat())
					{
						params.height_map.swap(
							window.get_height_changes(adventure_map, object, t_level_map_point_2d(candidate->pos, level)));
					}
					place_object(params);
					insert_points(points[level], params.points.begin(), params.points.end());
					object_ids.insert(params.object_id);
					for (std::map<int, int>::iterator change = params.height_changes.begin(); change != params.height_changes.end();
					     ++change)
					{
						std::pair<std::map<int, int>::iterator, bool> insertion;

						insertion = height_changes.insert(std::map<int, int>::value_type(change->first, 0));
						insertion.first->second += change->second;
					}

					t_map_point_2d offset;

					for (offset.row = 0; offset.row < size.row; ++offset.row)
					{
						for (offset.column = 0; offset.column < size.column; ++offset.column)
						{
							if (any_cells_impassable && !footprint.is_cell_impassable(offset))
								continue;

							t_level_map_point_2d covered_point(candidate->pos + offset, level);

							if (occupied_tiles.is_valid(covered_point))
								occupied_tiles.get(covered_point) = true;
							free_points.erase(covered_point);
						}
					}
				}
			}
		}
	next_level:;
	}
	return result;
}

VA(0x0060cc50, 0x22c)
bool t_obstacle_paint_brush_layer::read(std::streambuf& stream, unsigned short version, unsigned short entry_version,
                                        int object_version, t_adv_object_source source,
                                        t_adv_object_type_change_set& accepted_changes)
{
	if (version > k_version)
		return false;
	m_outer_extension = get<unsigned char>(stream);
	m_width = get<unsigned short>(stream);
	m_fill_factor = get<unsigned char>(stream);

	int count = get<int>(stream);

	m_entries.clear();
	for (; count != 0; --count)
	{
		m_entries.push_back(t_obstacle_paint_brush_layer_entry(100));
		if (!m_entries.back().read(stream, entry_version, object_version, source, accepted_changes))
		{
			m_entries.clear();
			return false;
		}
	}
	return true;
}

VA(0x0060ce80, 0x52)
void t_obstacle_paint_brush_layer::remove_entry(int position)
{
	t_entry_list::iterator entry = m_entries.begin();

	std::advance(entry, position);
	m_entries.erase(entry);
}

VA(0x0060cee0, 0xee)
bool t_obstacle_paint_brush_layer::write(std::streambuf& stream) const
{
	put(stream, m_outer_extension);
	put(stream, m_width);
	put(stream, m_fill_factor);
	put<int>(stream, m_entries.size());
	for (t_entry_list::const_iterator entry = m_entries.begin(); entry != m_entries.end(); ++entry)
	{
		if (!entry->write(stream))
			return false;
	}
	return true;
}
