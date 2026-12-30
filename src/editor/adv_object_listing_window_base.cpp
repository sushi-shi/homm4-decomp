#include "precompiled.h"

#include "adv_object_listing_window_base.h"

#include <chrono>

#include "adv_object_menu.h"
#include "create_object_thumbnail.h"
#include "edit_adv_object_context.h"
#include "edit_object.h"
#include "editor_clipboard.h"
#include "editor_ids.h"
#include "editor_script_action.h"
#include "editor_script_enumeration_client.h"
#include "editor_script_expression.h"
#include "editor_script_variable_enumerator.h"
#include "editor_scriptable_object.h"
#include "objects.h"
#include "screen_rect.h"

t_screen_point const editor::k_palette_thumbnail_size(60, 60);

namespace
{

using dialogs::ScrollStep;
using t_clock = std::chrono::steady_clock;

// While an object is held over the first or the last row.
constexpr std::chrono::milliseconds k_scroll_delay(333);

constexpr u16 k_face_color = 0x739c;
constexpr u16 k_face_shadow_color = 0x56b5;
constexpr u16 k_window_frame_color = 0x2108;

// An object in a list is on no map. Its scripts can name only the variables that they use
// themselves.
class t_internal_edit_context final : public t_edit_adv_object_context
{
public:
	t_internal_edit_context(t_editor_adv_object const& object);

	void                     add_boolean_variable_name(std::string const& name) const override;
	void                     add_numeric_variable_name(std::string const& name) const override;
	t_editor_name_set const& get_boolean_variable_names() const override;
	t_editor_name_set const& get_campaign_hero_names() const override;
	t_editor_name_set const& get_deletion_marker_names() const override;
	t_editor_name_set const& get_hero_names() const override;
	t_editor_name_set const& get_numeric_variable_names() const override;
	t_editor_name_set const& get_placed_event_names() const override;
	t_editor_name_set const& get_town_names() const override;
	t_town_type              get_town_type() const override;
	t_editor_name_set const& get_triggerable_event_names() const override;
	bool                     has_players() const override;

	void receive_boolean_variable_name(std::string const& name)
	{
		m_boolean_variable_names.insert(name);
	}
	void receive_numeric_variable_name(std::string const& name)
	{
		m_numeric_variable_names.insert(name);
	}

private:
	class t_variable_enumerator;

	t_editor_name_set         m_hero_names;
	t_editor_name_set         m_town_names;
	t_editor_name_set         m_deletion_marker_names;
	t_editor_name_set         m_triggerable_event_names;
	t_editor_name_set         m_placed_event_names;
	mutable t_editor_name_set m_boolean_variable_names;
	mutable t_editor_name_set m_numeric_variable_names;
};

class t_internal_edit_context::t_variable_enumerator
	: private t_editor_script_variable_enumerator<t_internal_edit_context&>
	, private t_editor_script_action_enumeration_client
	, private t_editor_script_expression_enumeration_client
{
public:
	t_variable_enumerator(t_internal_edit_context& context)
		: t_editor_script_variable_enumerator<t_internal_edit_context&>(context)
	{
	}

	void enumerate(t_editor_adv_object const& object)
	{
		t_editor_scriptable_object const* scriptable_object = dynamic_cast<t_editor_scriptable_object const*>(&object);

		if (scriptable_object != nullptr)
		{
			scriptable_object->enumerate_script_actions(*this);
			scriptable_object->enumerate_script_expressions(*this);
		}
	}

	void receive(t_editor_script_action const& action, t_script_context context) override;
	void receive(t_editor_script_boolean_expression const& expression, t_script_context context) override;
	void receive(t_editor_script_numeric_expression const& expression, t_script_context context) override;
};

}

class editor::t_adv_object_listing_window_base::t_impl
{
public:
	t_impl(t_adv_object_listing_window_base& window);

	void           clear_drag_object();
	t_screen_rect  compute_drag_rect() const;
	void           draw();
	void           draw_drag_image();
	void           draw_object(i32 index, t_screen_point const& pos, bool is_selected);
	void           edit_object(i32 index);
	void           ensure_visible(i32 index);
	t_screen_rect  get_client_rect() const;
	t_drop_effect  get_drop_effect(u32 key_state) const;
	t_screen_point get_grid_size(i32 width) const; // the columns and the rows in a window of this width
	t_screen_rect  get_object_rect(i32 index) const;
	i32            get_scroll_pos() const;
	i32            hit_test(t_screen_point const& point) const; // or k_no_selection beside the pictures
	t_drop_effect  on_drag_enter(t_data_object const& data_object, u32 key_state, dialogs::Point point);
	t_drop_effect  on_drag_over(u32 key_state, dialogs::Point point);
	bool           on_drop(t_drop_effect effect, dialogs::Point point);
	void           on_v_scroll(ScrollStep code, i32 new_pos);
	void           redraw();
	void           scroll_while_dragging();
	void           select_object(i32 index);
	void           update_scroll_bar();

	enum t_scroll_direction
	{
		k_scroll_none,
		k_scroll_up,
		k_scroll_down
	};

	// The frame of a picture, its shadow, and the space around both.
	static t_screen_point const k_frame_size;
	static t_screen_point const k_shadow_size;
	static t_screen_point const k_margin_size;

	t_adv_object_listing_window_base&     m_window;
	t_drag_drop                           m_drag_drop;
	t_screen_point                        m_client_size;
	std::unique_ptr<t_memory_bitmap<u16>> m_back_buffer; // null if it has to be drawn
	u32                                   m_version = 0;
	bool                                  m_had_focus = false; // when it was drawn
	i32                                   m_selection;
	t_screen_point                        m_drag_point;
	std::unique_ptr<t_editor_adv_object>  m_dragged_object; // null while nothing is dragged over the window
	std::unique_ptr<t_abstract_bitmap<u16>> m_drag_image;
	bool                                  m_is_own_object; // the dragged one
	bool                                  m_was_moved;     // the dragged object was dropped here again
	bool                                  m_moves_by_default;
	i32                                   m_move_target = -1;
	t_scroll_direction                    m_scroll_direction = k_scroll_none;
	t_clock::time_point                   m_scroll_time;
	std::function<void(dialogs::Menu&)>   m_context_menu_handler;
};

t_screen_point const editor::t_adv_object_listing_window_base::t_impl::k_frame_size(1, 1);
t_screen_point const editor::t_adv_object_listing_window_base::t_impl::k_shadow_size(4, 4);
t_screen_point const editor::t_adv_object_listing_window_base::t_impl::k_margin_size(1, 1);

namespace
{

void t_internal_edit_context::t_variable_enumerator::receive(t_editor_script_action const& action, t_script_context)
{
	t_editor_script_variable_enumerator<t_internal_edit_context&>::enumerate(action);
}

void t_internal_edit_context::t_variable_enumerator::receive(t_editor_script_boolean_expression const& expression,
                                                             t_script_context)
{
	t_editor_script_variable_enumerator<t_internal_edit_context&>::enumerate(expression);
}

void t_internal_edit_context::t_variable_enumerator::receive(t_editor_script_numeric_expression const& expression,
                                                             t_script_context)
{
	t_editor_script_variable_enumerator<t_internal_edit_context&>::enumerate(expression);
}

t_internal_edit_context::t_internal_edit_context(t_editor_adv_object const& object)
{
	t_variable_enumerator enumerator(*this);

	enumerator.enumerate(object);
}

void t_internal_edit_context::add_boolean_variable_name(std::string const& name) const
{
	m_boolean_variable_names.insert(name);
}

void t_internal_edit_context::add_numeric_variable_name(std::string const& name) const
{
	m_numeric_variable_names.insert(name);
}

t_editor_name_set const& t_internal_edit_context::get_boolean_variable_names() const
{
	return m_boolean_variable_names;
}

t_editor_name_set const& t_internal_edit_context::get_campaign_hero_names() const
{
	return m_hero_names;
}

t_editor_name_set const& t_internal_edit_context::get_deletion_marker_names() const
{
	return m_deletion_marker_names;
}

t_editor_name_set const& t_internal_edit_context::get_hero_names() const
{
	return m_hero_names;
}

t_editor_name_set const& t_internal_edit_context::get_numeric_variable_names() const
{
	return m_numeric_variable_names;
}

t_editor_name_set const& t_internal_edit_context::get_placed_event_names() const
{
	return m_placed_event_names;
}

t_editor_name_set const& t_internal_edit_context::get_town_names() const
{
	return m_town_names;
}

t_town_type t_internal_edit_context::get_town_type() const
{
	return k_town_none;
}

t_editor_name_set const& t_internal_edit_context::get_triggerable_event_names() const
{
	return m_triggerable_event_names;
}

bool t_internal_edit_context::has_players() const
{
	return false;
}

// A part of the bitmap in one color.
void pat_blt(t_abstract_bitmap<u16>& bitmap, t_screen_rect const& rect, u16 color)
{
	if (intersect(rect, bitmap.get_rect()))
		fill(bitmap, intersection(rect, bitmap.get_rect()), color);
}

void draw_rectangle(t_abstract_bitmap<u16>& bitmap, t_screen_rect const& rect, u16 color)
{
	pat_blt(bitmap, t_screen_rect(rect.left, rect.top, rect.right, rect.top + 1), color);
	pat_blt(bitmap, t_screen_rect(rect.left, rect.bottom - 1, rect.right, rect.bottom), color);
	pat_blt(bitmap, t_screen_rect(rect.left, rect.top, rect.left + 1, rect.bottom), color);
	pat_blt(bitmap, t_screen_rect(rect.right - 1, rect.top, rect.right, rect.bottom), color);
}

// Every other pixel of a rectangle, as Windows marks what has the focus.
void draw_focus_rect(t_abstract_bitmap<u16>& bitmap, t_screen_rect const& rect)
{
	for (i32 x = rect.left; x < rect.right; x += 2)
	{
		pat_blt(bitmap, t_screen_rect(x, rect.top, x + 1, rect.top + 1), k_window_frame_color);
		pat_blt(bitmap, t_screen_rect(x, rect.bottom - 1, x + 1, rect.bottom), k_window_frame_color);
	}
	for (i32 y = rect.top; y < rect.bottom; y += 2)
	{
		pat_blt(bitmap, t_screen_rect(rect.left, y, rect.left + 1, y + 1), k_window_frame_color);
		pat_blt(bitmap, t_screen_rect(rect.right - 1, y, rect.right, y + 1), k_window_frame_color);
	}
}

void bit_blt(t_abstract_bitmap<u16>& bitmap, t_screen_point const& pos, t_abstract_bitmap<u16> const& image)
{
	t_screen_rect rect(pos, t_screen_point(image.get_width(), image.get_height()));

	if (!intersect(rect, bitmap.get_rect()))
		return;
	rect = intersection(rect, bitmap.get_rect());
	draw(bitmap, rect.top_left(), image, rect - pos);
}

}

editor::t_adv_object_listing_window_base::t_impl::t_impl(t_adv_object_listing_window_base& window)
	: m_window(window), m_selection(k_no_selection), m_is_own_object(false), m_was_moved(false), m_moves_by_default(true)
{
}

void editor::t_adv_object_listing_window_base::t_impl::clear_drag_object()
{
	if (m_dragged_object == nullptr)
		return;
	m_dragged_object.reset();
	m_drag_image.reset();
	redraw();
}

t_screen_rect editor::t_adv_object_listing_window_base::t_impl::compute_drag_rect() const
{
	t_screen_rect rect(-(m_window.get_image_size() / 2 + k_frame_size), m_window.get_image_size() + k_frame_size * 2);

	rect += m_drag_point;
	return rect;
}

void editor::t_adv_object_listing_window_base::t_impl::draw()
{
	t_screen_rect  client_rect = get_client_rect();
	t_screen_point grid_size = get_grid_size(client_rect.width());
	i32            scroll_pos = get_scroll_pos();
	t_screen_point cell_size = m_window.get_cell_size();

	m_back_buffer = std::make_unique<t_memory_bitmap<u16>>(client_rect.width(), client_rect.height());
	m_version++;
	m_had_focus = m_window.hasFocus();
	fill(*m_back_buffer, m_back_buffer->get_rect(), k_face_color);

	i32 first_row = scroll_pos;
	i32 end_row = (client_rect.bottom + cell_size.y - 1) / cell_size.y + scroll_pos;

	if (end_row > grid_size.y)
		end_row = grid_size.y;

	i32  num_objects = m_window.get_num_objects();
	bool is_past_last = false;

	for (i32 row = first_row; row < end_row; row++)
	{
		for (i32 column = 0; column < grid_size.x; column++)
		{
			i32 index = row * grid_size.x + column;

			if (index >= num_objects)
			{
				is_past_last = true;
				break;
			}

			t_screen_point pos(column * cell_size.x, (row - scroll_pos) * cell_size.y);

			draw_object(index, pos, index == m_selection);
		}
		if (is_past_last)
			break;
	}
	if (m_dragged_object != nullptr)
		draw_drag_image();
}

void editor::t_adv_object_listing_window_base::t_impl::draw_drag_image()
{
	t_screen_rect rect = compute_drag_rect();

	draw_rectangle(*m_back_buffer, rect, k_window_frame_color);
	bit_blt(*m_back_buffer, rect.top_left() + k_frame_size, *m_drag_image);
}

void editor::t_adv_object_listing_window_base::t_impl::draw_object(i32 index, t_screen_point const& pos, bool is_selected)
{
	bool has_focus = m_had_focus;

	{
		t_screen_rect rect;

		rect.left = k_margin_size.x + m_window.get_image_size().x + k_frame_size.x * 2;
		rect.right = rect.left + k_shadow_size.x;
		rect.top = k_margin_size.y + k_shadow_size.y;
		rect.bottom = rect.top + m_window.get_image_size().y + k_frame_size.y * 2 - k_shadow_size.y;
		rect += pos;
		pat_blt(*m_back_buffer, rect, k_face_shadow_color);

		rect.left = k_margin_size.x + k_shadow_size.x;
		rect.right = rect.left + m_window.get_image_size().x + k_frame_size.x * 2;
		rect.top = k_margin_size.y + m_window.get_image_size().y + k_frame_size.y * 2;
		rect.bottom = rect.top + k_shadow_size.y;
		rect += pos;
		pat_blt(*m_back_buffer, rect, k_face_shadow_color);
	}
	{
		t_screen_rect rect;

		rect.left = k_margin_size.x;
		rect.right = rect.left + m_window.get_image_size().x + k_frame_size.x * 2;
		rect.top = k_margin_size.y;
		rect.bottom = rect.top + m_window.get_image_size().y + k_frame_size.y * 2;
		rect += pos;
		draw_rectangle(*m_back_buffer, rect, k_window_frame_color);
	}

	t_abstract_bitmap<u16> const& thumbnail = m_window.get_thumbnail(index, has_focus && is_selected);
	t_screen_point                image_pos = pos + k_margin_size + k_frame_size;

	bit_blt(*m_back_buffer, image_pos, thumbnail);
	if (is_selected)
	{
		t_screen_rect rect;

		rect.left = k_margin_size.x + k_frame_size.x + 1;
		rect.right = rect.left + m_window.get_image_size().x - 2;
		rect.top = k_margin_size.y + k_frame_size.y + 1;
		rect.bottom = rect.top + m_window.get_image_size().y - 2;
		rect += pos;
		draw_focus_rect(*m_back_buffer, rect);
	}
}

void editor::t_adv_object_listing_window_base::t_impl::edit_object(i32 index)
{
	std::unique_ptr<t_editor_adv_object> object = copy_object(m_window.get_adv_object(index));
	t_internal_edit_context              context(*object);

	if (editor::edit_object(*object, context))
		m_window.replace_adv_object(index, std::move(object));
}

void editor::t_adv_object_listing_window_base::t_impl::ensure_visible(i32 index)
{
	t_screen_rect  client_rect = get_client_rect();
	t_screen_point grid_size = get_grid_size(client_rect.width());
	i32            first_row = get_scroll_pos();
	i32            last_row = first_row + client_rect.height() / m_window.get_cell_size().y - 1;

	if (last_row - first_row < 0)
		last_row = first_row;

	i32 row = index / grid_size.x;

	if (row < first_row)
		on_v_scroll(ScrollStep::To, row);
	else if (row > last_row)
		on_v_scroll(ScrollStep::To, row - last_row + first_row);
}

t_screen_rect editor::t_adv_object_listing_window_base::t_impl::get_client_rect() const
{
	auto rect = m_window.client();

	return t_screen_rect(0, 0, std::max(0, rect.width), std::max(0, rect.height));
}

// What the user would get by dropping the object now.
editor::t_drop_effect editor::t_adv_object_listing_window_base::t_impl::get_drop_effect(u32 key_state) const
{
	if (!m_moves_by_default && !m_is_own_object)
		return key_state & dialogs::kShift ? k_drop_effect_move : k_drop_effect_copy;
	return key_state & dialogs::kControl ? k_drop_effect_copy : k_drop_effect_move;
}

t_screen_point editor::t_adv_object_listing_window_base::t_impl::get_grid_size(i32 width) const
{
	t_screen_point cell_size = m_window.get_cell_size();
	t_screen_point result;

	result.x = width >= cell_size.x * 2 ? width / cell_size.x : 1;
	result.y = (m_window.get_num_objects() + result.x - 1) / result.x;
	return result;
}

t_screen_rect editor::t_adv_object_listing_window_base::t_impl::get_object_rect(i32 index) const
{
	t_screen_point cell_size = m_window.get_cell_size();
	t_screen_rect  client_rect = get_client_rect();
	i32            width = client_rect.width();
	t_screen_point grid_size = get_grid_size(width);
	i32            row = index / grid_size.x;
	i32            column = index % grid_size.x;

	return t_screen_rect(t_screen_point(column * cell_size.x, (row - get_scroll_pos()) * cell_size.y), cell_size);
}

i32 editor::t_adv_object_listing_window_base::t_impl::get_scroll_pos() const
{
	return m_window.scrollBar(dialogs::Axis::Down).position;
}

i32 editor::t_adv_object_listing_window_base::t_impl::hit_test(t_screen_point const& point) const
{
	if (!is_point_in_rect(point, get_client_rect()))
		return k_no_selection;

	t_screen_point cell_size = m_window.get_cell_size();
	i32            scroll_pos = get_scroll_pos();
	i32            row = point.y / cell_size.y + scroll_pos;
	i32            column = point.x / cell_size.x;
	i32            num_columns = get_grid_size(get_client_rect().width()).x;

	if (column >= num_columns)
		return k_no_selection;

	i32 index = row * num_columns + column;

	if (index >= m_window.get_num_objects())
		return k_no_selection;

	t_screen_point rest(point.x - column * cell_size.x, point.y - (row - scroll_pos) * cell_size.y);
	t_screen_rect  rect(k_margin_size, k_frame_size * 2 + m_window.get_image_size());

	if (!is_point_in_rect(rest, rect))
		return k_no_selection;
	return index;
}

editor::t_drop_effect editor::t_adv_object_listing_window_base::t_impl::on_drag_enter(t_data_object const& data_object,
                                                                                      u32 key_state, dialogs::Point point)
{
	m_drag_image = create_object_thumbnail(*data_object.object, false, m_window.get_image_size());
	m_dragged_object = copy_object(*data_object.object);
	m_scroll_direction = k_scroll_none;
	m_drag_point = t_screen_point(point.x, point.y);
	m_is_own_object = m_window.is_own_drag_data(data_object);
	redraw();
	return get_drop_effect(key_state);
}

editor::t_drop_effect editor::t_adv_object_listing_window_base::t_impl::on_drag_over(u32 key_state, dialogs::Point point)
{
	if (m_dragged_object == nullptr)
		return k_drop_effect_none;

	t_screen_point cell_size = m_window.get_cell_size();

	m_drag_point = t_screen_point(point.x, point.y);
	redraw();

	t_scroll_direction direction = k_scroll_none;

	if (point.y <= cell_size.y / 2)
		direction = k_scroll_up;
	else if (point.y >= get_client_rect().height() - cell_size.y / 2)
		direction = k_scroll_down;
	if (direction != m_scroll_direction)
	{
		if (direction != k_scroll_none)
			m_scroll_time = t_clock::now();
		m_scroll_direction = direction;
	}
	return get_drop_effect(key_state);
}

// OLE calls on_drag_over also while the pointer rests. Here each picture does this part of it.
void editor::t_adv_object_listing_window_base::t_impl::scroll_while_dragging()
{
	if (m_dragged_object != nullptr && m_scroll_direction != k_scroll_none)
	{
		i32 num_rows = static_cast<i32>((t_clock::now() - m_scroll_time) / k_scroll_delay);

		if (num_rows != 0)
		{
			m_scroll_time += num_rows * k_scroll_delay;

			ScrollStep code = m_scroll_direction == k_scroll_up ? ScrollStep::LineBack : ScrollStep::LineOn;

			for (i32 i = 0; i < num_rows; i++)
				on_v_scroll(code, 0);
		}
	}
}

bool editor::t_adv_object_listing_window_base::t_impl::on_drop(t_drop_effect effect, dialogs::Point point)
{
	t_screen_point                       cell_size = m_window.get_cell_size();
	std::unique_ptr<t_editor_adv_object> object(m_dragged_object.release());

	m_drag_image.reset();

	i32 column = point.x / cell_size.x;
	i32 row = get_scroll_pos() + point.y / cell_size.y;
	i32 width = get_client_rect().width();
	i32 num_columns = get_grid_size(width).x;

	if (column >= num_columns)
		column = num_columns - 1;

	i32 index = row * num_columns + column;

	if ((effect & k_drop_effect_move) && m_is_own_object)
	{
		if (index >= m_window.get_num_objects())
			index = m_window.get_num_objects() - 1;
		m_was_moved = true;
		m_move_target = index;
	}
	else
	{
		if (index > m_window.get_num_objects())
			index = m_window.get_num_objects();
		m_window.insert_adv_object(index, std::move(object));
		select_object(index);
	}
	redraw();
	return true;
}

void editor::t_adv_object_listing_window_base::t_impl::on_v_scroll(ScrollStep code, i32 new_pos)
{
	t_screen_point cell_size = m_window.get_cell_size();
	t_screen_rect  client_rect = get_client_rect();
	i32            height = client_rect.height();
	i32            num_rows = get_grid_size(client_rect.width()).y;
	i32            num_visible_rows = height / cell_size.y;

	if (num_visible_rows < 1)
		num_visible_rows = 1;

	i32 old_pos = get_scroll_pos();
	i32 pos = old_pos;

	switch (code)
	{
	case ScrollStep::LineBack:
		pos = old_pos - 1;
		break;
	case ScrollStep::LineOn:
		pos = old_pos + 1;
		if (pos + num_visible_rows > num_rows)
			pos = num_rows - num_visible_rows;
		break;
	case ScrollStep::PageBack:
		pos = old_pos - num_visible_rows;
		break;
	case ScrollStep::PageOn:
		pos = old_pos + num_visible_rows;
		if (pos + num_visible_rows > num_rows)
			pos = num_rows - num_visible_rows;
		break;
	case ScrollStep::To:
		pos = new_pos;
		break;
	}
	if (pos < 0)
		pos = 0;
	if (pos == old_pos)
		return;

	auto bar = m_window.scrollBar(dialogs::Axis::Down);

	bar.position = pos;
	m_window.setScrollBar(dialogs::Axis::Down, bar);
	redraw();
}

void editor::t_adv_object_listing_window_base::t_impl::redraw()
{
	m_back_buffer.reset();
}

void editor::t_adv_object_listing_window_base::t_impl::select_object(i32 index)
{
	i32 old_selection = m_selection;

	if (index == old_selection)
		return;
	m_selection = index;
	if (m_selection != k_no_selection)
		ensure_visible(m_selection);
	redraw();
}

void editor::t_adv_object_listing_window_base::t_impl::update_scroll_bar()
{
	t_screen_point cell_size = m_window.get_cell_size();
	t_screen_rect  client_rect = get_client_rect();
	i32            num_rows = get_grid_size(client_rect.width()).y;
	auto           info = m_window.scrollBar(dialogs::Axis::Down);

	info.page = client_rect.height() / cell_size.y;
	if (info.page < 1)
		info.page = 1;
	if (info.position + info.page > num_rows)
		info.position = num_rows - info.page;
	if (info.position < 0)
		info.position = 0;
	info.range = num_rows;
	m_window.setScrollBar(dialogs::Axis::Down, info);
}

editor::t_adv_object_listing_window_base::t_adv_object_listing_window_base(u32 style)
	: Canvas(style | dialogs::kScrollsDown)
{
	m_impl.reset(new t_impl(*this));
}

editor::t_adv_object_listing_window_base::~t_adv_object_listing_window_base() = default;

void editor::t_adv_object_listing_window_base::select_object(i32 index)
{
	m_impl->select_object(index);
}

void editor::t_adv_object_listing_window_base::on_size()
{
	t_impl& impl = *m_impl;
	i32     cx = client().width;
	i32     cy = client().height;

	if (cx > 0 && cy > 0)
	{
		t_screen_point old_size = impl.m_client_size;
		t_screen_point cell_size = get_cell_size();
		t_screen_point grid_size = impl.get_grid_size(cx);
		t_screen_point old_grid_size = impl.get_grid_size(old_size.x);
		auto           info = scrollBar(dialogs::Axis::Down);
		i32            old_pos = info.position;
		i32            old_num_visible_rows = old_size.y / cell_size.y;

		if (old_size.y > 0 && old_num_visible_rows < 1)
			old_num_visible_rows = 1;

		i32 num_visible_rows = cy / cell_size.y;

		if (num_visible_rows < 1)
			num_visible_rows = 1;
		if (old_grid_size != grid_size && old_grid_size.y > 0)
		{
			// What was in the middle stays there.
			double old_top = static_cast<double>(info.position) / old_grid_size.y;
			double old_height = static_cast<double>(old_num_visible_rows) / old_grid_size.y;
			double height = static_cast<double>(num_visible_rows) / grid_size.y;
			double top = old_top + (old_height - height) * 0.5;
			i32    pos = static_cast<i32>(top * grid_size.y + 0.5);

			if (pos + num_visible_rows > grid_size.y)
				pos = grid_size.y - num_visible_rows;
			if (pos < 0)
				pos = 0;
			info.position = pos;
		}
		else
		{
			i32 pos = old_pos;

			if (pos + num_visible_rows > old_grid_size.y)
				pos = old_grid_size.y - num_visible_rows;
			if (pos < 0)
				pos = 0;
			info.position = pos;
		}
		info.page = num_visible_rows;
		info.range = grid_size.y;
		setScrollBar(dialogs::Axis::Down, info);
	}
	impl.redraw();
	impl.m_client_size = t_screen_point(cx, cy);
}

void editor::t_adv_object_listing_window_base::onScroll(dialogs::Axis, dialogs::ScrollStep step, i32 to)
{
	m_impl->on_v_scroll(step, to);
}

void editor::t_adv_object_listing_window_base::onPaint(dialogs::Drawing& drawing)
{
	t_impl& impl = *m_impl;

	if (client().width <= 0 || client().height <= 0)
		return;
	impl.scroll_while_dragging();
	if (impl.m_back_buffer == nullptr || impl.m_had_focus != hasFocus())
		impl.draw();
	drawing.picture({}, impl.m_back_buffer->get_data_ptr(), impl.m_back_buffer->get_width(), impl.m_back_buffer->get_height(),
	                impl.m_back_buffer->get_pitch() / static_cast<i32>(sizeof(u16)), impl.m_version);
}

void editor::t_adv_object_listing_window_base::onButtonDown(dialogs::MouseButton button, u32)
{
	t_impl& impl = *m_impl;

	if (button == dialogs::MouseButton::Middle || hasCapture())
		return;
	focus();
	if (on_pressed)
		on_pressed();

	i32 index = impl.hit_test(t_screen_point(pointer().x, pointer().y));

	impl.select_object(index);
	if (button != dialogs::MouseButton::Left || index == k_no_selection)
		return;

	t_data_object source;

	source.object = copy_object(get_adv_object(index));
	write_drag_data(source);
	impl.m_drag_drop.do_drag_drop(*this, std::move(source), k_drop_effect_copy | k_drop_effect_move,
	                              [this, index](t_drop_effect effect) {
		t_impl& impl = *m_impl;

		if (effect & k_drop_effect_move)
		{
			if (impl.m_was_moved)
			{
				move_adv_object(index, impl.m_move_target);
				impl.m_was_moved = false;
			}
			else
				remove_adv_object(index);
		}
		else if (!impl.m_drag_drop.was_moved() && on_clicked)
			on_clicked();
	});
}

void editor::t_adv_object_listing_window_base::onButtonUp(dialogs::MouseButton button)
{
	t_impl& impl = *m_impl;

	if (impl.m_drag_drop.is_active())
	{
		if (button == dialogs::MouseButton::Left)
			impl.m_drag_drop.on_button_up();
		else
			impl.m_drag_drop.cancel();
		return;
	}
	// Windows opens the menu when the right button comes up.
	if (button != dialogs::MouseButton::Right || impl.m_selection == k_no_selection)
		return;
	i32 command = track_adv_object_menu(impl.m_context_menu_handler);

	switch (command)
	{
	case 0:
		break;
	case ID_EDIT_PROPERTIES:
		OnEditProperties();
		break;
	case ID_EDIT_DELETE:
		OnEditDelete();
		break;
	default:
		on_command(command);
		break;
	}
}

void editor::t_adv_object_listing_window_base::onPointerMoved(dialogs::Point point)
{
	t_impl& impl = *m_impl;

	if (impl.m_drag_drop.is_active())
	{
		impl.m_drag_drop.on_pointer_moved();
		setTip("");
		return;
	}

	i32 index = impl.hit_test(t_screen_point(point.x, point.y));

	setTip(index != k_no_selection ? get_adv_object(index).get_name() : "");
}

void editor::t_adv_object_listing_window_base::onCaptureLost()
{
	m_impl->m_drag_drop.cancel();
}

void editor::t_adv_object_listing_window_base::onKey(dialogs::KeyPress press)
{
	if (press.key == dialogs::Key::Escape)
		m_impl->m_drag_drop.cancel();
	else
		onPointerMoved(pointer());
}

bool editor::t_adv_object_listing_window_base::press(dialogs::KeyPress press)
{
	t_impl& impl = *m_impl;

	if (press.modifiers != 0)
		return false;
	switch (press.key)
	{
	case dialogs::Key::Delete:
		OnEditDelete();
		return true;
	case dialogs::Key::Enter:
		if (impl.m_selection == k_no_selection)
			return false;
		OnEditProperties();
		return true;
	case dialogs::Key::Up:
	case dialogs::Key::Down:
	case dialogs::Key::Left:
	case dialogs::Key::Right:
		if (impl.m_selection != k_no_selection)
		{
			t_screen_point grid_size = impl.get_grid_size(impl.get_client_rect().width());
			i32            row = impl.m_selection / grid_size.x;
			i32            column = impl.m_selection % grid_size.x;

			switch (press.key)
			{
			case dialogs::Key::Up:
				if (row > 0)
					row--;
				break;
			case dialogs::Key::Down:
				if (row < grid_size.y - 1)
					row++;
				break;
			case dialogs::Key::Left:
				if (column > 0)
					column--;
				break;
			default:
				if (column < grid_size.x - 1)
					column++;
				break;
			}

			i32 index = row * grid_size.x + column;

			if (index >= get_num_objects())
				index = get_num_objects() - 1;
			impl.select_object(index);
		}
		return true;
	default:
		return false;
	}
}

void editor::t_adv_object_listing_window_base::onWheel(i32 notches, u32)
{
	for (; notches > 0; notches--)
		m_impl->on_v_scroll(ScrollStep::LineBack, 0);
	for (; notches < 0; notches++)
		m_impl->on_v_scroll(ScrollStep::LineOn, 0);
	onPointerMoved(pointer());
}

void editor::t_adv_object_listing_window_base::onDoubleClick()
{
	if (on_pressed)
		on_pressed();
	if (m_impl->m_selection != k_no_selection)
		m_impl->edit_object(m_impl->m_selection);
}

t_screen_point editor::t_adv_object_listing_window_base::get_cell_size() const
{
	return get_image_size() + t_impl::k_frame_size * 2 + t_impl::k_shadow_size + t_impl::k_margin_size * 2;
}

t_screen_rect editor::t_adv_object_listing_window_base::get_object_rect(i32 index) const
{
	return m_impl->get_object_rect(index);
}

void editor::t_adv_object_listing_window_base::redraw()
{
	m_impl->redraw();
}

void editor::t_adv_object_listing_window_base::update_scroll_bar()
{
	m_impl->update_scroll_bar();
}

i32 editor::t_adv_object_listing_window_base::get_selection() const
{
	return m_impl->m_selection;
}

void editor::t_adv_object_listing_window_base::offset_selection(i32 offset)
{
	m_impl->m_selection += offset;
}

void editor::t_adv_object_listing_window_base::set_context_menu_handler(std::function<void(dialogs::Menu& menu)> handler)
{
	m_impl->m_context_menu_handler = std::move(handler);
}

void editor::t_adv_object_listing_window_base::set_moves_by_default(bool moves_by_default)
{
	m_impl->m_moves_by_default = moves_by_default;
}

void editor::t_adv_object_listing_window_base::set_selection(i32 index)
{
	m_impl->m_selection = index;
}

void editor::t_adv_object_listing_window_base::begin_drag(t_data_object data_object, u32 effects)
{
	m_impl->m_drag_drop.do_drag_drop(*this, std::move(data_object), effects, [](t_drop_effect) {});
	m_impl->m_drag_drop.set_moved();
}

void editor::t_adv_object_listing_window_base::OnEditProperties()
{
	if (m_impl->m_selection != k_no_selection)
		m_impl->edit_object(m_impl->m_selection);
}

void editor::t_adv_object_listing_window_base::OnEditDelete()
{
	if (m_impl->m_selection != k_no_selection)
		remove_adv_object(m_impl->m_selection);
}

t_editor_adv_object const* editor::t_adv_object_listing_window_base::get_selected_object() const
{
	if (m_impl->m_selection == k_no_selection)
		return nullptr;
	return &get_adv_object(m_impl->m_selection);
}

void editor::t_adv_object_listing_window_base::OnEditCut()
{
	if (!supports_object_clipboard())
		return;

	t_impl& impl = *m_impl;

	if (impl.m_selection == k_no_selection)
		return;
	if (copy_to_clipboard(get_adv_object(impl.m_selection)))
		remove_adv_object(impl.m_selection);
}

void editor::t_adv_object_listing_window_base::OnEditCopy()
{
	if (!supports_object_clipboard())
		return;

	t_impl& impl = *m_impl;

	if (impl.m_selection == k_no_selection)
		return;
	copy_to_clipboard(get_adv_object(impl.m_selection));
}

void editor::t_adv_object_listing_window_base::OnEditPaste()
{
	if (!supports_object_clipboard())
		return;

	std::unique_ptr<t_editor_adv_object> object = paste_from_clipboard(k_adv_object_source_paste);

	if (object == nullptr)
		return;

	i32 selection = get_selection();
	i32 index;

	if (selection == k_no_selection)
		index = get_num_objects();
	else
	{
		index = selection + 1;
		if (index > get_num_objects())
			index = get_num_objects();
	}
	insert_adv_object(index, std::move(object));
	m_impl->select_object(index);
	focus();
	m_impl->redraw();
}

void editor::t_adv_object_listing_window_base::OnPasteObject()
{
	OnEditPaste();
}

editor::t_drop_effect editor::t_adv_object_listing_window_base::on_drag_enter(t_data_object const& data_object, u32 key_state,
                                                                              dialogs::Point point)
{
	return m_impl->on_drag_enter(data_object, key_state, point);
}

void editor::t_adv_object_listing_window_base::on_drag_leave()
{
	m_impl->clear_drag_object();
}

editor::t_drop_effect editor::t_adv_object_listing_window_base::on_drag_over(t_data_object const&, u32 key_state,
                                                                             dialogs::Point point)
{
	return m_impl->on_drag_over(key_state, point);
}

bool editor::t_adv_object_listing_window_base::on_drop(t_data_object const&, t_drop_effect effect, dialogs::Point point)
{
	return m_impl->on_drop(effect, point);
}
