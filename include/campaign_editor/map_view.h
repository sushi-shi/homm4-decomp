// The adventure map and its overview share one viewport, in map pixels.
#ifndef EDITOR_MAP_VIEW_H
#define EDITOR_MAP_VIEW_H

#include <functional>
#include <memory>
#include <optional>

#include "adv_map_point.h"
#include "dialogs/Canvas.h"
#include "map_renderer.h"
#include "editor_adv_object.h"
#include "mini_map_renderer.h"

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

	class t_map_view : public dialogs::Canvas, public t_map_renderer_client
	{
	public:
		t_map_view();
		void attach(t_editor_adventure_map* map, bool keep_view = false);
		void resize();
		void move(t_screen_point pos);
		void center(t_screen_point const& point);
		void set_level(i32 level);
		void select(i32 id);
		void show_object(i32 id);
		t_level_map_point_2d paste_position() const;
		void hold_object(std::unique_ptr<t_editor_adv_object> object, i32 from = -1);
		void drag_object(dialogs::Point point);
		void cancel_drag();
		bool holding() const { return bool(m_held); }
		bool drop_allowed() const { return m_drop.has_value(); }
		t_level_map_point_2d drop_position() const { return *m_drop; }
		std::unique_ptr<t_editor_adv_object> take_held();
		i32 selected() const { return m_selection; }
		i32 level() const { return m_level; }
		void set_brush(i32 side);
		std::optional<t_level_map_point_2d> brush_position() const { return m_brush; }
		void show_grid(bool enabled);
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
		std::function<void()> indicate;
		std::function<void(u32)> press_left;
		std::function<void()> drag;
		std::function<void(bool)> release_left;
		std::function<void()> inspect;
		t_overview* overview = nullptr;

	private:
		t_shared_ptr<t_abstract_bitmap<u16>> create_back_buffer(t_screen_point const& size) override;
		void on_rects_dirtied(std::vector<t_screen_rect> const&) override;
		void on_view_moved(i32 level, t_screen_point const& pos, t_screen_point const& size) override;
		void onPointerMoved(dialogs::Point point) override;
		void onPointerLeft() override;
		void onButtonDown(dialogs::MouseButton button, u32 modifiers) override;
		void onDoubleClick() override;
		void onButtonUp(dialogs::MouseButton button) override;
		void onCaptureLost() override;
		void onWheel(i32 notches, u32 modifiers) override;
		void onScroll(dialogs::Axis axis, dialogs::ScrollStep step, i32 to) override;
		void track_brush();
		void draw_brush(dialogs::Drawing& drawing) const;
		void position_view(t_screen_point pos, t_screen_point const& size);

		t_editor_adventure_map* m_map = nullptr;
		t_shared_ptr<t_abstract_bitmap<u16>> m_bitmap;
		std::unique_ptr<t_map_renderer> m_renderer;
		u32 m_version = 0;
		i32 m_selection = -1;
		i32 m_level = 0;
		bool m_grid = false;
		bool m_passability = false;
		bool m_animation = false;
		i32 m_brush_side = 0;
		std::optional<t_level_map_point_2d> m_brush;
		t_screen_point m_position;
		std::unique_ptr<t_editor_adv_object> m_held;
		t_screen_point m_drag_offset;
		std::optional<t_level_map_point_2d> m_drop;
		std::unique_ptr<t_memory_bitmap<u16>> m_preview;
		bool m_releasing = false;
		std::optional<t_screen_point> m_pan_origin;
	};
}

#endif
