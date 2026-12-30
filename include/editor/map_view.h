// The adventure map and its overview share one viewport, in map pixels. These are the original's t_map_window and
// t_mini_map_window without the document: what the player does to the map goes to the main window.
#ifndef EDITOR_MAP_VIEW_H
#define EDITOR_MAP_VIEW_H

#include <functional>
#include <memory>
#include <optional>

#include "adv_map_point.h"
#include "dialogs/Canvas.h"
#include "drag_drop.h"
#include "editor_adv_object.h"
#include "map_renderer.h"
#include "mini_map_renderer.h"
#include "player_color.h"

class t_editor_adventure_map;

namespace editor
{
	class t_map_view;

	class t_overview : public dialogs::Canvas, public t_mini_map_renderer_client
	{
	public:
		explicit t_overview(t_map_view& view);
		void attach(t_editor_adventure_map* map);
		void resize();
		void follow(i32 level, t_screen_rect const& view);
		void onPaint(dialogs::Drawing& drawing) override;
		// Changes with the picture.
		u32 version() const { return m_version; }

	private:
		t_shared_ptr<t_abstract_bitmap<u16>> create_back_buffer(t_screen_point const& size) override;
		void on_rect_dirtied(t_screen_rect const&) override;
		void onPointerMoved(dialogs::Point point) override;
		void onButtonDown(dialogs::MouseButton button, u32 modifiers) override;
		void onButtonUp(dialogs::MouseButton button) override;

		t_map_view& m_view;
		t_shared_ptr<t_abstract_bitmap<u16>> m_bitmap;
		std::unique_ptr<t_mini_map_renderer> m_renderer;
		u32 m_version = 0;
	};

	// How a map is shown. The original has a window for each map, which keeps this while another one is in front.
	struct t_view_state
	{
		t_screen_point position;
		i32 level = 0;
		i32 selected_object_id = -1;
		bool grid = false;
		bool passability = false;
	};

	class t_map_view : public dialogs::Canvas, public t_map_renderer_client, public t_drop_target
	{
	public:
		t_map_view();
		// A map without a state shows its middle.
		void attach(t_editor_adventure_map* map, std::optional<t_view_state> const& state = std::nullopt);
		t_view_state state() const;
		void resize();
		void move(t_screen_point pos);
		void center(t_screen_point const& point);
		void set_level(i32 level);
		void select(i32 id);
		void center_on_object(i32 id);
		// Where an object is pasted: at the pointer if that is wanted and it is on the map, or else beside the selected
		// object or in the middle of the view. is_visible says which.
		t_level_map_point_2d paste_position(bool at_mouse, bool& is_visible) const;

		// The next click on the map places the object. The original only drags.
		void hold_object(std::unique_ptr<t_editor_adv_object> object);
		void cancel_drag();
		bool holding() const { return bool(m_dragged_object); }
		bool drop_allowed() const { return m_can_place; }

		i32 selected() const { return m_selected_object_id; }
		i32 level() const { return m_level; }
		// Whether the pointer selects objects and moves them. If not, it is a tool's.
		void set_selecting(bool enabled);
		void set_brush(i32 side);
		std::optional<t_level_map_point_2d> brush_position() const { return m_brush; }
		bool shows_grid() const { return m_grid; }
		void show_grid(bool enabled);
		bool shows_passability() const { return m_passability; }
		void show_passability(bool enabled);
		void animate(bool enabled);
		void refresh();
		void onPaint(dialogs::Drawing& drawing) override;
		bool press(dialogs::KeyPress press) override;
		bool takesFocus() const override { return true; }

		// Coordinates and the object under the pointer are both useful. An
		// object's image can cover other tiles than the ones it stands on.
		std::optional<t_level_map_point_2d> tile_at_pointer() const;
		std::optional<t_level_map_point_2d> vertex_at_pointer() const;
		i32 object_at_pointer() const;

		t_drop_effect on_drag_enter(t_data_object const& data_object, u32 key_state, dialogs::Point point) override;
		void          on_drag_leave() override;
		t_drop_effect on_drag_over(t_data_object const& data_object, u32 key_state, dialogs::Point point) override;
		bool          on_drop(t_data_object const& data_object, t_drop_effect effect, dialogs::Point point) override;

		// The pointer is elsewhere, on the map or beside it.
		std::function<void()> indicate;
		// The button goes down with a tool, the pointer moves, and it is over.
		std::function<void()> press_tool;
		std::function<void()> drag_tool;
		std::function<void()> release_tool;
		// An object was clicked, or the ground beside all objects.
		std::function<void(i32 id)> clicked;
		// What came from elsewhere, or is a copy, goes on the map. An object of the map goes to another place, or away.
		std::function<void(std::unique_ptr<t_editor_adv_object> object, t_level_map_point_2d const& pos)> place_object;
		std::function<void(i32 id, t_level_map_point_2d const& pos)> move_object;
		std::function<void(i32 id)> remove_object;
		std::function<void()> edit_object;
		std::function<void()> open_menu;
		std::function<t_player_color()> get_player;
		t_overview* overview = nullptr;

	private:
		// What the pointer does while a button is down.
		enum class t_grip : u8 { none, tool, placing, scrolling };

		t_shared_ptr<t_abstract_bitmap<u16>> create_back_buffer(t_screen_point const& size) override;
		void on_rects_dirtied(std::vector<t_screen_rect> const&) override;
		void on_view_moved(i32 level, t_screen_point const& pos, t_screen_point const& size) override;
		void onPointerMoved(dialogs::Point point) override;
		void onPointerLeft() override;
		void onButtonDown(dialogs::MouseButton button, u32 modifiers) override;
		void OnLButtonDown(dialogs::Point point);
		void onDoubleClick() override;
		void onButtonUp(dialogs::MouseButton button) override;
		void onCaptureLost() override;
		void onKey(dialogs::KeyPress press) override;
		void onWheel(i32 notches, u32 modifiers) override;
		void onScroll(dialogs::Axis axis, dialogs::ScrollStep step, i32 to) override;
		void track_brush();
		void draw_brush(dialogs::Drawing& drawing) const;
		void position_view(t_screen_point pos, t_screen_point const& size);
		void set_drag_pos(dialogs::Point point);
		void clear_drag_object();
		t_drop_effect get_drop_effect(u32 key_state, bool is_own) const;

		t_editor_adventure_map* m_map = nullptr;
		t_shared_ptr<t_abstract_bitmap<u16>> m_bitmap;
		std::unique_ptr<t_map_renderer> m_renderer;
		u32 m_version = 0;
		i32 m_selected_object_id = -1;
		i32 m_level = 0;
		bool m_grid = false;
		bool m_passability = false;
		bool m_animation = true;
		bool m_selects = false;
		i32 m_brush_side = 0;
		std::optional<t_level_map_point_2d> m_brush;
		t_screen_point m_position;

		t_drag_drop m_drag_drop; // of an object of this map
		std::unique_ptr<t_editor_adv_object> m_dragged_object; // over this map, from wherever it is
		t_screen_point m_drag_offset;
		std::optional<t_map_point_2d> m_drag_pos;
		bool m_can_place = false;
		std::unique_ptr<t_memory_bitmap<u16>> m_preview;

		t_grip m_grip = t_grip::none;
		dialogs::MouseButton m_grip_button = dialogs::MouseButton::Left;
		dialogs::Point m_grip_point;
		t_screen_point m_grip_position; // of the view
		bool m_has_scrolled = false;
		std::optional<dialogs::Point> m_last_mouse_pos;
	};
}

#endif
