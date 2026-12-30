#include "precompiled.h"

#include "options_dialog.h"

#include "bitmap_group_cache.h"
#include "button.h"
#include "configuration.h"
#include "external_string.h"
#include "font.h"
#include "interface_help.h"
#include "main_window.h"
#include "options.h"
#include "screen_resolution.h"
#include "scrollbar.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "toggle_button.h"

DATA_AT(0x00ac12a8)
t_external_string const k_text_ok("Ok");

DATA_AT(0x00ac12a0)
static t_bitmap_group_cache const k_options_bitmaps("dialog.options");

namespace
{
	DATA_AT(0x00ac1288)
	t_external_string const k_text_screen_resolution("screen_resolution");
	DATA_AT(0x00ac1270)
	t_external_string const k_text_full_screen("full_screen");
	DATA_AT(0x00ac1258)
	t_external_string const k_text_quick_combat("options_quick_combat.misc");
	DATA_AT(0x00ac1240)
	t_external_string const k_text_show_coordinates("options_show_coordinates.misc");
	DATA_AT(0x00ac1228)
	t_external_string const k_text_move_army_reminder("options_army_reminder.misc");
	DATA_AT(0x00ac1210)
	t_external_string const k_text_movement_path("options_movement_path.misc");
	DATA_AT(0x00ac11f8)
	t_external_string const k_text_options_title("options_title.misc");
	DATA_AT(0x00ac11e0)
	t_external_string const k_text_right_options("options_right_options.misc");
	DATA_AT(0x00ac11c8)
	t_external_string const k_text_show_adventure_animations("options_adventure_animations.misc");
}

static int const k_enemy_speed_off = 800; // the end of the scroll bar: the moves of others are not shown

VA(0x007ca0d0, 0x539)
t_options_dialog::t_options_dialog(t_window* parent)
	: t_dialog_options_base(parent, k_options_bitmaps.get())
{
	t_screen_rect  rect;
	t_screen_point position(0, 0); // Dead in retail (never read)
	t_text_window* window;

	m_resolution = t_window::get_main_window()->get_width();
	m_quick_combat = use_quick_combat();
	m_show_coordinates = show_adventure_coordinates();
	m_move_army_reminder = army_movement_reminder();
	m_show_move_path = show_move_path();
	m_show_adventure_animations = show_adventure_animations();

	rect = m_bitmaps->find("title")->get_rect();
	window = new t_text_window(get_font(rect.height()), rect, m_background, k_text_options_title, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	window->set_center_horizontal();

	rect = m_bitmaps->find("resolution_text")->get_rect();
	window = new t_text_window(get_font(rect.height()), rect, m_background, k_text_screen_resolution, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	window->set_center_horizontal();

	rect = m_bitmaps->find("options")->get_rect();
	window = new t_text_window(get_font(rect.height()), rect, m_background, k_text_right_options, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	window->set_center_horizontal();

	create_checkboxes();
	create_scrollbars();
}

VA(0x007ca710, 0xdc0)
void t_options_dialog::create_checkboxes()
{
	t_screen_rect          rect; // Dead in retail (never used)
	t_handler_1<t_button*> handler;
	t_help_block const&    help = get_help_block("options_menu");
	t_toggle_button*       button;

	handler = add_2nd_argument(bound_handler(*this, &t_options_dialog::resolution_clicked), k_low_resolution_width);
	button = add_checkbox("800", handler, m_resolution == k_low_resolution_width, "800 x 600");
	m_resolution_buttons.add(button);
	set_help(button, help, "800_600");
	button->enable(g_game_graphics_modes[k_low_resolution].is_available);

	handler = add_2nd_argument(bound_handler(*this, &t_options_dialog::resolution_clicked), k_medium_resolution_width);
	button = add_checkbox("1024", handler, m_resolution == k_medium_resolution_width, "1024 x 768");
	m_resolution_buttons.add(button);
	set_help(button, help, "1024_768");
	button->enable(g_game_graphics_modes[k_medium_resolution].is_available);

	handler = add_2nd_argument(bound_handler(*this, &t_options_dialog::resolution_clicked), k_high_resolution_width);
	button = add_checkbox("1280", handler, m_resolution == k_high_resolution_width, "1280 x 1024");
	set_help(button, help, "1280_1024");
	m_resolution_buttons.add(button);
	button->enable(g_game_graphics_modes[k_high_resolution].is_available);

	m_full_screen = in_full_screen_mode();
	handler = bound_handler(*this, &t_options_dialog::full_screen_clicked);
	button = add_checkbox("full_screen", handler, m_full_screen, k_text_full_screen);
	set_help(button, help, "full_screen");

	handler = bound_handler(*this, &t_options_dialog::quick_combat_clicked);
	button = add_checkbox("quick_combat", handler, m_quick_combat, k_text_quick_combat);
	set_help(button, help, "quick_combat");

	handler = bound_handler(*this, &t_options_dialog::coordinates_clicked);
	button = add_checkbox("coordinates", handler, m_show_coordinates, k_text_show_coordinates);
	set_help(button, help, "coordinates");

	handler = bound_handler(*this, &t_options_dialog::move_army_reminder_clicked);
	button = add_checkbox("army_reminder", handler, m_move_army_reminder, k_text_move_army_reminder);
	set_help(button, help, "show_army_reminder");

	handler = bound_handler(*this, &t_options_dialog::show_move_path_clicked);
	button = add_checkbox("movement_path", handler, m_show_move_path, k_text_movement_path);
	set_help(button, help, "show_movement_path");

	handler = bound_handler(*this, &t_options_dialog::adventure_animations_clicked);
	button = add_checkbox("animation", handler, m_show_adventure_animations, k_text_show_adventure_animations);
	set_help(button, help, "animation");
}

DATA_AT(0x00ac11b0)
static t_external_string const k_text_your_armies("Your_armies.options");
DATA_AT(0x00ac1198)
static t_external_string const k_text_other_armies("Other_armies.options");
DATA_AT(0x00ac1180)
static t_external_string const k_text_speed_off("speed_off.options");

VA(0x007cb800, 0x4d4)
void t_options_dialog::create_scrollbars()
{
	t_screen_rect                  rect;
	t_handler_2<t_scrollbar*, int> handler;
	t_help_block const&            help = get_help_block("options_menu");
	t_scrollbar*                   scrollbar;

	m_army_speed = get_army_animation_speed();
	m_army_speed_text = create_text_with_value("army_speed_text", k_text_your_armies, m_army_speed);
	rect = m_bitmaps->find("army_animation_speed")->get_rect();
	scrollbar = new t_scrollbar(rect.top_left(), rect.width(), m_background, k_min_speed_position,
	                            k_max_speed_position, false);
	scrollbar->set_position(convert_speed_from_linear(m_army_speed));
	handler = bound_handler(*this, &t_options_dialog::army_speed_change);
	scrollbar->set_handler(handler);
	set_help(scrollbar, help, "army_speed");

	m_enemy_speed = get_enemy_animation_speed();
	m_enemy_speed_text = create_text_with_value("enemy_speed_text", k_text_other_armies, m_enemy_speed);
	if (m_enemy_speed == k_enemy_speed_off)
		m_enemy_speed_text->set_text(k_text_speed_off);
	rect = m_bitmaps->find("enemy_animation_speed")->get_rect();
	scrollbar = new t_scrollbar(rect.top_left(), rect.width(), m_background, k_min_speed_position,
	                            k_max_speed_position, false);
	scrollbar->set_position(convert_speed_from_linear(m_enemy_speed));
	handler = bound_handler(*this, &t_options_dialog::enemy_speed_change);
	scrollbar->set_handler(handler);
	set_help(scrollbar, help, "enemy_speed");
}

VA(0x007cbce0, 0x14)
void t_options_dialog::adventure_animations_clicked(t_button* button)
{
	m_show_adventure_animations = !m_show_adventure_animations;
}

VA(0x007cbd00, 0x14)
void t_options_dialog::full_screen_clicked(t_button* button)
{
	m_full_screen = !m_full_screen;
}

VA(0x007cbd20, 0x13)
void t_options_dialog::quick_combat_clicked(t_button* button)
{
	m_quick_combat = button->is_pressed();
}

VA(0x007cbd40, 0x13)
void t_options_dialog::coordinates_clicked(t_button* button)
{
	m_show_coordinates = button->is_pressed();
}

VA(0x007cbd60, 0x13)
void t_options_dialog::move_army_reminder_clicked(t_button* button)
{
	m_move_army_reminder = button->is_pressed();
}

VA(0x007cbd80, 0x13)
void t_options_dialog::show_move_path_clicked(t_button* button)
{
	m_show_move_path = button->is_pressed();
}

VA(0x007cbda0, 0xd)
void t_options_dialog::resolution_clicked(t_button* button, int width)
{
	m_resolution = width;
}

VA(0x007cbdb0, 0x28)
void t_options_dialog::army_speed_change(t_scrollbar* scrollbar, int position)
{
	m_army_speed = convert_speed_to_linear(position);
	set_text_value(m_army_speed_text, position);
}

VA(0x007cbde0, 0x5c)
void t_options_dialog::enemy_speed_change(t_scrollbar* scrollbar, int position)
{
	m_enemy_speed = convert_speed_to_linear(position);
	if (position < scrollbar->get_max_value())
		set_text_value(m_enemy_speed_text, position);
	else
		m_enemy_speed_text->set_text(k_text_speed_off);
}

VA(0x007cbe40, 0xa5)
void t_options_dialog::ok_clicked(t_button* button)
{
	set_army_animation_speed(m_army_speed);
	set_enemy_animation_speed(m_enemy_speed);
	set_show_enemy_moves(m_enemy_speed < k_enemy_speed_off);
	set_quick_combat(m_quick_combat);
	set_config_value("resolution", m_resolution);
	set_config_value("full_screen", m_full_screen);
	set_show_adventure_animations(m_show_adventure_animations);
	set_show_adventure_coordinates(m_show_coordinates);
	set_show_move_path(m_show_move_path);
	set_army_movement_reminder(m_move_army_reminder);
	t_dialog_options_base::ok_clicked(button);
}
