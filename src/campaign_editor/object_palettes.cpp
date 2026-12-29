#include "precompiled.h"

#include "object_palettes.h"

#include <algorithm>

#include "adv_object_palette.h"
#include "adv_object_palette_group.h"
#include "editor_player_name.h"
#include "expansion_version_visitor.h"

namespace
{
	using namespace dialogs;

	enum : i32 { k_groups = 1'100, k_sets, k_player };

	ControlTemplate const choices[] = {
		{ Kind::Combo, k_groups, { 0, 0, 110, 150 }, 0, "" },
		{ Kind::Combo, k_sets, { 0, 0, 110, 150 }, 0, "" },
		{ Kind::Combo, k_player, { 0, 0, 110, 150 }, 0, "" },
	};
	DialogTemplate const shape = { 0, "Objects", 0, 0, kInside, "", choices };

	// Center the object's whole image on a square before making a small
	// copy. Keep the shadow and the aspect ratio, even for tall buildings.
	void thumbnail(t_editor_adv_object const& object, t_memory_bitmap<u16>& grid, i32 x, i32 y, i32 side, bool selected)
	{
		auto bounds = get_extent(object.get_rect(0), object.get_shadow_rect(0));
		i32 width = bounds.width();
		i32 height = bounds.height();
		i32 size = std::max({ side, width, height });
		t_memory_bitmap<u16> image(size, size);
		t_screen_point origin((size - width) / 2, (size - height) / 2);

		origin -= bounds.top_left();
		fill(image, image.get_rect(), selected ? 0x379f : 0x7fff);
		object.draw_shadow_to(0, image, origin);
		object.draw_to(0, image, origin);
		for (i32 row = std::max(0, -y); row < std::min(side, grid.get_height() - y); ++row)
		{
			auto* dest = grid.advance_line(grid.get_data_ptr(), y + row) + x;
			auto* source = image.advance_line(image.get_data_ptr(), (2 * row + 1) * size / (2 * side));

			for (i32 column = 0; column < side; ++column)
				dest[column] = source[(2 * column + 1) * size / (2 * side)];
		}
	}
}

namespace editor
{
	t_object_grid::t_object_grid() : Canvas(kScrollsDown)
	{
		show();
	}

	void t_object_grid::change(t_adv_object_palette* palette)
	{
		if (cleared)
			cleared();
		m_palette = palette;
		m_selected = -1;
		m_first = 0;
		setTip("");
		resize();
	}

	void t_object_grid::resize()
	{
		auto area = client();

		m_columns = std::max(1, area.width / 60);
		m_side = std::max(1, area.width / m_columns);
		i32 count = m_palette ? m_palette->get_object_count() : 0;
		i32 rows = (count + m_columns - 1) / m_columns;
		i32 height = rows * m_side;

		m_first = std::clamp(m_first, 0, std::max(0, height - area.height));
		setScrollBar(Axis::Down, { height, area.height, m_first });
		m_bitmap.reset();
	}

	void t_object_grid::clear_selection()
	{
		m_selected = -1;
		m_bitmap.reset();
	}

	t_editor_adv_object const* t_object_grid::selected() const
	{
		return m_palette && m_selected >= 0 ? &m_palette->get_object(m_selected) : nullptr;
	}

	i32 t_object_grid::index_at(Point point) const
	{
		if (!m_palette || point.x < 0 || point.x >= m_columns * m_side || point.y < 0 || point.y >= client().height)
			return -1;
		i32 id = (point.y + m_first) / m_side * m_columns + point.x / m_side;

		return id < m_palette->get_object_count() ? id : -1;
	}

	void t_object_grid::draw_icons()
	{
		auto area = client();

		m_bitmap = std::make_unique<t_memory_bitmap<u16>>(area.width, area.height);
		fill(*m_bitmap, m_bitmap->get_rect(), 0x739c);
		auto count = m_palette->get_object_count();

		for (i32 i = m_first / m_side * m_columns; i < count; ++i)
		{
			i32 x = (i % m_columns) * m_side;
			i32 y = (i / m_columns) * m_side - m_first;

			if (y >= area.height)
				break;
			thumbnail(m_palette->get_object(i), *m_bitmap, x + 1, y + 1, m_side - 2, i == m_selected);
		}
		++m_version;
	}

	void t_object_grid::onPaint(Drawing& drawing)
	{
		auto area = client();

		if (!m_palette || area.width < 4 || area.height < 1)
			return;
		if (!m_bitmap)
			draw_icons();
		drawing.picture({}, m_bitmap->get_data_ptr(), area.width, area.height, m_bitmap->get_pitch() / sizeof(u16), m_version);
	}

	void t_object_grid::onButtonDown(MouseButton button, u32)
	{
		if (button != MouseButton::Left)
			return;
		if (cleared)
			cleared();
		m_selected = index_at(pointer());
		m_bitmap.reset();
		if (selected())
			capture();
	}

	void t_object_grid::onPointerMoved(Point point)
	{
		i32 index = index_at(point);

		setTip(index < 0 ? "" : m_palette->get_object(index).get_name());
		if (hasCapture() && dragged)
			dragged(point);
	}

	void t_object_grid::onButtonUp(MouseButton button)
	{
		if (button != MouseButton::Left || !hasCapture())
			return;
		releaseCapture();
		if (index_at(pointer()) == m_selected && picked)
			picked();
		else if (dropped)
			dropped(pointer());
	}

	void t_object_grid::onScroll(Axis axis, ScrollStep step, i32 to)
	{
		m_first = scrollBar(axis).after(step, to, m_side);
		resize();
	}

	void t_object_grid::onWheel(i32 notches, u32)
	{
		m_first -= notches * m_side;
		resize();
		onPointerMoved(pointer());
	}

	t_object_palettes::t_object_palettes() : Dialog(shape), grid(static_cast<t_object_grid&>(adopt(std::make_unique<t_object_grid>())))
	{
		onSelect(k_groups, &t_object_palettes::change_group);
		onSelect(k_sets, &t_object_palettes::change_palette);
		auto& groups = get<Combo>(k_groups);
		auto& owners = get<Combo>(k_player);

		for (i32 i = 0; i < k_player_color_count; ++i)
			owners.add(get_editor_player_name(t_player_color(i)));
		owners.select(k_player_gray);

		if (load_palettes(m_palettes) && m_palettes.get_group_count())
		{
			for (i32 i = 0; i < m_palettes.get_group_count(); ++i)
				groups.add(m_palettes.get_group(i).get_name());
			groups.select(0);
			change_group();
		}
		else
		{
			groups.add("No installed object palettes");
			groups.select(0);
			groups.enable(false);
			control(k_sets).enable(false);
		}
	}

	void t_object_palettes::onSize()
	{
		i32 width = rect().width;
		i32 height = rect().height;
		i32 owner = height >= 144 ? 30 : 0;

		control(k_player).show(owner > 0);
		control(k_player).setRect({ 0, 0, width, 26 });
		control(k_groups).setRect({ 0, owner, width, 26 });
		control(k_sets).setRect({ 0, owner + 30, width, 26 });
		grid.setRect({ 0, owner + 60, width, std::max(0, height - owner - 60) });
		grid.resize();
	}

	void t_object_palettes::select_player()
	{
		get<Combo>(k_player).focus();
	}

	t_player_color t_object_palettes::player() const
	{
		return t_player_color(get<Combo>(k_player).selected());
	}

	std::unique_ptr<t_editor_adv_object> t_object_palettes::make_object() const
	{
		auto const* object = grid.selected();

		if (!object || !t_expansion_version_visitor().is_supported(*object))
			return {};
		auto copy = copy_object(*object);

		set_owner(*copy, player());
		return copy;
	}

	void t_object_palettes::change_group()
	{
		auto& sets = get<Combo>(k_sets);
		auto& group = m_palettes.get_group(get<Combo>(k_groups).selected());

		sets.clear();
		for (i32 i = 0; i < group.get_palette_count(); ++i)
			sets.add(group.get_palette(i).get_name());
		sets.enable(group.get_palette_count() > 0);
		sets.select(group.get_palette_count() ? 0 : -1);
		change_palette();
	}

	void t_object_palettes::change_palette()
	{
		auto& group = m_palettes.get_group(get<Combo>(k_groups).selected());
		i32 index = get<Combo>(k_sets).selected();

		grid.change(index < 0 ? nullptr : &group.get_palette(index));
	}
}
