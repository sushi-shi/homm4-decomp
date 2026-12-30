// An editing stroke visits many tiles but creates a single undo entry.
#ifndef EDITOR_PAINT_H
#define EDITOR_PAINT_H

#include <optional>
#include <variant>

#include "adv_map_point.h"
#include "full_terrain_type.h"
#include "player_color.h"

class t_editor_adventure_map;
class t_obstacle_paint_brush;
class t_obstacle_paint_brush_list;

namespace editor
{
	class t_document;
	struct t_eraser {};
	struct t_obstacle_area
	{
		t_obstacle_paint_brush const& brush;
		bool erase;
	};
	using t_paint = std::variant<t_full_terrain_type, t_road_type, t_rock_terrain_type, t_eraser, t_obstacle_area>;

	class t_stroke
	{
	public:
		t_stroke(t_document& document, t_paint paint, i32 side);
		~t_stroke();
		bool visit(t_level_map_point_2d const& start);

	private:
		t_document& m_document;
		t_paint m_paint;
		i32 m_side;
		bool m_changed = false;
		std::optional<t_level_map_point_2d> m_last;
	};

	bool load_brushes(t_obstacle_paint_brush_list& brushes);
	void show_obstacle_area(t_editor_adventure_map const& map, t_obstacle_paint_brush const* brush);
	void clear_obstacle_areas(t_document& document);
	bool fill_area(t_document& document, t_obstacle_paint_brush const& brush, t_player_color player);
	bool is_system_object(t_editor_adventure_map const& map, i32 id);
	void delete_object(t_document& document, i32 id);
}

#endif
