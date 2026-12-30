#include "precompiled.h"

#include "paint.h"

#include <fstream>
#include <utility>

#include "compressed_filter.h"
#include "direction.h"
#include "document.h"
#include "editor_adv_object_subtype_getter.h"
#include "elevation.h"
#include "handler.h"
#include "objects.h"
#include "obstacle_paint_brush_list.h"
#include "place_object_callback_params.h"
#include "platform/file.h"
#include "installed_expansion.h"
#include "expansion_version.h"
#include "editor_system_adv_object.h"
#include "footprint.h"
#include "map_renderer.h"
#include "map_window.h"
#include "mini_map_renderer.h"
#include "rock_terrain.h"
#include "transition_calculator.h"
#include "vector_set.h"

namespace
{
	using t_tiles = t_vector_set<t_map_point_2d>;
	using t_ids = t_vector_set<i32>;

	// Puts an object of a brush on the map, on ground that is flat where it needs it.
	class t_obstacle_placer : public t_handler_base_1<t_place_object_callback_params&>
	{
	public:
		explicit t_obstacle_placer(t_editor_adventure_map& map)
			: m_map(map)
		{
		}

		void operator()(t_place_object_callback_params& params) override
		{
			auto changes = editor::apply_ground(m_map, params.pos.level, params.height_map);

			params.object_id = editor::place_map_object(m_map, std::move(params.object), params.pos);
			params.points = changes.tiles;
			params.height_changes = changes.objects;
		}

	private:
		t_editor_adventure_map& m_map;
	};

	bool is_flat(t_editor_adventure_map const& map, t_level_map_point_2d const& pos)
	{
		auto heights = map.get_tile_vertex_quad(pos);
		i32 height = heights.top.get_height();

		return height == heights.left.get_height() && height == heights.right.get_height()
		    && height == heights.bottom.get_height();
	}

	t_tiles with_neighbors(t_editor_adventure_map const& map, t_tiles const& tiles)
	{
		t_tiles out(tiles);

		for (auto const& tile : tiles)
			for (i32 direction = 0; direction < k_direction_count; ++direction)
			{
				auto neighbor = tile + get_direction_offset(t_direction(direction));

				if (map.is_valid(neighbor))
					out.insert(neighbor);
			}
		return out;
	}

	// Any cell of a passable object will do. Buildings and other blocking
	// objects can be erased only at an impassable cell of their footprint.
	t_ids objects_under(t_editor_adventure_map const& map, i32 level, t_tiles const& points)
	{
		t_ids result;

		for (auto const& point : points)
		{
			auto const& tile = map.get_const_tile({ point, level });

			for (i32 i = 0; i < tile.get_intersecting_object_count(); ++i)
			{
				i32 id = tile.get_intersecting_object_id(i);

				if (result.find(id) != result.end() || editor::is_system_object(map, id))
					continue;
				auto const& footprint = map.get_editor_object(id).get_footprint();

				if (!footprint.are_any_cells_impassable() || footprint.is_cell_impassable(point - map.get_object_pos(id)))
					result.insert(id);
			}
		}
		return result;
	}

	void remove_objects(t_editor_adventure_map& map, t_ids const& objects)
	{
		for (i32 id : objects)
			editor::take_object(map, id);
	}

	void before_removal(t_editor_adventure_map const& map, t_ids const& ids)
	{
		t_map_renderer::on_removing_multiple_adv_objects(map, ids);
		for (i32 id : ids)
			t_mini_map_renderer::on_removing_adv_object(map, id);
	}

	void erase(t_editor_adventure_map& map, t_ids const& ids)
	{
		before_removal(map, ids);
		remove_objects(map, ids);
		t_map_renderer::on_multiple_adv_objects_removed(map);
	}

	// A wall is a system object. Work on a copy until both the disappearing
	// walls and the new ones are known, so the views can still see the old IDs.
	bool paint_rock(editor::t_document& document, i32 level, t_tiles const& points, t_rock_terrain_type type, bool first)
	{
		auto& map = document.map();
		t_editor_adventure_map copy(map);
		t_tiles changed;
		t_ids removed;
		t_ids added;

		if (type != k_rock_none)
		{
			removed = objects_under(map, level, points);
			remove_objects(copy, removed);
		}
		for (auto const& tile : points)
		{
			t_level_map_point_2d pos(tile, level);

			if (map.get_const_tile(pos).get_rock_terrain_type() != type)
			{
				copy.get_tile(pos).set_rock_terrain_type(type);
				changed.insert(tile);
			}
		}
		for (auto const& tile : with_neighbors(copy, changed))
		{
			i32 created;
			i32 erased;

			if (update_rock_terrain(copy, { tile, level }, created, erased))
				changed.insert(tile);
			if (created != -1)
				added.insert(created);
			if (erased != -1)
				removed.insert(erased);
		}
		if (changed.empty() && removed.empty() && added.empty())
			return false;
		if (first)
			document.remember();
		if (!removed.empty())
			before_removal(map, removed);
		map = copy;
		t_map_renderer::on_rock_terrain_changed(map, level, changed, added);
		for (i32 id : added)
			t_mini_map_renderer::on_adv_object_placed(map, id);
		t_mini_map_renderer::on_terrain_changed(map, level, changed);
		return true;
	}

	bool apply(editor::t_document& document, editor::t_paint const& paint, i32 level, t_tiles const& points, bool first)
	{
		auto& map = document.map();

		if (auto area = std::get_if<editor::t_obstacle_area>(&paint))
		{
			bool changed = false;

			for (auto const& point : points)
			{
				t_level_map_point_2d tile(point, level);

				if (map.is_in_obstacle_area(tile) != area->erase)
					continue;
				if (first && !changed)
				{
					document.remember();
					map.erase_previous_obstacle_area();
				}
				map.set_in_obstacle_area(tile, !area->erase);
				changed = true;
			}
			if (changed)
				editor::show_obstacle_area(map, &area->brush);
			return changed;
		}
		if (std::holds_alternative<editor::t_eraser>(paint))
		{
			auto ids = objects_under(map, level, points);

			if (ids.empty())
				return false;
			if (first)
				document.remember();
			erase(map, ids);
			return true;
		}
		if (auto rock = std::get_if<t_rock_terrain_type>(&paint))
			return paint_rock(document, level, points, *rock, first);

		auto terrain = std::get_if<t_full_terrain_type>(&paint);
		t_tiles changed;

		for (auto const& point : points)
		{
			auto const& tile = map.get_const_tile({ point, level });

			if (terrain)
			{
				if (tile.get_terrain() == terrain->get_type() && tile.get_terrain_subtype() == terrain->get_subtype())
					continue;
			}
			else if (tile.get_road_type() == std::get<t_road_type>(paint))
				continue;
			changed.insert(point);
		}
		if (changed.empty())
			return false;
		if (first)
			document.remember();
		for (auto const& point : changed)
		{
			auto& tile = map.get_tile({ point, level });

			if (terrain)
			{
				tile.set_terrain(terrain->get_type());
				tile.set_terrain_subtype(terrain->get_subtype());
			}
			else
				tile.set_road_type(std::get<t_road_type>(paint));
		}

		t_transition_calculator calculator;

		for (auto const& point : with_neighbors(map, changed))
			if (calculator.set_transitions(map, { point, level }))
				changed.insert(point);
		t_map_renderer::on_terrain_changed(map, level, changed);
		t_mini_map_renderer::on_terrain_changed(map, level, changed);
		return true;
	}
}

bool editor::load_brushes(t_obstacle_paint_brush_list& brushes)
{
	if (get_installed_expansion() < k_winds_of_war)
		return false;
	for (auto path : { "Data/current.pbg", "Data/default.pbg" })
	{
		std::ifstream file(platform::file_to_read(path), std::ios::binary);

		if (!file)
			continue;
		t_adv_object_type_change_set accepted;
		t_inflate_filter input(*file.rdbuf(), 3);
		t_obstacle_paint_brush_list available;

		if (available.read(input, k_adv_object_source_brush, accepted) && available.size() > 0)
		{
			brushes.swap(available);
			return true;
		}
	}
	return false;
}

void editor::show_obstacle_area(t_editor_adventure_map const& map, t_obstacle_paint_brush const* brush)
{
	if (brush && map.has_obstacle_area())
	{
		auto layers = brush->create_layer_map(map, true);

		if (layers.get())
		{
			t_map_renderer::set_obstacle_brush_layer_map(map, *layers);
			t_mini_map_renderer::set_obstacle_brush_layer_map(map, *layers);
			return;
		}
	}
	t_map_renderer::clear_obstacle_brush_layer_map(map);
	t_mini_map_renderer::clear_obstacle_brush_layer_map(map);
}

void editor::clear_obstacle_areas(t_document& document)
{
	auto& campaign = document.campaign();
	bool saved = false;

	for (i32 i = 0; i < campaign.get_map_count(); ++i)
	{
		auto& map = campaign.get_map(campaign.get_map_id(i));

		if (!map.has_obstacle_area())
			continue;
		if (!saved)
		{
			document.remember_all();
			saved = true;
		}
		map.erase_obstacle_area();
		show_obstacle_area(map, nullptr);
	}
}

bool editor::fill_area(t_document& document, t_obstacle_paint_brush const& brush, t_player_color player)
{
	auto& map = document.map();

	if (!map.has_obstacle_area() && !map.has_previous_obstacle_area())
		return false;
	document.remember();
	if (map.has_obstacle_area())
	{
		map.keep_obstacle_area();
		show_obstacle_area(map, nullptr);
	}
	else
	{
		// A second fill replaces only the objects left by the last brush.
		t_ids old(map.get_recorded_obstacles());

		if (!old.empty())
		{
			map.record_obstacles(t_ids{});
			erase(map, old);
		}
	}
	t_ids ids;
	std::vector<t_tiles> tiles;
	std::map<i32, i32> heights;
	t_map_window window(player);
	bool filled = brush.paint(window, map, ids, tiles, heights,
	                          t_handler_1<t_place_object_callback_params&>(new t_obstacle_placer(map)));

	t_map_renderer::on_multiple_adv_objects_placed(map, ids, tiles, heights);
	for (i32 id : ids)
		t_mini_map_renderer::on_adv_object_placed(map, id);
	for (size_t level = 0; level < tiles.size(); ++level)
		t_mini_map_renderer::on_terrain_changed(map, level, tiles[level]);
	return filled;
}

bool editor::is_system_object(t_editor_adventure_map const& map, i32 id)
{
	return get_subtype<t_editor_system_adv_object>(map.get_editor_object(id)) != nullptr;
}

void editor::delete_object(t_document& document, i32 id)
{
	if (id < 0 || is_system_object(document.map(), id))
		return;
	t_ids ids;

	ids.insert(id);
	document.remember();
	erase(document.map(), ids);
}

editor::t_stroke::t_stroke(t_document& document, t_paint paint, i32 side)
	: m_document(document), m_paint(std::move(paint)), m_side(side)
{
}

// A stroke that marked nothing new still forgets the area that was filled last, and Undo knows nothing of it.
editor::t_stroke::~t_stroke()
{
	if (std::holds_alternative<t_obstacle_area>(m_paint) && !m_changed && m_document.map().has_previous_obstacle_area())
		m_document.map().erase_previous_obstacle_area();
}

bool editor::t_stroke::visit(t_level_map_point_2d const& start)
{
	if (m_last && *m_last == start)
		return false;
	m_last = start;
	t_editor_adventure_map const& map = m_document.map();
	auto terrain = std::get_if<t_full_terrain_type>(&m_paint);
	bool flat = std::holds_alternative<t_rock_terrain_type>(m_paint)
	         || (terrain && (terrain->get_type() == k_terrain_water || terrain->get_type() == k_terrain_swamp));
	t_tiles points;

	for (i32 column = start.column; column < start.column + m_side; ++column)
		for (i32 row = start.row; row < start.row + m_side; ++row)
		{
			t_level_map_point_2d point(row, column, start.level);

			if (map.is_valid(point) && (!flat || is_flat(map, point)))
				points.insert(point);
		}
	if (points.empty() || !apply(m_document, m_paint, start.level, points, !m_changed))
		return false;
	m_changed = true;
	return true;
}
