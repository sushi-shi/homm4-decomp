#include "precompiled.h"

#include "new_game_details.h"

#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button_cache.h"
#include "external_string.h"
#include "font.h"
#include "interface_help.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "toggle_button.h"

#include "va.h"

extern t_bitmap_group_cache const k_new_map_bitmaps;
extern t_external_string const    k_text_cancel_button;
extern t_external_string const    k_text_ok;

DATA(0x00ac0330)
static t_bitmap_group_cache const k_bitmaps("new_game_details");
DATA(0x00ac0318)
static t_external_string const k_text_title("details_title");
DATA(0x00ac0300)
static t_external_string const k_text_size("size");
DATA(0x00ac02e8)
static t_external_string const k_text_difficulty("difficulty");
DATA(0x00ac02d0)
static t_external_string const k_text_players("players");
DATA(0x00ac02b8)
static t_external_string const k_text_human_players("human_players");
DATA(0x00ac02a0)
static t_external_string const k_text_allies("allies");
// Dead in retail (never used):
DATA(0x00ac0288)
static t_external_string const k_text_victory_conditions("victory_conditions");
// Dead in retail (never used):
DATA(0x00ac0270)
static t_external_string const k_text_loss_conditions("loss_conditions");
DATA(0x00ac0258)
static t_external_string const k_text_map_type("map_type.misc");

VA(0x007ae290, 0x946)
t_new_game_details_dialog::t_new_game_details_dialog(bool show_size, bool show_difficulty, bool show_players,
                                                     bool show_human_players, bool show_allies, bool show_map_type,
                                                     t_window* parent)
	: t_dialog_box(parent)
{
	t_cached_ptr<t_bitmap_group> bitmaps = k_bitmaps.get();

	m_icons = k_new_map_bitmaps.get();

	t_screen_rect window_rect = bitmaps->find("window_size")->get_rect();
	t_screen_rect rect;

	m_show_size = show_size;
	m_show_difficulty = show_difficulty;
	m_show_players = show_players;
	m_show_human_players = show_human_players;
	m_show_allies = show_allies;
	m_show_map_type = show_map_type;

	rect = bitmaps->find("title_text")->get_rect();

	t_text_window* text_window = new t_text_window(get_font(rect.height()), rect, this, k_text_title,
	                                               t_pixel_24(0, 0, 0), false, false);

	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	add_item("size", &m_show_size, k_text_size, bitmaps.get());
	add_item("difficulty", &m_show_difficulty, k_text_difficulty, bitmaps.get());
	add_item("players", &m_show_players, k_text_players, bitmaps.get());
	add_item("humans", &m_show_human_players, k_text_human_players, bitmaps.get());
	add_item("allies", &m_show_allies, k_text_allies, bitmaps.get());
	add_item("map_type", &m_show_map_type, k_text_map_type, bitmaps.get());

	t_help_block const& help = get_help_block("map_details");
	t_button*           button;

	rect = bitmaps->find("ok")->get_rect();
	button = new t_button(g_large_button.get(), rect.top_left(), this, k_text_ok);
	add_close_button(button, 1);
	set_help(button, help, "ok");
	rect = bitmaps->find("cancel")->get_rect();
	button = new t_button(g_large_button.get(), rect.top_left(), this, k_text_cancel_button);
	add_close_button(button, 0);
	set_help(button, help, "cancel");
	window_rect += t_screen_point((get_parent()->get_width() - window_rect.width()) / 2,
	                              (get_parent()->get_height() - window_rect.height()) / 2);
	init(window_rect);
}

VA(0x007aecf0, 0x613)
void t_new_game_details_dialog::add_item(std::string const& name, bool* flag, std::string const& text,
                                         t_bitmap_group* layout)
{
	t_screen_rect       rect;
	t_help_block const& help = get_help_block("map_details");

	rect = layout->find((name + "_icon").c_str())->get_rect();

	t_bitmap_layer const* layer = m_icons->find((name + "_released").c_str());
	t_window*             window = new t_bitmap_layer_window(
        layer, rect.top_left() - layer->get_rect().top_left(), this, true);

	set_help(window, help, name);
	rect = layout->find((name + "_checkbox").c_str())->get_rect();

	t_toggle_button* button = new t_toggle_button(g_checkbox.get(), rect.top_left(), this, false, "");

	button->set_pressed(*flag);
	button->set_click_handler(
		add_2nd_argument(bound_handler(*this, &t_new_game_details_dialog::button_clicked), flag));
	set_help(button, help, name);
	rect = layout->find((name + "_text").c_str())->get_rect();

	t_text_window* text_window
		= new t_text_window(get_font(rect.height()), rect, this, text, t_pixel_24(0, 0, 0), false, false);

	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	set_help(text_window, help, name);
}

VA(0x007af310, 0x13)
void t_new_game_details_dialog::button_clicked(t_button* button, bool* flag)
{
	*flag = button->is_pressed();
}
