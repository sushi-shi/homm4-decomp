#include "precompiled.h"

// FLAGGED FOR CLEANUP (accepted for 100%): three names that nothing uses, two here and one further
// down. With them the type information and the adjustors of this file stand in the original's
// order, which gives the 8 bytes of filler in front of its data.
extern int q_1_name;
extern int q_2_name;
#include "scrollbar.h"

#include "abstract_resource_cache.h"
#include "adventure_sounds.h"
// The third name: see the FLAGGED FOR CLEANUP note at the top of this file.
#define q_3_n
// FLAGGED FOR CLEANUP (accepted for 100%): nothing here needs this header. With it the type
// information calls no class of this file ambiguous, as in the original.
//
// Evidence: the original read one more header with a cache here (a mark in the type information of
// four of seven editions). Which one is not known; of 24 that were tried, this one and
// scaled_animation_cache.h give the mark.
#include "animation_cache.h"
#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "main_window.h"
#include "mouse_event.h"
#include "scrollbar_bitmaps.h"
#include "sound.h"
#include "sound_configurations.h"

class t_scrollbar_cache : public t_conversion_cache<t_bitmap_group_24, t_scrollbar_bitmaps>
{
public:
	t_scrollbar_cache(char const* name)
		: t_conversion_cache<t_bitmap_group_24, t_scrollbar_bitmaps>(name)
	{
	}
};

DATA_AT(0x00ac3b48)
t_scrollbar_cache g_vertical_scroll("vertical_scroll");

DATA_AT(0x00ac3b38)
t_scrollbar_cache g_horizontal_scroll("horizontal_scroll");

namespace
{
	unsigned long const k_first_delay = 500; // milliseconds
	unsigned long const k_repeat_delay = 10;

	// Tells when the mouse leaves it.
	class t_scrollbar_button : public t_button
	{
	public:
		t_scrollbar_button(t_screen_point point, t_window* parent)
			: t_button(point, parent)
		{
		}

		virtual void mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event);
		void         set_mouse_leaving_handler(t_handler_1<t_button*> const& handler)
		{
			m_mouse_leaving_handler = handler;
		}

	protected:
		t_handler_1<t_button*> m_mouse_leaving_handler;
	}; // SIZE(t_scrollbar_button, 0x17c)

	VA(0x0083abd0, 0x3f)
	void t_scrollbar_button::mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event)
	{
		t_button::mouse_leaving(old_window, new_window, event);
		if (!is_child(new_window))
			m_mouse_leaving_handler(this);
	}
}

VA(0x0083ac10, 0x1a9)
t_scrollbar::t_scrollbar(t_screen_point point, int length, t_window* parent, int min_value, int max_value, bool is_vertical)
	: t_window(k_opaque, parent), t_idle_processor(1, k_first_delay), m_pressed_button(k_no_button)
{
	if (is_vertical)
		init(point, length, min_value, max_value, is_vertical, g_vertical_scroll.get());
	else
		init(point, length, min_value, max_value, is_vertical, g_horizontal_scroll.get());
}

// Dead in retail (never called).
t_scrollbar::t_scrollbar(t_screen_point point, int length, t_window* parent, int min_value, int max_value, bool is_vertical,
                         t_cached_ptr<t_scrollbar_bitmaps>& bitmaps)
	: t_window(k_opaque, parent), t_idle_processor(1, k_first_delay), m_pressed_button(k_no_button)
{
	init(point, length, min_value, max_value, is_vertical, bitmaps);
}

VA(0x0083aed0, 0x129)
void t_scrollbar::left_button_down(t_mouse_event const& event)
{
	if (!is_point_in_rect(event.point, m_rect))
		return;
	if (m_thumb == 0)
		return;
	if (m_thumb->is_contained(m_thumb->to_client(event.screen_point)))
	{
		m_is_dragging = true;
		m_drag_point = event.point;
		return;
	}
	if (m_is_vertical)
	{
		if (event.screen_point.y < m_thumb->get_screen_rect().top)
			set_position(m_position - m_page_size);
		else
			set_position(m_position + m_page_size);
	}
	else
	{
		if (event.screen_point.x < m_thumb->get_screen_rect().left)
			set_position(m_position - m_page_size);
		else
			set_position(m_position + m_page_size);
	}
}

VA(0x0083b000, 0x2a)
void t_scrollbar::left_button_up(t_mouse_event const& event)
{
	if (m_is_dragging)
		drag(event.point);
	m_is_dragging = false;
}

VA(0x0083b030, 0x13)
void t_scrollbar::mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event)
{
	drag(event.point);
}

VA(0x0083b050, 0x82)
void t_scrollbar::mouse_move(t_mouse_event const& event)
{
	if (m_is_dragging)
	{
		if (!event.left_button)
		{
			m_is_dragging = false;
			return;
		}
		if (event.point != get_mouse_position(this))
			return;
		if (!is_point_in_rect(event.point, m_rect))
			return;
		drag(event.point);
	}
}

// Retail bug: the size of a page stays what init() made of the first limits, a fifth of them. A
// window that begins with 0 to 0 or 0 to 1 and does not call set_page_size() has pages of 0, and a
// click beside the thumb does nothing: the files to load, the quest log, the prison, the
// marketplace, the trade with a kingdom, the backpack, the heroes for hire, the exits of a
// teleporter and the kingdom overview.
VA(0x0083b0e0, 0x2d)
void t_scrollbar::set_limits(int min_value, int max_value)
{
	m_min_value = min_value;
	m_max_value = max_value;
	if (m_max_value < min_value)
		m_max_value = min_value;
	set_position(m_position);
}

VA(0x0083b110, 0x1c2)
void t_scrollbar::set_position(int position)
{
	int old_position = m_position;

	if (position < m_min_value)
		position = m_min_value;
	if (position > m_max_value)
		position = m_max_value;
	m_position = position;
	if (m_thumb != 0)
	{
		t_screen_point point = to_client(m_thumb->get_screen_rect().top_left());
		int            range = m_max_value - m_min_value;

		if (m_is_vertical)
		{
			int space = m_rect.height() - m_thumb->get_height();

			if (space <= 0)
				return;
			if (range > 0)
				point.y = ((position - m_min_value) * space + range / 2) / range + m_rect.top;
			else
				point.y = m_rect.top;
		}
		else
		{
			int space = m_rect.width() - m_thumb->get_width();

			if (space <= 0)
				return;
			if (range > 0)
				point.x = ((position - m_min_value) * space + range / 2) / range + m_rect.left;
			else
				point.x = m_rect.left;
		}
		m_thumb->move(m_thumb->get_client_rect() + point);
	}
	if (old_position != m_position)
		m_handler(this, m_position);
}

VA(0x0083b2e0, 0x121)
void t_scrollbar::up_button_down_clicked(t_button* button)
{
	if (!is_active())
	{
		set_delay(k_first_delay);
		resume_idle_processing();
	}
	set_position(m_position - 1);
	m_pressed_button = k_up_button;
	get_dialog_sound(k_dialog_sound_button)->play(get_sound_volume());
}

VA(0x0083b410, 0x121)
void t_scrollbar::down_button_down_clicked(t_button* button)
{
	if (!is_active())
	{
		set_delay(k_first_delay);
		resume_idle_processing();
	}
	set_position(m_position + 1);
	m_pressed_button = k_down_button;
	get_dialog_sound(k_dialog_sound_button)->play(get_sound_volume());
}

// The end of a press, for both buttons.
//
// Evidence: the debug build and the Mac version have click_up() and click_down(), equal and each in
// front of the function for its press. This one stands behind both of those, so Complete has a new
// function in their place. The name is ours.
VA(0x0083b540, 0x26)
void t_scrollbar::button_released(t_button* button)
{
	if (is_active())
		suspend_idle_processing();
	m_pressed_button = k_no_button;
}

VA(0x0083b570, 0x198)
void t_scrollbar::drag(t_screen_point point)
{
	if (!m_is_dragging)
		return;

	t_screen_point distance = point - m_drag_point;
	t_screen_point old_position = to_client(m_thumb->get_screen_rect().top_left());
	t_screen_point new_position = old_position + distance;
	int            range = m_max_value - m_min_value;
	int            position;

	if (range <= 0)
		return;
	if (m_is_vertical)
	{
		int space = m_rect.height() - m_thumb->get_height();
		int offset;

		if (space <= 0)
			return;
		offset = new_position.y - m_rect.top;
		if (offset < 0)
			offset = 0;
		if (offset > space)
			offset = space;
		position = (offset * range + space / 2) / space + m_min_value;
	}
	else
	{
		int space = m_rect.width() - m_thumb->get_width();
		int offset;

		if (space <= 0)
			return;
		offset = new_position.x - m_rect.left;
		if (offset < 0)
			offset = 0;
		if (offset > space)
			offset = space;
		position = (offset * range + space / 2) / space + m_min_value;
	}
	set_position(position);
	m_drag_point += to_client(m_thumb->get_screen_rect().top_left()) - old_position;
}

VA(0x0083c210, 0x163)
static void set_button_images(t_button* button, t_bitmap_layer const* released, t_bitmap_layer const* pressed,
                              t_screen_point& origin)
{
	t_screen_rect rect = get_extent(released->get_rect(), pressed->get_rect());

	origin = rect.top_left();
	button->set_released_image(new t_bitmap_layer_window(released, -origin, button));
	button->set_pressed_image(new t_bitmap_layer_window(pressed, -origin, button));
}

VA(0x0083b710, 0x8e7)
void t_scrollbar::init(t_screen_point point, int length, int min_value, int max_value, bool is_vertical,
                       t_cached_ptr<t_scrollbar_bitmaps>& bitmaps)
{
	t_screen_rect         rect;
	t_bitmap_layer const* thumb = bitmaps->get_thumb();
	t_bitmap_layer const* background = bitmaps->get_background();

	m_bitmaps = bitmaps;
	m_is_dragging = false;

	t_scrollbar_button* up_button = new t_scrollbar_button(t_screen_point(0, 0), this);
	t_scrollbar_button* down_button = new t_scrollbar_button(t_screen_point(0, 0), this);
	t_screen_point      up_origin;
	t_screen_point      down_origin;

	set_button_images(up_button, bitmaps->get_up_released(), bitmaps->get_up_pressed(), up_origin);
	set_button_images(down_button, bitmaps->get_down_released(), bitmaps->get_down_pressed(), down_origin);
	up_button->set_click_handler(bound_handler(*this, &t_scrollbar::button_released));
	up_button->set_down_click_handler(bound_handler(*this, &t_scrollbar::up_button_down_clicked));
	up_button->set_mouse_leaving_handler(bound_handler(*this, &t_scrollbar::button_released));
	down_button->set_click_handler(bound_handler(*this, &t_scrollbar::button_released));
	down_button->set_down_click_handler(bound_handler(*this, &t_scrollbar::down_button_down_clicked));
	down_button->set_mouse_leaving_handler(bound_handler(*this, &t_scrollbar::button_released));
	// Dead in retail (redundant): both branches below set it for every scrollbar.
	if (up_button->get_transparency() != k_opaque || down_button->get_transparency() != k_opaque
	    || background->get_alpha_depth() > 0)
		m_transparency = k_invisible;

	m_min_value = min_value;
	m_max_value = max_value;
	if (m_max_value < m_min_value)
		m_max_value = m_min_value;
	m_position = m_min_value;
	m_is_vertical = is_vertical;
	m_page_size = (m_max_value - m_min_value) / 5;

	t_screen_point origin = background->get_rect().top_left();

	up_button->move(up_origin);
	if (is_vertical)
	{
		int width = to_client(up_button->get_screen_rect()).right;
		int other_width = to_client(down_button->get_screen_rect()).right;

		if (other_width > width)
			width = other_width;
		other_width = background->get_rect().right;
		if (other_width > width)
			width = other_width;
		m_transparency = k_invisible;
		rect = t_screen_rect(point.x, point.y, point.x + width, point.y + length);
		m_rect.left = origin.x;
		m_rect.top = up_button->get_height();
		m_rect.right = background->get_rect().right;
		m_rect.bottom = rect.height() - down_button->get_height();

		t_screen_point position(0, 0);
		int            height = m_rect.height();
		t_window*      window = new t_window(m_rect, k_invisible, this);

		while (position.y < height)
		{
			// the parent keeps each of them
			t_bitmap_layer_window* tile = new t_bitmap_layer_window(background, position - origin, window);

			position.y += background->get_height();
		}
		if (thumb != 0 && m_rect.height() >= thumb->get_height())
			m_thumb = new t_bitmap_layer_window(thumb, m_rect.top_left() - origin, this);
		position.x = down_origin.x;
		position.y = m_rect.bottom;
		down_button->move(position);
	}
	else
	{
		int height = up_button->get_height();
		int other_height = down_button->get_height();

		if (other_height > height)
			height = other_height;
		other_height = background->get_height();
		m_transparency = k_invisible;
		if (other_height > height)
			height = other_height;
		rect = t_screen_rect(point.x, point.y, point.x + length, point.y + height);
		m_rect.left = up_button->get_width();
		m_rect.top = origin.y;
		m_rect.right = rect.width() - down_button->get_width();
		m_rect.bottom = background->get_rect().bottom;

		t_screen_point position(0, 0);
		int            width = m_rect.width();
		t_window*      window = new t_window(m_rect, k_invisible, this);

		while (position.x < width)
		{
			// the parent keeps it
			t_bitmap_layer_window* tile = new t_bitmap_layer_window(background, position - origin, window);

			position.x += background->get_width();
		}
		if (thumb != 0 && m_rect.width() >= thumb->get_width())
			m_thumb = new t_bitmap_layer_window(thumb, m_rect.top_left() - origin, this);
		position.x = m_rect.right;
		position.y = down_origin.y;
		down_button->move(position);
	}
	up_button->move_to_front();
	down_button->move_to_front();
	t_window::init(rect);
}

VA(0x0083c380, 0x52)
void t_scrollbar::on_idle()
{
	if (is_open())
	{
		set_delay(k_repeat_delay);
		if (m_pressed_button == k_up_button)
			set_position(m_position - 1);
		else if (m_pressed_button == k_down_button)
			set_position(m_position + 1);
	}
}
