#include "precompiled.h"

#include "dialog_network_join.h"

#include <algorithm>
#include <stdlib.h>
#include <string.h>

#include "bitmap_group_cache.h"
#include "bitmap_group_window.h"
#include "button.h"
#include "button_cache.h"
#include "configuration.h"
#include "adventure_sounds.h"
#include "difficulty.h"
#include "expansion_version.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "hero_portrait.h"
#include "host_game.h"
#include "installed_expansion.h"
#include "interface_help.h"
#include "key_event.h"
#include "main_menu.h"
#include "mouse_event.h"
#include "network_direct_connect.h"
#include "network_host_info.h"
#include "network_manager.h"
#include "network_message.h"
#include "network_peer.h"
#include "player_name_value.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "sound.h"
#include "sound_configurations.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"
#include "text_edit_window.h"
#include "text_window.h"

DATA_AT(0x00ab97e8)
static t_bitmap_group_cache const k_bitmaps("dialog.multiplayer.join");
DATA_AT(0x00ab97e0)
static t_bitmap_group_cache const k_difficulty_icons("icons.difficulty");
DATA_AT(0x00ab97d0)
static t_button_cache const k_large_button("large_button");
DATA_AT(0x00ab97c0)
static t_button_cache const k_difficulty_button("button.multiplayer.join.difficulty");
DATA_AT(0x00ab97b0)
static t_button_cache const k_players_button("button.multiplayer.join.players");
DATA_AT(0x00ab9798)
static t_external_string const k_text_description("join_game_description");
DATA_AT(0x00ab9780)
static t_external_string const k_text_back("join_game_back");
DATA_AT(0x00ab9768)
static t_external_string const k_text_go("join_game_go");
DATA_AT(0x00ab9750)
static t_external_string const k_text_refresh("join_game_refresh");
DATA_AT(0x00ab9738)
static t_external_string const k_text_player_name("join_game_player_name");
// Dead in retail (never used).
DATA_AT(0x00ab9720)
static t_external_string const k_text_internet("join_game_internet");
DATA_AT(0x00ab9708)
static t_external_string const k_text_lan("join_game_lan");
// Dead in retail (never used).
DATA_AT(0x00ab96f0)
static t_external_string const k_text_direct_connect("join_game_direct_connect");
DATA_AT(0x00ab96d8)
static t_external_string const k_text_ping("join_game_ping");
DATA_AT(0x00ab96c0)
static t_external_string const k_text_server("join_game_server");
DATA_AT(0x00ab96a8)
static t_external_string const k_text_map("join_game_map");
DATA_AT(0x00ab9690)
static t_external_string const k_text_tcp_ip("join_game_tcpip");
DATA_AT(0x00ab9678)
static t_external_string const k_text_gamespy("join_game_gamespy");
DATA_AT(0x00ab9660)
static t_external_string const k_text_no_selection("join_no_selection");
DATA_AT(0x00ab9648)
static t_external_string const k_text_enumeration_failed("join_enumeration_failed");
DATA_AT(0x00ab9630)
static t_external_string const k_text_password("host_game_server_password");
DATA_AT(0x00ab9618)
static t_external_string const k_text_title("main_menu_join_game");

namespace
{
	// An area of the picture that can be clicked. It passes its number on.
	class t_simple_hidden_button : public t_window
	{
	public:
		t_simple_hidden_button(t_screen_rect rect, t_window* parent);

		virtual bool is_contained(t_screen_point point) const;
		virtual void left_button_down(t_mouse_event const& event);
		virtual void left_button_up(t_mouse_event const& event);
		virtual void left_double_click(t_mouse_event const& event);
		void         set_click_handler(t_handler_1<int> const& handler)
		{
			m_click_handler = handler;
		}
		void set_double_click_handler(t_handler_1<int> const& handler)
		{
			m_double_click_handler = handler;
		}
		void set_index(int index)
		{
			m_index = index;
		}

	private:
		int              m_index;
		t_handler_1<int> m_click_handler;
		t_handler_1<int> m_double_click_handler;
		bool             m_is_pressed;
	}; // SIZE(t_simple_hidden_button, 0xd4)

	struct t_sort_by_difficulty
	{
		bool operator()(t_server_info const& left, t_server_info const& right) const
		{
			return left.map_difficulty < right.map_difficulty;
		}
	};

	struct t_sort_by_map_name
	{
		bool operator()(t_server_info const& left, t_server_info const& right) const
		{
			// Right only with the strcmp of Visual C++ 6, which returns -1, 0 or 1.
			return strcmp(left.map_name.c_str(), right.map_name.c_str()) == -1;
		}
	};

	struct t_sort_by_players
	{
		bool operator()(t_server_info const& left, t_server_info const& right) const
		{
			return left.player_count < right.player_count;
		}
	};

	struct t_sort_by_ping
	{
		bool operator()(t_server_info const& left, t_server_info const& right) const
		{
			return left.ping < right.ping;
		}
	};

	struct t_sort_by_server_name
	{
		bool operator()(t_server_info const& left, t_server_info const& right) const
		{
			// As with the names of the maps: any number below 0 is meant.
			return strcmp(left.server_name.c_str(), right.server_name.c_str()) == -1;
		}
	};

	VA(0x006cf4c0, 0x74)
	t_simple_hidden_button::t_simple_hidden_button(t_screen_rect rect, t_window* parent)
		: t_window(k_transparent, parent)
	{
		init(rect);
		m_is_pressed = false;
		m_index = 0;
	}

	// Evidence: the table of virtual functions has t_bitmap_raw_window::is_contained here and not
	// that of t_window. The class does not derive from it, so LINK folded two equal functions.
	bool t_simple_hidden_button::is_contained(t_screen_point point) const
	{
		if (!is_point_in_rect(point, get_client_rect()))
			return false;
		return true;
	}

	VA(0x006cf5e0, 0x1f)
	void t_simple_hidden_button::left_double_click(t_mouse_event const& event)
	{
		m_double_click_handler(m_index);
	}

	VA(0x006cf600, 0xe2)
	void t_simple_hidden_button::left_button_down(t_mouse_event const& event)
	{
		if (!m_is_pressed)
		{
			m_is_pressed = true;
			get_dialog_sound(k_dialog_sound_button)->play(get_sound_volume());
		}
	}

	VA(0x006cf6f0, 0x30)
	void t_simple_hidden_button::left_button_up(t_mouse_event const& event)
	{
		if (m_is_pressed)
		{
			m_is_pressed = false;
			m_click_handler(m_index);
		}
	}
}

// Evidence: next_id stands between the texts of two functions, where VC6 writes a variable of an
// inline function. One of the file would stand beside k_player_name_value.
inline t_server_info::t_server_info() // expansion is not set
{
	DATA_AT(0x00a6a830)
	static int next_id = 1;

	player_count = 0;
	ping = 0;
	map_difficulty = k_difficulty_novice;
	id = next_id;
	next_id++;
	has_password = false;
}

// Evidence: update_servers() compares the parts one by one, where IsEqualGUID() of the library
// calls memcmp(), and with the comparison written into its loop it has other code.
static inline bool is_same_session(GUID const& left, GUID const& right)
{
	return left.Data1 == right.Data1 && left.Data2 == right.Data2 && left.Data3 == right.Data3
	       && left.Data4[0] == right.Data4[0] && left.Data4[1] == right.Data4[1] && left.Data4[2] == right.Data4[2]
	       && left.Data4[3] == right.Data4[3] && left.Data4[4] == right.Data4[4] && left.Data4[5] == right.Data4[5]
	       && left.Data4[6] == right.Data4[6] && left.Data4[7] == right.Data4[7];
}

// Evidence: the code of t_screen_point(0, 0) would be the same here. The code of the Chinese
// edition shows t_screen_point() at the window for the password, and the size of the debug build
// shows it in create_icons of dialog_view_world.
VA(0x006cf720, 0x6cd)
t_network_join::t_network_join(t_window* parent)
	: t_window(k_invisible, parent)
{
	m_selection_positions.resize(k_row_array_size);
	m_server_ids.resize(k_row_array_size);
	m_difficulty_windows.resize(k_row_array_size);
	m_map_name_windows.resize(k_row_array_size);
	m_ping_windows.resize(k_row_array_size);
	m_player_count_windows.resize(k_row_array_size);
	m_server_name_windows.resize(k_row_array_size);
	m_is_tcp_ip = false;
	m_selected_id = k_no_server;
	m_first_server = 0;

	t_screen_rect rect;
	t_screen_rect limits;

	limits = parent->get_client_rect();
	m_bitmaps = k_bitmaps.get();
	rect = m_bitmaps->get_rect();
	rect += t_screen_point((limits.width() - rect.width()) / 2, (limits.height() - rect.height()) / 2);
	rect.right += 5;
	rect.bottom += 5;
	m_background = new t_bitmap_layer_window(m_bitmaps->find("background"), t_screen_point(), this);
	m_background->set_drop_shadow(true);
	m_offset = -m_background->get_screen_rect().top_left();
	m_selection = new t_bitmap_layer_window(m_bitmaps->find("Selection_Hightlight"), t_screen_point(), this);
	m_selection->set_visible(false);
	create_text();
	create_server_rows();
	create_buttons();
	init(rect);
	show_servers(1);
}

VA(0x006d0030, 0x65)
void t_network_join::difficulty_clicked(t_button* button)
{
	std::sort(m_servers.begin(), m_servers.end(), t_sort_by_difficulty());
	scrollbar_move(m_scrollbar, 1);
	m_scrollbar->set_position(1);
}

VA(0x006d00a0, 0x65)
void t_network_join::map_name_clicked(int index)
{
	std::sort(m_servers.begin(), m_servers.end(), t_sort_by_map_name());
	scrollbar_move(m_scrollbar, 1);
	m_scrollbar->set_position(1);
}

VA(0x006d0110, 0x65)
void t_network_join::players_clicked(t_button* button)
{
	std::sort(m_servers.begin(), m_servers.end(), t_sort_by_players());
	scrollbar_move(m_scrollbar, 1);
	m_scrollbar->set_position(1);
}

VA(0x006d0180, 0x65)
void t_network_join::ping_clicked(int index)
{
	std::sort(m_servers.begin(), m_servers.end(), t_sort_by_ping());
	scrollbar_move(m_scrollbar, 1);
	m_scrollbar->set_position(1);
}

VA(0x006d01f0, 0x65)
void t_network_join::server_name_clicked(int index)
{
	std::sort(m_servers.begin(), m_servers.end(), t_sort_by_server_name());
	scrollbar_move(m_scrollbar, 1);
	m_scrollbar->set_position(1);
}

VA(0x006d0260, 0x8)
void t_network_join::internet_clicked(t_button* button)
{
	launch_gamespy_arcade();
}

// Retail bug: the game has no text of this name, so the player reads the name.
DATA_AT(0x00ab9600)
static t_external_string const k_text_creation_failure("multiplayer_creation_failure");

VA(0x006d0380, 0x146)
void t_network_join::lan_clicked(t_button* button)
{
	m_is_tcp_ip = false;
	try
	{
		m_address.reset(new t_network_address(k_network_protocol_ipx));
	}
	catch (...)
	{
		ok_dialog(k_text_creation_failure);
		return;
	}
	enumerate_servers();
}

// Retail bug: m_is_tcp_ip stays set when the player cancels the dialog. Who then joins a game of
// the local network reads 450 bytes of each piece of a message, but the host puts up to 65,536 into
// one. Long messages, such as the game itself at the start, never become complete.
VA(0x006d04d0, 0x22f)
void t_network_join::specific_ip_clicked(t_button* button)
{
	m_is_tcp_ip = true;

	t_counted_ptr<t_network_direct_connect> dialog = new t_network_direct_connect(this);

	if (!dialog->run_modal())
		return;
	try
	{
		m_address.reset(new t_network_address(k_network_protocol_tcp_ip));
		m_address->set_host_name(dialog->get_ip_address());
	}
	catch (...)
	{
		ok_dialog(k_text_creation_failure);
		return;
	}
	enumerate_servers();
}

// The games are added when their answers arrive.
//
// Retail bug: the number of the selected game stays, although every game gets a new one when it
// is found again. "Go" without a new choice then finds no game: get_server() returns one without
// an address, in which nothing has set the number of the addition that the map needs.
VA(0x006d0700, 0x1df)
void t_network_join::enumerate_servers()
{
	if (m_address.get() == NULL)
		return;
	m_servers.clear();
	m_scrollbar->set_visible(false);
	show_servers(1);

	t_counted_ptr<t_network_manager> manager = get_network_manager();

	manager->add_message_processor(this);
	if (!manager->enumerate_hosts(*m_address))
	{
		manager->terminate();
		ok_dialog(k_text_enumeration_failed);
		return;
	}
}

VA(0x006d08e0, 0x8b)
void t_network_join::on_close()
{
	t_window::on_close();
	get_network_manager()->remove_message_processor(this);
}

VA(0x006d0970, 0x447)
void t_network_join::join_clicked(t_button* button)
{
	if (m_selected_id == k_no_server)
	{
		ok_dialog(k_text_no_selection);
		return;
	}

	t_server_info server = get_server(m_selected_id);

	if (server.expansion > get_installed_expansion())
	{
		if (server.expansion == k_gathering_storm)
			ok_dialog(k_text_gathering_storm_required_error);
		else
			ok_dialog(k_text_x2_required_error);
		return;
	}

	std::string name = m_player_name_edit->get_text();

	if (name.size() != 0)
	{
		while (name[0] == ' ')
			name.erase(name.begin());
	}
	if (name.size() == 0 || name[0] == 0)
	{
		ok_dialog(k_text_valid_player_name);
		m_player_name_edit->begin_edit();
		return;
	}
	get_network_manager()->terminate();
	set_config_value(k_player_name_value, name);
	m_password = m_password_edit->get_text();
	m_modal_result = k_result_join;
	close();
}

VA(0x006d0e70, 0x43)
void t_network_join::refresh_clicked(t_button* button)
{
	m_scrollbar->set_limits(1, m_servers.size());
	enumerate_servers();
}

// Evidence: the Mac version has it at this place (0x6260f0).
void t_network_join::back_clicked(t_button* button)
{
	close();
}

// The field for the password belongs to the game that is selected.
//
// Evidence: select_server and create_text have it inline.
void t_network_join::show_password(bool is_visible)
{
	m_password_background->set_visible(is_visible);
	m_password_label->set_visible(is_visible);
	m_password_edit->set_text("");
	m_password_edit->set_visible(is_visible);
}

// Retail bug: show_password empties the field also if the game was selected before. The first click
// of a double click does that, so whoever has typed the password can join only with "Go".
VA(0x006d0ec0, 0x277)
void t_network_join::select_server(int row)
{
	m_selection->move(m_selection_positions[row]);
	m_selected_id = m_server_ids[row];
	show_servers(m_first_server);
	if (m_selected_id > 0)
	{
		t_server_info server = get_server(m_selected_id);
		std::string   text = format_string("%s:\n%s", k_text_description.c_str(), server.description.c_str());

		m_description_window->set_text(text);
		show_password(server.has_password);
	}
	else
		m_description_window->set_text("");
}

VA(0x006d1140, 0x14)
void t_network_join::server_double_clicked(int row)
{
	if (m_selected_id > 0)
		join_clicked(NULL);
}

VA(0x006d1160, 0x3a)
void t_network_join::scrollbar_move(t_scrollbar* scrollbar, int position)
{
	show_servers(position);
	if (m_selected_row > 0 && m_selected_row <= k_visible_row_count)
		m_selection->move(m_selection_positions[m_selected_row]);
}

VA(0x006d11a0, 0x12e)
t_screen_point t_network_join::find_location(std::string const& name) const
{
	t_bitmap_layer const* layer = m_bitmaps->find(name.c_str());

	return m_background->to_client(layer->get_rect().top_left());
}

VA(0x006d12d0, 0x101)
t_screen_rect t_network_join::find_rect(std::string const& name) const
{
	t_bitmap_layer* layer = m_bitmaps->find(name.c_str());

	return layer->get_rect();
}

VA(0x006d13e0, 0xa8)
void t_network_join::show_servers(int first)
{
	m_first_server = first;
	m_selected_row = 0;
	m_selection->set_visible(false);
	clear_servers();
	if (first > m_servers.size() || first < 1)
		return;

	int index = 0;

	for (std::vector<t_server_info>::const_iterator server = m_servers.begin(); server != m_servers.end(); server++)
	{
		index++;
		if (index == first)
		{
			for (int row = 1; row <= k_visible_row_count; row++)
			{
				show_server(*server, row);
				server++;
				if (server == m_servers.end())
					break;
			}
			return;
		}
	}
}

VA(0x006d1490, 0x36e)
void t_network_join::show_server(t_server_info const& server, int row)
{
	if (row <= 0 || row > k_visible_row_count)
		return;
	m_server_ids[row] = server.id;
	m_difficulty_windows[row]->set_frame(k_difficulty_icon_names[server.map_difficulty]);
	m_map_name_windows[row]->set_text(server.map_name);
	m_ping_windows[row]->set_text(format_string("%i", server.ping));
	m_player_count_windows[row]->set_text(format_string("%i", server.player_count));
	m_server_name_windows[row]->set_text(server.server_name);
	m_difficulty_windows[row]->set_visible(true);
	m_map_name_windows[row]->set_visible(true);
	m_ping_windows[row]->set_visible(true);
	m_player_count_windows[row]->set_visible(true);
	m_server_name_windows[row]->set_visible(true);
	if (m_selected_id > 0 && server.id == m_selected_id)
	{
		m_map_name_windows[row]->set_color(m_selected_text_color);
		m_map_name_windows[row]->set_drop_shadow(true, m_selected_shadow_color);
		m_ping_windows[row]->set_color(m_selected_text_color);
		m_ping_windows[row]->set_drop_shadow(true, m_selected_shadow_color);
		m_player_count_windows[row]->set_color(m_selected_text_color);
		m_player_count_windows[row]->set_drop_shadow(true, m_selected_shadow_color);
		m_server_name_windows[row]->set_color(m_selected_text_color);
		m_server_name_windows[row]->set_drop_shadow(true, m_selected_shadow_color);
		m_selected_row = row;
		m_selection->set_visible(true);
	}
	else
	{
		m_map_name_windows[row]->set_color(m_text_color);
		m_map_name_windows[row]->set_drop_shadow(true, m_shadow_color);
		m_ping_windows[row]->set_color(m_text_color);
		m_ping_windows[row]->set_drop_shadow(true, m_shadow_color);
		m_player_count_windows[row]->set_color(m_text_color);
		m_player_count_windows[row]->set_drop_shadow(true, m_shadow_color);
		m_server_name_windows[row]->set_color(m_text_color);
		m_server_name_windows[row]->set_drop_shadow(true, m_shadow_color);
	}
}

VA(0x006d1800, 0x71)
void t_network_join::clear_servers()
{
	for (int row = 1; row <= k_visible_row_count; row++)
	{
		m_server_ids[row] = k_no_server;
		m_difficulty_windows[row]->set_visible(false);
		m_map_name_windows[row]->set_visible(false);
		m_ping_windows[row]->set_visible(false);
		m_player_count_windows[row]->set_visible(false);
		m_server_name_windows[row]->set_visible(false);
	}
}

VA(0x006d1880, 0x1a2)
t_server_info t_network_join::get_server(int id) const
{
	std::vector<t_server_info>::const_iterator it;

	for (it = m_servers.begin(); it != m_servers.end(); it++)
	{
		if (it->id == id)
			return *it;
	}
	return t_server_info();
}

// The buttons of the server list. The five column titles sort the list when clicked: players
// and difficulty are real buttons, server name, ping and map name are invisible areas over the
// titles in the picture. Six more invisible areas, numbered from one, select a row of the list
// and join on a double click. The scrollbar starts hidden with a range of one to two.
VA(0x006d1a30, 0x227e)
void t_network_join::create_buttons()
{
	t_help_block const& shared_help = get_help_block("shared");
	t_help_block const& help = get_help_block("multiplayer_join");
	t_button*           button;

	button = new t_button(k_large_button.get(), find_location("Back_Button"), this, k_text_back);
	button->set_click_handler(bound_handler(*this, &t_network_join::back_clicked));
	set_help(button, shared_help, "cancel");
	button->add_hotkey(t_key_event(k_key_escape));
	button = new t_button(k_large_button.get(), find_location("Go_Button"), this, k_text_go);
	button->set_click_handler(bound_handler(*this, &t_network_join::join_clicked));
	set_help(button, help, "join");
	button->add_hotkey(t_key_event(k_key_enter));
	button = new t_button(k_large_button.get(), find_location("Refresh_Button"), this, k_text_refresh);
	button->set_click_handler(bound_handler(*this, &t_network_join::refresh_clicked));
	set_help(button, help, "refresh");
	button = new t_button(k_large_button.get(), find_location("Internet_Button"), this, k_text_gamespy);
	button->set_click_handler(bound_handler(*this, &t_network_join::internet_clicked));
	set_help(button, help, "gamespy");
	button = new t_button(k_large_button.get(), find_location("LAN_Button"), this, k_text_lan);
	button->set_click_handler(bound_handler(*this, &t_network_join::lan_clicked));
	set_help(button, help, "lan");
	button = new t_button(k_large_button.get(), find_location("Specific_IP_Button"), this, k_text_tcp_ip);
	button->set_click_handler(bound_handler(*this, &t_network_join::specific_ip_clicked));
	set_help(button, help, "tcp_ip");
	button = new t_button(k_players_button.get(), find_location("Players_Placement"), this, "");
	button->set_click_handler(bound_handler(*this, &t_network_join::players_clicked));
	set_help(button, help, "players");
	button = new t_button(k_difficulty_button.get(), find_location("Difficulty_Placement"), this, "");
	button->set_click_handler(bound_handler(*this, &t_network_join::difficulty_clicked));
	set_help(button, help, "difficulty");

	t_screen_point          offset = m_offset;
	t_screen_rect           rect;
	t_simple_hidden_button* area;

	rect = m_bitmaps->find("ServerName_Title")->get_rect() + offset;
	area = new t_simple_hidden_button(rect, this);
	area->set_click_handler(bound_handler(*this, &t_network_join::server_name_clicked));
	set_help(area, help, "server");
	rect = m_bitmaps->find("Ping_Title")->get_rect() + offset;
	area = new t_simple_hidden_button(rect, this);
	area->set_click_handler(bound_handler(*this, &t_network_join::ping_clicked));
	set_help(area, help, "ping");
	rect = m_bitmaps->find("Map_Name_Title")->get_rect() + offset;
	area = new t_simple_hidden_button(rect, this);
	area->set_click_handler(bound_handler(*this, &t_network_join::map_name_clicked));
	set_help(area, help, "map");
	rect = m_bitmaps->find("Select_1")->get_rect() + offset;
	area = new t_simple_hidden_button(rect, this);
	area->set_click_handler(bound_handler(*this, &t_network_join::select_server));
	area->set_double_click_handler(bound_handler(*this, &t_network_join::server_double_clicked));
	area->set_index(1);
	m_selection_positions[1] = rect.top_left();
	rect = m_bitmaps->find("Select_2")->get_rect() + offset;
	area = new t_simple_hidden_button(rect, this);
	area->set_click_handler(bound_handler(*this, &t_network_join::select_server));
	area->set_double_click_handler(bound_handler(*this, &t_network_join::server_double_clicked));
	area->set_index(2);
	m_selection_positions[2] = rect.top_left();
	rect = m_bitmaps->find("Select_3")->get_rect() + offset;
	area = new t_simple_hidden_button(rect, this);
	area->set_click_handler(bound_handler(*this, &t_network_join::select_server));
	area->set_double_click_handler(bound_handler(*this, &t_network_join::server_double_clicked));
	area->set_index(3);
	m_selection_positions[3] = rect.top_left();
	rect = m_bitmaps->find("Select_4")->get_rect() + offset;
	area = new t_simple_hidden_button(rect, this);
	area->set_click_handler(bound_handler(*this, &t_network_join::select_server));
	area->set_double_click_handler(bound_handler(*this, &t_network_join::server_double_clicked));
	area->set_index(4);
	m_selection_positions[4] = rect.top_left();
	rect = m_bitmaps->find("Select_5")->get_rect() + offset;
	area = new t_simple_hidden_button(rect, this);
	area->set_click_handler(bound_handler(*this, &t_network_join::select_server));
	area->set_double_click_handler(bound_handler(*this, &t_network_join::server_double_clicked));
	area->set_index(5);
	m_selection_positions[5] = rect.top_left();
	rect = m_bitmaps->find("Select_6")->get_rect() + offset;
	area = new t_simple_hidden_button(rect, this);
	area->set_click_handler(bound_handler(*this, &t_network_join::select_server));
	area->set_double_click_handler(bound_handler(*this, &t_network_join::server_double_clicked));
	area->set_index(6);
	m_selection_positions[6] = rect.top_left();

	t_handler_2<t_scrollbar*, int> handler;
	t_screen_rect                  scrollbar_rect = find_rect("Scrollbar");

	m_scrollbar = new t_scrollbar(scrollbar_rect.top_left(), scrollbar_rect.height(), m_background, 1, 2, true);
	handler = bound_handler(*this, &t_network_join::scrollbar_move);
	m_scrollbar->set_position(1);
	m_scrollbar->set_handler(handler);
	m_scrollbar->set_page_size(k_visible_row_count);
	m_scrollbar->set_visible(false);
}

VA(0x006d3cb0, 0x12ec)
void t_network_join::create_text()
{
	t_help_block const&     help = get_help_block("multiplayer_join");
	t_screen_point          offset = -m_background->get_screen_rect().top_left();
	t_counted_ptr<t_window> unused_window; // Dead in retail (never used): the game sets it to zero
	t_screen_rect           rect;

	m_text_color = t_pixel_24(0, 0, 0);
	m_shadow_color = t_pixel_24(200, 200, 200);
	m_selected_text_color = t_pixel_24(255, 255, 255);
	m_selected_shadow_color = t_pixel_24(0, 0, 0);

	t_text_window* window;

	rect = m_bitmaps->find("join.game.text")->get_rect() + offset;
	window = new t_text_window(get_font(rect.height()), rect, this, k_text_title, m_text_color);
	window->set_drop_shadow(true, m_shadow_color);
	window->set_center_horizontal();
	rect = m_bitmaps->find("player.name.text")->get_rect() + offset;
	window = new t_text_window(get_font(rect.height()), rect, this, k_text_player_name, m_text_color);
	window->set_drop_shadow(true, m_shadow_color);
	window->set_center_horizontal();
	rect = m_bitmaps->find("Ping_Title")->get_rect() + offset;
	window = new t_text_window(get_font(rect.height()), rect, this, k_text_ping, m_text_color);
	window->set_drop_shadow(true, m_shadow_color);
	window->set_center_horizontal();
	rect = m_bitmaps->find("ServerName_Title")->get_rect() + offset;
	window = new t_text_window(get_font(rect.height()), rect, this, k_text_server, m_text_color);
	window->set_drop_shadow(true, m_shadow_color);
	window->set_center_horizontal();
	rect = m_bitmaps->find("Map_Name_Title")->get_rect() + offset;
	window = new t_text_window(get_font(rect.height()), rect, this, k_text_map, m_text_color);
	window->set_drop_shadow(true, m_shadow_color);
	window->set_center_horizontal();
	rect = m_bitmaps->find("Description")->get_rect() + offset;
	m_description_window = new t_text_window(get_font(16), rect, this, "", m_text_color);
	m_description_window->set_drop_shadow(true, m_shadow_color);
	set_help(m_description_window, help, "description");

	std::string player_name;

	get_config_value(k_player_name_value, player_name);
	rect = m_bitmaps->find("player.name.input")->get_rect();
	m_player_name_edit = new t_text_edit_window(get_font(rect.height()), rect, this, player_name, m_text_color);
	m_player_name_edit->set_drop_shadow(true, m_shadow_color);
	set_help(m_player_name_edit, help, "player_name");
	m_password_background = new t_bitmap_layer_window(m_bitmaps->find("Password_Input"), t_screen_point(), this);
	rect = m_bitmaps->find("password.text")->get_rect() - m_password_background->get_screen_rect().top_left() + offset;
	m_password_label = new t_text_window(get_font(rect.height()), rect, m_password_background, k_text_password, m_text_color);
	m_password_label->set_drop_shadow(true, m_shadow_color);
	m_password_label->set_center_horizontal();
	set_help(m_password_label, help, "password");
	rect = m_bitmaps->find("password.input")->get_rect() + offset;
	m_password_edit = new t_text_edit_window(get_font(rect.height()), rect, this, "", m_text_color);
	m_password_edit->set_drop_shadow(true, m_shadow_color);
	set_help(m_password_edit, help, "password");
	show_password(false);
}

// The five fields of each visible row of the server list, at the layout's "Server_N",
// "Map_Name_N", "Ping_N", "Players_N" and "Difficulty_N", rows numbered from one. All start
// hidden with stand-in contents: the texts "test" and "4", and a difficulty icon drawn at
// random from the five.
VA(0x006d4fa0, 0xc32)
void t_network_join::create_server_rows()
{
	std::string    name;
	std::string    prefix;
	t_screen_rect  rect;
	t_text_window* window;
	int            i;

	prefix = "Server_";
	for (i = 1; i <= k_visible_row_count; i++)
	{
		name = format_string("%s%i", prefix.c_str(), i);
		rect = m_bitmaps->find(name)->get_rect() + m_offset;
		window = new t_text_window(get_font(rect.height()), rect, this, "test", t_pixel_24(0, 0, 0));
		window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		window->set_visible(false);
		m_server_name_windows[i] = window;
	}
	prefix = "Map_Name_";
	for (i = 1; i <= k_visible_row_count; i++)
	{
		name = format_string("%s%i", prefix.c_str(), i);
		rect = m_bitmaps->find(name)->get_rect() + m_offset;
		window = new t_text_window(get_font(rect.height()), rect, this, "test", t_pixel_24(0, 0, 0));
		window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		window->set_visible(false);
		m_map_name_windows[i] = window;
	}
	prefix = "Ping_";
	for (i = 1; i <= k_visible_row_count; i++)
	{
		name = format_string("%s%i", prefix.c_str(), i);
		rect = m_bitmaps->find(name)->get_rect() + m_offset;
		window = new t_text_window(get_font(rect.height()), rect, this, "test", t_pixel_24(0, 0, 0));
		window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		window->set_center_horizontal();
		window->set_visible(false);
		m_ping_windows[i] = window;
	}
	prefix = "Players_";
	for (i = 1; i <= k_visible_row_count; i++)
	{
		name = format_string("%s%i", prefix.c_str(), i);
		rect = m_bitmaps->find(name)->get_rect() + m_offset;
		window = new t_text_window(get_font(rect.height()), rect, this, "4", t_pixel_24(0, 0, 0));
		window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		window->set_center_horizontal();
		window->set_visible(false);
		m_player_count_windows[i] = window;
	}
	prefix = "Difficulty_";
	for (i = 1; i <= k_visible_row_count; i++)
	{
		name = format_string("%s%i", prefix.c_str(), i);
		rect = m_bitmaps->find(name)->get_rect() + m_offset;

		t_bitmap_group_window* icon = new t_bitmap_group_window(k_difficulty_icons.get(), rect.top_left(), rand() % 5, this);

		icon->set_visible(false);
		m_difficulty_windows[i] = icon;
	}
}

VA(0x006d5be0, 0xa8)
bool t_network_join::process_message(t_counted_ptr<t_network_message> message)
{
	if (get<t_network_message_type>(*message) == k_message_host_found)
		update_servers();
	return false;
}

VA(0x006d5c90, 0xdb)
bool t_network_join::get_selected_address(t_network_address& address) const
{
	if (m_selected_id > 0)
	{
		address = get_server(m_selected_id).address;
		return true;
	}
	return false;
}

VA(0x006d5d70, 0x7)
std::string const& t_network_join::get_password() const
{
	return m_password;
}

// Adds the games that are not in the list yet.
VA(0x006d5d80, 0x37e)
void t_network_join::update_servers()
{
	t_network_peer* peer = get_network_manager()->get_peer();

	if (peer == NULL)
		return;

	t_network_peer::t_host_list const&          hosts = peer->get_hosts();
	t_network_peer::t_host_list::const_iterator host = hosts.begin();
	t_network_peer::t_host_list::const_iterator end = hosts.end();

	while (host != end)
	{
		if (host->is_started)
		{
			host++;
			continue;
		}
		int  count = m_servers.size();
		bool is_known = false;

		for (int i = 0; i < count; i++)
		{
			t_server_info const& listed = m_servers[i];

			if (is_same_session(listed.session_id, host->session_id))
			{
				is_known = true;
				break;
			}
		}
		if (!is_known)
		{
			t_server_info server;

			server.player_count = host->player_count;
			server.has_password = host->has_password;
			server.ping = host->ping;
			server.map_difficulty = host->map_difficulty;
			server.map_name = host->map_name;
			server.server_name = host->session_name;
			server.address = host->address;
			server.session_id = host->session_id;
			server.description = host->map_description;
			server.expansion = host->expansion;
			m_servers.push_back(server);
			show_servers(m_first_server);
		}
		host++;
	}
	if (m_servers.size() <= k_visible_row_count)
		m_scrollbar->set_visible(false);
	else
	{
		m_scrollbar->set_visible(true);
		m_scrollbar->set_limits(1, m_servers.size() - k_visible_row_count + 1);
	}
}

VA(0x006d6100, 0x7)
bool t_network_join::is_tcp_ip() const
{
	return m_is_tcp_ip;
}
