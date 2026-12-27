#include "precompiled.h"

#include "host_game.h"

#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "configuration.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "key_code.h"
#include "player_name_value.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "text_edit_window.h"
#include "text_window.h"

#include <cstdlib>

static char const* k_session_name_value = "Multiplayer_Session_Name";
static char const* k_port_value = "Multiplayer_Port_Number";
static char const* k_password_value = "Multiplayer_Password";
static char const* k_player_count_value = "Multiplayer_Player_Count";

static int const k_min_players = 2;
static int const k_max_players = 6;
static int const k_drop_shadow_size = 5;

DATA_AT(0x00ab95f8)
static t_bitmap_group_cache k_host_game_bitmaps("dialog.multiplayer.host");
DATA_AT(0x00ab95e8)
static t_button_cache k_button("large_button");
DATA_AT(0x00ab95d0)
static t_external_string const k_text_session_name("host_game_server_name");
DATA_AT(0x00ab95b8)
static t_external_string const k_text_password("host_game_server_password");
DATA_AT(0x00ab95a0)
static t_external_string const k_text_player_name("host_game_player_name");
DATA_AT(0x00ab9588)
static t_external_string const k_text_port("host_game_game_port");
DATA_AT(0x00ab9570)
static t_external_string const k_text_max_players("host_game_number_players");
DATA_AT(0x00ab9558)
static t_external_string const k_text_title("main_menu_host_game");
DATA_AT(0x00ab9540)
static t_external_string const k_text_cancel("host_game_cancel");
DATA_AT(0x00ab9528)
static t_external_string const k_text_create("host_game_create");
DATA_AT(0x00ab9510)
static t_external_string const k_text_load_saved("host_load_saved");
DATA_AT(0x00ab94f8)
static t_external_string const k_text_valid_session_name("multiplayer_valid_server_name");
DATA_AT(0x00ab94e0)
static t_external_string const k_text_valid_port("multiplayer_valid_port");
DATA_AT(0x00ab94c8)
extern t_external_string const k_text_valid_player_name("multiplayer_valid_player_name");

VA(0x006cb110, 0x17e)
t_host_game::t_host_game(t_window* parent, bool hide_port)
	: t_window(k_invisible, parent)
	, m_hide_port(hide_port)
{
	m_bitmaps = k_host_game_bitmaps.get();
	create_windows(parent);

	t_screen_rect parent_rect = parent->get_client_rect();
	t_screen_rect rect = m_bitmaps->get_rect();

	rect += t_screen_point((parent_rect.width() - rect.width()) / 2, (parent_rect.height() - rect.height()) / 2);
	rect.right += k_drop_shadow_size;
	rect.bottom += k_drop_shadow_size;
	init(rect);
}

VA(0x006cb380, 0x20)
void t_host_game::ok_clicked(t_button* button)
{
	m_modal_result = k_result_new_game;
	if (create_game_info())
		close();
}

VA(0x006cb3a0, 0x20)
void t_host_game::load_saved_game_clicked(t_button* button)
{
	m_modal_result = k_result_load_game;
	if (create_game_info())
		close();
}

// Takes the host's entries into a new game description, or says what is wrong and puts the
// cursor into that field: the session name, then the player name, must have something after
// their leading spaces, and the port, when the dialog shows one, must be a number other than
// zero (a hidden port is stored as zero). Only a valid set is remembered in the configuration,
// and there with the texts as typed, leading spaces included.
VA(0x006cb3c0, 0x6f7)
bool t_host_game::create_game_info()
{
	m_game_info = new t_network_game_info;

	std::string& session_name = m_game_info->m_session_name;
	std::string& player_name = m_game_info->m_player_name;

	session_name = m_session_name_window->get_text();
	player_name = m_player_name_window->get_text();
	if (session_name.size() != 0)
	{
		while (session_name[0] == ' ')
			session_name.erase(session_name.begin());
	}
	if (session_name.size() == 0 || session_name[0] == '\0')
	{
		ok_dialog(k_text_valid_session_name);
		m_session_name_window->begin_edit();
		return false;
	}
	if (!player_name.empty())
	{
		while (player_name[0] == ' ')
			player_name.erase(player_name.begin());
	}
	if (player_name.size() == 0 || player_name[0] == '\0')
	{
		ok_dialog(k_text_valid_player_name);
		m_player_name_window->begin_edit();
		return false;
	}
	m_game_info->m_max_players = m_max_players_scrollbar->get_position();
	m_game_info->m_password = m_password_window->get_text();
	if (m_hide_port)
		m_game_info->m_port = 0;
	else
	{
		std::string text = m_port_window->get_text();
		int         port;

		if (!text.empty())
		{
			while (text[0] == ' ')
				text.erase(text.begin());
		}
		port = atoi(text.c_str());
		if (port == 0 || text.size() == 0 || text[0] == '\0')
		{
			ok_dialog(k_text_valid_port);
			m_port_window->set_text("");
			m_port_window->begin_edit();
			return false;
		}
		m_game_info->m_port = port;
	}
	set_config_value(k_player_name_value, m_player_name_window->get_text());
	set_config_value(k_session_name_value, m_session_name_window->get_text());
	set_config_value(k_password_value, m_password_window->get_text());
	set_config_value(k_player_count_value, format_string("%d", m_max_players_scrollbar->get_position()));
	if (!m_hide_port)
		set_config_value(k_port_value, m_port_window->get_text());
	return true;
}

VA(0x006cbbe0, 0x20)
t_counted_ptr<t_network_game_info> t_host_game::get_game_info() const
{
	return m_game_info;
}

// Evidence: the Mac version has it at this place (0x61f180).
void t_host_game::cancel_clicked(t_button* button)
{
	m_modal_result = 0;
	close();
}

VA(0x006cbc00, 0xb1)
void t_host_game::scrollbar_move(t_scrollbar* scrollbar, int position)
{
	std::string text = format_string("%s  %d", k_text_max_players.c_str(), position);

	m_max_players_window->set_text(text);
}

VA(0x006cbcc0, 0x12e)
t_screen_point t_host_game::find_location(std::string const& name) const
{
	t_bitmap_layer const* layer = m_bitmaps->find(name.c_str());

	return m_background->to_client(layer->get_rect().top_left());
}

VA(0x006cbdf0, 0x101)
t_screen_rect t_host_game::find_rect(std::string const& name) const
{
	t_bitmap_layer const* layer = m_bitmaps->find(name.c_str());

	return layer->get_rect();
}

// Builds the dialog for hosting a game. Every field starts with what the configuration
// remembers from the last time; without that the port is 4377, the number of players the
// maximum, the names are their own captions and the password is empty. The port field and its
// background are left out when the port is hidden.
VA(0x006cbf00, 0x1ff9)
void t_host_game::create_windows(t_window* parent)
{
	t_screen_rect       rect;
	t_help_block const& shared_help = get_help_block("shared");
	t_help_block const& help = get_help_block("multiplayer_host");
	t_pixel_24          text_color(0, 0, 0);
	t_pixel_24          shadow_color(200, 200, 200);

	m_background = new t_bitmap_layer_window(m_bitmaps->find("background"), t_screen_point(0, 0), this);
	m_background->set_drop_shadow(true);

	t_screen_point origin = -m_background->get_screen_rect().top_left();
	t_button*      button;

	button = new t_button(k_button.get(), find_location("cancel_button"), this, k_text_cancel);
	button->set_click_handler(bound_handler(*this, &t_host_game::cancel_clicked));
	set_help(button, shared_help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape));
	button = new t_button(k_button.get(), find_location("ok_button"), this, k_text_create);
	button->set_click_handler(bound_handler(*this, &t_host_game::ok_clicked));
	set_help(button, help, "create");
	button->add_hotkey(t_key_event(k_key_enter));
	button = new t_button(k_button.get(), find_location("load_saved_game"), this, k_text_load_saved);
	button->set_click_handler(bound_handler(*this, &t_host_game::load_saved_game_clicked));
	set_help(button, help, "load_saved");

	std::string    text;
	t_text_window* text_window;

	if (!m_hide_port)
	{
		t_counted_ptr<t_window> port_background
			= new t_bitmap_layer_window(m_bitmaps->find("Port.Input.Background"), t_screen_point(0, 0), this);

		rect = m_bitmaps->find("Port")->get_rect() - port_background->get_screen_rect().top_left();
		text_window = new t_text_window(get_font(rect.height()), rect, port_background.get(), k_text_port, text_color);
		text_window->set_drop_shadow(true, shadow_color);
		text_window->set_center_horizontal();
		set_help(text_window, help, "game_port");
		if (!get_config_value(k_port_value, text))
			text = "4377";
		rect = m_bitmaps->find("port.input")->get_rect();
		m_port_window = new t_text_edit_window(get_font(rect.height()), rect, this, text, text_color);
		m_port_window->set_drop_shadow(true, shadow_color);
		set_help(m_port_window, help, "game_port");
	}
	if (!get_config_value(k_player_count_value, text))
		text = format_string("%d", k_max_players);

	int           player_count = atoi(text.c_str());
	t_screen_rect scrollbar_rect = find_rect("max_Players_Scrollbar");

	m_max_players_scrollbar = new t_scrollbar(scrollbar_rect.top_left(), scrollbar_rect.width(), m_background.get(),
	                                          k_min_players, k_max_players, false);

	t_handler_2<t_scrollbar*, int> handler = bound_handler(*this, &t_host_game::scrollbar_move);

	m_max_players_scrollbar->set_position(player_count);
	m_max_players_scrollbar->set_handler(handler);
	set_help(m_max_players_scrollbar, help, "num_players");
	rect = m_bitmaps->find("Player Name")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height()), rect, m_background.get(), k_text_player_name, text_color);
	text_window->set_drop_shadow(true, shadow_color);
	text_window->set_center_horizontal();
	set_help(text_window, help, "player_name");
	rect = m_bitmaps->find("Server Name")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height()), rect, m_background.get(), k_text_session_name, text_color);
	text_window->set_drop_shadow(true, shadow_color);
	text_window->set_center_horizontal();
	set_help(text_window, help, "server_name");
	rect = m_bitmaps->find("Server Password")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height()), rect, m_background.get(), k_text_password, text_color);
	text_window->set_drop_shadow(true, shadow_color);
	text_window->set_center_horizontal();
	set_help(text_window, help, "password");
	rect = m_bitmaps->find("host.game.text")->get_rect() + origin;
	text_window = new t_text_window(get_font(rect.height()), rect, m_background.get(), k_text_title, text_color);
	text_window->set_drop_shadow(true, shadow_color);
	text_window->set_center_horizontal();
	rect = m_bitmaps->find("Max Players")->get_rect() + origin;

	std::string max_players_text
		= format_string("%s  %d", k_text_max_players.c_str(), player_count);

	m_max_players_window = new t_text_window(get_font(rect.height()), rect, m_background.get(), max_players_text,
	                                         text_color);
	m_max_players_window->set_drop_shadow(true, shadow_color);
	set_help(m_max_players_window, help, "num_players");
	rect = m_bitmaps->find("player.name.input")->get_rect();
	if (!get_config_value(k_player_name_value, text))
		text = k_text_player_name;
	m_player_name_window = new t_text_edit_window(get_font(rect.height()), rect, this, text, text_color);
	m_player_name_window->set_drop_shadow(true, shadow_color);
	set_help(m_player_name_window, help, "player_name");
	rect = m_bitmaps->find("server.name.input")->get_rect();
	if (!get_config_value(k_session_name_value, text))
		text = k_text_session_name;
	m_session_name_window = new t_text_edit_window(get_font(rect.height()), rect, this, text, text_color);
	m_session_name_window->set_drop_shadow(true, shadow_color);
	set_help(m_session_name_window, help, "server_name");
	if (!get_config_value(k_password_value, text))
		text = "";
	rect = m_bitmaps->find("server.password.input")->get_rect();
	m_password_window = new t_text_edit_window(get_font(rect.height()), rect, this, text, text_color);
	m_password_window->set_drop_shadow(true, shadow_color);
	set_help(m_password_window, help, "password");
}
