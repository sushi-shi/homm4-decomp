// The start of the game: the resource files, the main window, the first films and the main menu.
#include "precompiled.h"

#include "abstract_bitmap.h"
#include "adventure_frame.h"
#include "adventure_map.h"
#include "animated_window.h"
#include "animation_cache.h"
#include "button_cache.h"
#include "cheat_commands.h"
#include "configuration.h"
#include "convert_16_bit.h"
#include "counted_ptr.h"
#include "dialog_cinematic.h"
#include "expansion_version.h"
#include "external_string.h"
#include "idle_processor.h"
#include "installed_expansion.h"
#include "main_menu.h"
#include "main_window.h"
#include "memory_manager.h"
#include "menu_commands.h"
#include "mouse_window.h"
#include "music.h"
#include "options.h"
#include "paint_surface.h"
#include "pointer_cache.h"
#include "resource_directory.h"
#include "screen_resolution.h"
#include "shared_ptr.h"
#include "string_table.h"
#include "window.h"
#include "windows_game.h"

#include <algorithm>
#include <direct.h>
#include <iostream>
#include <stdlib.h>
#include <windows.h>

DATA_AT(0x00abd810) t_button_cache g_large_button("large_button");
DATA_AT(0x00abd800) t_button_cache g_ok_button("button.ok");
DATA_AT(0x00abd7f0) t_button_cache g_cancel_button("cancel_button");
DATA_AT(0x00abd7e0) t_button_cache g_checkbox("checkbox");
DATA_AT(0x00abd7d0) t_animation_cache g_sample_cursor("sample_cursor");

namespace
{

// The main window. The windows of the game lie on it.
class t_gray_window : public t_window
{
public:
	t_gray_window(t_screen_rect const& rect, t_window* parent)
		: t_window(k_opaque, parent)
	{
		init(rect);
	}

	virtual void paint(t_paint_surface& surface);
}; // SIZE(t_gray_window, 0xc4)

class t_game : public t_windows_game
{
public:
	t_game();
	virtual ~t_game();

	void                  free_materials();
	virtual std::string   get_main_window_caption() const;
	virtual unsigned long idle();
	virtual void          initialize();
	virtual bool          menu_click(int item);

private:
	t_counted_ptr<t_gray_window> m_window;
};

DATA_AT(0x00abd828)
static t_gray_window* s_window = NULL;

} // namespace

VA(0x0073c170, 0x15d)
void t_gray_window::paint(t_paint_surface& surface)
{
	t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();
	t_pixel_24                                       black;
	t_screen_rect                                    rect = surface.get_rect();

	black.red = 0;
	black.green = 0;
	black.blue = 0;

	unsigned short  color = convert_to_16_bit(black);
	int             skip = bitmap->get_pitch() - rect.width() * sizeof(unsigned short);
	unsigned short* dest = bitmap->get_data_ptr();

	for (int y = 0; y < rect.height(); y++)
	{
		for (int x = 0; x < rect.width(); x++)
			*dest++ = color;
		dest = bitmap->byte_increment(dest, skip);
	}
}

VA(0x0073c2d0, 0xd6)
t_game::t_game()
	: t_windows_game("Heroes4", k_game_icon, k_menu_without_cheats)
{
}

VA(0x0073c3d0, 0x8d)
t_game::~t_game()
{
}

VA(0x0073c4b0, 0xc7)
std::string t_game::get_main_window_caption() const
{
	return "Heroes 4";
}

// Dead in retail (never called): it does nothing any more.
void t_game::free_materials()
{
}

VA(0x0073c580, 0x16)
bool t_game::menu_click(int item)
{
	switch (item)
	{
	case k_menu_quit:
		close_game();
		return true;
	}
	return false;
}

VA(0x0073c5a0, 0x15)
unsigned long t_game::idle()
{
	unsigned long delay = t_game_application::idle();
	unsigned long next_delay = t_idle_processor::run();

	if (next_delay < delay)
		return next_delay;
	return delay;
}

DATA_AT(0x00abd7b8) static t_external_string const k_text_access_cheat_menu("access_cheat_menu.cheats");
DATA_AT(0x00abd7a0) extern t_external_string const k_text_cinematic_voice_over("intro movie");
DATA_AT(0x00abd788) extern t_external_string const k_text_cinematic_sound_track("intro movie sound track");
DATA_AT(0x00abd770) extern t_external_string const k_text_storm_intro_movie("storm intro movie");
DATA_AT(0x00abd758) extern t_external_string const k_text_wow_intro_movie("wow intro movie");
DATA_AT(0x00abd740) static t_external_string const k_text_missing_components("missing_components");
DATA_AT(0x00abd728) static t_external_string const k_text_missing_x2_components("missing_x2_components");
DATA_AT(0x00abd710) static t_external_string const k_text_prerelease_register("prerelease_register.misc"); // Dead in retail (never used)

// Evidence: the Mac version has the resolutions like this (a switch for the height, then a test of
// each mode), a test of its own for each storm file, and one run_modal behind the movies. The
// length of the code in the debug build agrees with the resolutions. By the same lengths the key of
// the registry and the new animated window stand in variables.
VA(0x0073ce40, 0x10ab)
void t_game::initialize()
{
	t_counted_ptr<t_window> unused_window; // Dead in retail (never used): the game constructs it

	set_default_configuration_key_name("SOFTWARE\\New World Computing\\Heroes of Might and Magic IV");
	set_fast_memory_debug();
	load_options();
	check_menu_item(k_cheat_shroud_fow, get_enable_shroud());
	enable_menu_item(k_menu_quit, false);
	enable_menu_item(k_menu_new_game, false);
	enable_menu_item(k_menu_load_game, false);
	enable_menu_item(k_menu_save_game, false);
	if (_chdir("data") != 0)
	{
		HKEY          key;
		char          buffer[400];
		unsigned long size;
		unsigned long type;
		long          result;
		char const*   name = "SOFTWARE\\New World Computing\\Heroes of Might and Magic IV\\1.0";

		result = RegOpenKeyEx(HKEY_LOCAL_MACHINE, name, REG_OPTION_RESERVED, KEY_READ, &key);
		if (result != ERROR_SUCCESS)
			exit(EXIT_FAILURE);

		size = 390;

		result = RegQueryValueEx(key, "apppath", NULL, &type, reinterpret_cast<unsigned char*>(buffer), &size);

		RegCloseKey(key);
		if (result != ERROR_SUCCESS)
			exit(EXIT_FAILURE);
		if (type != REG_SZ)
			exit(EXIT_FAILURE);
		if (_chdir(buffer) != 0)
			exit(EXIT_FAILURE);
	}
	else
		_chdir("..");

	bool has_storm = get_installed_expansion() >= k_gathering_storm;
	bool has_x2 = get_installed_expansion() >= k_winds_of_war;

	add_resource_file("data/new.h4r");
	if (has_x2)
		add_resource_file("data/x2_updates.h4r");
	if (has_x2)
		add_resource_file("data/x2_override.h4r");
	if (has_storm)
		add_resource_file("data/storm_updates.h4r");
	if (has_storm)
		add_resource_file("data/storm_override.h4r");
	add_resource_file("data/updates.h4r");

	bool has_text = add_resource_file("data/text.h4r");

	add_resource_file("data/music.h4r");
	add_resource_file("data/movies.h4r");
	if (has_x2 && !add_resource_file("data/x2.h4r") && get_installed_expansion() == k_winds_of_war)
	{
		if (has_text)
		{
			t_pointer_cache<t_string_table> text("text");

			t_external_string::add_table(*text.get());
			fatal_error(k_text_missing_x2_components);
		}
		else
			fatal_error("Unable to open x2.h4r");
	}
	if (has_storm && !add_resource_file("data/storm.h4r") && get_installed_expansion() == k_gathering_storm)
	{
		if (has_text)
		{
			t_pointer_cache<t_string_table> text("text");

			t_external_string::add_table(*text.get());
			fatal_error(k_text_missing_components);
		}
		else
			fatal_error("Unable to open storm.h4r");
	}
	add_resource_folder("data");
	if (!add_resource_file("data/heroes4.h4r"))
		fatal_error("Unable to open data/heroes4.h4r");

	t_pointer_cache<t_string_table> text("text");
	t_pointer_cache<t_string_table> voice_over_text("intro voice over text");
	t_pointer_cache<t_string_table> credits("credits");

	t_external_string::add_table(*text.get());
	t_external_string::add_table(*voice_over_text.get());
	t_external_string::add_table(*credits.get());

	std::string value;

	if (get_command_line_argument(k_text_access_cheat_menu, value))
	{
		load_menu(k_menu_with_cheats);
		set_show_cheat_menus(true);
		disable_newer_creature_cheats();
	}

	t_screen_point desktop_size = get_desktop_size();

	s_window = new t_gray_window(t_screen_rect(0, 0, k_medium_resolution_width, k_medium_resolution_height), NULL);
	m_window = s_window;

	t_mouse_window* cursor = new t_mouse_window(t_screen_point(0, 0));

	// The parent keeps it. That animation is a t_window is chosen, not proven: the function costs
	// 3 to 16 tuples more than with a t_animated_window, and brackets for desktop_size would do,
	// too. The local for the edges of t_progress_bar is a t_window for certain.
	t_window* animation = new t_animated_window(g_sample_cursor.get(), t_screen_point(0, 0), k_normal_animation_speed, cursor);
	m_window->set_cursor(cursor);

	int width;
	int height;
	int full_screen;

	if (!get_config_value("resolution", width))
		width = k_medium_resolution_width;
	switch (width)
	{
	case k_low_resolution_width:
		height = k_low_resolution_height;
		break;
	case k_medium_resolution_width:
		height = k_medium_resolution_height;
		break;
	case k_high_resolution_width:
		height = k_high_resolution_height;
		break;
	default:
		width = k_medium_resolution_width;
		height = k_medium_resolution_height;
		break;
	}
	if (width == k_high_resolution_width && !g_game_graphics_modes[k_high_resolution].is_available)
	{
		width = k_medium_resolution_width;
		height = k_medium_resolution_height;
	}
	if (width == k_medium_resolution_width && !g_game_graphics_modes[k_medium_resolution].is_available)
	{
		width = k_low_resolution_width;
		height = k_low_resolution_height;
	}
	if (!get_config_value("full_screen", full_screen))
		full_screen = 1;
	if (desktop_size.x <= width)
		full_screen = 1;
	set_resolution(width, height, false, full_screen != 0);
	initialize_platform();

	t_sound_cache music = get_music_playing();

	stop_music();

	t_cinematic_window* window = new t_cinematic_window(t_window::get_main_window());

	window->init_bink(window, "3do_logo", std::string(), std::string(), k_cinematic_frame_logo, false, 0);
	if (window->run_modal(true) != t_cinematic_window::k_result_cancel)
	{
		window = new t_cinematic_window(t_window::get_main_window());
		window->init_bink(window, "nwc_logo", std::string(), std::string(), k_cinematic_frame_logo, false, 0);
		window->run_modal(true);
	}

	bool        is_x2 = get_installed_expansion() == k_winds_of_war;
	bool        is_storm = get_installed_expansion() == k_gathering_storm;
	int         was_shown = 0;
	char const* name;

	if (is_x2)
		name = "wow_intro";
	else if (is_storm)
		name = "storm_intro";
	else
		name = "game_intro";
	get_config_value(name, was_shown);
	if (was_shown == 0)
	{
		was_shown = 1;
		set_config_value(name, was_shown);

		bool selects_sound_track = false;
		int  sound_track = 0;

		if (k_text_cinematic_sound_track.c_str() != NULL)
		{
			sound_track = atoi(k_text_cinematic_sound_track.c_str());
			selects_sound_track = true;
		}
		window = new t_cinematic_window(t_window::get_main_window());
		if (is_x2)
			window->init_bink(window, "wow_intro", std::string(), k_text_wow_intro_movie,
			                  k_cinematic_frame_gathering_storm, selects_sound_track, sound_track);
		else if (is_storm)
			window->init_bink(window, "storm_intro", std::string(), k_text_storm_intro_movie,
			                  k_cinematic_frame_gathering_storm, selects_sound_track, sound_track);
		else
			window->init_bink(window, "intro", std::string(), k_text_cinematic_voice_over, k_cinematic_frame_prologue,
			                  selects_sound_track, sound_track);
		window->run_modal(true);
	}
	play_music(music);

	t_main_menu*               menu = new t_main_menu(m_window);
	t_counted_ptr<t_main_menu> reference = menu;

	menu->process_command_line(t_game_application::get().get_command_line_arguments_map());
}

DATA_AT(0x00abd6e0)
static t_game s_game;
