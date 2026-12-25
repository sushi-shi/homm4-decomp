#include "precompiled.h"

#include "main_window.h"
#include "window.h"

#include "blend_window.h"
#include "drag_object.h"
#include "game_application.h"
#include "help_balloon.h"
#include "key_event.h"
#include "mouse_event.h"
#include "paint_surface.h"
#include "rect_list_cache.h"
#include "simple_dialog.h"
#include "windows_game.h"

#include "va.h"

#include <assert.h>

int const k_drop_shadow_distance = 5;
int const k_drop_shadow_opacity = 8;

inline t_clip_list::t_clip_list(t_screen_rect* first, t_screen_rect* last)
{
	m_free_rects = get_global_free_rect_list();
	while (first != last)
	{
		m_free_rects->push_back_use_free_list(m_rects, *first);
		first++;
	}
	update_extent();
}

DATA(0x00abad00)
int g_window_count;

DATA(0x00abacfc)
static t_counted_ptr<t_help_balloon> g_help_balloon;

DATA(0x00abacf8)
static t_counted_ptr<t_drag_object> g_drag_object;

DATA(0x00abacf4)
static t_counted_ptr<t_window> g_main_window;

// The last window of the list gets the events of the mouse.
DATA(0x00abace8)
static t_window_list g_mouse_windows;

DATA(0x00abace4)
static t_counted_ptr<t_window> g_modal_window = 0;

DATA(0x00abacd8)
static t_window_list g_invalid_windows;

DATA(0x00abacd0)
static t_counted_ptr<t_window> g_keyboard_focus;

VA(0x0071e330, 0x295)
t_window::t_window(t_screen_rect const& rect, t_transparency transparency, t_window* parent)
	: m_screen_rect(0, 0, 0, 0)
{
	g_window_count++;
	m_is_open = false;
	m_is_visible = false;
	m_has_mouse = false;
	m_is_invalid = false;
	m_transparency = transparency;
	m_position = 0;
	m_parent = parent;
	if (m_parent == 0)
		m_parent = g_main_window;
	if (m_parent != 0)
		m_cursor = m_parent->m_cursor;
	init(rect);
}

VA(0x0071e6d0, 0x13e)
t_window::t_window(t_transparency transparency, t_window* parent)
	: m_screen_rect(0, 0, 0, 0)
{
	g_window_count++;
	m_is_open = false;
	m_is_visible = false;
	m_has_mouse = false;
	m_is_invalid = false;
	m_transparency = transparency;
	m_position = 0;
	m_parent = parent;
	if (m_parent == 0)
		m_parent = g_main_window;
	if (m_parent != 0)
		m_cursor = m_parent->m_cursor;
}

VA(0x0071e810, 0x167)
t_window::~t_window()
{
	g_window_count--;
	close_children();
}

VA(0x0071e980, 0x1eb)
void t_window::init(t_screen_rect const& rect)
{
	if (m_is_open)
		return;
	m_is_visible = true;
	if (m_parent == 0)
	{
		g_main_window = this;
		g_modal_window = this;
		move(get_main_window_rect(), true);
	}
	else
	{
		move(rect, true);
		m_parent->add_child(this);
	}
	m_is_open = true;
	if (m_parent == 0 || m_parent->m_is_open)
		invalidate();
}

VA(0x0071eb70, 0x1d3)
void t_window::open(t_screen_rect const& rect, t_window* parent)
{
	if (is_open())
		return;

	t_counted_ptr<t_window> window = this; // so that nobody deletes it meanwhile

	assert(!is_open());
	if (parent == 0)
		parent = g_main_window;
	m_parent = parent;
	init(rect);
}

VA(0x0071ed50, 0x6)
t_window* t_window::get_main_window()
{
	return g_main_window;
}

VA(0x0071ed60, 0xcc)
void t_window::add_child(t_window* child)
{
	if (child->m_position != 0)
		return;
	m_children.push_back(child);
	child->m_position = m_children.end();
	child->m_position--;
}

VA(0x0071ee30, 0xa5)
void t_window::move(t_screen_point point)
{
	t_screen_point old_point = m_screen_rect.top_left();

	if (m_parent != 0)
		point = m_parent->to_screen(point);
	if (point == old_point)
		return;
	move_screen_rect(m_screen_rect - old_point + point, true);
}

VA(0x0071eee0, 0x77)
void t_window::move(t_screen_rect const& rect, bool move_children)
{
	t_screen_rect screen_rect = rect;

	if (m_parent != 0)
		screen_rect = m_parent->to_screen(screen_rect);
	move_screen_rect(screen_rect, move_children);
}

VA(0x0071ef60, 0x414)
void t_window::move_screen_rect(t_screen_rect const& rect, bool move_children)
{
	t_screen_rect old_rect = m_screen_rect;
	t_screen_rect new_rect = rect;
	t_screen_rect minimized_rect;

	minimized_rect = rect;
	if (old_rect == new_rect)
		return;

	bool was_visible = m_is_visible;

	if (m_is_open && m_is_visible)
		set_visible(false);
	// Windows puts a minimized window there; such a place is not kept.
	minimized_rect = t_screen_rect(-32000, -32000, -32000, -32000);
	if (new_rect != minimized_rect)
		m_screen_rect = new_rect;

	t_screen_point          distance = m_screen_rect.top_left() - old_rect.top_left();
	t_window_list::iterator child;

	if (move_children)
	{
		for (child = m_children.begin(); child != m_children.end(); child++)
			(*child)->move(to_client((*child)->m_screen_rect + distance), true);
	}
	if (m_drop_shadow != 0)
		m_drop_shadow->move(m_parent->to_client(m_screen_rect + t_screen_point(k_drop_shadow_distance, k_drop_shadow_distance)), true);
	if (m_is_open)
	{
		if (old_rect.width() != new_rect.width() || old_rect.height() != new_rect.height())
			on_size_change(get_client_rect());
		if (was_visible)
			set_visible(true);
	}
}

void t_window::paint(t_paint_surface& surface)
{
}

void t_window::on_close()
{
}

VA(0x0071f3c0, 0xc8)
void t_window::remove_from_drawing()
{
	t_window_list::iterator window;

	release_mouse();
	if (g_keyboard_focus.get() == this)
		g_keyboard_focus = 0;
	if (m_is_invalid)
	{
		m_is_invalid = false;
		for (window = g_invalid_windows.begin(); window != g_invalid_windows.end(); window++)
		{
			if (window->get() == this)
			{
				g_invalid_windows.erase(window);
				break;
			}
		}
	}
}

void t_window::close_window()
{
	m_is_open = false;
	m_is_visible = false;
	m_cursor = 0;
	m_parent = 0;
	m_transparent_regions.clear();
	remove_from_drawing();
}

// Evidence: 2002 compares `visible == m_is_visible`; Complete's instruction has the member first (cmp [esi+0xa0], bl).
VA(0x0071f490, 0x91)
void t_window::set_visible(bool visible)
{
	if (m_is_visible == visible)
		return;
	if (m_drop_shadow != 0)
		m_drop_shadow->set_visible(visible);
	m_is_visible = visible;
	if (m_is_open && m_parent != 0)
		m_parent->invalidate(m_parent->to_client(m_screen_rect));
	on_visibility_change();
}

void t_window::on_visibility_change()
{
}

VA(0x0071f530, 0xb5)
void t_window::close_children()
{
	t_window_list::iterator child;

	close_window();
	for (child = m_children.begin(); child != m_children.end(); child++)
	{
		(*child)->on_close();
		(*child)->close_children();
	}
	if (m_drop_shadow != 0)
	{
		m_drop_shadow->close(true);
		m_drop_shadow = 0;
	}
	m_children.clear();
}

VA(0x0071f5f0, 0x24f)
void t_window::close(bool for_children)
{
	if (!m_is_open)
		return;

	t_window_list::iterator child;
	t_window_list::iterator end;
	t_window_list          windows;

	m_transparent_regions.clear();
	windows.push_back(this);
	set_visible(false);
	on_close();
	if (m_parent != 0)
		m_parent->remove_child(this);
	if (for_children)
	{
		close_children();
		return;
	}
	close_window();
	while (!windows.empty())
	{
		t_counted_ptr<t_window> window = windows.back();

		end = window->m_children.end();
		windows.pop_back();
		for (child = window->m_children.begin(); child != end; child++)
		{
			t_window* child_window = *child;

			windows.push_back(child_window);
			child_window->remove_from_drawing();
		}
	}
}

void t_window::remove_child(t_window* child)
{
	t_window_list::iterator position = child->m_position;

	assert(position != 0);
	m_children.erase(position);
	child->m_position = 0;
}

VA(0x0071f840, 0x11)
void t_window::move_to_front()
{
	if (m_parent != 0)
	{
		assert(m_position != 0);
		move_before(m_parent->m_children.end());
	}
}

VA(0x0071f860, 0x13)
void t_window::move_to_back()
{
	if (m_parent != 0)
	{
		assert(m_position != 0);
		move_before(m_parent->m_children.begin());
	}
}

VA(0x0071f880, 0x27)
void t_window::move_before(t_window* window)
{
	if (m_parent == 0)
		return;
	if (window == 0)
		move_before(m_parent->m_children.end());
	else
	{
		assert(window->m_parent == m_parent);
		move_before(window->m_position);
	}
}

VA(0x0071f8b0, 0x1da)
void t_window::move_before(t_window_list::iterator position)
{
	if (m_position == position)
		return;

	t_window_list::iterator next = m_position;

	next++;
	if (next == position)
		return;

	bool was_visible = m_is_visible;

	set_visible(false);

	t_window_list& children = m_parent->m_children;

	children.insert(position, this);
	children.erase(m_position);
	m_position = position;
	m_position--;
	if (was_visible)
		set_visible(true);
}

// Dead in retail (never called), like the function below.
void t_window::remove_regions(t_clip_list& list, t_screen_rect const& rect) const
{
	if (!m_is_visible)
		return;

	t_screen_rect visible_rect = intersection(m_screen_rect, rect);

	if (m_transparency == k_opaque)
	{
		list -= visible_rect;
		return;
	}

	t_window_list::const_iterator child;

	for (child = m_children.begin(); child != m_children.end(); child++)
		(*child)->remove_regions(list, visible_rect);
}

// What set_visible_regions would find, without a change to the window.
void t_window::get_visible_regions(t_clip_list& list, t_window_clip_list& windows, t_screen_rect const& rect) const
{
	if (!m_is_visible)
		return;

	t_screen_rect visible_rect = intersection(m_screen_rect, rect);

	if (visible_rect.width() <= 0 || visible_rect.height() <= 0)
		return;

	t_window_list::const_reverse_iterator child;

	for (child = m_children.rbegin(); child != m_children.rend(); child++)
		(*child)->get_visible_regions(list, windows, visible_rect);
	if (m_transparency == k_transparent)
	{
		t_clip_list region = list;

		region.intersect(visible_rect);
		windows.add(region, const_cast<t_window*>(this));
	}
	else if (m_transparency == k_opaque)
	{
		list -= visible_rect;
		windows -= visible_rect;
	}
}

VA(0x0071fa90, 0x1ed)
void t_window::set_visible_regions(t_clip_list& list, t_window_clip_list& windows, t_screen_rect const& rect)
{
	t_screen_rect                   visible_rect = intersection(m_screen_rect, rect);
	t_window_list::reverse_iterator child;

	if (!m_is_visible || list.empty())
	{
		m_visible_regions.clear();
		m_transparent_regions.clear();
		for (child = m_children.rbegin(); child != m_children.rend(); child++)
			(*child)->set_visible_regions(m_visible_regions, windows, visible_rect);
		return;
	}
	for (child = m_children.rbegin(); child != m_children.rend(); child++)
		(*child)->set_visible_regions(list, windows, visible_rect);
	m_visible_regions = list;
	m_visible_regions.intersect(visible_rect);
	m_transparent_regions = windows;
	m_transparent_regions.intersect(m_visible_regions);
	if (m_transparency == k_transparent)
		windows.add(m_visible_regions, this);
	else if (m_transparency == k_opaque)
	{
		list -= visible_rect;
		windows -= visible_rect;
	}
}

VA(0x0071fc80, 0x2e)
void t_window::clear_obscured_regions()
{
	if (!m_is_visible)
		return;

	t_window_list::iterator child = m_children.begin();
	t_window_list::iterator end = m_children.end();

	m_transparent_regions.clear();
	for (; child != end; ++child)
		(*child)->clear_obscured_regions();
}

// Dead in retail (never called): the part of the window that its parents show.
t_screen_rect t_window::get_clipped_rect() const
{
	if (m_parent == 0)
		return m_screen_rect;
	return intersection(m_screen_rect, m_parent->get_clipped_rect());
}

void t_window::on_size_change(t_screen_rect const& rect)
{
}

VA(0x0071fcb0, 0x57)
void t_window::invalidate()
{
	if (!m_is_visible)
		return;
	invalidate(to_client(m_screen_rect));
}

VA(0x0071fd10, 0x8e)
void t_window::invalidate(t_screen_rect const& rect)
{
	if (!m_is_visible)
		return;

	t_clip_list region = rect;

	region.offset(m_screen_rect.top_left());
	invalidate_screen_region(region, true);
}

// Dead in retail (never called): the same for a region.
void t_window::invalidate(t_clip_list const& list)
{
	if (!m_is_visible)
		return;

	t_clip_list region = list;

	region.offset(m_screen_rect.top_left());
	invalidate_screen_region(region, true);
}

VA(0x0071fda0, 0x1bf)
void t_window::invalidate_screen_region(t_clip_list const& list, bool for_parent)
{
	if (!m_is_visible)
		return;
	if (!intersect(m_screen_rect, list.get_extent()))
		return;
	if (m_transparency != k_opaque && m_parent != 0 && for_parent)
	{
		m_parent->invalidate_screen_region(list, true);
		return;
	}

	t_window_list::reverse_iterator child;

	for (child = m_children.rbegin(); child != m_children.rend(); child++)
		(*child)->invalidate_screen_region(list, false);
	if (m_transparency != k_opaque)
		return;

	t_clip_list region = list;

	region.intersect(m_screen_rect);
	region.offset(-m_screen_rect.top_left());
	m_invalid_region += region;
	if (!m_is_invalid)
	{
		m_is_invalid = true;
		g_invalid_windows.push_back(this);
	}
}

VA(0x0071ff60, 0x4f)
void t_window::left_button_down(t_mouse_event const& event)
{
	if (m_parent == 0)
		return;

	t_mouse_event parent_event = event;

	parent_event.point = m_parent->to_client(event.screen_point);
	m_parent->left_button_down(parent_event);
}

VA(0x0071ffb0, 0x4f)
void t_window::left_button_up(t_mouse_event const& event)
{
	if (m_parent == 0)
		return;

	t_mouse_event parent_event = event;

	parent_event.point = m_parent->to_client(event.screen_point);
	m_parent->left_button_up(parent_event);
}

VA(0x00720000, 0x4f)
void t_window::left_double_click(t_mouse_event const& event)
{
	if (m_parent == 0)
		return;

	t_mouse_event parent_event = event;

	parent_event.point = m_parent->to_client(event.screen_point);
	m_parent->left_double_click(parent_event);
}

VA(0x00720050, 0x4f)
void t_window::right_button_down(t_mouse_event const& event)
{
	if (m_parent == 0)
		return;

	t_mouse_event parent_event = event;

	parent_event.point = m_parent->to_client(event.screen_point);
	m_parent->right_button_down(parent_event);
}

VA(0x007200a0, 0x7f)
void t_window::right_button_up(t_mouse_event const& event)
{
	if (!m_right_click_text.empty())
	{
		show_popup_text(m_right_click_text, this);
		return;
	}
	if (m_parent == 0)
		return;

	t_mouse_event parent_event = event;

	parent_event.point = m_parent->to_client(event.screen_point);
	m_parent->right_button_up(parent_event);
}

VA(0x00720120, 0x4f)
void t_window::right_double_click(t_mouse_event const& event)
{
	if (m_parent == 0)
		return;

	t_mouse_event parent_event = event;

	parent_event.point = m_parent->to_client(event.screen_point);
	m_parent->right_double_click(parent_event);
}

VA(0x00720170, 0x1d)
bool t_window::is_child(t_window const* window) const
{
	while (window != 0)
	{
		if (window == this)
			return true;
		window = window->get_parent();
	}
	return false;
}

VA(0x00720190, 0x59)
void t_window::mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event)
{
	if (m_parent == 0)
		return;

	t_mouse_event parent_event = event;

	parent_event.point = m_parent->to_client(event.screen_point);
	m_parent->mouse_leaving(old_window, new_window, parent_event);
}

VA(0x007201f0, 0x66)
void t_window::mouse_move(t_mouse_event const& event)
{
	if (this == g_modal_window.get())
		return;
	if (m_parent == 0)
		return;
	if (!t_game_application::is_cursor_visible())
		return;

	t_mouse_event parent_event = event;

	parent_event.point = m_parent->to_client(event.screen_point);
	m_parent->mouse_move(parent_event);
}

VA(0x00720260, 0x4c)
void t_window::paint_transparency(t_paint_surface& surface, t_window_list& windows)
{
	t_window_list::iterator window;

	paint(surface);
	for (window = windows.begin(); window != windows.end(); window++)
	{
		surface.set_window_origin((*window)->m_screen_rect.top_left());
		(*window)->paint(surface);
	}
	surface.copy_buffer();
}

// Adds what it paints to the rectangle.
VA(0x007202b0, 0x265)
void t_window::paint_changes(t_screen_rect& rect)
{
	std::list<t_screen_rect>::iterator region;
	t_window_clip_list                 windows;
	t_screen_point                     origin = m_screen_rect.top_left();

	m_invalid_region.offset(origin);
	m_invalid_region.intersect(m_visible_regions);
	windows = m_transparent_regions;
	windows.intersect(m_invalid_region);
	subtract(m_invalid_region, windows);
	for (region = m_invalid_region.begin(); region != m_invalid_region.end(); region++)
	{
		if (rect.width() == 0)
			rect = *region;
		else
			rect = get_extent(rect, *region);
		paint_window(this, origin, *region);
	}
	m_invalid_region.clear();

	std::list<t_window_rect>::iterator window;

	for (window = windows.begin(); window != windows.end(); window++)
	{
		if (rect.width() == 0)
			rect = *window;
		else
			rect = get_extent(rect, *window);
		paint_window_transparency(this, origin, *window);
	}
}

VA(0x00720520, 0xe)
bool t_window::painting_needed()
{
	return !g_invalid_windows.empty();
}

VA(0x00720530, 0x300)
void t_window::paint_windows(t_screen_rect& rect)
{
	t_counted_ptr<t_window>    window;
	std::vector<t_screen_rect> screen_rects;

	get_main_window_visible_rects(screen_rects);

	t_clip_list             invalid_region;
	t_clip_list             window_region;
	t_clip_list             region(screen_rects.begin(), screen_rects.end());
	t_window_clip_list      transparent_region;
	t_window_list::iterator position;

	for (position = g_invalid_windows.begin(); position != g_invalid_windows.end(); position++)
	{
		window_region = (*position)->m_invalid_region;
		window_region.offset((*position)->m_screen_rect.top_left());
		invalid_region += window_region;
	}
	region.intersect(invalid_region);
	g_main_window->set_visible_regions(region, transparent_region, g_main_window->m_screen_rect);
	while (!g_invalid_windows.empty())
	{
		window = g_invalid_windows.front();
		g_invalid_windows.pop_front();
		window->m_is_invalid = false;
		if (window->m_is_visible)
			window->paint_changes(rect);
	}
	g_main_window->clear_obscured_regions();
}

VA(0x00720830, 0x11)
void t_window::invalidate_main_window(t_screen_rect const& rect)
{
	g_main_window->invalidate(rect);
}

VA(0x00720850, 0xbc)
void t_window::close_system()
{
	g_help_balloon = 0;
	g_main_window = 0;
	g_modal_window = 0;
	g_mouse_windows.clear();
}

bool t_window::is_contained(t_screen_point point) const
{
	return is_point_in_rect(point, get_client_rect());
}

VA(0x00720910, 0xca)
t_window* t_window::get_child(t_screen_point point, bool even_if_hidden)
{
	if (!m_is_visible && !even_if_hidden)
		return 0;
	if (!is_contained(point))
		return 0;

	t_screen_point                  screen_point = to_screen(point);
	t_window_list::reverse_iterator child;

	for (child = m_children.rbegin(); child != m_children.rend(); child++)
	{
		t_window* window = (*child)->get_child((*child)->to_client(screen_point), false);

		if (window != 0)
			return window;
	}
	if (m_transparency == k_invisible)
		return 0;
	return this;
}

void t_window::update_size()
{
}

void t_window::update_transparency()
{
}

VA(0x007209e0, 0x1c9)
void t_window::open_help_balloon(t_screen_point point)
{
	if (g_help_balloon != 0)
		return;

	t_window* window = get_window(point);

	if (window == 0)
		return;

	std::string text = window->get_help_text(window->to_client(point));

	if (text.size() == 0)
		return;
	g_help_balloon = new t_help_balloon(g_main_window->to_client(point), text.c_str());
}

VA(0x00720bb0, 0x8d)
std::string t_window::get_help_text(t_screen_point point) const
{
	if (m_help_balloon_text.size() != 0 || m_parent == 0)
		return m_help_balloon_text;
	return m_parent->get_help_text(m_parent->to_client(to_screen(point)));
}

VA(0x00720c40, 0x3a)
void t_window::close_help_balloon()
{
	if (g_help_balloon == 0)
		return;
	g_help_balloon->close(true);
	g_help_balloon = 0;
}

// Runs until the window is closed. Without `keep_handlers` the handlers of the mouse and the keyboard are put aside
// meanwhile.
VA(0x00720c80, 0x486)
int t_window::run_modal(bool keep_handlers)
{
	m_modal_result = 0;
	clear_pending_messages();

	bool cursor_was_hidden = !t_game_application::is_cursor_visible();

	if (cursor_was_hidden)
		t_game_application::set_cursor_visible(true);

	t_mouse_event_handler  left_up_handler;
	t_mouse_event_handler  left_down_handler;
	t_mouse_event_handler  left_double_click_handler;
	t_mouse_event_handler  right_up_handler;
	t_mouse_event_handler  right_down_handler;
	t_mouse_event_handler  right_double_click_handler;
	t_key_pressed_handler  key_handler;
	t_char_pressed_handler char_handler;

	if (!keep_handlers)
	{
		get_left_button_handlers(left_down_handler, left_up_handler, left_double_click_handler);
		get_right_button_handlers(right_down_handler, right_up_handler, right_double_click_handler);
		key_handler = get_key_pressed_handler();
		char_handler = get_char_pressed_handler();
		set_left_button_handlers(0, 0, 0);
		set_right_button_handlers(0, 0, 0);
		set_key_pressed_handler(0);
		set_char_pressed_handler(0);
	}

	t_counted_ptr<t_window> old_modal_window = g_modal_window;
	t_counted_ptr<t_window> window = this;

	g_modal_window = this;
	if (g_keyboard_focus != 0 && !is_child(g_keyboard_focus))
		set_keyboard_focus();
	while (is_open())
		process_message();
	g_modal_window = old_modal_window;
	if (cursor_was_hidden)
		t_game_application::set_cursor_visible(false);
	if (!keep_handlers)
	{
		set_left_button_handlers(left_down_handler, left_up_handler, left_double_click_handler);
		set_right_button_handlers(right_down_handler, right_up_handler, right_double_click_handler);
		set_key_pressed_handler(key_handler);
		set_char_pressed_handler(char_handler);
	}
	return m_modal_result;
}

VA(0x00721110, 0x6)
t_window* t_window::get_modal_window()
{
	return g_modal_window;
}

VA(0x00721120, 0xf)
t_window* t_window::get_keyboard_focus()
{
	if (g_keyboard_focus == 0)
		return g_modal_window;
	return g_keyboard_focus;
}

VA(0x00721130, 0x4c)
void t_window::set_keyboard_focus()
{
	if (g_keyboard_focus.get() == this)
		return;
	if (g_keyboard_focus != 0)
		g_keyboard_focus->on_keyboard_focus_lost();
	g_keyboard_focus = this;
}

VA(0x00721180, 0x29)
void t_window::release_keyboard_focus()
{
	g_keyboard_focus = 0;
}

void t_window::on_keyboard_focus_lost()
{
}

VA(0x007211b0, 0xc8)
bool t_window::capture_mouse()
{
	if (!m_has_mouse)
		g_mouse_windows.push_back(this);
	m_has_mouse = true;
	return true;
}

VA(0x00721280, 0x51)
void t_window::release_mouse()
{
	if (!m_has_mouse)
		return;
	m_has_mouse = false;

	t_window_list::iterator window;

	for (window = g_mouse_windows.begin(); window != g_mouse_windows.end(); window++)
	{
		if (window->get() == this)
		{
			g_mouse_windows.erase(window);
			break;
		}
	}
}

VA(0x007212e0, 0x58)
t_window* t_window::get_mouse_window(t_screen_point point)
{
	if (!g_mouse_windows.empty())
		return g_mouse_windows.back();
	if (g_modal_window)
	{
		point = g_modal_window->to_client(point);
		return g_modal_window->get_child(point, false);
	}
	return 0;
}

VA(0x00721340, 0x1d1)
void t_window::set_drop_shadow(bool enabled)
{
	if (m_drop_shadow != 0)
	{
		m_drop_shadow->set_visible(enabled);
		return;
	}
	if (!enabled)
		return;

	t_screen_rect rect = get_screen_rect() + t_screen_point(k_drop_shadow_distance, k_drop_shadow_distance);

	rect = m_parent->to_client(rect);
	m_drop_shadow = new t_blend_window(t_pixel_24(0, 0, 0), k_drop_shadow_opacity, rect, m_parent);
	if (m_is_open)
		m_drop_shadow->move_before(this);
}

VA(0x00721520, 0x4a)
void t_window::set_child_cursor(t_mouse_window* cursor)
{
	m_cursor = cursor;

	t_window_list::iterator child;

	for (child = m_children.begin(); child != m_children.end(); child++)
		(*child)->set_child_cursor(cursor);
}

VA(0x00721570, 0x70)
void t_window::set_cursor(t_mouse_window* cursor, bool for_children)
{
	m_cursor = cursor;
	if (for_children)
		set_child_cursor(cursor);
	if (m_is_open)
		t_game_application::update_cursor();
}

VA(0x007215e0, 0x37)
void t_window::begin_drag(t_drag_object* object)
{
	assert(g_drag_object == 0);
	g_drag_object = object;
	t_game_application::update_cursor();
}

VA(0x00721620, 0x3f)
void t_window::cancel_drag()
{
	if (g_drag_object == 0)
		return;
	g_drag_object->close(true);
	g_drag_object = 0;
	t_game_application::update_cursor();
}

VA(0x00721660, 0x64)
bool t_window::accept_drag(t_mouse_event const& event)
{
	if (g_drag_object == 0)
		return false;

	bool result = accept_drag(g_drag_object, event);

	cancel_drag();
	return result;
}

VA(0x007216d0, 0x1e)
bool t_window::accept_drag(t_drag_object* object, t_mouse_event const& event)
{
	if (m_parent == 0)
		return false;
	return m_parent->accept_drag(object, event);
}

VA(0x007216f0, 0x4f)
void t_window::drag_event(t_mouse_event const& event)
{
	if (m_parent == 0)
		return;

	t_mouse_event parent_event = event;

	parent_event.point = m_parent->to_client(event.screen_point);
	m_parent->drag_event(parent_event);
}

VA(0x00721740, 0x17)
t_mouse_window* t_window::get_cursor(bool even_if_dragging) const
{
	if (even_if_dragging && g_drag_object != 0)
		return g_drag_object;
	return m_cursor;
}

VA(0x00721760, 0x6)
t_drag_object* t_window::get_drag_object()
{
	return g_drag_object;
}

VA(0x00721770, 0xea)
void t_window::set_size_from_children()
{
	t_window_list::iterator child = get_children_begin();
	t_screen_rect           rect;

	if (child == get_children_end())
	{
		rect = m_screen_rect;
		rect.right = rect.left;
		rect.bottom = rect.top;
	}
	else
	{
		rect = (*child)->get_screen_rect();
		child++;
		while (child != get_children_end())
		{
			rect = get_extent((*child)->get_screen_rect(), rect);
			child++;
		}
	}
	move_screen_rect(rect, false);
}

VA(0x00721860, 0x42)
bool t_window::menu_click(int item)
{
	if (!m_is_visible)
		return false;

	t_window_list::iterator child = get_children_begin();

	while (child != get_children_end())
	{
		if ((*child)->menu_click(item))
			return true;
		child++;
	}
	return false;
}

VA(0x007218b0, 0x9f)
bool t_window::key_down(t_key_event event)
{
	if (!m_is_visible)
		return false;

	t_window_list::iterator child = get_children_begin();

	while (child != get_children_end())
	{
		if ((*child)->key_down(event))
			return true;
		child++;
	}
	return false;
}

VA(0x00721950, 0x42)
bool t_window::key_press(char character)
{
	if (!m_is_visible)
		return false;

	t_window_list::iterator child = get_children_begin();

	while (child != get_children_end())
	{
		if ((*child)->key_press(character))
			return true;
		child++;
	}
	return false;
}

VA(0x007219a0, 0x9f)
bool t_window::key_up(t_key_event event)
{
	if (!m_is_visible)
		return false;

	t_window_list::iterator child = get_children_begin();

	while (child != get_children_end())
	{
		if ((*child)->key_up(event))
			return true;
		child++;
	}
	return false;
}

// Moves the window so that no part of it lies outside of its parent.
VA(0x00721a40, 0x124)
void t_window::fit_to_parent_rect()
{
	t_screen_rect rect = m_parent->to_client(m_screen_rect);
	t_screen_rect parent_rect = m_parent->get_client_rect();

	if (rect.bottom > parent_rect.bottom)
		rect += t_screen_point(0, parent_rect.bottom - rect.bottom);
	if (rect.top < 0)
		rect -= t_screen_point(0, rect.top);
	if (rect.right > parent_rect.right)
		rect += t_screen_point(parent_rect.right - rect.right, 0);
	if (rect.left < 0)
		rect -= t_screen_point(rect.left, 0);
	move(rect, true);
}
