#include "precompiled.h"

#include "adventure_map.h"
#include "adventure_frame.h"
#include "adventure_map_window.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "convert_16_bit.h"
#include "dialog_teleporter_entrance.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "mini_map_marker_window.h"
#include "paint_surface.h"
#include "scrollbar.h"
#include "standard_fonts.h"
#include "text_window.h"

#include <stdio.h>

namespace
{
t_bitmap_group_cache k_teleporter_bitmaps("dialog.teleporter");
t_bitmap_group_cache k_teleporter_icons("icons.teleporter"); // Dead in retail (never used)
} // namespace

int const k_exits_shown = 3;

// What run_modal() returns; the names are ours. Nobody asks for it, all callers take the exit.
enum
{
	k_result_cancel,
	k_result_ok
};

VA(0x006f82e0, 0xcc)
t_mini_map_marker_window::t_mini_map_marker_window(t_abstract_adventure_map const& adventure_map, t_screen_rect const& rect,
                                                   t_adventure_map_window* adventure_map_window, t_window* parent)
	: t_window(k_opaque, parent), t_mini_map_renderer(adventure_map, adventure_map_window->get_frame()->get_team_view()),
	  m_adventure_map_window(adventure_map_window)
{
	init(rect);
	resize(rect.size());
	m_dragging = false;
}

void t_mini_map_marker_window::paint(t_paint_surface& surface)
{
	update(surface.get_rect());
	surface.draw_direct(t_screen_point(0, 0), *m_back_buffer, m_back_buffer->get_rect());
}

VA(0x006f8490, 0x1b1)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_mini_map_marker_window::create_back_buffer(t_screen_point const& size)
{
	m_back_buffer = new t_dib_section<unsigned short>(size.x, size.y, g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask);
	return m_back_buffer;
}

void t_mini_map_marker_window::on_rect_dirtied(t_screen_rect const& rect)
{
	invalidate(rect);
}

VA(0x006f8650, 0x36)
void t_mini_map_marker_window::on_size_change(t_screen_rect const& rect)
{
	resize(rect.size());
}

void t_mini_map_marker_window::on_view_level_changed(int level)
{
}

void t_mini_map_marker_window::on_view_resized(t_screen_point const& size)
{
}

// Dead in retail (never called): nobody drags the view in this window.
void t_mini_map_marker_window::center_view(t_screen_point point)
{
	if (!m_dragging)
		return;

	t_screen_point map_view_size = get_adventure_map().get_view_size();
	t_screen_point mini_view_size = get_view_size();

	point.x = point.x * map_view_size.x / mini_view_size.x;
	point.y = point.y * map_view_size.y / mini_view_size.y;
	m_adventure_map_window->center_view(point);
}

VA(0x006f8690, 0x16b)
t_dialog_teleporter_entrance::t_dialog_teleporter_entrance(t_adventure_frame* frame)
	: t_window(k_invisible, frame), t_adventure_frame_listener(frame)
{
}

VA(0x006f89e0, 0x1706)
void t_dialog_teleporter_entrance::init_dialog(t_level_map_point_2d_list exits, std::vector<std::string> names, int selected,
                                               std::string const& title, std::string const& text)
{
	t_screen_point          offset(0, 0);
	t_bitmap_layer*         layer = NULL;
	t_screen_point          point;
	t_screen_point          position;
	t_screen_rect           rect;
	t_text_window*          text_window;
	char                    name[128]; // of the function: in the debug build the locals behind it lie far
	t_button*               button;
	t_window*               window;
	t_adventure_map*        map = m_frame->get_map();
	t_adventure_map_window* map_window = map->get_map_window(); // Dead in retail (never used)
	t_help_block const&     help = get_help_block("shared");

	m_first_exit = 0;
	if (exits.size() == 0)
	{
		m_selected_map = k_no_exit;
		return;
	}
	if (exits.size() == 1)
	{
		m_selected_map = selected;
		m_modal_result = k_result_ok;
		return;
	}
	m_selected_map = 0;
	m_names = names;

	t_screen_point text_origin(0, 0);
	t_screen_point origin(0, 0);

	m_bitmaps = k_teleporter_bitmaps.get();
	layer = m_bitmaps->find("background");
	window = new t_bitmap_layer_window(layer, offset, this);
	layer = m_bitmaps->find("text_scroll");
	window = new t_bitmap_layer_window(layer, offset, this);
	layer = m_bitmaps->find("title_scroll");
	window = new t_bitmap_layer_window(layer, offset, this);

	m_frame_layer = m_bitmaps->find("mini_map_frame");
	rect = m_frame_layer->get_rect();
	position = rect.top_left();
	m_frame_window = new t_bitmap_layer_window(m_frame_layer, origin, this);
	rect = m_bitmaps->find("mini_map_1")->get_rect();
	offset = position - rect.top_left();

	rect = m_bitmaps->find("ok_button")->get_rect();
	button = new t_button(g_ok_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_teleporter_entrance::ok_click));
	set_help(button, help, "accept");
	button->add_hotkey(t_key_event(k_key_enter));

	rect = m_bitmaps->find("cancel_button")->get_rect();
	button = new t_button(g_cancel_button.get(), rect.top_left(), this, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_teleporter_entrance::close_click));
	set_help(button, help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape));

	m_marker_layer = m_bitmaps->find("marker");
	rect = m_marker_layer->get_rect();
	m_marker_layer->offset(-rect.top_left());

	if (exits.size() > k_exits_shown)
	{
		t_handler_2<t_scrollbar*, int> handler; // Dead in retail (never used)

		rect = m_bitmaps->find("slide_bar")->get_rect();
		m_scrollbar = new t_scrollbar(rect.top_left(), rect.height(), this, 0, 0, true);
		m_scrollbar->set_handler(bound_handler(*this, &t_dialog_teleporter_entrance::map_scrollbar_move));
		m_scrollbar->set_position(0);
		m_scrollbar->set_limits(0, exits.size() < k_exits_shown ? 0 : exits.size() - k_exits_shown);
	}

	t_screen_point            view_size(map->get_view_size()); // Dead in retail (never read)
	t_mini_map_marker_window* mini_map;

	m_frame_positions.clear();
	m_buttons.clear();
	for (int i = 0; i < k_exits_shown; i++)
	{
		sprintf(name, "mini_map_%d", i + 1);
		rect = m_bitmaps->find(name)->get_rect();
		point = rect.top_left();
		point += offset;
		m_frame_positions.push_back(point);

		t_button* map_button = new t_button(rect.top_left(), this);

		m_buttons.push_back(map_button);
		rect -= rect.top_left();
		mini_map = new t_mini_map_marker_window(*map, rect, m_frame->get_map_window(), map_button);
		m_maps.push_back(mini_map);
		window = new t_bitmap_layer_window(m_marker_layer, t_screen_point(0, 0), mini_map);
		m_markers.push_back(window);
		map_button->enable(true);
		map_button->update_size();
		map_button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_dialog_teleporter_entrance::map_clicked), i));

		sprintf(name, "name_%d", i + 1);
		rect = m_bitmaps->find(name)->get_rect();
		text_window = new t_text_window(get_font(22), rect, this, format_string(""), t_pixel_24(0, 0, 0));
		text_window->set_center_horizontal();
		text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
		m_name_windows.push_back(text_window);
	}

	m_marker_positions.clear();
	m_levels.clear();

	t_level_map_point_2d_list::iterator exit_point;

	for (exit_point = exits.begin(); exit_point != exits.end(); exit_point++)
	{
		t_level_map_point_2d exit_position = *exit_point;

		m_levels.push_back(exit_position.level);
		rect = mini_map->get_tile_rect(exit_position);
		m_marker_positions.push_back(rect.top_left());
	}
	show_exits(m_first_exit);

	rect = m_bitmaps->find("title")->get_rect() + text_origin;
	text_window = new t_text_window(get_font(22), rect, this, title, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	rect = m_bitmaps->find("text")->get_rect() + text_origin;
	text_window = new t_text_window(get_font(20), rect, this, text, t_pixel_24(0, 0, 0));
	text_window->set_center_horizontal();
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));

	t_screen_rect parent_rect = get_parent()->get_client_rect();

	rect = m_bitmaps->get_rect();
	rect += (parent_rect.size() - rect.size()) / 2;
	init(rect);
}

VA(0x006fa0f0, 0x1ec)
void t_dialog_teleporter_entrance::show_exits(int first)
{
	int i = 0;

	m_first_exit = first;
	do
	{
		t_screen_point position = m_marker_positions[first];

		m_markers[i]->move(position);
		m_buttons[i]->enable(true);
		m_buttons[i]->set_visible(true);
		m_name_windows[i]->set_text(m_names[first]);
		m_maps[i]->set_view_level(m_levels[first]);
		i++;
		first++;
	} while (i < k_exits_shown && i != m_marker_positions.size());
	if (i < k_exits_shown)
	{
		m_buttons[i]->enable(false);
		m_buttons[i]->set_visible(false);
		m_name_windows[i]->set_text("");
	}
}

VA(0x006fa2e0, 0x13)
void t_dialog_teleporter_entrance::map_scrollbar_move(t_scrollbar* scrollbar, int position)
{
	m_first_exit = position;
	show_exits(m_first_exit);
}

// Retail bug: after a cancel this is k_no_exit only while the first exits are shown. Otherwise it
// is the exit before the first one shown, and the army is sent there.
VA(0x006fa300, 0xf)
int t_dialog_teleporter_entrance::get_selected_exit()
{
	return m_first_exit + m_selected_map;
}

void t_dialog_teleporter_entrance::left_button_down(t_mouse_event const& event)
{
}

VA(0x006fa310, 0x2d)
void t_dialog_teleporter_entrance::map_clicked(t_button* button, int index)
{
	m_frame_window->move(m_frame_positions[index]);
	m_selected_map = index;
}

void t_dialog_teleporter_entrance::ok_click(t_button* button)
{
	m_modal_result = k_result_ok;
	close();
}

VA(0x006fa340, 0x1b)
void t_dialog_teleporter_entrance::close_click(t_button* button)
{
	m_selected_map = k_no_exit;
	m_modal_result = k_result_cancel;
	close();
}

VA(0x006fa360, 0x26)
void t_dialog_teleporter_entrance::close_dialog()
{
	if (is_open())
		close_click(NULL);
}
