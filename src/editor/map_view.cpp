#include "precompiled.h"

#include "map_view.h"

#include <algorithm>

#include "draw_terrain.h"
#include "editor_adventure_map.h"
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

	void t_map_view::attach(t_editor_adventure_map* map, bool keep_view)
	{
		if (hasCapture())
			releaseCapture();
		cancel_drag();
		if (overview)
			overview->attach(nullptr);
		m_renderer.reset();
		m_bitmap = nullptr;
		m_map = map;
		m_brush.reset();
		m_selection = -1;
		if (!map)
			return;

		m_renderer = std::make_unique<t_map_renderer>(*this, *map);
		m_renderer->enable_animation(m_animation);
		m_renderer->set_view_grid(m_grid);
		m_renderer->set_view_passability(m_passability);
		if (overview)
			overview->attach(map);
		if (!keep_view)
		{
			m_position = map->get_view_size() / 2 - t_screen_point(client().width, client().height) / 2;
			m_level = 0;
		}
		set_level(std::min(m_level, map->get_num_levels() - 1));
		resize();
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

	void t_map_view::set_level(i32 level)
	{
		if (!m_renderer || level < 0 || level >= m_map->get_num_levels())
			return;
		m_selection = -1;
		cancel_drag();
		m_level = level;
		m_renderer->set_view_level(level);
		m_brush.reset();
	}

	void t_map_view::select(i32 id)
	{
		m_selection = id;
	}

	void t_map_view::show_object(i32 id)
	{
		t_level_map_point_2d pos = m_map->get_object_pos(id);

		set_level(pos.level);
		select(id);
		auto rect = m_renderer->get_adv_object_extent(id);

		center(m_position + rect.top_left() + rect.size() / 2);
	}

	t_level_map_point_2d t_map_view::paste_position() const
	{
		if (auto point = tile_at_pointer())
			return *point;
		if (m_selection != -1)
		{
			auto point = m_map->get_object_pos(m_selection);

			for (i32 distance : { 2, 1 })
			{
				auto other = point + t_map_point_2d(0, distance);

				if (m_map->is_valid(other))
					return other;
			}
			return point;
		}
		t_map_point_2d tile;
		auto center = m_renderer->clamp_to_map(m_renderer->get_view_size() / 2);

		if (!m_renderer->tile_hit_test(center, tile))
			tile = t_map_point_2d(0, m_map->get_row_start(0));
		return { tile, m_level };
	}

	void t_map_view::hold_object(std::unique_ptr<t_editor_adv_object> object, i32 from)
	{
		cancel_drag();
		if (!object)
			return;
		if (from != -1)
		{
			t_screen_point position = m_map->get_screen_point(m_map->get_object_pos(from)) - m_position;

			position.y -= m_map->get_object_height(from);
			m_drag_offset = pixels(pointer()) - position;
		}
		else
		{
			auto bounds = object->get_rect();

			m_drag_offset = (bounds.top_left() + bounds.bottom_right()) / 2;
		}
		m_held = std::move(object);
	}

	void t_map_view::drag_object(dialogs::Point point)
	{
		if (m_drop)
		{
			m_drop.reset();
			++m_version;
		}
		if (!m_held || !m_renderer || point.x < 0 || point.y < 0 || point.x >= client().width || point.y >= client().height)
			return;

		// Follow the middle of the footprint in subtiles. The player can
		// grab an object anywhere on its picture, even above its base.
		auto position = pixels(point) - m_drag_offset;
		auto size = m_held->get_footprint().get_size();

		position.x += (size.column - size.row) * k_adventure_tile_width / 4;
		position.y += (size.row + size.column) * k_adventure_tile_height / 4;
		t_map_point_2d subtile;

		if (!m_renderer->subtile_hit_test(m_renderer->clamp_to_map(position), subtile))
			return;
		subtile -= size * 8;
		t_level_map_point_2d tile((subtile + t_map_point_2d(8, 8)) >> 4, m_level);

		if (can_place(*m_map, *m_held, tile))
		{
			m_drop = tile;
			++m_version;
		}
	}

	void t_map_view::cancel_drag()
	{
		m_held.reset();
		m_preview.reset();
		m_drop.reset();
		++m_version;
	}

	std::unique_ptr<t_editor_adv_object> t_map_view::take_held()
	{
		auto object = std::move(m_held);

		cancel_drag();
		return object;
	}

	void t_map_view::set_brush(i32 side)
	{
		m_brush_side = side;
		m_brush.reset();
		track_brush();
	}

	// Sixteen subtiles per tile. The half-tile margin stops the brush
	// oscillating as the pointer crosses the edge of a raised tile.
	void t_map_view::track_brush()
	{
		if (!m_renderer || !m_brush_side || !isPointerOver() || !m_bitmap.get())
		{
			m_brush.reset();
			return;
		}
		t_map_point_2d subtile;

		if (!m_renderer->subtile_hit_test(m_renderer->clamp_to_map(pixels(pointer())), subtile))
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
			if (m_held && m_drop)
			{
				auto position = m_map->get_screen_point(*m_drop) - m_position;

				position.y -= m_map->compute_height(*m_held, *m_drop);
				if (!m_preview || m_preview->get_width() != m_bitmap->get_width() || m_preview->get_height() != m_bitmap->get_height())
					m_preview = std::make_unique<t_memory_bitmap<u16>>(m_bitmap->get_width(), m_bitmap->get_height());
				m_bitmap->draw_to(*m_preview);
				auto clip = m_preview->get_rect() - position;

				m_held->draw_shadow_to(0, clip, *m_preview, position);
				m_held->draw_to(0, clip, *m_preview, position);
				draw(drawing, *m_preview, m_version);
			}
			else
				draw(drawing, *m_bitmap, m_version);
			if (m_brush)
				draw_brush(drawing);
			if (m_selection != -1)
				outline(drawing, m_renderer->get_adv_object_extent(m_selection));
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

	void t_map_view::onButtonDown(dialogs::MouseButton button, u32 modifiers)
	{
		if (!m_renderer || hasCapture())
			return;
		focus();
		track_brush();
		if (button == dialogs::MouseButton::Left)
		{
			capture();
			if (press_left)
				press_left(modifiers);
		}
		else
		{
			m_pan_origin = m_position + pixels(pointer());
			capture();
		}
	}

	void t_map_view::onPointerMoved(dialogs::Point point)
	{
		if (!m_renderer)
			return;
		track_brush();
		if (m_pan_origin)
			move(*m_pan_origin - pixels(point));
		else if (hasCapture() && drag)
			drag();
		else if (m_held)
			drag_object(point);
		if (indicate)
			indicate();
	}

	void t_map_view::onPointerLeft()
	{
		m_brush.reset();
		if (m_held)
			drag_object({ -1, -1 });
		if (indicate)
			indicate();
	}

	void t_map_view::onButtonUp(dialogs::MouseButton button)
	{
		if (hasCapture())
		{
			m_releasing = button == dialogs::MouseButton::Left;
			releaseCapture();
			m_releasing = false;
		}
	}

	void t_map_view::onCaptureLost()
	{
		if (!m_pan_origin && release_left)
			release_left(m_releasing);
		m_pan_origin.reset();
	}

	void t_map_view::onDoubleClick()
	{
		if (m_renderer && inspect)
			inspect();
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
			if (m_selection != -1 && inspect)
				inspect();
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
