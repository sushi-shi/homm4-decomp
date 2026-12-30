#include "precompiled.h"

#include "dialog_options_base.h"

#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "external_string.h"
#include "format_string.h"
#include "interface_help.h"
#include "key_code.h"
#include "music.h"
#include "options.h"
#include "scrollbar.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "text_window.h"
#include "toggle_button.h"

#include <limits.h>
#include <math.h>

static double const k_logarithm_of_2 = 0.69314718055994530942;

t_dialog_options_base::t_dialog_options_base(t_window* parent, t_cached_ptr<t_bitmap_group> bitmaps)
	: t_window(k_invisible, parent)
{
	t_help_block const&   help = get_help_block("options_menu");
	t_bitmap_layer const* layer;

	m_bitmaps = bitmaps;
	layer = m_bitmaps->find("background");
	m_background = new t_bitmap_layer_window(layer, t_screen_point(0, 0), this);

	t_screen_rect rect = m_background->get_client_rect();
	t_screen_rect button_rect;
	t_button*     button;

	button_rect = m_bitmaps->find("ok_button")->get_rect();
	button = new t_button(g_ok_button.get(), button_rect.top_left(), m_background, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_options_base::ok_clicked));
	set_help(button, help, "ok");
	button->add_hotkey(t_key_event(k_key_enter));

	button_rect = m_bitmaps->find("cancel_button")->get_rect();
	button = new t_button(g_cancel_button.get(), button_rect.top_left(), m_background, "");
	button->set_click_handler(bound_handler(*this, &t_dialog_options_base::cancel));
	set_help(button, help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape));

	rect += t_screen_point((parent->get_width() - rect.width()) / 2, (parent->get_height() - rect.height()) / 2);
	init(rect);
	create_scrollbars();
}

// Never called: every text of the dialog has a value beside it.
void t_dialog_options_base::create_text(char const* name, std::string text)
{
	t_screen_rect  rect;
	t_text_window* window;

	rect = m_bitmaps->find(name)->get_rect();
	window = new t_text_window(get_font(rect.height()), rect, m_background, text, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	window->set_justification(k_justify_left);
}

t_text_window* t_dialog_options_base::create_text_with_value(char const* name, std::string text, i32 value)
{
	t_text_window* window;
	t_screen_rect  rect;

	rect = m_bitmaps->find(name)->get_rect();
	window = new t_text_window(get_font(rect.height()), rect, m_background, text, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	window->set_justification(k_justify_left);

	rect = m_bitmaps->find(name)->get_rect();
	window = new t_text_window(get_font(rect.height()), rect, m_background,
                            format_string("%d", convert_speed_from_linear(value)), t_pixel_24(0, 0, 0));
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	window->set_justification(k_justify_right);
	return window;
}

void t_dialog_options_base::set_text_value(t_text_window* window, i32 value)
{
	window->set_text(format_string("%d", value));
}

i32 t_dialog_options_base::convert_speed_from_linear(i32 speed)
{
	// A sound volume of 0 comes through here too, for a text that is replaced at once. Its logarithm lies below every
	// integer, and the original's conversion gave the smallest one.
	if (speed <= 0)
		return INT_MIN;

	double position = log(speed * 0.01) * 2.0 / k_logarithm_of_2;

	if (position > 0.0)
		return position + 0.5;
	return position - 0.5;
}

i32 t_dialog_options_base::convert_speed_to_linear(i32 position)
{
	return exp(position * k_logarithm_of_2 * 0.5) * 100.0 + 0.5;
}

static t_external_string const k_text_sound("Sound.dialog");
static t_external_string const k_text_music("Music.dialog");
// Unused.
static t_external_string const k_text_animation_speed("Animation_Speed.dialog");
static t_external_string const k_text_combat("Combat.dialog");

void t_dialog_options_base::create_scrollbars()
{
	t_screen_rect                  rect;
	t_handler_2<t_scrollbar*, i32> handler;
	t_help_block const&            help = get_help_block("options_menu");
	t_scrollbar*                   scrollbar;
	i32                            position;

	m_old_sound_volume = get_sound_volume();
	m_sound_volume = m_old_sound_volume;
	rect = m_bitmaps->find("sound_volume")->get_rect();
	scrollbar = new t_scrollbar(rect.top_left(), rect.width(), m_background, 0, 100, false);
	scrollbar->set_position(get_linear_volume(m_old_sound_volume));
	handler = bound_handler(*this, &t_dialog_options_base::sound_change);
	scrollbar->set_handler(handler);
	set_help(scrollbar, help, "effects_volume");
	m_sound_text = create_text_with_value("sound_text", k_text_sound, m_old_sound_volume);
	set_text_value(m_sound_text, get_linear_volume(m_old_sound_volume));

	m_old_music_volume = get_music_volume();
	rect = m_bitmaps->find("music_volume")->get_rect();
	scrollbar = new t_scrollbar(rect.top_left(), rect.width(), m_background, 0, 100, false);
	scrollbar->set_position(get_linear_volume(m_old_music_volume));
	handler = bound_handler(*this, &t_dialog_options_base::music_change);
	scrollbar->set_handler(handler);
	set_help(scrollbar, help, "music_volume");
	m_music_text = create_text_with_value("music_text", k_text_music, m_old_music_volume);
	set_text_value(m_music_text, get_linear_volume(m_old_music_volume));

	m_combat_speed = get_combat_animation_speed();
	m_combat_speed_text = create_text_with_value("combat_speed_text", k_text_combat, m_combat_speed);
	rect = m_bitmaps->find("combat_animation_speed")->get_rect();
	scrollbar = new t_scrollbar(rect.top_left(), rect.width(), m_background, k_min_speed_position,
                             k_max_speed_position, false);
	position = convert_speed_from_linear(m_combat_speed);
	scrollbar->set_position(position);
	handler = bound_handler(*this, &t_dialog_options_base::combat_speed_change);
	scrollbar->set_handler(handler);
	set_help(scrollbar, help, "combat_speed");
}

void t_dialog_options_base::sound_change(t_scrollbar* scrollbar, i32 position)
{
	set_sound_volume(get_millibel_volume(position));
	set_text_value(m_sound_text, position);
	m_sound_volume = position;
}

void t_dialog_options_base::music_change(t_scrollbar* scrollbar, i32 position)
{
	set_music_volume(get_millibel_volume(position));
	set_text_value(m_music_text, position);
}

void t_dialog_options_base::combat_speed_change(t_scrollbar* scrollbar, i32 position)
{
	m_combat_speed = convert_speed_to_linear(position);
	set_text_value(m_combat_speed_text, position);
}

void t_dialog_options_base::cancel(t_button* button)
{
	m_modal_result = k_result_cancel;
	set_sound_volume(m_old_sound_volume);
	set_music_volume(m_old_music_volume);
	close();
}

void t_dialog_options_base::ok_clicked(t_button* button)
{
	m_modal_result = k_result_ok;
	set_combat_animation_speed(m_combat_speed);
	close();
}

t_toggle_button* t_dialog_options_base::add_checkbox(std::string const& name, t_handler_1<t_button*> handler,
                                                     bool pressed, std::string const& text, t_help_block const* help)
{
	t_toggle_button* button;
	t_text_window*   window;
	t_screen_rect    rect;

	rect = m_bitmaps->find(name + "_checkbox")->get_rect();
	button = new t_toggle_button(g_checkbox.get(), rect.top_left(), m_background, false, "");
	button->set_pressed(pressed);
	button->set_click_handler(handler);

	rect = m_bitmaps->find(name + "_text")->get_rect();
	window = new t_text_window(get_font(rect.height()), rect, m_background, text, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	if (help != NULL)
	{
		set_help(button, *help, name);
		set_help(window, *help, name);
	}
	return button;
}
