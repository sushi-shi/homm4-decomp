#include "precompiled.h"

#include "split_creatures_dialog.h"

#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "combat_model_window.h"
#include "creature_traits.h"
#include "external_string.h"
#include "format_string.h"
#include "interface_help.h"
#include "main_window.h"
#include "replace_keywords.h"
#include "scrollbar.h"
#include "standard_fonts.h"
#include "text_window.h"

DATA_AT(0x00acebf0)
static t_bitmap_group_cache const k_bitmaps("dialog.split_creatures");
DATA_AT(0x00acebd8)
static t_external_string const k_text_split_creatures("split_creatures.dialog");

VA(0x00872ef0, 0xe48)
t_split_creatures_dialog::t_split_creatures_dialog(t_creature_type type, int source_count, int dest_count,
                                                   t_adventure_frame* frame, int source_minimum, int dest_minimum)
	: t_dialog_box(NULL), t_adventure_frame_listener(frame)
{
	m_creature_type = type;
	m_dest_count = dest_count;
	m_total = source_count + dest_count;
	m_dest_minimum = dest_minimum;
	m_dest_maximum = m_total - source_minimum;
	m_can_be_interrupted = false;
	if (m_dest_maximum < m_dest_minimum)
		m_dest_maximum = m_dest_minimum;
	m_bitmaps = k_bitmaps.get();
	if (m_dest_count < m_dest_minimum)
		m_dest_count = m_dest_minimum;
	else if (m_dest_count > m_dest_maximum)
		m_dest_count = m_dest_maximum;

	t_screen_rect          rect;
	t_bitmap_layer const*  layer = m_bitmaps->find("background");
	// This dialog keeps the windows.
	//
	// Evidence: the frame of the debug build has room for one pointer only for the background, the
	// two models and the parent below.
	t_window*              window = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);
	std::string            text;

	text = replace_keywords(k_text_split_creatures, "%creatures", get_traits(type).plural_name);
	add_text(text, "title");

	rect = m_bitmaps->find("left_box")->get_rect();
	window = new t_combat_model_window(rect, this, type);
	rect = m_bitmaps->find("right_box")->get_rect();
	window = new t_combat_model_window(rect, this, type);
	m_source_text = add_text(format_string("%i", m_total - m_dest_count), "source_number");
	m_dest_text = add_text(format_string("%i", m_dest_count), "dest_number");

	layer = m_bitmaps->find("scrollbar");
	rect = layer->get_rect();
	m_scrollbar = new t_scrollbar(rect.top_left(), rect.width(), this, m_dest_minimum, m_dest_maximum, false);
	m_scrollbar->set_position(m_dest_count);
	m_scrollbar->set_page_size((m_dest_maximum - m_dest_minimum + 4) / 5);
	m_scrollbar->set_handler(bound_handler(*this, &t_split_creatures_dialog::slider_change));

	t_help_block const& help = get_help_block("shared");
	t_button*           button;

	layer = m_bitmaps->find("ok_button");
	button = new t_button(g_ok_button.get(), layer->get_rect().top_left(), this, "");
	set_help(button, help, "ok");
	add_close_button(button, k_result_ok);

	layer = m_bitmaps->find("cancel_button");
	button = new t_button(g_cancel_button.get(), layer->get_rect().top_left(), this, "");
	set_help(button, help, "cancel");
	add_close_button(button, k_result_cancel);

	// The dialog opens above the mouse, but inside of its parent.
	window = get_parent();

	t_screen_rect  frame_rect = m_bitmaps->find("frame")->get_rect();
	t_screen_point position = get_mouse_position(window);

	position.y -= frame_rect.height();
	position.x -= frame_rect.width() / 2;
	if (position.x < 0)
		position.x = 0;
	if (position.x + frame_rect.width() > window->get_width())
		position.x = window->get_width() - frame_rect.width();
	if (position.y < 0)
		position.y = 0;
	if (position.y + frame_rect.height() > window->get_height())
		position.y = window->get_height() - frame_rect.height();
	frame_rect += position - frame_rect.top_left();
	init(frame_rect);
}

VA(0x00873eb0, 0x1f3)
t_text_window* t_split_creatures_dialog::add_text(std::string const& text, std::string const& layer_name)
{
	t_screen_rect         rect;
	t_cached_ptr<t_font>  font;
	t_bitmap_layer const* layer = m_bitmaps->find(layer_name);

	rect = layer->get_rect();
	font = get_font(rect.height());

	t_text_window* window = new t_text_window(font, rect, this, text, t_pixel_24(0, 0, 0));

	window->set_center_horizontal();
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	return window;
}

VA(0x008740b0, 0x101)
void t_split_creatures_dialog::slider_change(t_scrollbar* scrollbar, int position)
{
	if (m_dest_count == position)
		return;
	m_dest_count = position;
	m_source_text->set_text(format_string("%i", m_total - m_dest_count));
	m_dest_text->set_text(format_string("%i", m_dest_count));
}

VA(0x008741c0, 0x29)
void t_split_creatures_dialog::close_dialog()
{
	if (is_open() && m_can_be_interrupted)
	{
		m_modal_result = k_result_cancel;
		close();
	}
}
