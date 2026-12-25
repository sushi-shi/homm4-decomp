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
#include "external_string.h"
#include "idle_processor.h"
#include "installed_expansion.h"
#include "main_menu.h"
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
#include "va.h"
#include "window.h"
#include "windows_game.h"

#include <algorithm>
#include <direct.h>
#include <iostream>
#include <stdlib.h>
#include <windows.h>

DATA(0x00abd810) t_button_cache g_large_button("large_button");
DATA(0x00abd800) t_button_cache g_ok_button("button.ok");
DATA(0x00abd7f0) t_button_cache g_cancel_button("cancel_button");
DATA(0x00abd7e0) t_button_cache g_checkbox("checkbox");
DATA(0x00abd7d0) t_animation_cache g_sample_cursor("sample_cursor");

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
};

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

DATA(0x00abd828)
static t_gray_window* s_window = 0;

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

	for (int y = rect.height(); y > 0; y--)
	{
		for (int x = rect.width(); x > 0; x--)
			*dest++ = color;
		dest = t_abstract_bitmap<unsigned short>::byte_increment(dest, skip);
	}
}

VA(0x0073c2d0, 0xd6)
t_game::t_game()
	: t_windows_game("Heroes4", 107, 133)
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

// Does nothing any more.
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

DATA(0x00abd7b8) static t_external_string const k_text_access_cheat_menu("access_cheat_menu.cheats");
DATA(0x00abd7a0) extern t_external_string const k_text_cinematic_voice_over("intro movie");
DATA(0x00abd788) extern t_external_string const k_text_cinematic_sound_track("intro movie sound track");
DATA(0x00abd770) extern t_external_string const k_text_storm_intro_movie("storm intro movie");
DATA(0x00abd758) extern t_external_string const k_text_wow_intro_movie("wow intro movie");
DATA(0x00abd740) static t_external_string const k_text_missing_components("missing_components");
DATA(0x00abd728) static t_external_string const k_text_missing_x2_components("missing_x2_components");
DATA(0x00abd710) static t_external_string const k_text_prerelease_register("prerelease_register.misc"); // Dead in retail (never used)

// Open: the game keeps 0 in EDI from the null check of the animated window on; ours loads it anew for set_resolution.
//
// Evidence, by the length of the code in 2002: key, size, type and result stand near in the frame, which the compiler sorts by
// name: not with an array `path`, but with `buffer`. A constant stands in a variable before RegOpenKeyEx, and the new animated
// window in another. At the resolutions 2002 has 49 bytes more: three assignments and two reads of an index far in the frame
// (`mode` stands near here). With all that the calls agree with the game.
VA(0x0073ce40, 0x10ab)
void t_game::initialize()
{
	t_counted_ptr<t_window> unused_window; // the original constructs it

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

		result = RegOpenKeyEx(HKEY_LOCAL_MACHINE, name, 0, KEY_READ, &key);
		if (result != ERROR_SUCCESS)
			exit(1);

		size = 390;

		result = RegQueryValueEx(key, "apppath", 0, &type, reinterpret_cast<unsigned char*>(buffer), &size);

		RegCloseKey(key);
		if (result != ERROR_SUCCESS)
			exit(1);
		if (type != REG_SZ)
			exit(1);
		if (_chdir(buffer) != 0)
			exit(1);
	}
	else
		_chdir("..");

	bool has_storm = get_installed_expansion() >= 1;
	bool has_x2 = get_installed_expansion() >= 2;

	add_resource_file("data/new.h4r");
	if (has_x2)
	{
		add_resource_file("data/x2_updates.h4r");
		add_resource_file("data/x2_override.h4r");
	}
	if (has_storm)
	{
		add_resource_file("data/storm_updates.h4r");
		add_resource_file("data/storm_override.h4r");
	}
	add_resource_file("data/updates.h4r");

	bool has_text = add_resource_file("data/text.h4r");

	add_resource_file("data/music.h4r");
	add_resource_file("data/movies.h4r");
	if (has_x2 && !add_resource_file("data/x2.h4r") && get_installed_expansion() == 2)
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
	if (has_storm && !add_resource_file("data/storm.h4r") && get_installed_expansion() == 1)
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

	s_window = new t_gray_window(t_screen_rect(0, 0, 1024, 768), 0);
	m_window = s_window;

	t_mouse_window* cursor = new t_mouse_window(t_screen_point(0, 0));

	t_animated_window* animation = new t_animated_window(g_sample_cursor.get(), t_screen_point(0, 0), 100, cursor);
	m_window->set_cursor(cursor, true);

	int width;
	int height;
	int mode;
	int full_screen;

	if (!get_config_value("resolution", width, true))
		width = 1024;
	switch (width)
	{
	case 1280:
		height = 1024;
		mode = 2;
		if (g_game_graphics_modes[mode].is_available)
			break;
	default:
		width = 1024;
	case 1024:
		height = 768;
		mode = 1;
		if (g_game_graphics_modes[mode].is_available)
			break;
		width = 800;
	case 800:
		height = 600;
		mode = 0;
		break;
	}
	if (!get_config_value("full_screen", full_screen, true))
		full_screen = 1;
	if (desktop_size.x <= width)
		full_screen = 1;
	set_resolution(width, height, false, full_screen != 0);
	initialize_platform();

	t_sound_cache music = get_music_playing();

	stop_music();

	t_cinematic_window* window = new t_cinematic_window(t_window::get_main_window());

	window->init_bink(window, "3do_logo", std::string(), std::string(), k_cinematic_frame_logo, false, 0);
	if (window->run_modal(true) != 0)
	{
		window = new t_cinematic_window(t_window::get_main_window());
		window->init_bink(window, "nwc_logo", std::string(), std::string(), k_cinematic_frame_logo, false, 0);
		window->run_modal(true);
	}

	bool        is_x2 = get_installed_expansion() == 2;
	bool        is_storm = get_installed_expansion() == 1;
	int         was_shown = 0;
	char const* name;

	if (is_x2)
		name = "wow_intro";
	else if (is_storm)
		name = "storm_intro";
	else
		name = "game_intro";
	get_config_value(name, was_shown, true);
	if (was_shown == 0)
	{
		was_shown = 1;
		set_config_value(name, was_shown, true);

		bool selects_sound_track = false;
		int  sound_track = 0;

		if (k_text_cinematic_sound_track.c_str() != 0)
		{
			sound_track = atoi(k_text_cinematic_sound_track.c_str());
			selects_sound_track = true;
		}
		window = new t_cinematic_window(t_window::get_main_window());
		if (is_x2)
		{
			window->init_bink(window, "wow_intro", std::string(), k_text_wow_intro_movie,
			                  k_cinematic_frame_gathering_storm, selects_sound_track, sound_track);
			window->run_modal(true);
		}
		else if (is_storm)
		{
			window->init_bink(window, "storm_intro", std::string(), k_text_storm_intro_movie,
			                  k_cinematic_frame_gathering_storm, selects_sound_track, sound_track);
			window->run_modal(true);
		}
		else
		{
			window->init_bink(window, "intro", std::string(), k_text_cinematic_voice_over, k_cinematic_frame_prologue,
			                  selects_sound_track, sound_track);
			window->run_modal(true);
		}
	}
	play_music(music);

	t_main_menu*               menu = new t_main_menu(m_window);
	t_counted_ptr<t_main_menu> reference = menu;

	menu->process_command_line(t_game_application::get().get_command_line_arguments_map());
}

DATA(0x00abd6e0)
static t_game s_game;
