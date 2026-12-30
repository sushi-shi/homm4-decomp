#include "precompiled.h"

#include "map_view.h"

#include <algorithm>
#include <cstdlib>
#include <utility>

#include "draw_terrain.h"
#include "editor_adventure_map.h"
#include "expansion_version_visitor.h"
#include "paint.h"
#include "footprint.h"
#include "objects.h"
#include "tile_size.h"

namespace
{
	t_screen_point pixels(dialogs::Point point)
	{
		return t_screen_point(point.x, point.y);
	}

	void draw(dialogs::Drawing& drawing, t_abstract_bitmap<u16> const& bitmap, u32 version)
	{
		drawing.picture({}, bitmap.get_data_ptr(), bitmap.get_width(), bitmap.get_height(),
		                bitmap.get_pitch() / sizeof(u16), version);
	}

	void outline(dialogs::Drawing& drawing, t_screen_rect const& area)
	{
		constexpr u32 color = 0xff52deff;

		drawing.fill({ area.left, area.top, area.width(), 2 }, color);
		drawing.fill({ area.left, area.bottom - 2, area.width(), 2 }, color);
		drawing.fill({ area.left, area.top, 2, area.height() }, color);
		drawing.fill({ area.right - 2, area.top, 2, area.height() }, color);
	}
}

namespace editor
{
	t_map_view::t_map_view() : Canvas(dialogs::kScrollsAcross | dialogs::kScrollsDown)
	{
		show();
	}

	void t_map_view::attach(t_editor_adventure_map* map, std::optional<t_view_state> const& state)
	{
		if (hasCapture())
			releaseCapture();
		cancel_drag();
		setTip("");
		if (overview)
			overview->attach(nullptr);
		m_renderer.reset();
		m_bitmap = nullptr;
		m_map = map;
		m_brush.reset();
		m_selected_object_id = -1;
		if (!map)
			return;

		t_view_state shown;

		if (state)
			shown = *state;
		else
			shown.position = map->get_view_size() / 2 - t_screen_point(client().width, client().height) / 2;
		m_position = shown.position;
		m_level = std::min(shown.level, map->get_num_levels() - 1);
		m_grid = shown.grid;
		m_passability = shown.passability;
		m_renderer = std::make_unique<t_map_renderer>(*this, *map);
		m_renderer->enable_animation(m_animation);
		m_renderer->set_view_grid(m_grid);
		m_renderer->set_view_passability(m_passability);
		if (overview)
			overview->attach(map);
		set_level(m_level);
		m_selected_object_id = shown.selected_object_id;
		resize();
	}

	t_view_state t_map_view::state() const
	{
		return { m_position, m_level, m_selected_object_id, m_grid, m_passability };
	}

	void t_map_view::resize()
	{
		auto area = client();

		if (!m_renderer || area.width <= 0 || area.height <= 0)
			return;
		auto size = m_map->get_view_size();

		position_view(m_position, { std::min(area.width, size.x), std::min(area.height, size.y) });
	}

	void t_map_view::position_view(t_screen_point pos, t_screen_point const& size)
	{
		t_screen_point limit = m_map->get_view_size() - size;

		pos.x = std::clamp(pos.x, 0, limit.x);
		pos.y = std::clamp(pos.y, -k_max_tile_height, limit.y);
		// Resizing rebuilds the dirty list. A panel layout pass between
		// opening a map and the first paint must leave that list intact.
		if (size == m_renderer->get_view_size())
			m_renderer->move_view(pos);
		else
			m_renderer->move_view(pos, size);
		track_brush();
	}

	void t_map_view::move(t_screen_point pos)
	{
		if (m_renderer)
			position_view(pos, m_renderer->get_view_size());
	}

	void t_map_view::center(t_screen_point const& point)
	{
		if (m_renderer)
			move(point - m_renderer->get_view_size() / 2);
	}

	// Retail bug: the selected object stays selected on the level that is out of sight, and Delete removes it there.
	void t_map_view::set_level(i32 level)
	{
		if (!m_renderer || level < 0 || level >= m_map->get_num_levels())
			return;
		cancel_drag();
		m_level = level;
		m_renderer->set_view_level(level);
		m_brush.reset();
		track_brush();
	}

	void t_map_view::select(i32 id)
	{
		m_selected_object_id = id;
	}

	void t_map_view::center_on_object(i32 id)
	{
		t_level_map_point_2d pos = m_map->get_object_pos(id);

		center(m_map->get_screen_point(pos));
		set_level(pos.level);
	}

	t_level_map_point_2d t_map_view::paste_position(bool at_mouse, bool& is_visible) const
	{
		t_level_map_point_2d pos;

		is_visible = at_mouse;
		if (is_visible)
		{
			if (isPointerOver())
			{
				t_screen_point screen_point = m_renderer->clamp_to_map(pixels(pointer()));

				if (m_renderer->tile_hit_test(screen_point, pos))
					pos.level = m_level;
				else
					is_visible = false;
			}
			else
				is_visible = false;
		}
		if (!is_visible)
		{
			if (m_selected_object_id != -1)
			{
				pos = m_map->get_object_pos(m_selected_object_id);
				for (i32 distance = 2; distance > 0; distance--)
				{
					if (m_map->is_valid(pos + t_map_point_2d(0, distance)))
					{
						pos.column += distance;
						break;
					}
				}
			}
			else
			{
				pos.level = m_level;
				t_screen_point screen_point(client().width / 2, client().height / 2);

				screen_point = m_renderer->clamp_to_map(screen_point);
				if (!m_renderer->tile_hit_test(screen_point, pos))
				{
					pos.row = 0;
					pos.column = m_map->get_row_start(0);
				}
			}
		}
		return pos;
	}

	void t_map_view::hold_object(std::unique_ptr<t_editor_adv_object> object)
	{
		cancel_drag();
		if (!object)
			return;
		t_screen_rect rect = object->get_rect();

		m_drag_offset = t_screen_point(rect.left + rect.right, rect.top + rect.bottom) / 2;
		m_dragged_object = std::move(object);
	}

	// Where the object would go. Its middle follows the pointer in sixteenths of a tile, so that it can be held anywhere
	// on its picture, even above its base.
	void t_map_view::set_drag_pos(dialogs::Point point)
	{
		t_screen_point pos = pixels(point) - m_drag_offset;
		t_map_point_2d size = m_dragged_object->get_footprint().get_size();

		pos.x += (size.column - size.row) * k_adventure_tile_width / 4;
		pos.y += (size.row + size.column) * k_adventure_tile_height / 4;
		pos = m_renderer->clamp_to_map(pos);

		t_map_point_2d subtile;

		m_renderer->subtile_hit_test(pos, subtile);
		subtile -= size * 8;
		m_drag_pos = (subtile + t_map_point_2d(8, 8)) >> 4;
		m_can_place = can_place(*m_map, *m_dragged_object, t_level_map_point_2d(*m_drag_pos, m_level));
		++m_version;
	}

	void t_map_view::clear_drag_object()
	{
		m_dragged_object.reset();
		m_preview.reset();
		m_drag_pos.reset();
		m_can_place = false;
		++m_version;
	}

	void t_map_view::cancel_drag()
	{
		m_drag_drop.cancel();
		clear_drag_object();
	}

	t_drop_effect t_map_view::get_drop_effect(u32 key_state, bool is_own) const
	{
		if (!m_can_place)
			return k_drop_effect_none;
		if ((!is_own && !(key_state & dialogs::kShift)) || (key_state & dialogs::kControl))
			return k_drop_effect_copy;
		return k_drop_effect_move;
	}

	t_drop_effect t_map_view::on_drag_enter(t_data_object const& data_object, u32 key_state, dialogs::Point point)
	{
		if (!m_renderer || !t_expansion_version_visitor().is_supported(*data_object.object))
			return k_drop_effect_none;
		clear_drag_object();

		auto object = copy_object(*data_object.object);

		if (data_object.source != m_map)
			set_owner(*object, get_player());

		t_screen_rect rect = object->get_rect();

		m_drag_offset = data_object.offset ? *data_object.offset
		                                   : t_screen_point(rect.left + rect.right, rect.top + rect.bottom) / 2;
		m_dragged_object = std::move(object);
		return on_drag_over(data_object, key_state, point);
	}

	void t_map_view::on_drag_leave()
	{
		clear_drag_object();
	}

	t_drop_effect t_map_view::on_drag_over(t_data_object const& data_object, u32 key_state, dialogs::Point point)
	{
		if (!m_dragged_object)
			return k_drop_effect_none;
		set_drag_pos(point);
		return get_drop_effect(key_state, data_object.source == m_map);
	}

	bool t_map_view::on_drop(t_data_object const& data_object, t_drop_effect effect, dialogs::Point point)
	{
		if (!m_dragged_object)
			return false;
		set_drag_pos(point);

		t_level_map_point_2d pos(*m_drag_pos, m_level);
		auto object = std::move(m_dragged_object);

		clear_drag_object();
		if (!(effect & k_drop_effect_move) || data_object.source != m_map)
			place_object(std::move(object), pos);
		else
			m_drag_pos = pos; // for the source, which hears of the move next
		return true;
	}

	void t_map_view::set_selecting(bool enabled)
	{
		m_selects = enabled;
		setTip("");
	}

	// The square stays around the same middle.
	void t_map_view::set_brush(i32 side)
	{
		if (m_brush && side)
		{
			m_brush->row -= (side - m_brush_side) / 2;
			m_brush->column -= (side - m_brush_side) / 2;
			m_brush_side = side;
			return;
		}
		m_brush_side = side;
		m_brush.reset();
		track_brush();
	}

	// Sixteen subtiles per tile. The half-tile margin stops the brush
	// oscillating as the pointer crosses the edge of a raised tile.
	void t_map_view::track_brush()
	{
		if (!m_renderer || !m_brush_side || !(isPointerOver() || hasCapture()) || !m_bitmap.get())
		{
			m_brush.reset();
			return;
		}
		t_map_point_2d subtile;
		// A stroke goes on at the edge while the pointer is beyond it.
		dialogs::Point point{ std::clamp(pointer().x, 0, client().width - 1), std::clamp(pointer().y, 0, client().height - 1) };

		if (!m_renderer->subtile_hit_test(m_renderer->clamp_to_map(pixels(point)), subtile))
		{
			m_brush.reset();
			return;
		}
		constexpr i32 shift = 4;
		constexpr i32 unit = 1 << shift;
		i32 inset = (m_brush_side - 1) * unit / 2;

		subtile -= t_map_point_2d(inset, inset);
		if (m_brush)
		{
			auto offset = subtile - (static_cast<t_map_point_2d const&>(*m_brush) << shift);

			if (offset.row >= -unit / 2 && offset.row < 3 * unit / 2 && offset.column >= -unit / 2
			    && offset.column < 3 * unit / 2)
				return;
		}
		m_brush = t_level_map_point_2d(subtile >> shift, m_level);
	}

	void t_map_view::draw_brush(dialogs::Drawing& drawing) const
	{
		auto const& map = *m_map;

		for (i32 row = 0; row < m_brush_side; ++row)
			for (i32 column = 0; column < m_brush_side; ++column)
			{
				auto pos = *m_brush + t_map_point_2d(row, column);

				if (!map.is_valid(pos))
					continue;
				auto point = map.get_screen_point(pos) - m_position;
				auto corners = map.get_tile_vertex_quad(pos);
				i32 mid = point.y + k_tile_size.y / 2;
				dialogs::Point left{ point.x - k_tile_size.x / 2, mid - corners.left.get_height() };
				dialogs::Point top{ point.x, point.y - corners.top.get_height() };
				dialogs::Point right{ point.x + k_tile_size.x / 2, mid - corners.right.get_height() };
				dialogs::Point bottom{ point.x, point.y + k_tile_size.y - corners.bottom.get_height() };
				constexpr u32 ink = 0xffffffff;

				drawing.line(left, top, ink);
				drawing.line(top, right, ink);
				drawing.line(right, bottom, ink);
				drawing.line(bottom, left, ink);
			}
	}

	void t_map_view::show_grid(bool enabled)
	{
		m_grid = enabled;
		if (m_renderer)
			m_renderer->set_view_grid(enabled);
	}

	void t_map_view::show_passability(bool enabled)
	{
		m_passability = enabled;
		if (m_renderer)
			m_renderer->set_view_passability(enabled);
	}

	void t_map_view::animate(bool enabled)
	{
		m_animation = enabled;
		if (m_renderer)
			m_renderer->enable_animation(enabled);
	}

	void t_map_view::refresh()
	{
		if (m_map)
		{
			t_map_renderer::refresh(*m_map);
			t_mini_map_renderer::refresh(*m_map);
		}
	}

	t_shared_ptr<t_abstract_bitmap<u16>> t_map_view::create_back_buffer(t_screen_point const& size)
	{
		m_bitmap = new t_memory_bitmap<u16>(size.x, size.y);
		++m_version;
		return m_bitmap;
	}

	void t_map_view::on_rects_dirtied(std::vector<t_screen_rect> const&)
	{
		++m_version;
	}

	void t_map_view::on_view_moved(i32 level, t_screen_point const& pos, t_screen_point const& size)
	{
		m_position = pos;
		auto extent = m_map->get_view_size();

		setScrollBar(dialogs::Axis::Across, { extent.x, size.x, pos.x });
		setScrollBar(dialogs::Axis::Down, { extent.y + k_max_tile_height, size.y, pos.y + k_max_tile_height });
		if (overview)
			overview->follow(level, t_screen_rect(pos, size));
		++m_version;
	}

	void t_map_view::onPaint(dialogs::Drawing& drawing)
	{
		drawing.fill(client(), 0xff303030);
		if (m_renderer && m_bitmap.get())
		{
			m_renderer->update(m_bitmap->get_rect());
			if (m_dragged_object && m_drag_pos)
			{
				auto position = m_map->get_screen_point(*m_drag_pos) - m_position;

				position.y -= m_map->compute_height(*m_dragged_object, t_level_map_point_2d(*m_drag_pos, m_level));
				if (!m_preview || m_preview->get_width() != m_bitmap->get_width() || m_preview->get_height() != m_bitmap->get_height())
					m_preview = std::make_unique<t_memory_bitmap<u16>>(m_bitmap->get_width(), m_bitmap->get_height());
				m_bitmap->draw_to(*m_preview);
				m_dragged_object->draw_to(0, m_preview->get_rect() - position, *m_preview, position);
				draw(drawing, *m_preview, m_version);
			}
			else
				draw(drawing, *m_bitmap, m_version);
			if (m_brush)
				draw_brush(drawing);
			if (m_selected_object_id != -1)
				outline(drawing, m_renderer->get_adv_object_extent(m_selected_object_id));
		}
		else
			drawing.text(client(), "New scenario or campaign (Ctrl+N)     Open map (Ctrl+O)", 0xffeeeeee);
	}

	std::optional<t_level_map_point_2d> t_map_view::vertex_at_pointer() const
	{
		t_map_point_2d point;

		if (!isPointerOver() || !m_renderer || !m_renderer->subtile_hit_test(m_renderer->clamp_to_map(pixels(pointer())), point))
			return std::nullopt;
		// Choose the nearest of the four corners, in sixteenths of a tile.
		point = (point + t_map_point_2d(8, 8)) >> 4;
		if (!m_map->is_vertex_valid(point))
			return std::nullopt;
		return t_level_map_point_2d(point, m_level);
	}

	std::optional<t_level_map_point_2d> t_map_view::tile_at_pointer() const
	{
		t_map_point_2d point;

		if (!isPointerOver() || !m_renderer || !m_renderer->tile_hit_test(pixels(pointer()), point))
			return std::nullopt;
		return t_level_map_point_2d(point, m_level);
	}

	i32 t_map_view::object_at_pointer() const
	{
		if (isPointerOver() && m_renderer)
			return m_renderer->adv_object_hit_test(pixels(pointer()), [this](i32 id) { return is_system_object(*m_map, id); });
		return -1;
	}

	void t_map_view::onButtonDown(dialogs::MouseButton button, u32)
	{
		if (!m_renderer || hasCapture())
			return;
		focus();
		m_grip = t_grip::none;
		m_grip_button = button;
		m_grip_point = pointer();
		if (button == dialogs::MouseButton::Left)
		{
			OnLButtonDown(pointer());
			return;
		}
		if (button == dialogs::MouseButton::Right)
		{
			if (m_dragged_object)
			{
				cancel_drag();
				return;
			}
			if (m_selects)
				select(object_at_pointer());
		}
		// Not in the original: the button drags the map. The menu opens if it stays where it is.
		m_grip = t_grip::scrolling;
		m_grip_position = m_position;
		m_has_scrolled = false;
		capture();
	}

	void t_map_view::OnLButtonDown(dialogs::Point point)
	{
		if (m_dragged_object)
		{
			m_grip = t_grip::placing;
			capture();
			return;
		}
		if (!m_selects)
		{
			track_brush();
			m_grip = t_grip::tool;
			capture();
			press_tool();
			return;
		}
		select(object_at_pointer());
		clicked(m_selected_object_id);
		if (m_selected_object_id == -1)
			return;

		i32 object_id = m_selected_object_id;
		t_data_object data;

		data.object = copy_object(std::as_const(*m_map).get_editor_object(object_id));
		data.source_type = &typeid(t_map_view);
		data.source = m_map;

		t_screen_point position = m_map->get_screen_point(m_map->get_object_pos(object_id)) - m_renderer->get_view_pos();

		position.y -= m_map->get_object_height(object_id);
		data.offset = pixels(point) - position;
		m_drag_drop.do_drag_drop(*this, std::move(data), k_drop_effect_copy | k_drop_effect_move,
		                         [this, object_id](t_drop_effect effect) {
			auto drop_pos = std::exchange(m_drag_pos, std::nullopt);

			if (effect & k_drop_effect_move)
			{
				if (drop_pos)
					move_object(object_id, t_level_map_point_2d(*drop_pos, m_level));
				else
					remove_object(object_id);
			}
		});
	}

	void t_map_view::onPointerMoved(dialogs::Point point)
	{
		if (!m_renderer)
			return;
		auto last_mouse_pos = std::exchange(m_last_mouse_pos, point);

		track_brush();
		if (m_drag_drop.is_active())
			m_drag_drop.on_pointer_moved();
		else if (hasCapture())
		{
			switch (m_grip)
			{
			case t_grip::tool: drag_tool(); break;
			case t_grip::placing: set_drag_pos(point); break;
			case t_grip::scrolling:
				if (std::abs(point.x - m_grip_point.x) >= 4 || std::abs(point.y - m_grip_point.y) >= 4)
					m_has_scrolled = true;
				if (m_has_scrolled)
					move(m_grip_position - (pixels(point) - pixels(m_grip_point)));
				break;
			case t_grip::none: break;
			}
		}
		else
		{
			if (m_dragged_object)
				set_drag_pos(point);
			// Shift alone moves the map with the pointer.
			if (modifiers() == dialogs::kShift && last_mouse_pos)
				move(m_position - (pixels(point) - pixels(*last_mouse_pos)));
		}
		i32 object_id = m_selects && !hasCapture() && !m_dragged_object ? object_at_pointer() : -1;

		setTip(object_id != -1 ? std::as_const(*m_map).get_editor_object(object_id).get_name() : "");
		if (indicate)
			indicate();
	}

	void t_map_view::onPointerLeft()
	{
		m_last_mouse_pos.reset();
		setTip("");
		if (!hasCapture())
		{
			m_brush.reset();
			m_drag_pos.reset();
			m_can_place = false;
			++m_version;
		}
		if (indicate)
			indicate();
	}

	void t_map_view::onButtonUp(dialogs::MouseButton button)
	{
		if (m_drag_drop.is_active())
		{
			if (button == dialogs::MouseButton::Left)
				m_drag_drop.on_button_up();
			else
				m_drag_drop.cancel();
			return;
		}
		if (!hasCapture() || button != m_grip_button)
			return;
		auto grip = m_grip;

		releaseCapture();
		if (grip == t_grip::placing)
		{
			set_drag_pos(pointer());
			if (m_can_place)
			{
				t_level_map_point_2d pos(*m_drag_pos, m_level);
				auto object = std::move(m_dragged_object);

				clear_drag_object();
				place_object(std::move(object), pos);
			}
			else
				clear_drag_object();
		}
		else if (grip == t_grip::scrolling && button == dialogs::MouseButton::Right && !m_has_scrolled
		         && m_selected_object_id != -1)
			open_menu();
	}

	void t_map_view::onCaptureLost()
	{
		m_drag_drop.cancel();
		if (std::exchange(m_grip, t_grip::none) == t_grip::tool)
			release_tool();
		track_brush();
	}

	void t_map_view::onKey(dialogs::KeyPress press)
	{
		if (press.key == dialogs::Key::Escape && (m_drag_drop.is_active() || m_grip == t_grip::placing))
			releaseCapture();
	}

	void t_map_view::onDoubleClick()
	{
		if (m_renderer && m_selects && !m_dragged_object && m_selected_object_id != -1)
			edit_object();
	}

	void t_map_view::onWheel(i32 notches, u32 modifiers)
	{
		if (modifiers & dialogs::kShift)
			move(m_position - t_screen_point(notches * k_tile_size.x, 0));
		else
			move(m_position - t_screen_point(0, notches * k_tile_size.y * 2));
	}

	void t_map_view::onScroll(dialogs::Axis axis, dialogs::ScrollStep step, i32 to)
	{
		auto pos = m_position;

		if (axis == dialogs::Axis::Across)
			pos.x = scrollBar(axis).after(step, to, k_tile_size.x);
		else
			pos.y = scrollBar(axis).after(step, to, k_tile_size.y) - k_max_tile_height;
		move(pos);
	}

	bool t_map_view::press(dialogs::KeyPress press)
	{
		if (!m_renderer || press.modifiers)
			return false;
		auto pos = m_position;

		switch (press.key)
		{
		case dialogs::Key::Enter:
			if (m_selects && m_selected_object_id != -1)
				edit_object();
			return true;
		case dialogs::Key::Left: pos.x -= k_tile_size.x; break;
		case dialogs::Key::Right: pos.x += k_tile_size.x; break;
		case dialogs::Key::Up: pos.y -= k_tile_size.y; break;
		case dialogs::Key::Down: pos.y += k_tile_size.y; break;
		case dialogs::Key::PageUp: pos.y -= client().height; break;
		case dialogs::Key::PageDown: pos.y += client().height; break;
		default: return false;
		}
		move(pos);
		return true;
	}

	t_overview::t_overview(t_map_view& view) : m_view(view)
	{
		m_view.overview = this;
		show();
	}

	void t_overview::attach(t_editor_adventure_map* map)
	{
		m_renderer.reset();
		m_bitmap = nullptr;
		if (map)
		{
			m_renderer = std::make_unique<t_mini_map_renderer>(*this, *map, -1);
			resize();
		}
	}

	void t_overview::resize()
	{
		auto area = client();

		if (m_renderer && area.width > 0 && area.height > 0)
			m_renderer->resize({ area.width, area.height });
	}

	void t_overview::follow(i32 level, t_screen_rect const& view)
	{
		if (m_renderer)
		{
			m_renderer->set_view_level(level);
			m_renderer->set_viewport_rect(view);
		}
	}

	t_shared_ptr<t_abstract_bitmap<u16>> t_overview::create_back_buffer(t_screen_point const& size)
	{
		m_bitmap = new t_memory_bitmap<u16>(size.x, size.y);
		++m_version;
		return m_bitmap;
	}

	void t_overview::on_rect_dirtied(t_screen_rect const&)
	{
		++m_version;
	}

	void t_overview::onPaint(dialogs::Drawing& drawing)
	{
		if (m_renderer && m_bitmap.get())
		{
			m_renderer->update(m_bitmap->get_rect());
			draw(drawing, *m_bitmap, m_version);
		}
	}

	void t_overview::onButtonDown(dialogs::MouseButton button, u32)
	{
		if (button == dialogs::MouseButton::Left && m_renderer)
		{
			capture();
			onPointerMoved(pointer());
		}
	}

	void t_overview::onPointerMoved(dialogs::Point point)
	{
		if (m_renderer && hasCapture())
			m_view.center(m_renderer->mini_to_view(pixels(point)));
	}

	void t_overview::onButtonUp(dialogs::MouseButton)
	{
		if (hasCapture())
			releaseCapture();
	}
}
