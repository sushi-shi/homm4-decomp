#include "precompiled.h"

#include "main_menu.h"

#include <dplay8.h>
#include <fstream>
#include <map>
#include <stdlib.h>
#include <vector>

#include "adventure_frame.h"
#include "adventure_map.h"
#include "adventure_sounds.h"
#include "animated_window.h"
#include "animation_cache.h"
#include "basic_dialog.h"
#include "bitmap_group_cache.h"
#include "bitmap_raw_cache.h"
#include "bitmap_raw_window.h"
#include "button.h"
#include "button_cache.h"
#include "campaign_file_header.h"
#include "campaign_file_ref.h"
#include "compressed_filter.h"
#include "configuration.h"
#include "dialog_campaign.h"
#include "dialog_campaign_selection.h"
#include "dialog_cinematic.h"
#include "dialog_high_score.h"
#include "dialog_load_game.h"
#include "dialog_network_join.h"
#include "dialog_password.h"
#include "enum_operators.h"
#include "expansion_version.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "high_scores.h"
#include "host_game.h"
#include "installed_expansion.h"
#include "interface_help.h"
#include "key_event.h"
#include "keyword_replacer.h"
#include "main_window.h"
#include "map_header.h"
#include "memory_buffer.h"
#include "memory_window.h"
#include "menu_commands.h"
#include "mouse_event.h"
#include "mouse_window.h"
#include "music.h"
#include "network_address.h"
#include "network_application_description.h"
#include "network_game_info.h"
#include "network_manager.h"
#include "network_message.h"
#include "network_player_map.h"
#include "network_setup.h"
#include "new_map_dialog.h"
#include "new_map_options_dialog.h"
#include "options_dialog.h"
#include "owned_ptr.h"
#include "password_entry_listener.h"
#include "player.h"
#include "player_name_value.h"
#include "player_setup.h"
#include "progress_bar_dialog.h"
#include "progress_handler.h"
#include "replace_keywords.h"
#include "saved_game_header.h"
#include "screen_resolution.h"
#include "scroll_menu.h"
#include "simple_dialog.h"
// Chosen for the match, not proven: the header of t_sound, whose cache this file defines for its
// music. 55 of the 61 sources that name t_sound_cache read it themselves. The guards of the static
// variables at the end of .bss have names with numbers, and with the three numbers of this header
// they stand where the original has them.
#include "sound.h"
#include "sound_cache.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"
#include "text_window.h"
#include "windows_game.h"

// Evidence: in the debug build <iostream> is read here, behind the last header with a number.
#include "debug_message.h"

extern t_animation_cache       g_sample_cursor;
extern t_external_string const k_text_cinematic_sound_track; // a number, only where the films have several
extern t_external_string const k_text_cinematic_voice_over;
extern t_external_string const k_text_new_campaigns[k_expansion_version_count];
extern t_external_string const k_text_storm_intro_movie;
extern t_external_string const k_text_wow_intro_movie;

// The results of the dialog that waits for the connection, besides k_result_cancel of its button.
enum
{
	k_result_connected = 1,
	k_result_invalid_password,
	k_result_failed
};

enum
{
	k_tcp_ip_port = 0x1973,
	k_tcp_ip_payload = 450,
	k_ipx_payload = 0x10000
};

DATA_AT(0x00a71518)
static char const* k_gamespy_key = "Software\\GameSpy\\GameSpy Arcade";
DATA_AT(0x00a7151c)
static char const* k_intro_names[k_expansion_version_count] = {"intro", "storm_intro", "wow_intro"};
DATA_AT(0x00a71528)
static t_external_string const* k_intro_texts[k_expansion_version_count] = {&k_text_cinematic_voice_over, &k_text_storm_intro_movie,
                                                                            &k_text_wow_intro_movie};
DATA_AT(0x0098ba28)
static t_cinematic_frame const k_intro_frames[k_expansion_version_count] = {
	k_cinematic_frame_prologue, k_cinematic_frame_gathering_storm, k_cinematic_frame_gathering_storm};

DATA_AT(0x00abe070)
extern t_external_string const k_text_default_player_name("main_menu_player.misc");
DATA_AT(0x00abe068)
extern t_sound_cache const k_main_menu_music("main_menu");
namespace
{
DATA_AT(0x00abe390)
t_bitmap_group_cache const k_bitmaps_800("menu.main.0800");
DATA_AT(0x00abe248)
t_bitmap_group_cache const k_bitmaps_1024("menu.main.1024");
DATA_AT(0x00abe308)
t_bitmap_group_cache const k_bitmaps_1280("menu.main.1280");
DATA_AT(0x00abe300)
t_bitmap_raw_cache const k_bitmap_raw_800("menu.main.0800");
DATA_AT(0x00abe388)
t_bitmap_raw_cache const k_bitmap_raw_1024("menu.main.1024");
DATA_AT(0x00abe2c8)
t_bitmap_raw_cache const k_bitmap_raw_1280("menu.main.1280");

// Finds the name of a map or campaign that the player has chosen. A campaign of
// the game itself has none.
class t_campaign_file_name_getter : private t_campaign_file_ref_accessor
{
public:
	std::string operator()(t_campaign_file_ref const& file);

private:
	virtual void access(std::string const& file_name);

	std::string m_name;
};
}

VA(0x00768400, 0x169)
std::string t_campaign_file_name_getter::operator()(t_campaign_file_ref const& file)
{
	m_name = std::string();
	file.accept(*this);
	return m_name;
}

void t_campaign_file_name_getter::access(std::string const& file_name)
{
	m_name = file_name;
}

namespace
{
DATA_AT(0x00abe410)
t_button_cache const k_large_button("large_button");
DATA_AT(0x00abe4f8)
t_external_string const k_text_gamespy_not_installed("multiplayer_no_gamespy");
DATA_AT(0x00abe328)
t_external_string const k_text_failed_gamespy("multiplayer_failed_gamespy");
DATA_AT(0x00abe2e8)
t_external_string const k_text_new_multiplayer("main_menu.new_multiplayer");
DATA_AT(0x00abe4c8)
t_external_string const k_text_load_multiplayer("main_menu.saved_multiplayer");
DATA_AT(0x00abe140)
t_external_string const k_text_select_game_type("main_menu.select_multiplayer_game_type");
DATA_AT(0x00abe230)
t_external_string const k_text_copyright("copyright.main_menu");
DATA_AT(0x00abe438)
t_external_string const k_text_x2_copyright("x2_copyright.main_menu");
DATA_AT(0x00abe3e0)
t_external_string const k_text_storm_copyright("storm_copyright.main_menu");
DATA_AT(0x00abe4b0)
t_external_string const k_text_new_game("new_game.main_menu");
DATA_AT(0x00abe498)
t_external_string const k_text_load_game("load_game.main_menu");
DATA_AT(0x00abe170)
t_external_string const k_text_multiplayer("multiplayer.main_menu");
DATA_AT(0x00abe4e0)
t_external_string const k_text_options("options.main_menu");
DATA_AT(0x00abe1b8)
t_external_string const k_text_quit("quit.main_menu");
DATA_AT(0x00abe268)
t_external_string const k_text_scenario("main_menu_scenario.misc");
DATA_AT(0x00abe3f8)
t_external_string const k_text_campaign("main_menu_campaign.misc");
DATA_AT(0x00abe0c8)
t_external_string const k_text_tutorial("main_menu_tutorial.misc");
DATA_AT(0x00abe510)
t_external_string const k_text_loading_label("loading.dialog");
DATA_AT(0x00abe188)
t_external_string const k_text_receiving_label("receiving.dialog");
// Retail bug: the game has no text of this name, so the player reads the name.
DATA_AT(0x00abe0f8)
t_external_string const k_text_general_error("multiplayer_msg_general_failure");
DATA_AT(0x00abe1d0)
t_external_string const k_text_multiplayer_patch("main_menu_multiplayer_message.misc"); // Dead in retail (never used)
DATA_AT(0x00abe3c8)
t_external_string const k_text_host_game("main_menu_host_game");
DATA_AT(0x00abe480)
t_external_string const k_text_join_game("main_menu_join_game");
DATA_AT(0x00abe1e8)
t_external_string const k_text_load_network_game("main_menu_load_network_game"); // Dead in retail (never used)
DATA_AT(0x00abe2b0)
t_external_string const k_text_direct_connect_game("main_menu_direct_connect_game"); // Dead in retail (never used)
DATA_AT(0x00abe1a0)
t_external_string const k_text_join_game_internet("join_game_internet"); // Dead in retail (never used)
DATA_AT(0x00abe358)
t_external_string const k_text_join_game_lan("join_game_lan"); // Dead in retail (never used)
DATA_AT(0x00abe2d0)
t_external_string const k_text_gamespy("main_menu_gamespy");
DATA_AT(0x00abe3b0)
t_external_string const k_text_tcpip("main_menu_tcpip");
DATA_AT(0x00abe468)
t_external_string const k_text_lan("main_menu_lan");
DATA_AT(0x00abe110)
t_external_string const k_text_connecting("multiplayer_msg_establishing");
DATA_AT(0x00abe128)
t_external_string const k_text_failed_connect("multiplayer_msg_failed_connection");
// Retail bug: the game has no text of this name, so the player reads the name.
DATA_AT(0x00abe450)
t_external_string const k_text_join_no_connection("multiplayer_join_no_connection_selected");
DATA_AT(0x00abe250)
t_external_string const k_text_cannot_host_session("multiplayer_host_failed_start_listening");
DATA_AT(0x00abe370)
t_external_string const k_text_awaiting_state("multiplayer_awaiting_state");
// Retail bug: the game has no text of this name, so the player reads the name.
DATA_AT(0x00abe298)
t_external_string const k_text_creation_failure("multiplayer_creation_failure");
DATA_AT(0x00abe310)
t_external_string const k_text_settings("main_menu_settings.misc");
DATA_AT(0x00abe158)
t_external_string const k_text_high_score("main_menu_high_score.misc");
DATA_AT(0x00abe398)
t_external_string const k_text_replay_intro("main_menu_replay_intro.misc");
DATA_AT(0x00abe420)
t_external_string const k_text_replay_storm_intro("main_menu_replay_intro.storm_misc");
DATA_AT(0x00abe218)
t_external_string const k_text_replay_x2_intro("main_menu_replay_intro.x2_misc");
DATA_AT(0x00abe0e0)
t_external_string const k_text_credits("main_menu_credits.misc");
DATA_AT(0x00abe340)
t_external_string const k_text_game_credits("credits.main_menu");
DATA_AT(0x00abe280)
t_external_string const k_text_invalid_password("multiplayer_invalid_password");
DATA_AT(0x00abe200)
t_external_string const k_text_old_saved_game_multiplayer("multiplayer_load_old_version");
DATA_AT(0x00abe0b0)
t_external_string const k_text_campaign_carryin_data_not_available("campaign.carryin_data_not_available");
}

VA(0x0076b570, 0xb6)
t_player_setup const* find_player_setup(t_counted_ptr<t_adventure_map> map, t_player_setup const* setups,
                                        t_player_color color)
{
	int count = map->get_player_count();

	for (int i = 0; i < count; i++)
	{
		t_player_setup const& setup = setups[i];

		if (setup.color == color)
			return &setup;
	}
	return NULL;
}

// The setups say who sits at which computer. A computer player is moved by the machine of the last
// human player before it, or by that of the first human if there is none before it.
//
//     player     computer  human 1  computer  computer  human 2  computer
//     machine    1         1        1         1         2        2
VA(0x0076b630, 0x1ce)
void set_loaded_game_players(t_counted_ptr<t_adventure_map> map, t_player_setup const* setups)
{
	unsigned long         local_id = get_network_manager()->get_local_player_id();
	int                   count = map->get_player_count();
	t_player_setup const* setup;
	int                   i;

	std::vector<t_counted_ptr<t_player> > const& players = map->get_players();
	unsigned long                                last_id = k_no_network_player;

	for (i = 0; i < count; i++)
	{
		setup = find_player_setup(map, setups, players[i]->get_color());
		if (setup->is_human)
		{
			last_id = setup->network_id;
			break;
		}
	}
	for (i = 0; i < count; i++)
	{
		t_player& player = *players[i];

		setup = find_player_setup(map, setups, player.get_color());

		bool          is_computer = !setup->is_human;
		unsigned long id = is_computer ? last_id : setup->network_id;
		bool          is_local = id == local_id;

		if (!is_computer)
		{
			if (is_local)
				map->set_local_player(i);
			last_id = id;
		}
		player.set_local_flag(is_local);
		player.set_computer(is_computer);
		player.set_network_player_id(id);
	}
	map->update_shroud_transition_maps();
}

VA(0x0076b800, 0x1bd)
void set_new_game_players(t_counted_ptr<t_adventure_map> map, t_player_setup const* setups)
{
	int count = map->get_player_count();
	int i;

	std::vector<t_counted_ptr<t_player> > const& players = map->get_players();
	unsigned long                                last_id = k_no_network_player;

	for (i = 0; i < count; i++)
	{
		t_player& player = *players[i];

		if (player.is_computer())
			break;
		for (int j = 0; j < count; j++)
		{
			t_player_setup const& setup = setups[j];

			if (player.get_color() == setup.color)
			{
				last_id = setup.network_id;

				bool is_local = setup.network_id == get_network_manager()->get_local_player_id();

				player.set_network_player_id(setup.network_id);
				player.set_local_flag(is_local);
				break;
			}
		}
	}

	bool is_local = last_id == get_network_manager()->get_local_player_id();

	for (int j = i; j < count; j++)
	{
		t_player& player = *players[j];

		player.set_network_player_id(last_id);
		player.set_local_flag(is_local);
	}
}

// Every person of the new game chooses a password. Returns false if somebody has cancelled.
VA(0x0076b9c0, 0x352)
bool request_player_passwords(t_adventure_map* map)
{
	int                       count = map->get_player_count();
	t_password_entry_listener listener;
	int                       i;

	for (i = 0; i < count; i++)
	{
		t_player&      player = map->get_player(i);
		t_player_color color = player.get_color();

		if (player.is_computer() || player.is_local())
			continue;
		listener.add_player(&player, color);

		t_counted_ptr<t_network_message> message = new t_network_message(k_message_choose_password);

		put(*message, static_cast<unsigned char>(color));
		if (!get_network_manager()->send(player.get_network_id(), message))
			listener.remove_player(color);
	}
	for (i = 0; i < count; i++)
	{
		t_player&      player = map->get_player(i);
		t_player_color color = player.get_color();

		if (player.is_computer() || !player.is_local())
			continue;

		t_counted_ptr<t_dialog_password> dialog = new t_dialog_password(true, color, NULL);

		if (!dialog->run_modal())
			return false;
		player.set_password(dialog->get_password());
	}
	return listener.wait_for_passwords();
}

DATA_AT(0x00abe528)
extern t_external_string const k_text_do_you_want_to_quit("ask_quit");

VA(0x0076be30, 0x2d7)
void launch_gamespy_arcade()
{
	std::string directory;

	if (!get_config_value(k_gamespy_key, "InstDir", directory))
	{
		ok_dialog(k_text_gamespy_not_installed);
		return;
	}

	std::string command = "\"" + std::string(directory.c_str()) + "\\aphex.exe\" +svc homm4";

	if (!run_program(command))
	{
		ok_dialog(k_text_failed_gamespy);
		return;
	}
	t_game_application::exit(EXIT_SUCCESS);
}

VA(0x0076c110, 0x2ad)
bool check_carryin_data(t_campaign_file_header& header)
{
	t_string_vector missing;

	if (!header.has_required_campaigns(missing))
	{
		t_keyword_replacer replacer;

		replacer.add_keyword("%campaign_name", header.get_name());
		for (std::vector<std::string>::iterator it = missing.begin(); it != missing.end(); it++)
			replacer.add_to_list("%other_campaigns", std::distance(missing.begin(), it) + 1, *it);
		ok_dialog(replacer(k_text_campaign_carryin_data_not_available));
		return false;
	}
	return true;
}

// One person plays, with the first color that a person can have.
VA(0x0076c3c0, 0x1d2)
std::vector<t_player_setup> create_default_player_setup_vector(t_map_header const& header)
{
	std::vector<t_player_setup> result;
	bool                        has_human = false;

	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		if (!header.is_present[color])
			continue;

		t_player_setup setup;

		if (!has_human && header.can_be_human[color])
		{
			setup.is_human = true;
			has_human = true;
		}
		else
			setup.is_human = false;
		setup.name = k_text_default_player_name;
		setup.color = color;
		setup.alignment = k_town_none;
		result.push_back(setup);
	}
	assert(!result.empty());
	assert(has_human);
	return result;
}

VA(0x0076c5a0, 0x203)
void file_open_failure(t_campaign_file_ref const& file)
{
	std::string file_name = t_campaign_file_name_getter()(file);

	ok_dialog(replace_keywords(k_text_open_failure, "%file_name", file_name));
}

VA(0x0076c800, 0x144)
void verify_external_strings()
{
#ifdef _DEBUG
	int missing_count = t_external_string::load_all();
#else
	int missing_count = 0;
#endif

	// The words of the second message are ours.
	if (missing_count == 0)
		ok_dialog("All external strings loaded.");
	else
		ok_dialog(format_string("%i external strings are missing.", missing_count));
}

namespace
{
// Keeps one line of the menu highlighted, whatever the mouse does, while a dialog is open.
class t_item_locker
{
public:
	t_item_locker(t_main_menu::t_item* items, int index);
	~t_item_locker();

private:
	t_main_menu::t_item* m_items;
};

t_item_locker::t_item_locker(t_main_menu::t_item* items, int index)
	: m_items(items)
{
	for (int i = 0; i < t_main_menu::k_item_count; i++)
	{
		items[i].set_selected(i == index);
		items[i].lock(true);
	}
}

VA(0x0076c950, 0x35)
t_item_locker::~t_item_locker()
{
	for (int i = 0; i < t_main_menu::k_item_count; i++)
	{
		m_items[i].lock(false);
		m_items[i].set_selected(false);
	}
}

// Highlights its whole line when the mouse comes over it.
class t_menu_button : public t_button
{
public:
	t_menu_button(t_screen_point point, int index, t_main_menu* menu);

	virtual void mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event);
	virtual void mouse_move(t_mouse_event const& event);

private:
	t_main_menu* m_menu;
	int          m_index;
}; // SIZE(t_menu_button, 0x180)
}

VA(0x0076c990, 0x214)
t_menu_button* create_menu_button(t_cached_ptr<t_bitmap_group> bitmaps, std::string name, t_main_menu* menu,
                                  t_screen_point offset, int index)
{
	t_screen_rect   rect;
	t_bitmap_layer* layer = bitmaps->find(name + "_released");

	if (layer == NULL)
		return NULL;
	rect = layer->get_rect();

	t_menu_button* button = new t_menu_button(rect.top_left() - offset, index, menu);
	set_button_layers(button, bitmaps, name);
	return button;
}

VA(0x0076cbb0, 0x13)
t_main_menu::t_item::t_item()
{
	m_button = NULL;
	m_animation = NULL;
	m_still = NULL;
	m_text = NULL;
	m_is_locked = false;
}

void t_main_menu::t_item::set(t_button* button, t_text_window* text)
{
	m_button = button;
	m_text = text;
	m_is_locked = false;
}

void t_main_menu::t_item::set_visible(bool is_visible)
{
	if (m_button != NULL)
		m_button->set_visible(is_visible);
	if (m_animation != NULL)
		m_animation->set_visible(is_visible);
	if (m_still != NULL)
		m_still->set_visible(is_visible);
	if (m_text != NULL)
		m_text->set_visible(is_visible);
}

// Dead in retail (never called): does what a click on the button does. Only t_main_menu::click,
// which is dead as well, calls it.
//
// Evidence: size and calls are those of the debug build. A class t_menu_animation there takes the
// mouse button and has the length of a call of t_main_menu::click; the game has no such class.
void t_main_menu::t_item::click()
{
	if (m_button != NULL)
		m_button->get_click_handler()(m_button);
}

void t_main_menu::t_item::lock(bool is_locked)
{
	m_is_locked = is_locked;
}

VA(0x0076cbd0, 0x1b)
void t_main_menu::t_item::set_selected(bool is_selected)
{
	if (m_is_locked || m_button == NULL)
		return;
	m_button->set_highlighted(is_selected);
}

t_menu_button::t_menu_button(t_screen_point point, int index, t_main_menu* menu)
	: t_button(point, menu)
	, m_menu(menu)
	, m_index(index)
{
}

VA(0x0076cdf0, 0x5e)
void t_menu_button::mouse_move(t_mouse_event const& event)
{
	bool was_highlighted = m_highlighted;

	t_button::mouse_move(event);
	if (!was_highlighted && m_highlighted)
		m_menu->select(m_index);
}

VA(0x0076ce50, 0x51)
void t_menu_button::mouse_leaving(t_window* old_window, t_window* new_window, t_mouse_event const& event)
{
	m_menu->select(t_main_menu::k_item_none);
	t_button::mouse_leaving(old_window, new_window, event);
}

VA(0x0076ceb0, 0x279)
t_main_menu::t_main_menu(t_window* parent)
	: t_window(k_invisible, parent)
	, m_menu_position(0, 0)
{
	enable_menu_item(k_menu_quit, true);
	enable_menu_item(k_menu_new_game, true);
	enable_menu_item(k_menu_load_game, true);
	enable_menu_item(k_menu_save_game, false);

	t_screen_rect rect = get_parent()->get_client_rect();

	init(rect);
	play_music(k_main_menu_music);

	t_mouse_window* cursor = new t_mouse_window(t_screen_point(0, 0));

	new t_animated_window(g_sample_cursor.get(), t_screen_point(0, 0), k_normal_animation_speed, cursor);
	set_cursor(cursor);
	set_resolution(rect.width());
	move_memory_window_to_front();
	get_network_manager()->terminate();
}

VA(0x0076d150, 0x15d)
t_main_menu::~t_main_menu()
{
}

// GameSpy Arcade starts the game with these arguments.
VA(0x0076d2b0, 0x700)
void t_main_menu::process_command_line(t_game_application::t_argument_map const& arguments)
{
	t_game_application::t_argument_map::const_iterator end = arguments.end();

	if (arguments.find("host") != end)
	{
		t_game_application::t_argument_map::const_iterator name = arguments.find("name");

		if (name == end)
			return;
		m_game_info = new t_network_game_info;
		m_game_info->m_max_players = k_max_players;
		m_game_info->m_session_name = "GameSpy Server";
		m_game_info->m_player_name = name->second;
		m_game_info->m_is_lan = false;
		m_game_info->m_port = k_tcp_ip_port;

		t_counted_ptr<t_basic_dialog> dialog = new t_basic_dialog(NULL);
		t_button*                     new_button =
			new t_button(k_large_button.get(), t_screen_point(0, 0), dialog, k_text_new_multiplayer);
		t_button* saved_button = new t_button(k_large_button.get(), t_screen_point(0, 0), dialog, k_text_load_multiplayer);

		dialog->set_text(k_text_select_game_type);
		dialog->add_close_button(new_button, t_host_game::k_result_new_game);
		dialog->add_close_button(saved_button, t_host_game::k_result_load_game);
		dialog->open();

		int result = dialog->run_modal();

		if (result == t_host_game::k_result_cancel)
			return;
		else
			net_host(result == t_host_game::k_result_new_game);
	}
	else if (arguments.find("join") != end)
	{
		t_game_application::t_argument_map::const_iterator name = arguments.find("name");
		t_game_application::t_argument_map::const_iterator ip = arguments.find("ip");

		if (name == end || ip == end)
			return;

		std::string address = ip->second;
		std::string player_name = name->second;

		get_network_manager()->set_max_payload(k_tcp_ip_payload);

		t_network_address host(k_network_protocol_tcp_ip);

		host.set_host_name(address);
		host.set_port(k_tcp_ip_port);
		net_join(player_name, host, "");
	}
}

void t_main_menu::select(int index)
{
	for (int i = 0; i < k_item_count; i++)
		m_items[i].set_selected(i == index);
}

// Dead in retail (never called): clicks a line of the menu.
//
// Evidence: size and calls are those of the debug build, with an assert behind the negative
// numbers. Chosen for the match, not proven: what it asserts. `index == -1` has the same length.
void t_main_menu::click(int index)
{
	if (index >= 0)
		m_items[index].click();
	else
		assert(false);
}

VA(0x0076d9b0, 0x252)
void t_main_menu::set_resolution(int width)
{
	t_window_list::iterator it;

	while ((it = get_children_begin()) != get_children_end())
		(*it)->close();

	switch (width)
	{
	case k_low_resolution_width:
		m_bitmaps = k_bitmaps_800.get();
		m_background = k_bitmap_raw_800.get();
		break;
	case k_medium_resolution_width:
		m_bitmaps = k_bitmaps_1024.get();
		m_background = k_bitmap_raw_1024.get();
		break;
	case k_high_resolution_width:
		m_bitmaps = k_bitmaps_1280.get();
		m_background = k_bitmap_raw_1280.get();
		break;
	}

	t_screen_point       origin(0, 0);
	t_bitmap_raw_window* window = new t_bitmap_raw_window(m_background, origin, this, true); // the parent keeps it

	create_buttons(width);
}

VA(0x0076dc10, 0x295)
t_button* t_main_menu::create_group(std::string const& button_name, std::string const& text_layer, std::string const& text,
                                    t_item& item, int index, t_handler_1<t_button*> handler, std::string help)
{
	t_help_block const& block = get_help_block("main_menu");
	t_screen_rect       rect(0, 0, 100, 100);
	t_pixel_24          color(0, 0, 0);
	t_pixel_24          drop_shadow_color(200, 200, 200);
	t_screen_point      offset(0, 0);
	t_bitmap_layer*     layer = m_bitmaps->find(text_layer);
	t_button*           button = create_menu_button(m_bitmaps, button_name, this, offset, index);

	button->set_click_handler(handler);
	set_help(button, block, help);
	if (layer != NULL)
		rect = layer->get_rect();

	t_text_window* window = new t_text_window(get_font(rect.height()), rect, this, text, color);

	window->set_center_horizontal();
	window->set_center_vertical();
	window->set_drop_shadow(true, drop_shadow_color);
	item.set(button, window);
	return button;
}

VA(0x0076deb0, 0x8a5)
void t_main_menu::create_buttons(int width)
{
	m_new_game_button = create_group("new_game", "new_game_text", k_text_new_game, m_items[k_item_new_game],
	                                 k_item_new_game, bound_handler(*this, &t_main_menu::new_game_clicked), "new_game");
	create_group("load_game", "load_game_text", k_text_load_game, m_items[k_item_load_game], k_item_load_game,
	             bound_handler(*this, &t_main_menu::load_game_clicked), "load_game");
	create_group("options", "options_text", k_text_options, m_items[k_item_options], k_item_options,
	             bound_handler(*this, &t_main_menu::options_clicked), "options");
	create_group("quit", "quit_text", k_text_quit, m_items[k_item_quit], k_item_quit,
	             bound_handler(*this, &t_main_menu::quit_clicked), "quit");
	m_multiplayer_button = create_group("network", "network_text", k_text_multiplayer, m_items[k_item_multiplayer],
	                                    k_item_multiplayer, bound_handler(*this, &t_main_menu::multiplayer_clicked),
	                                    "multiplayer");

	int           font_size;
	t_screen_rect rect;

	if (width == k_low_resolution_width)
		font_size = 10;
	else if (width == k_medium_resolution_width)
		font_size = 12;
	else if (width == k_high_resolution_width)
		font_size = 14;

	rect = m_bitmaps->find("copywright_text")->get_rect();

	t_external_string const* text;

	switch (get_installed_expansion())
	{
	case k_gathering_storm:
		text = &k_text_storm_copyright;
		break;
	case k_winds_of_war:
		text = &k_text_x2_copyright;
		break;
	default:
		text = &k_text_copyright;
	}

	t_text_window* window =
		new t_text_window(get_font(font_size), rect, this, *text, t_pixel_24(255, 255, 255));

	window->set_drop_shadow(true, t_pixel_24(0, 0, 0));
}

VA(0x0076e760, 0x411)
void t_main_menu::new_game_clicked(t_button* button)
{
	get_network_manager()->terminate();

	t_scroll_menu* menu = new t_scroll_menu(this);

	button = m_new_game_button;
	menu->add_item(k_text_scenario, bound_handler(*this, &t_main_menu::start_scenario));
	if (get_installed_expansion() == k_original_game)
		menu->add_item(k_text_campaign, add_argument(bound_handler(*this, &t_main_menu::start_campaign), k_original_game));
	else
	{
		for (int i = get_installed_expansion(); i >= 0; i--)
		{
			t_expansion_version version = static_cast<t_expansion_version>(i);

			if (are_campaigns_available(version))
				menu->add_item(k_text_new_campaigns[i],
				               add_argument(bound_handler(*this, &t_main_menu::start_campaign), version));
		}
	}
	menu->add_item(k_text_tutorial, bound_handler(*this, &t_main_menu::start_tutorial));
	menu->open(to_client(button->get_screen_rect()).top_left());
}

VA(0x0076eb80, 0xcb)
void t_main_menu::start_campaign(t_expansion_version version)
{
	t_counted_ptr<t_main_menu>     self = this;
	t_counted_ptr<t_adventure_map> map;

	if (start_new_campaign(map, version))
	{
		close();
		launch_new_game(map);
	}
}

VA(0x0076ec50, 0x8)
void t_main_menu::start_scenario()
{
	start_new_game(false);
}

// Retail bug: as in start_new_campaign, nobody asks whether the map could be read.
VA(0x0076ec60, 0x691)
void t_main_menu::start_tutorial()
{
	t_counted_ptr<t_window> parent = get_parent();
	std::string             path;

	// Dead in retail (never read): the path. The tutorial comes from the archive of the game.
	path = get_current_folder();
	if (path[path.length() - 1] != '\\')
		path += '\\';
	path += "maps\\tutorial.h4c";

	t_campaign_file_ref                                   ref(k_standard_campaign_tutorial);
	t_counted_ptr<t_single_scenario_campaign_file_header> header = create_single_scenario_campaign_file_header(ref, NULL);

	if (header.get() == NULL)
	{
		file_open_failure(ref);
		return;
	}

	t_campaign_file_header&                 file_header = *header;
	t_map_header const&                     map_header = file_header.get_map_header(0);
	std::vector<t_player_setup>             setups;
	t_counted_ptr<t_new_map_options_dialog> dialog;

	setups.resize(map_header.player_count);
	for (int i = 0; i < map_header.player_count; i++)
	{
		if (map_header.can_be_human[i])
		{
			setups[i].name = "Squire";
			setups[i].is_human = true;
			setups[i].color = static_cast<t_player_color>(i);
			setups[i].alignment = k_town_life;
		}
		else
		{
			setups[i].name = "Computer Squire";
			setups[i].is_human = false;
			setups[i].color = static_cast<t_player_color>(i);
			setups[i].alignment = k_town_death;
		}
	}
	dialog = new t_new_map_options_dialog(parent, map_header);
	if (!dialog->run_modal())
		return;

	t_counted_ptr<t_adventure_map> map = read_game_file(parent, file_header, ref, 0, k_difficulty_novice, setups.begin(), 0,
	                                                    t_counted_ptr<t_carryover_data>(), true, false);

	launch_game(map);
}

// Retail bug: if the file of the campaign is damaged, this returns true and no map. The player
// reads that the file cannot be read, and then the game crashes in the constructor of the frame.
VA(0x0076f320, 0x2ee)
bool start_new_campaign(t_counted_ptr<t_adventure_map>& map, t_expansion_version version)
{
	t_counted_ptr<t_window>                    parent = t_window::get_main_window();
	t_counted_ptr<t_campaign_selection_dialog> dialog;

	dialog = new t_campaign_selection_dialog(t_window::get_main_window(), version);
	if (dialog->run_modal())
	{
		t_standard_campaign_id                               id = dialog->get_campaign_id();
		t_difficulty                                         difficulty = dialog->get_difficulty();
		t_counted_ptr<t_multi_scenario_campaign_file_header> header = dialog->get_file_header_ptr();
		t_map_header const&                                  map_header = header->get_map_header(0); // Dead in retail (never read)
		std::vector<t_player_setup>&                         setups = dialog->get_player_setups();
		bool                                                 guards_can_move = dialog->guards_can_move();

		if (!check_carryin_data(*header))
			return false;
		map = read_game_file(parent, *header, id, 0, difficulty, &setups[0], 0, header->create_carryover_data(),
		                     guards_can_move, false);
		return true;
	}
	return false;
}

VA(0x0076f630, 0xbc)
void launch_new_game(t_counted_ptr<t_adventure_map> map)
{
	close_active_sounds();

	t_adventure_frame* frame = new t_adventure_frame(map, t_window::get_main_window());

	frame->start_new_game(map);
}

VA(0x0076f6f0, 0xa3)
void t_main_menu::launch_game(t_counted_ptr<t_adventure_map> map)
{
	t_counted_ptr<t_main_menu> self = this;

	close();
	launch_new_game(map);
}

VA(0x0076f7a0, 0x1a3)
void t_main_menu::start_new_game(bool)
{
	t_counted_ptr<t_window>        parent = get_parent();
	t_counted_ptr<t_adventure_map> map;

	{
		t_item_locker locker(m_items, k_item_new_game);

		map = read_new_game(parent);
		if (map == NULL)
			return;
	}
	launch_game(map);
}

VA(0x0076f950, 0x57b)
t_counted_ptr<t_adventure_map> read_game_file(t_window* parent, t_campaign_file_header& header,
                                              t_campaign_file_ref const& file, int scenario, t_difficulty difficulty,
                                              t_player_setup* setups, int turn_duration,
                                              t_counted_const_ptr<t_carryover_data> carryover, bool guards_can_move,
                                              bool is_password_protected)
{
	close_active_sounds();

	t_owned_ptr<std::streambuf> stream(open_campaign_file(file));

	if (stream.get() == NULL)
	{
		file_open_failure(file);
		return NULL;
	}

	t_progress_bar_dialog*         progress = new t_progress_bar_dialog(parent, k_text_loading_label);
	t_progress_handler*            handler = progress->get_handler();
	bool                           shows_error = true;
	bool                           result;
	t_counted_ptr<t_adventure_map> map;

	t_game_application::set_cursor_visible(false);
	try
	{
		// The size of the map stands behind its data.
		stream->pubseekpos(header.get_map_data_end(scenario) - 4L);

		int data_size = get<int>(*stream);

		stream->pubseekpos(header.get_map_data_start(scenario));

		t_map_header const& map_header = header.get_map_header(scenario); // Dead in retail (never read)
		t_inflate_filter    filter(*stream);

		handler->set_maximum(data_size);
		map = new t_adventure_map;
		result = map->read_from_map(filter, file, scenario, header.is_multi_scenario(), header.can_choose_position(), handler,
		                             setups, difficulty, turn_duration, carryover, guards_can_move, is_password_protected);
	}
	catch (t_adventure_map::t_read_failure_no_message&)
	{
		result = false;
		shows_error = false;
	}
	catch (...)
	{
		result = false;
	}
	t_game_application::set_cursor_visible(true);
	progress->close();
	if (!result)
	{
		if (shows_error)
			ok_dialog(replace_keywords(k_text_read_failed, "%file", header.get_name()));
		return NULL;
	}
	clear_pending_messages();
	return map;
}

VA(0x0076fed0, 0xef)
t_counted_ptr<t_adventure_map> read_new_game(t_window* parent)
{
	t_counted_ptr<t_new_map_dialog> dialog = new t_new_map_dialog(parent, false);

	if (!dialog->run_modal())
		return NULL;
	return dialog->get_adventure_map();
}

VA(0x0076ffe0, 0x554)
t_counted_ptr<t_adventure_map> read_saved_game_file(t_window* parent, t_saved_game_header const& header,
                                                    std::string const& file_name, t_network_player_map const* players)
{
	std::filebuf file;

	if (file.open(file_name.c_str(), std::ios_base::in | std::ios_base::binary) == NULL)
	{
		file_open_failure(file_name);
		return NULL;
	}

	t_progress_bar_dialog*         progress = new t_progress_bar_dialog(parent, k_text_loading_label);
	t_progress_handler*            handler = progress->get_handler();
	t_inflate_filter               filter(file);
	bool                           shows_error = true;
	bool                           result;
	t_counted_ptr<t_adventure_map> map;

	t_game_application::set_cursor_visible(false);
	try
	{
		map = new t_adventure_map(header.size, header.level_count, header.terrain_random_seed, header.player_difficulty,
		                          header.turn_duration, header.guards_can_move, header.expansion);
		result = map->read(filter, handler, players);
	}
	catch (t_adventure_map::t_read_failure_no_message&)
	{
		result = false;
		shows_error = false;
	}
	catch (...)
	{
		result = false;
	}
	t_game_application::set_cursor_visible(true);
	progress->close();
	if (!result)
	{
		if (shows_error)
			ok_dialog(replace_keywords(k_text_read_failed, "%file", file_name));
		return NULL;
	}
	clear_pending_messages();
	return map;
}

VA(0x00770540, 0x1c2)
t_counted_ptr<t_adventure_map> read_saved_game(t_window* parent)
{
	t_counted_ptr<t_dialog_load_game> dialog;

	dialog = new t_dialog_load_game(parent, false);
	if (!dialog->run_modal())
		return NULL;

	t_network_player_map players;

	return read_saved_game_file(parent, dialog->get_header(), dialog->get_full_name(), &players);
}

VA(0x00770800, 0xde)
void set_local_player(unsigned long player_id, t_counted_ptr<t_adventure_map> map)
{
	t_adventure_map* adventure_map = map.get();

	if (adventure_map == NULL)
		return;
	std::vector<t_counted_ptr<t_player> > const& players = adventure_map->get_players();

	for (int i = 0; i < players.size(); i++)
	{
		t_player& player = *players[i];

		if (player.get_network_id() == player_id)
		{
			player.set_local_flag(true);
			if (!player.is_computer() && !player.is_eliminated())
				adventure_map->set_local_player(i);
		}
		else
			player.set_local_flag(false);
	}
}

VA(0x007708e0, 0x3e6)
t_counted_ptr<t_adventure_map> read_network_game(t_window* parent, unsigned long player_id, std::streambuf& stream,
                                                 t_owned_ptr<t_memory_buffer>& buffer)
{
	bool                           shows_error = true;
	bool                           result;
	t_counted_ptr<t_adventure_map> map;
	t_saved_game_header            header; // Dead in retail (never used): the game constructs it

	t_game_application::set_cursor_visible(false);

	t_progress_bar_dialog* progress = new t_progress_bar_dialog(parent, k_text_receiving_label);
	t_progress_handler*    handler = progress->get_handler();
	int                    size = 0;

	stream >> size;

	t_owned_array<char> data(new char[size]);

	stream.sgetn(data.get(), size);
	buffer.reset(new t_memory_buffer);
	buffer->sputn(data.get(), size);
	buffer->compact();
	buffer->reset_for_read();
	try
	{
		map = new t_adventure_map;
		result = map->read(*buffer, handler, NULL);
	}
	catch (t_adventure_map::t_read_failure_no_message&)
	{
		result = false;
		shows_error = false;
	}
	catch (...)
	{
		result = false;
	}
	progress->close();
	t_game_application::set_cursor_visible(true);
	if (!result)
	{
		if (shows_error)
			ok_dialog(k_text_general_error);
		return NULL;
	}
	set_local_player(player_id, map);
	return map;
}

VA(0x00770cd0, 0x352)
t_counted_ptr<t_adventure_map> read_restarted_game(t_window* parent, t_adventure_map* map)
{
	t_campaign_file_ref const&            file = map->get_file_ref();
	t_counted_ptr<t_campaign_file_header> header = create_campaign_file_header(file, NULL);

	if (header.get() == NULL)
	{
		file_open_failure(file);
		return NULL;
	}

	t_map_header const&                          map_header = header->get_map_header(map->get_map_number());
	std::vector<t_counted_ptr<t_player> > const& players = map->get_players();
	std::vector<t_player_setup>                  setups;

	for (t_player_color color = k_player_red; color < k_max_players; enum_incr(color))
	{
		if (!map_header.is_present[color])
			continue;

		std::vector<t_counted_ptr<t_player> >::const_iterator it;

		for (it = players.begin(); true; it++)
		{
			assert(it != players.end());
			if ((*it)->get_color() == color)
				break;
		}

		t_player const& player = **it;
		t_player_setup  setup;

		setup.name = player.get_name();
		setup.is_human = !player.is_computer();
		setup.color = color;
		setup.alignment = player.get_alignment();
		setups.push_back(setup);
	}
	assert(!setups.empty());
	return read_game_file(parent, *header, file, map->get_map_number(), map->get_player_difficulty(), &setups[0],
	                      map->get_turn_duration_index(), map->get_carry_in_data(), map->guards_can_move(), false);
}

// The map after the one that was won. Unset after the last one, and also after "Cancel" in the
// window of the next map. Then the victory is lost, for nothing has saved it.
VA(0x00771070, 0x6d1)
t_counted_ptr<t_adventure_map> read_next_scenario(t_window* parent, t_adventure_map& map, bool* is_finished)
{
	assert(map.is_multi_scenario());
	if (is_finished != NULL)
		*is_finished = false;

	t_campaign_file_ref const&                           file = map.get_file_ref();
	t_counted_ptr<t_multi_scenario_campaign_file_header> header = create_multi_scenario_campaign_file_header(file, NULL);

	if (header.get() == NULL)
	{
		file_open_failure(file);
		return NULL;
	}

	t_map_header const& map_header = header->get_map_header(map.get_map_number());
	std::string         epilogue = map_header.epilogue.get_text();

	if (!epilogue.empty())
	{
		t_counted_ptr<t_multi_scenario_dialog> dialog =
			new t_multi_scenario_dialog(t_window::get_main_window(), header, map.get_map_number(), false, NULL);

		dialog->run_modal();
	}

	int scenario = map.get_map_number() + 1;

	if (scenario >= header->get_map_count())
	{
		if (is_finished != NULL)
			*is_finished = true;
		header->save_carryover_data(map.build_carry_out_data());
		return NULL;
	}

	t_counted_ptr<t_multi_scenario_dialog> dialog =
		new t_multi_scenario_dialog(t_window::get_main_window(), header, scenario, true, &map);

	if (!dialog->run_modal())
		return NULL;

	std::vector<t_player_setup> setups;

	create_default_player_setup_vector(header->get_map_header(scenario)).swap(setups);

	// With a choice of positions, the players keep those that they had.
	if (header->get_position_choice().is_enabled())
	{
		t_map_header const& next_header = header->get_map_header(scenario);
		bool                has_human = false;
		int                 i;

		for (i = 0; !has_human && i < k_max_players; i++)
		{
			t_player_color color = static_cast<t_player_color>(i);

			if (next_header.is_present[i] && map.get_player(color) != NULL && !map.get_player(color)->is_computer())
				has_human = true;
		}
		if (has_human)
		{
			for (i = 0; i < k_max_players; i++)
			{
				t_player_color                        color = static_cast<t_player_color>(i);
				std::vector<t_player_setup>::iterator it;

				for (it = setups.begin(); it != setups.end(); it++)
				{
					if (it->color == color)
						break;
				}
				if (it == setups.end())
					continue;
				it->is_human = map.get_player(color) != NULL && !map.get_player(color)->is_computer();
				if (map.get_player(color) != NULL)
					it->name = map.get_player(color)->get_name();
			}
		}
	}
	return read_game_file(parent, *header, file, scenario, map.get_player_difficulty(), &setups[0], 0,
	                      map.build_carry_out_data(), map.guards_can_move(), map.is_password_protected());
}

VA(0x00771750, 0xf7)
void launch_saved_game(t_counted_ptr<t_adventure_map> map)
{
	t_adventure_frame* frame = new t_adventure_frame(map, t_window::get_main_window());

	if (get_network_manager()->is_active())
		frame->net_send_full_update(k_all_network_players, true);
	frame->start_saved_game();
}

VA(0x00771850, 0x1f7)
void t_main_menu::load_game_clicked(t_button* button)
{
	get_network_manager()->terminate();

	t_counted_ptr<t_window>        parent = get_parent();
	t_counted_ptr<t_adventure_map> map;

	{
		t_item_locker locker(m_items, k_item_load_game);

		map = read_saved_game(parent);
		if (map == NULL)
			return;
	}

	t_counted_ptr<t_main_menu> self = this;

	close();
	launch_saved_game(map);
}

VA(0x00771a50, 0x16)
void t_main_menu::on_size_change(t_screen_rect const& rect)
{
	set_resolution(rect.width());
}

VA(0x00771a70, 0x21c)
void t_main_menu::multiplayer_clicked(t_button* button)
{
	t_scroll_menu* menu = new t_scroll_menu(this);

	menu->add_item(k_text_host_game, bound_handler(*this, &t_main_menu::host_game_clicked));
	menu->add_item(k_text_join_game, bound_handler(*this, &t_main_menu::join_game_clicked));

	t_screen_rect rect = to_client(button->get_screen_rect());

	m_menu_position = rect.top_left();
	menu->open(m_menu_position);
}

VA(0x00771c90, 0x278)
void t_main_menu::host_game_clicked()
{
	t_scroll_menu* menu = new t_scroll_menu(this);

	menu->add_item(k_text_gamespy, bound_handler(*this, &t_main_menu::host_gamespy_clicked));
	menu->add_item(k_text_tcpip, bound_handler(*this, &t_main_menu::host_tcpip_clicked));
	menu->add_item(k_text_lan, bound_handler(*this, &t_main_menu::host_lan_clicked));
	menu->open(m_menu_position);
}

VA(0x00771f10, 0x326)
void t_main_menu::join_game_clicked()
{
	t_counted_ptr<t_main_menu>    self = this;
	t_counted_ptr<t_network_join> dialog = new t_network_join(this);

	if (!dialog->run_modal())
	{
		get_network_manager()->terminate();
		return;
	}

	t_network_address address;

	if (!dialog->get_selected_address(address))
	{
		get_network_manager()->terminate();
		ok_dialog(k_text_join_no_connection);
		return;
	}

	std::string player_name;

	get_config_value(k_player_name_value, player_name);
	if (dialog->is_tcp_ip())
		get_network_manager()->set_max_payload(k_tcp_ip_payload);
	else
		get_network_manager()->set_max_payload(k_ipx_payload);
	self->net_join(player_name, address, dialog->get_password());
}

namespace
{
// The messages wait from the result of the connection until the dialog for it can take them.
class t_connection_result_holder
{
public:
	~t_connection_result_holder()
	{
		get_network_manager()->suspend_messages(false);
	}
};
}

// Ends the connection.
//
// Evidence: net_join() and net_host() are other code when they call terminate()
// of the manager themselves.
static inline void terminate_network()
{
	get_network_manager()->terminate();
}

VA(0x00772240, 0x5df)
void t_main_menu::net_join(std::string const& player_name, t_network_address const& address, std::string const& password)
{
	t_network_message_processor_registration registration(this);
	t_network_manager*                       manager = get_network_manager().get();
	t_network_application_description        description(true);

	if (password.size() != 0 && password[0] != 0)
		description.set_password(password);
	m_setup_message = NULL;
	if (!manager->start_join(player_name, description, address))
	{
		terminate_network();
		ok_dialog(k_text_failed_connect);
		return;
	}
	m_message_dialog = new t_basic_dialog(NULL);
	m_message_dialog->set_text(k_text_connecting);
	m_message_dialog->add_cancel_button();
	m_message_dialog->open();

	int                                     result = m_message_dialog->run_modal();
	t_owned_ptr<t_connection_result_holder> holder(new t_connection_result_holder);

	switch (result)
	{
	case t_basic_dialog::k_result_cancel:
		terminate_network();
		return;
	case k_result_invalid_password:
		ok_dialog(k_text_invalid_password);
		terminate_network();
		return;
	case k_result_failed:
		ok_dialog(k_text_failed_connect);
		terminate_network();
		return;
	}
	m_message_dialog = NULL;
	if (!manager->is_active())
		return;

	t_counted_ptr<t_network_setup> setup = new t_network_setup(this);

	holder.reset();
	if (m_setup_message != NULL)
	{
		setup->process_message(m_setup_message);
		m_setup_message = NULL;
	}
	if (!setup->run_modal())
	{
		terminate_network();
		return;
	}
	m_message_dialog = new t_basic_dialog(NULL);
	m_message_dialog->set_text(k_text_awaiting_state);
	m_message_dialog->open();
	m_message_dialog->run_modal();
	m_message_dialog = NULL;
	// Evidence: without it the unwind map has 16 states, the original has 17.
	return;
}

VA(0x00772850, 0x8)
void t_main_menu::host_lan_clicked()
{
	host_game(true);
}

VA(0x00772860, 0x8)
void t_main_menu::host_tcpip_clicked()
{
	host_game(false);
}

VA(0x00772870, 0x5)
void t_main_menu::host_gamespy_clicked()
{
	launch_gamespy_arcade();
}

VA(0x00772880, 0x193)
void t_main_menu::host_game(bool is_lan)
{
	t_counted_ptr<t_main_menu> self = this;
	t_counted_ptr<t_host_game> dialog = new t_host_game(this, is_lan);
	int                        result = dialog->run_modal();

	if (result == t_host_game::k_result_cancel)
		return;
	m_game_info = dialog->get_game_info();
	m_game_info->m_is_lan = is_lan;
	net_host(result == t_host_game::k_result_new_game);
}

// Retail bug: a new map that cannot be read crashes the game of the host, which asks for the map
// only when it loads a saved game.
VA(0x00772a20, 0xb91)
void t_main_menu::net_host(bool is_new_game)
{
	t_owned_ptr<t_network_address> address;
	t_network_game_info*           game_info = m_game_info.get();

	try
	{
		if (!game_info->m_is_lan)
		{
			get_network_manager()->set_max_payload(k_tcp_ip_payload);
			address.reset(new t_network_address(k_network_protocol_tcp_ip));
			address->set_port(m_game_info->m_port);
		}
		else
		{
			get_network_manager()->set_max_payload(k_ipx_payload);
			address.reset(new t_network_address(k_network_protocol_ipx));
		}
	}
	catch (...)
	{
		ok_dialog(k_text_creation_failure);
		return;
	}

	t_network_application_description description(m_game_info->m_session_name, true);
	bool                              has_password = false;

	if (m_game_info->m_password.size() != 0 && m_game_info->m_password[0] != 0)
	{
		description.set_password(m_game_info->m_password);
		has_password = true;
	}
	description.set_max_players(m_game_info->m_max_players);

	t_network_message_processor_registration registration(this);
	t_network_manager*                       manager = get_network_manager().get();

	if (is_new_game)
	{
		t_counted_ptr<t_new_map_dialog> dialog = new t_new_map_dialog(this, true);

		if (!dialog->run_modal())
		{
			terminate_network();
			return;
		}
		if (!check_carryin_data(dialog->get_file_header()))
		{
			terminate_network();
			return;
		}

		t_map_header const& header = dialog->get_file_header().get_map_header(0);

		description.set_application_data(header.name, header.description, header.difficulty, has_password, header.expansion);
		if (!manager->start_host(m_game_info->m_player_name, description, *address))
		{
			terminate_network();
			ok_dialog(k_text_cannot_host_session);
			return;
		}

		t_counted_ptr<t_network_setup> setup =
			new t_network_setup(this, header, m_game_info->m_player_name, !game_info->m_is_lan);

		manager->set_accepting_players(true);
		if (!setup->run_modal())
		{
			terminate_network();
			return;
		}
		manager->set_accepting_players(false);

		t_counted_ptr<t_adventure_map> map = read_game_file(
			t_window::get_main_window(), dialog->get_file_header(), dialog->get_file_name(), 0, setup->get_difficulty(),
			setup->get_player_setup(), setup->get_turn_time_limit(), dialog->get_file_header().create_carryover_data(),
			setup->get_guards_move(), setup->is_password_checked());

		set_new_game_players(map, setup->get_player_setup());
		if (setup->is_password_checked() && !request_player_passwords(map.get()))
		{
			terminate_network();
			return;
		}
		launch_game(map);
	}
	else
	{
		t_counted_ptr<t_dialog_load_game> dialog = new t_dialog_load_game(this, true);

		if (!dialog->run_modal())
			return;
		else
		{
			t_saved_game_header const& header = dialog->get_header();

			if (header.version < k_saved_game_version_with_teams)
			{
				ok_dialog(k_text_old_saved_game_multiplayer);
				return;
			}
			description.set_application_data(header.map_name, header.description, header.map_difficulty, has_password,
			                                 header.expansion);
			if (!manager->start_host(m_game_info->m_player_name, description, *address))
			{
				terminate_network();
				ok_dialog(k_text_cannot_host_session);
				return;
			}

			t_counted_ptr<t_network_setup> setup =
				new t_network_setup(this, header, m_game_info->m_player_name, !game_info->m_is_lan);

			manager->set_accepting_players(true);
			if (!setup->run_modal())
			{
				terminate_network();
				return;
			}
			manager->set_accepting_players(false);

			t_player_setup const*          setups = setup->get_player_setup();
			t_network_player_map           players(setups);
			t_counted_ptr<t_adventure_map> map = read_saved_game_file(this, header, dialog->get_full_name(), &players);

			// Retail bug: only here the connection stays open. The other players wait at a message
			// without a button until the host begins or loads another game.
			if (map == NULL)
				return;
			else
			{
				set_loaded_game_players(map, setups);
				launch_saved_game(map);
			}
		}
	}
}

VA(0x00773620, 0x195)
void t_main_menu::replay_intro_clicked(t_expansion_version version)
{
	set_visible(false);

	t_sound_cache music = get_music_playing();

	stop_music();

	t_cinematic_window* window = new t_cinematic_window(t_window::get_main_window());
	bool                selects_sound_track = false;
	int                 sound_track = 0;

	if (k_text_cinematic_sound_track.c_str() != NULL)
	{
		sound_track = atoi(k_text_cinematic_sound_track.c_str());
		selects_sound_track = true;
	}
	window->init_bink(window, k_intro_names[version], std::string(), *k_intro_texts[version], k_intro_frames[version],
	                  selects_sound_track, sound_track);
	window->run_modal(true);
	set_visible(true);
	play_music(music);
}

VA(0x007737c0, 0x5dc)
void t_main_menu::options_clicked(t_button* button)
{
	t_scroll_menu* menu = new t_scroll_menu(this);

	menu->add_item(k_text_settings, bound_handler(*this, &t_main_menu::settings_clicked));
	menu->add_item(k_text_high_score, bound_handler(*this, &t_main_menu::high_score_clicked));
	menu->add_item(k_text_replay_intro,
	               add_argument(bound_handler(*this, &t_main_menu::replay_intro_clicked), k_original_game));

	int expansion = get_installed_expansion();

	if (expansion >= k_gathering_storm && cinematic_exists(k_intro_names[k_gathering_storm]))
		menu->add_item(k_text_replay_storm_intro,
		               add_argument(bound_handler(*this, &t_main_menu::replay_intro_clicked), k_gathering_storm));
	if (expansion >= k_winds_of_war && cinematic_exists(k_intro_names[k_winds_of_war]))
		menu->add_item(k_text_replay_x2_intro,
		               add_argument(bound_handler(*this, &t_main_menu::replay_intro_clicked), k_winds_of_war));
	menu->add_item(k_text_credits, bound_handler(*this, &t_main_menu::credits_clicked));
	menu->open(to_client(button->get_screen_rect()).top_left());
}

// Retail bug: the line for the options is the fourth, and this highlights the third.
VA(0x00773da0, 0x213)
void t_main_menu::settings_clicked()
{
	t_item_locker                   locker(m_items, k_item_multiplayer);
	t_counted_ptr<t_options_dialog> dialog = new t_options_dialog(this);

	if (!dialog->run_modal())
		return;
	switch (dialog->get_resolution())
	{
	case k_low_resolution_width:
		::set_resolution(k_low_resolution_width, k_low_resolution_height, true, dialog->get_screen_mode());
		move(t_screen_rect(0, 0, k_low_resolution_width, k_low_resolution_height));
		break;
	case k_medium_resolution_width:
		::set_resolution(k_medium_resolution_width, k_medium_resolution_height, true, dialog->get_screen_mode());
		move(t_screen_rect(0, 0, k_medium_resolution_width, k_medium_resolution_height));
		break;
	case k_high_resolution_width:
		::set_resolution(k_high_resolution_width, k_high_resolution_height, true, dialog->get_screen_mode());
		move(t_screen_rect(0, 0, k_high_resolution_width, k_high_resolution_height));
		break;
	}
}

VA(0x00773fc0, 0x106)
void t_main_menu::high_score_clicked()
{
	t_counted_ptr<t_window>      parent = get_parent();
	t_counted_ptr<t_high_scores> scores = read_high_scores_file();

	if (scores)
	{
		t_counted_ptr<t_high_score_dialog> dialog;

		dialog = new t_high_score_dialog(parent, *scores, true);
		dialog->run_modal();
	}
}

VA(0x007740d0, 0x2ec)
void t_main_menu::credits_clicked()
{
	t_screen_rect const& rect = m_bitmaps->find("credits")->get_rect();
	t_cinematic_window*  window = new t_cinematic_window(this);
	int                  i;

	window->init_text_only(k_text_game_credits, rect, 90000, t_pixel_24(255, 255, 255), true, t_pixel_24(0, 0, 0));
	for (i = 0; i < k_item_count; i++)
		m_items[i].set_visible(false);

	t_sound_cache music = get_music_playing();
	t_sound_cache credits_music("credits");

	stop_music();
	play_music(credits_music);
	window->run_modal(true);
	play_music(music);
	for (i = 0; i < k_item_count; i++)
		m_items[i].set_visible(true);
}

// Retail bug: the line for this is the fifth, but the number says the sixth, so
// that none is highlighted.
VA(0x007743c0, 0x103)
void t_main_menu::quit_clicked(t_button* button)
{
	t_item_locker locker(m_items, 5);

	if (yes_no_dialog(k_text_do_you_want_to_quit))
	{
		get_network_manager()->terminate();
		t_game_application::exit(EXIT_SUCCESS);
	}
}

VA(0x007744d0, 0x53)
bool t_main_menu::menu_click(int item)
{
	switch (item)
	{
	case k_menu_quit:
		quit_clicked(NULL);
		return true;
	case k_menu_load_game:
		load_game_clicked(NULL);
		return true;
	case k_menu_new_game:
		new_game_clicked(NULL);
		return true;
	case k_menu_verify_external_strings:
		verify_external_strings();
		return true;
	}
	return false;
}

VA(0x00774530, 0x2e)
bool t_main_menu::key_press(char character)
{
	switch (character)
	{
	case '\r':
		if (memory_window_is_open())
			close_memory_window();
		else
			show_memory_window();
		return true;
	}
	return t_window::key_press(character);
}

// Evidence: the debug build has a message for the developers in this function, in the next one and
// in net_start_receive_game; the texts are a guess.
bool t_main_menu::net_async_connected(long result)
{
	DEBUG_MESSAGE("net_async_connected\n");
	if (m_message_dialog)
	{
		get_network_manager()->suspend_messages(true);
		if (result == DPN_OK)
			m_message_dialog->close_click_result(NULL, k_result_connected);
		else
			m_message_dialog->close_click_result(
				NULL, result == DPNERR_INVALIDPASSWORD ? k_result_invalid_password : k_result_failed);
	}
	return true;
}

bool t_main_menu::net_async_disconnected(long reason)
{
	DEBUG_MESSAGE("net_async_disconnected\n");
	if (m_message_dialog)
		m_message_dialog->close_click_result(NULL, t_basic_dialog::k_result_cancel);
	return true;
}

void t_main_menu::net_wrong_password(t_network_message* message)
{
	ok_dialog(k_text_password_incorrect);
	net_enter_password(message);
}

VA(0x00774560, 0x346)
bool t_main_menu::process_message(t_counted_ptr<t_network_message> message)
{
	switch (get<t_network_message_type>(*message))
	{
	case k_message_connected:
		net_async_connected(get<int>(*message));
		return true;
	case k_message_disconnected:
		net_async_disconnected(get<int>(*message));
		return true;
	case k_message_map_replaced:
		net_start_receive_game(message);
		return true;
	case k_message_setup:
		m_setup_message = message;
		message->reset_for_read();
		return true;
	case k_message_choose_password:
		net_choose_password(message.get());
		return true;
	case k_message_enter_password:
		net_enter_password(message.get());
		return true;
	case k_message_wrong_password:
		net_wrong_password(message.get());
		return true;
	case k_message_password_cancelled:
		net_password_cancelled(message.get());
		return true;
	default:
		return false;
	}
}

// Retail bug: this runs inside the handling of a message, and until it returns no other one is
// handled. If the game begins with a computer player of this computer who attacks a human
// elsewhere, the answer never comes.
VA(0x007748b0, 0x2f8)
void t_main_menu::net_start_receive_game(t_counted_ptr<t_network_message> message)
{
	DEBUG_MESSAGE("net_start_receive_game\n");
	if (m_message_dialog)
		m_message_dialog->close_click_result(NULL, k_result_connected);

	t_counted_ptr<t_window>        parent = get_parent();
	t_owned_ptr<t_memory_buffer>   buffer;
	t_counted_ptr<t_adventure_map> map =
		read_network_game(parent, get_network_manager()->get_local_player_id(), *message, buffer);

	if (map == NULL)
	{
		get_network_manager()->terminate();
		// Retail bug: read_network_game has shown this message already, so it comes twice.
		ok_dialog(k_text_general_error);
		return;
	}
	clear_pending_messages();
	close();

	t_adventure_frame* frame = new t_adventure_frame(map, parent);

	frame->swap_map_image(buffer);
	if (map->get_current_player().is_local())
		frame->start_saved_game();
	else
		frame->start_network_game(map);
}

VA(0x00774bb0, 0x29e)
void t_main_menu::net_choose_password(t_network_message* message)
{
	t_player_color color = static_cast<t_player_color>(get<unsigned char>(*message));

	m_password_dialog = new t_dialog_password(true, color, NULL);

	bool                             has_password = m_password_dialog->run_modal() != t_dialog_password::k_result_cancel;
	t_counted_ptr<t_network_message> answer = new t_network_message(k_message_password_chosen);

	put(*answer, static_cast<unsigned char>(color));
	put(*answer, has_password);
	if (has_password)
		write_string16(*answer, m_password_dialog->get_password());
	get_network_manager()->send(message->get_sender_id(), answer);
}

VA(0x00774e50, 0x358)
void t_main_menu::net_enter_password(t_network_message* message)
{
	t_player_color color = static_cast<t_player_color>(get<unsigned char>(*message));

	m_password_dialog = new t_dialog_password(false, color, NULL);

	int result = m_password_dialog->run_modal();

	if (result == t_dialog_password::k_result_cancel)
	{
		t_counted_ptr<t_network_message> answer = new t_network_message(k_message_password_cancelled);

		put(*answer, static_cast<unsigned char>(color));
		get_network_manager()->send(k_all_network_players, answer);
		if (m_message_dialog)
			m_message_dialog->close_click_result(NULL, t_basic_dialog::k_result_cancel);
	}
	else if (result != t_dialog_password::k_result_given_up)
	{
		t_counted_ptr<t_network_message> answer = new t_network_message(k_message_password_entered);

		put(*answer, static_cast<unsigned char>(color));
		write_string16(*answer, m_password_dialog->get_password());
		get_network_manager()->send(message->get_sender_id(), answer);
	}
}

DATA_AT(0x00abe088)
static t_external_string const k_text_password_entry_cancelled("password_entry_cancelled");

VA(0x007752c0, 0x25a)
void t_main_menu::net_password_cancelled(t_network_message* message)
{
	if (m_message_dialog)
		m_message_dialog->close_click_result(NULL, t_basic_dialog::k_result_cancel);
	if (m_password_dialog != NULL)
		m_password_dialog->close_with_result(t_dialog_password::k_result_given_up);

	t_player_color color = static_cast<t_player_color>(get<unsigned char>(*message));

	ok_dialog(replace_keywords(k_text_password_entry_cancelled, "%color", get_player_color_name(color)));
}

VA(0x00775520, 0x7b)
bool t_main_menu::key_down(t_key_event event)
{
	if (event.check_key_event(k_key_f4))
	{
		toggle_fullscreen();
		return true;
	}
	return false;
}
