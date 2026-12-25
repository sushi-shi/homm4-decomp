#include "precompiled.h"
#include "dialog_caravan_initial.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "external_string.h"
#include "font.h"
#include "handler.h"
#include "interface_help.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "town_window.h"

#include "va.h"

DATA(0x00ab8a48)
static t_external_string const k_hotkey_create("create.hot_keys");
DATA(0x00ab8a30)
static t_external_string const k_hotkey_view("view.hot_keys");
DATA(0x00ab8a18)
static t_external_string const k_hotkey_arrived("arrived.hot_keys");
DATA(0x00ab8a00)
static t_external_string const k_text_title("caravan_initial.title");
DATA(0x00ab89e8)
static t_external_string const k_text_question("caravan_initial.text");
DATA(0x00ab89d0)
static t_external_string const k_text_create("caravan_initial.create_text");
DATA(0x00ab89b8)
static t_external_string const k_text_view("caravan_initial.view_text");
DATA(0x00ab89a0)
static t_external_string const k_text_arrived("caravan_initial.arrived_text");
DATA(0x00ab8998)
static t_bitmap_group_cache k_initial_bitmaps("dialog.caravan_initial");

static int const k_text_font_size = 18; // of all texts but the title

VA(0x00693a90, 0x119a)
t_dialog_caravan_initial::t_dialog_caravan_initial(t_town_window* town_window, t_town* town)
	: t_window(k_invisible, town_window), t_adventure_frame_listener(town_window->get_adventure_frame()), m_town(town)
{
	t_help_block const& help = get_help_block("caravan_initial");

	m_bitmaps = k_initial_bitmaps.get(0);

	t_bitmap_layer* layer = m_bitmaps->find("background");
	t_window*       background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this, true);
	t_text_window*  text_window;

	layer = m_bitmaps->find("title");
	text_window = new t_text_window(get_font(20), layer->get_rect(), background, k_text_title, t_pixel_24(0, 0, 0), false,
	                                false);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	layer = m_bitmaps->find("text");
	text_window = new t_text_window(get_font(k_text_font_size), layer->get_rect(), background, k_text_question, t_pixel_24(0, 0, 0),
	                                false, false);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	layer = m_bitmaps->find("create_text");
	text_window = new t_text_window(get_font(k_text_font_size), layer->get_rect(), background, k_text_create, t_pixel_24(0, 0, 0),
	                                false, false);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	layer = m_bitmaps->find("view_text");
	text_window = new t_text_window(get_font(k_text_font_size), layer->get_rect(), background, k_text_view, t_pixel_24(0, 0, 0), false,
	                                false);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);
	layer = m_bitmaps->find("arrived_text");
	text_window = new t_text_window(get_font(k_text_font_size), layer->get_rect(), background, k_text_arrived, t_pixel_24(0, 0, 0),
	                                false, false);
	text_window->set_drop_shadow(false, t_pixel_24(0, 0, 0));
	text_window->set_justification(k_justify_center);

	t_button* button;

	button = create_button(m_bitmaps, "create", background, t_screen_point(0, 0));
	button->set_click_handler(
		add_2nd_argument(bound_handler(*this, &t_dialog_caravan_initial::on_button), k_result_create));
	set_help(button, help, "create");
	button->add_hotkey(t_key_event(k_hotkey_create.c_str()[0], 0));
	button = create_button(m_bitmaps, "view", background, t_screen_point(0, 0));
	button->set_click_handler(add_2nd_argument(bound_handler(*this, &t_dialog_caravan_initial::on_button), k_result_view));
	set_help(button, help, "view");
	button->add_hotkey(t_key_event(k_hotkey_view.c_str()[0], 0));
	button = create_button(m_bitmaps, "arrived", background, t_screen_point(0, 0));
	button->set_click_handler(
		add_2nd_argument(bound_handler(*this, &t_dialog_caravan_initial::on_button), k_result_arrived));
	set_help(button, help, "arrived");
	button->add_hotkey(t_key_event(k_hotkey_arrived.c_str()[0], 0));
	layer = m_bitmaps->find("close_button");
	button = new t_button(k_close_button.get(0), layer->get_rect().top_left(), background, "");
	button->set_click_handler(
		add_2nd_argument(bound_handler(*this, &t_dialog_caravan_initial::on_button), k_result_close));
	button->add_hotkey(t_key_event(k_key_escape, 0));

	t_screen_rect rect = m_bitmaps->get_rect();

	rect += (town_window->get_client_rect().size() - rect.size()) / 2;
	init(rect);
}

void t_dialog_caravan_initial::close_dialog()
{
	if (is_open())
	{
		m_modal_result = k_result_close;
		close(true);
	}
}

void t_dialog_caravan_initial::on_button(t_button* button, t_result result)
{
	m_modal_result = result;
	close(true);
}
