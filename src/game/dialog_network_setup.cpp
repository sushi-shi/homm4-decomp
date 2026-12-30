#include "precompiled.h"

#include "network_setup.h"

#include <algorithm>

#include "bitmap_group_cache.h"
#include "bitmap_group_window.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "button_cache.h"
#include "enum_operators.h"
#include "external_string.h"
#include "format_string.h"
#include "handler.h"
#include "interface_help.h"
#include "key_event.h"
#include "map_header.h"
#include "network_manager.h"
#include "network_message.h"
#include "network_peer.h"
#include "network_player_info.h"
#include "new_map_options_dialog.h"
#include "player_name_value.h"
#include "replace_keywords.h"
#include "saved_game_header.h"
#include "scrollbar.h"
#include "simple_dialog.h"
#include "standard_fonts.h"
#include "streambuf_operators.h"
#include "text_edit_window.h"
#include "text_window.h"
#include "toggle_button.h"

static int const k_max_chat_lines = 100;
static int const k_turn_limit_count = 11;

DATA_AT(0x009873f8)
static int const k_turn_minutes[k_turn_limit_count] = { 1, 2, 4, 6, 8, 10, 15, 20, 25, 30, 0 };

DATA_AT(0x00ab9a68)
static t_button_cache const k_kick_button("button.multiplayer.setup.kick");
DATA_AT(0x00ab9a60)
static t_bitmap_group_cache const k_bitmaps("dialog.multiplayer.setup");
DATA_AT(0x00ab9a58)
static t_bitmap_group_cache const k_difficulty_icons("icons.difficulty_60");
DATA_AT(0x00ab9a48)
static t_button_cache const k_left_button("button.multiplayer.setup.leftarrow");
DATA_AT(0x00ab9a38)
static t_button_cache const k_right_button("button.multiplayer.setup.rightarrow");
DATA_AT(0x00ab9a28)
static t_button_cache const k_guards_button("button.multiplayer.setup.roaming");
DATA_AT(0x00ab9a18)
static t_button_cache const k_large_button("large_button");
DATA_AT(0x00ab9a00)
static t_external_string const k_text_win_condition("new_map_win_condition.misc");
DATA_AT(0x00ab99e8)
static t_external_string const k_text_loss_condition("new_map_loss_condition.misc");
DATA_AT(0x00ab99d0)
static t_external_string const k_text_guards_move("guards_move.shared");
DATA_AT(0x00ab99b8)
static t_external_string const k_text_guards_dont_move("guards_dont_move.shared");
DATA_AT(0x00ab99a0)
static t_external_string const k_text_begin("multiplayer_setup_begin");
DATA_AT(0x00ab9988)
static t_external_string const k_text_cancel("multiplayer_setup_cancel");
DATA_AT(0x00ab9970)
static t_external_string const k_text_exit("multiplayer_setup_exit");
DATA_AT(0x00ab9958)
static t_external_string const k_text_name("Name.new_game");
// Dead in retail (never used).
DATA_AT(0x00ab9940)
static t_external_string const k_text_human("Human.new_game");
// Dead in retail (never used).
DATA_AT(0x00ab9928)
static t_external_string const k_text_color("Color.new_game");
DATA_AT(0x00ab9910)
static t_external_string const k_text_ready("multiplayer_setup_ready");
DATA_AT(0x00ab98f8)
static t_external_string const k_text_team("new_map_team.misc");
// Dead in retail (never used).
DATA_AT(0x00ab98e0)
static t_external_string const k_text_difficulty("new_map_difficulty.misc");
DATA_AT(0x00ab98c8)
static t_external_string const k_text_alignment("Alignment.new_game");
DATA_AT(0x00ab98b0)
static t_external_string const k_text_minutes("multiplayer_setup_minutes");
DATA_AT(0x00ab9898)
static t_external_string const k_text_minute("multiplayer_setup_minute");
DATA_AT(0x00ab9880)
static t_external_string const k_text_no_time_limit("multiplayer_setup_no_time_limit");
// Dead in retail (never used).
DATA_AT(0x00ab9868)
static t_external_string const k_text_direct_connection("main_menu_direct_connect_game");
DATA_AT(0x00ab9850)
static t_external_string const k_text_computer("multiplayer_host_computer");
DATA_AT(0x00ab9838)
static t_external_string const k_text_ip_message("multiplayer_setup_ip_message");
DATA_AT(0x00ab9820)
static t_external_string const k_text_host_dropped("multiplayer_setup_host_dropped");
DATA_AT(0x00ab9808)
static t_external_string const k_text_kicked("multiplayer_setup_kicked");
DATA_AT(0x00ab97f0)
static t_external_string const k_text_password("multiplayer_password_protect_save_files");

DATA_AT(0x00ab9a74)
static int const k_turn_times[k_turn_limit_count] = {
	k_turn_minutes[0] * 60000, k_turn_minutes[1] * 60000, k_turn_minutes[2] * 60000,  k_turn_minutes[3] * 60000,
	k_turn_minutes[4] * 60000, k_turn_minutes[5] * 60000, k_turn_minutes[6] * 60000,  k_turn_minutes[7] * 60000,
	k_turn_minutes[8] * 60000, k_turn_minutes[9] * 60000, k_turn_minutes[10] * 60000,
};

VA(0x006dcbb0, 0xc)
int get_turn_time_limit(int index)
{
	return k_turn_times[index];
}

// Returns the next color that takes part, or -1.
//
// Retail bug: it goes up to k_player_gray, for which is_present has no place, and reads the byte
// behind the array. The callers stop after as many colors as take part, so they never get that far.
static inline int find_next_color(bool const* is_present, int color)
{
	if (color >= k_player_color_count)
		return k_player_none;
	for (int i = color + 1; i < k_player_color_count; i++)
	{
		if (is_present[i] == true)
			return i;
	}
	return k_player_none;
}

VA(0x006dcbc0, 0x1de)
t_network_setup::t_network_setup(t_window* parent)
	: t_window(k_invisible, parent), m_is_host(false), m_is_saved_game(false), m_shows_address(false)
{
	initialize(parent);
}

VA(0x006dcec0, 0x1ef)
t_network_setup::t_network_setup(t_window* parent, t_map_header const& header, std::string const& player_name,
                                 bool shows_address)
	: t_window(k_invisible, parent), m_is_host(true), m_is_saved_game(false), m_shows_address(shows_address)
{
	initialize(parent);
	set_map_header(header);
}

VA(0x006dd0b0, 0x1f0)
t_network_setup::t_network_setup(t_window* parent, t_saved_game_header const& header, std::string const& player_name,
                                 bool shows_address)
	: t_window(k_invisible, parent), m_is_host(true), m_is_saved_game(true), m_shows_address(shows_address)
{
	initialize(parent);
	set_saved_game_header(header);
}

VA(0x006dd2a0, 0x21f)
t_network_setup::~t_network_setup()
{
}

VA(0x006dd4c0, 0x2f0)
void t_network_setup::initialize(t_window* parent)
{
	get_network_manager()->add_message_processor(this);
	if (m_is_host)
		m_host_id = get_network_manager()->get_local_player_id();
	else
		m_host_id = k_no_network_player;
	m_player_count = 0;
	m_difficulty = k_difficulty_intermediate;
	m_local_panel = NULL;
	m_turn_limit_scrollbar = NULL;
	m_game_type_icon = NULL;
	m_guards_button = NULL;

	t_screen_rect rect;
	t_screen_rect parent_rect;

	parent_rect = parent->get_client_rect();
	m_bitmaps = k_bitmaps.get();
	rect = m_bitmaps->get_rect();
	rect += t_screen_point((parent_rect.width() - rect.width()) / 2, (parent_rect.height() - rect.height()) / 2);
	rect.right += 5;
	rect.bottom += 5;
	m_background = new t_bitmap_layer_window(m_bitmaps->find("background"), t_screen_point(0, 0), this);
	m_background->set_drop_shadow(true);
	m_offset = -m_background->get_screen_rect().top_left();
	create_text();
	create_controls();
	create_buttons();
	set_turn_limit(k_turn_limit_count - 1);
	init(rect);
}

// Those that are not ready have to go.
VA(0x006dd7b0, 0x282)
void t_network_setup::begin(t_button* button)
{
	m_modal_result = k_result_begin;

	t_network_peer* peer = get_network_manager()->get_peer();

	if (peer == NULL)
		return;
	peer->lock(true);

	t_network_peer::t_player_map const&          players = peer->get_players();
	// Dead in retail (never read):
	unsigned long                                local_id = get_network_manager()->get_local_player_id();
	t_network_peer::t_player_map::const_iterator it = players.begin();
	t_network_peer::t_player_map::const_iterator end = players.end();
	std::vector<unsigned long>                   unready_players;

	for (; it != end; it++)
	{
		bool is_ready = false;

		for (int i = 1; i <= k_last_panel; i++)
		{
			t_player_panel& panel = m_panels[i];

			if (panel.is_human() && panel.is_ready() && panel.get_network_id() == it->first)
			{
				is_ready = true;
				break;
			}
		}
		if (!is_ready)
			unready_players.push_back(it->first);
	}
	peer->lock(false);

	int count = unready_players.size();

	for (int i = 0; i < count; i++)
		get_network_manager()->kick_player(unready_players[i]);
	if (m_is_host)
		get_network_manager()->send(k_all_network_players, new t_network_message(k_message_begin_game));
	close();
}

// Evidence: the Mac version has it at this place (0x6058d0).
void t_network_setup::back_clicked(t_button* button)
{
	close();
}

VA(0x006dda40, 0x9b)
void t_network_setup::on_close()
{
	t_window::on_close();
	get_network_manager()->remove_message_processor(this);
	if (m_modal_result != k_result_back)
		store_player_setup();
}

VA(0x006ddae0, 0x12e)
t_screen_point t_network_setup::find_location(std::string const& name) const
{
	t_bitmap_layer const* layer = m_bitmaps->find(name.c_str());

	return m_background->to_client(layer->get_rect().top_left());
}

VA(0x006ddc10, 0x101)
t_screen_rect t_network_setup::find_rect(std::string const& name) const
{
	t_bitmap_layer* layer = m_bitmaps->find(name.c_str());

	return layer->get_rect();
}

// Shows a map that was chosen for a new game: its name, the two conditions, and one panel for
// each colour that takes part, sorted by team. Every panel starts as a computer, so the seat of
// the local player is given up too, and the panels that are left over are hidden. A map
// without players hides them all.
VA(0x006ddd20, 0x33c)
void t_network_setup::set_map_header(t_map_header const& header)
{
	m_local_panel = NULL;
	m_map_name_window->set_text(header.name);
	set_difficulty(m_difficulty);

	std::string text;

	text = k_text_loss_condition;
	text += header.loss_condition;
	text += "\n\n";
	text += k_text_win_condition;
	text += header.victory_condition;
	m_conditions_window->set_text(text);
	m_player_count = header.player_count;
	if (header.player_count == 0)
	{
		for (int i = 1; i <= k_last_panel; i++)
			m_panels[i].set_visible(false);
		return;
	}

	int                            previous_color = k_player_none;
	std::vector<t_player_position> positions;
	int                            i;

	for (i = 1; i <= header.player_count; i++)
	{
		int color = find_next_color(header.is_present, previous_color);

		if (color == k_player_none)
			break;
		previous_color = color;

		t_player_position position;

		position.color = color;
		position.team = header.team[color];
		positions.push_back(position);
	}
	std::sort(positions.begin(), positions.end(), t_sort_by_team());
	i = 1;
	for (std::vector<t_player_position>::iterator it = positions.begin(); it != positions.end(); it++)
	{
		t_player_panel& panel = m_panels[i];
		int             color = it->color;

		panel.reset();
		panel.set_visible(true);
		panel.set_color(t_player_color(color));
		panel.set_can_be_human(header.can_be_human[color]);
		panel.set_team(header.team[color]);
		panel.set_alignments(header.alignments[color]);
		panel.set_name(k_text_computer);
		i++;
	}
	for (; i <= k_last_panel; i++)
		m_panels[i].set_visible(false);
	set_panel_handlers();
}

// Retail bug: nobody asks whether the player has been eliminated in the saved game. Who takes that
// line can only watch.
VA(0x006de060, 0x3e8)
void t_network_setup::set_saved_game_header(t_saved_game_header const& header)
{
	m_local_panel = NULL;
	m_map_name_window->set_text(header.map_name);
	set_difficulty(header.player_difficulty);
	set_guards_move(header.guards_can_move);

	std::string text;

	text = k_text_loss_condition;
	text += header.loss_condition;
	text += "\n\n";
	text += k_text_win_condition;
	text += header.victory_condition;
	m_conditions_window->set_text(text);

	int count = 0;
	int i;

	for (i = 0; i < k_max_players; i++)
	{
		if (header.is_present[i])
			count++;
	}
	m_player_count = count;
	if (count == 0)
	{
		for (i = 1; i <= k_last_panel; i++)
			m_panels[i].set_visible(false);
		return;
	}

	int                            previous_color = k_player_none;
	std::vector<t_player_position> positions;

	for (i = 1; i <= count; i++)
	{
		int color = find_next_color(header.is_present, previous_color);

		if (color == k_player_none)
			break;
		previous_color = color;

		t_player_position position;

		position.color = color;
		position.team = header.teams[color];
		positions.push_back(position);
	}
	std::sort(positions.begin(), positions.end(), t_sort_by_team());
	i = 1;
	for (std::vector<t_player_position>::iterator it = positions.begin(); it != positions.end(); it++)
	{
		t_player_panel& panel = m_panels[i];
		int             color = it->color;

		panel.reset();
		panel.set_visible(true);
		panel.set_color(t_player_color(color));
		panel.set_can_be_human(header.can_be_human[color]);
		panel.set_team(header.teams[color]);
		panel.clear_alignments();
		panel.add_alignment(header.alignments[color]);
		panel.select_alignment(0);
		panel.set_name(k_text_computer);
		i++;
	}
	for (; i <= k_last_panel; i++)
		m_panels[i].set_visible(false);
	for (i = 0; i < k_turn_limit_count; i++)
	{
		if (k_turn_times[i] == header.turn_duration)
		{
			set_turn_limit(i);
			break;
		}
	}
	m_password_button->set_pressed(header.is_password_protected);
	set_panel_handlers();
}

VA(0x006de450, 0x677)
void t_network_setup::create_buttons()
{
	t_help_block const& shared_help = get_help_block("shared");
	t_help_block const& help = get_help_block("multiplayer_setup");
	t_button*           button;

	if (m_is_host)
	{
		button = new t_button(k_large_button.get(), find_location("Back_Button"), this, k_text_cancel);
		button->set_click_handler(bound_handler(*this, &t_network_setup::back_clicked));
		set_help(button, shared_help, "cancel");
		button->add_hotkey(t_key_event(k_key_escape));
		button = m_begin_button = new t_button(k_large_button.get(), find_location("Begin_Button"), this, k_text_begin);
		button->set_click_handler(bound_handler(*this, &t_network_setup::begin));
		set_help(button, help, "begin_game");
		button->add_hotkey(t_key_event(k_key_enter));
		button->enable(false);
	}
	else
	{
		button = new t_button(k_large_button.get(), find_location("Back_Button"), this, k_text_exit);
		button->set_click_handler(bound_handler(*this, &t_network_setup::back_clicked));
		set_help(button, shared_help, "cancel");
		button->add_hotkey(t_key_event(k_key_escape));
	}
}

VA(0x006dead0, 0x390)
void t_network_setup::create_game_type_icon()
{
	t_help_block const& help = get_help_block("multiplayer_setup");

	if (m_game_type_icon != NULL)
	{
		m_game_type_icon->close();
		m_game_type_icon = NULL;
	}
	if (m_is_saved_game)
	{
		m_game_type_icon
		    = new t_bitmap_layer_window(m_bitmaps->find("Loaded_game_icon"), t_screen_point(0, 0), this);
		set_help(m_game_type_icon, help, "loaded_game");
	}
	else
	{
		m_game_type_icon
		    = new t_bitmap_layer_window(m_bitmaps->find("New_game_icon"), t_screen_point(0, 0), this);
		set_help(m_game_type_icon, help, "new_game");
	}
}

// The player panels, numbered from one, and the game settings below them. Only the host of a
// new game gets working difficulty arrows, guard and password switches and the scrollbar for
// the turn limit; for a guest or for a loaded game the arrows are hidden, the two switches are
// locked and there is no scrollbar. A guest sees the icon for a new or a loaded game instead,
// and a host who shows addresses gets the own IP address as a first line in the chat.
VA(0x006dee60, 0x159a)
void t_network_setup::create_controls()
{
	t_help_block const& shared_help = get_help_block("shared");
	t_help_block const& help = get_help_block("multiplayer_setup");

	m_panels.resize(k_panel_count);

	std::string name;

	for (int i = 1; i <= k_last_panel; i++)
	{
		name = format_string("Player_%i", i);

		t_screen_rect  rect = find_rect(name);
		t_screen_point point = m_offset + (rect.top_left() - find_rect("Player_1").top_left());

		m_panels[i].create_windows(this, point, help);
	}

	t_screen_rect rect;

	rect = m_bitmaps->find("Roaming_Button")->get_rect() + m_offset;
	m_guards_button = new t_toggle_button(k_guards_button.get(), rect.top_left(), this, false, "");
	set_help(m_guards_button, shared_help, "guards_released");
	rect = m_bitmaps->find("Left_Arrow")->get_rect() + m_offset;
	m_decrease_difficulty_button = new t_button(k_left_button.get(), rect.top_left(), this, "");
	set_help(m_decrease_difficulty_button, help, "difficulty_easier");
	rect = m_bitmaps->find("Right_Arrow")->get_rect() + m_offset;
	m_increase_difficulty_button = new t_button(k_right_button.get(), rect.top_left(), this, "");
	set_help(m_increase_difficulty_button, help, "difficulty_harder");
	new t_bitmap_layer_window(m_bitmaps->find("Player_Difficulty_Box"), t_screen_point(0, 0), this);
	rect = m_bitmaps->find("Player_Difficulty")->get_rect() + m_offset;
	m_difficulty_icon = new t_bitmap_group_window(k_difficulty_icons.get(), rect.top_left(), 0, this);
	m_difficulty_icon->set_frame(k_difficulty_icon_names[m_difficulty]);
	rect = m_bitmaps->find("Password_Text")->get_rect() + m_offset;

	t_text_window* text_window = new t_text_window(get_font(rect.height()), rect, m_background, k_text_password,
	                                               t_pixel_24(0, 0, 0));

	text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	set_help(text_window, help, "save_file_password");
	rect = m_bitmaps->find("Password_button")->get_rect() + m_offset;
	m_password_button = new t_toggle_button(g_checkbox.get(), rect.top_left(), m_background, false, "");
	set_help(m_password_button, help, "save_file_password");
	if (m_is_host && !m_is_saved_game)
	{
		t_handler_1<t_button*> handler;

		handler = bound_handler(*this, &t_network_setup::increase_difficulty);
		m_increase_difficulty_button->set_click_handler(handler);
		handler = bound_handler(*this, &t_network_setup::decrease_difficulty);
		m_decrease_difficulty_button->set_click_handler(handler);
		handler = bound_handler(*this, &t_network_setup::guards_clicked);
		m_guards_button->set_click_handler(handler);
		handler = bound_handler(*this, &t_network_setup::password_clicked);
		m_password_button->set_click_handler(handler);

		t_handler_2<t_scrollbar*, int> scroll_handler;
		t_screen_rect                  scroll_rect = find_rect("Turn_Limit_Scrollbar");

		m_turn_limit_scrollbar = new t_scrollbar(scroll_rect.top_left(), scroll_rect.width(), m_background, 0,
		                                         k_turn_limit_count - 1, false);
		scroll_handler = bound_handler(*this, &t_network_setup::turn_limit_scrollbar_move);
		m_turn_limit_scrollbar->set_position(0);
		m_turn_limit_scrollbar->set_handler(scroll_handler);
		set_help(m_turn_limit_scrollbar, help, "turn_time");
	}
	else
	{
		m_increase_difficulty_button->set_visible(false);
		m_decrease_difficulty_button->set_visible(false);
		m_guards_button->set_locked(true);
		m_password_button->set_locked(true);
	}
	if (!m_is_host)
		create_game_type_icon();
	create_kick_buttons();
	if (m_is_host && m_shows_address)
	{
		std::string address;

		if (get_network_manager()->get_local_ip_address(address))
		{
			std::string keyword = "%address";

			add_chat_line(replace_keywords(k_text_ip_message, keyword, address) + std::string("\n"));
		}
	}
	set_panel_handlers();
}

VA(0x006e0430, 0x2d4)
void t_network_setup::set_panel_handlers()
{
	for (int i = 1; i <= k_last_panel; i++)
	{
		t_player_panel& panel = m_panels[i];

		if (panel.can_be_human())
		{
			panel.get_human_button()->set_click_handler(
			    add_1st_argument(bound_handler(*this, &t_network_setup::human_clicked), i));
			panel.get_ready_button()->set_click_handler(
			    add_1st_argument(bound_handler(*this, &t_network_setup::ready_clicked), i));
			panel.get_alignment_up_button()->set_click_handler(
			    add_1st_argument(bound_handler(*this, &t_network_setup::next_alignment_clicked), i));
			panel.get_alignment_down_button()->set_click_handler(
			    add_1st_argument(bound_handler(*this, &t_network_setup::previous_alignment_clicked), i));
			panel.get_name_window()->set_end_edit_handler(
			    add_1st_argument(bound_handler(*this, &t_network_setup::name_edited), i));
		}
	}
}

VA(0x006e0710, 0x714)
void t_network_setup::create_kick_buttons()
{
	t_help_block const& help = get_help_block("multiplayer_setup");
	std::string         help_name;

	if (m_is_host)
		help_name = "kick_players";
	else
		help_name = "other_players";
	m_player_windows.resize(k_other_player_count);
	m_kick_buttons.resize(k_other_player_count);
	m_player_ids.resize(k_other_player_count);

	t_screen_rect rect;

	for (int i = 0; i < k_other_player_count; i++)
	{
		std::string name = format_string("Player_List%i", i + 1);

		rect = m_bitmaps->find(name)->get_rect() + m_offset;

		t_text_window* text_window
		    = new t_text_window(get_font(rect.height()), rect, m_background, format_string("Player_%i", i),
		                        t_pixel_24(0, 0, 0));

		text_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
		text_window->set_visible(false);
		set_help(text_window, help, help_name);
		m_player_windows[i] = text_window;
		name = format_string("kick_text%i", i + 1);
		rect = m_bitmaps->find(name)->get_rect() + m_offset;

		t_button*              button = new t_button(k_kick_button.get(), rect.top_left(), this, "");
		t_handler_1<t_button*> handler = add_1st_argument(bound_handler(*this, &t_network_setup::kick_clicked), i);

		button->set_click_handler(handler);
		set_help(button, help, help_name);
		m_kick_buttons[i] = button;
		m_player_windows[i]->set_visible(false);
		m_kick_buttons[i]->set_visible(false);
		m_player_ids[i] = k_no_network_player;
		if (!m_is_host)
			m_kick_buttons[i]->enable(false);
	}
}

VA(0x006e0e30, 0x134)
void t_network_setup::turn_limit_scrollbar_move(t_scrollbar* scrollbar, int position)
{
	set_turn_limit(position);

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_turn_limit);

	*message << position;
	get_network_manager()->send(k_all_network_players, message);
}

VA(0x006e0f70, 0x188)
void t_network_setup::increase_difficulty(t_button* button)
{
	m_decrease_difficulty_button->enable(true);
	if (m_difficulty != k_difficulty_count - 1)
		enum_incr(m_difficulty);
	set_difficulty(m_difficulty);

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_difficulty);

	put(*message, m_difficulty);
	get_network_manager()->send(k_all_network_players, message);
	if (m_difficulty == k_difficulty_count - 1)
		m_increase_difficulty_button->enable(false);
}

VA(0x006e1100, 0x187)
void t_network_setup::decrease_difficulty(t_button* button)
{
	m_increase_difficulty_button->enable(true);
	if (m_difficulty != k_difficulty_novice)
		enum_decr(m_difficulty);
	set_difficulty(m_difficulty);

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_difficulty);

	put(*message, m_difficulty);
	get_network_manager()->send(k_all_network_players, message);
	if (m_difficulty == k_difficulty_novice)
		m_decrease_difficulty_button->enable(false);
}

VA(0x006e1290, 0x154)
void t_network_setup::guards_clicked(t_button* button)
{
	set_guards_move(button->is_pressed());

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_guards_move);

	put(*message, button->is_pressed());
	get_network_manager()->send(k_all_network_players, message);
}

VA(0x006e13f0, 0x138)
void t_network_setup::password_clicked(t_button* button)
{
	t_counted_ptr<t_network_message> message = new t_network_message(k_message_password_protection);

	put(*message, button->is_pressed());
	get_network_manager()->send(k_all_network_players, message);
}

VA(0x006e1530, 0xd)
void t_network_setup::kick_clicked(int index, t_button* button)
{
	kick_player(index);
}

// A player without a name gets that of the color.
//
// Retail bug: this is called only at the enter key. A name that is typed without it is never sent,
// and the game begins with the old one, because it takes the names that the host has.
VA(0x006e1540, 0x2c1)
void t_network_setup::name_edited(int index, t_text_edit_window* window)
{
	std::string name = window->get_text();
	int         size = name.size();

	if (size != 0)
	{
		while (name[0] == ' ')
			name.erase(name.begin());
		if (size != name.size())
			window->set_text(name);
	}
	if (name == "")
	{
		name = get_player_color_name(m_panels[index].get_color());
		window->set_text(name);
	}
	get_network_manager()->get_peer()->set_player_name(name);

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_player_name);

	write_string16(*message, name);
	get_network_manager()->send(k_all_network_players, message);
}

// The host can begin when all persons are ready.
void t_network_setup::update_begin_button()
{
	if (!m_is_host)
		return;
	if (m_local_panel == NULL)
	{
		m_begin_button->enable(false);
		return;
	}
	for (int i = 1; i < k_panel_count; i++)
	{
		t_player_panel& panel = m_panels[i];

		if (panel.is_human() && !panel.is_ready())
		{
			m_begin_button->enable(false);
			return;
		}
	}
	m_begin_button->enable(true);
}

VA(0x006e1810, 0x20f)
void t_network_setup::ready_clicked(int index, t_button* button)
{
	bool is_ready = button->is_pressed();

	m_local_panel->set_ready(is_ready);

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_ready);

	*message << index;
	*message << is_ready;
	get_network_manager()->send(k_all_network_players, message);
	update_begin_button();
}

void t_network_setup::lock_free_panels(bool locked)
{
	for (int i = 1; i <= k_last_panel; i++)
	{
		t_player_panel& panel = m_panels[i];

		if (panel.can_be_human() && !panel.is_human())
		{
			panel.get_human_button()->set_locked(locked);
			panel.set_name_dimmed(locked);
		}
	}
}

// The host decides who gets a line; the others have to ask.
VA(0x006e1a20, 0x5c7)
void t_network_setup::human_clicked(int index, t_button* button)
{
	if (m_local_panel == NULL)
	{
		if (!m_is_host)
		{
			t_counted_ptr<t_network_message> message = new t_network_message(k_message_position_request);

			*message << index;
			*message << true;
			get_network_manager()->send(get_network_manager()->get_host_player_id(), message);
			return;
		}
		m_local_panel = &m_panels[index];
		m_local_panel->set_network_id(get_network_manager()->get_local_player_id());
		m_local_panel->set_human(true);
		lock_free_panels(true);

		t_counted_ptr<t_network_message> message = new t_network_message(k_message_position);

		*message << index;
		*message << true;
		*message << get_network_manager()->get_local_player_id();
		get_network_manager()->send(k_all_network_players, message);
		return;
	}
	if (&m_panels[index] != m_local_panel)
		return;

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_position);

	*message << index;
	*message << false;
	get_network_manager()->send(k_all_network_players, message);
	m_local_panel->set_human(false);
	m_local_panel = NULL;
	lock_free_panels(false);
}

VA(0x006e1ff0, 0x1b1)
void t_network_setup::next_alignment_clicked(int index, t_button* button)
{
	if (m_local_panel == NULL || &m_panels[index] != m_local_panel)
		return;
	m_local_panel->next_alignment();

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_alignment);

	*message << index;
	*message << m_local_panel->get_alignment();
	get_network_manager()->send(k_all_network_players, message);
}

VA(0x006e21b0, 0x1b1)
void t_network_setup::previous_alignment_clicked(int index, t_button* button)
{
	if (m_local_panel == NULL || &m_panels[index] != m_local_panel)
		return;
	m_local_panel->previous_alignment();

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_alignment);

	*message << index;
	*message << m_local_panel->get_alignment();
	get_network_manager()->send(k_all_network_players, message);
}

VA(0x006e2370, 0x27d)
void t_network_setup::set_turn_limit(int index)
{
	if (index < 0 || index >= k_turn_limit_count)
		return;
	m_turn_limit_index = index;

	int         minutes = k_turn_minutes[index];
	std::string text;

	if (minutes == 1)
		text = format_string("%i %s", 1, k_text_minute.c_str());
	else if (minutes != 0)
		text = format_string("%i %s", minutes, k_text_minutes.c_str());
	else
		text = k_text_no_time_limit;
	m_turn_limit_window->set_text(text);
	if (m_turn_limit_scrollbar != NULL)
		m_turn_limit_scrollbar->set_position(m_turn_limit_index);
}

VA(0x006e25f0, 0x288)
void t_network_setup::set_difficulty(t_difficulty difficulty)
{
	m_difficulty = difficulty;
	m_difficulty_icon->set_frame(k_difficulty_icon_names[m_difficulty]);
	m_difficulty_text->set_text(k_difficult_balloon_help[m_difficulty]);
	m_difficulty_icon->set_help_balloon_text(k_difficult_balloon_help[difficulty]);
	m_difficulty_icon->set_right_click_text(k_difficulty_help[difficulty]);
	m_difficulty_text->set_help_balloon_text(k_difficult_balloon_help[difficulty]);
	m_difficulty_text->set_right_click_text(k_difficulty_help[difficulty]);
}

VA(0x006e2880, 0x38b)
void t_network_setup::set_guards_move(bool guards_move)
{
	t_help_block const& help = get_help_block("shared");

	m_guards_move = guards_move;
	if (m_guards_button != NULL)
		set_pressed(m_guards_button, guards_move);
	if (m_guards_move)
	{
		m_guards_window->set_text(k_text_guards_move);
		set_help(m_guards_window, help, "guards_pressed");
		if (m_guards_button != NULL)
			set_help(m_guards_button, help, "guards_pressed");
	}
	else
	{
		m_guards_window->set_text(k_text_guards_dont_move);
		set_help(m_guards_window, help, "guards_released");
		if (m_guards_button != NULL)
			set_help(m_guards_button, help, "guards_released");
	}
}

void t_network_setup::add_player(unsigned long id)
{
	if (id == get_network_manager()->get_local_player_id())
		return;
	update_player_list();
}

void t_network_setup::drop_player(unsigned long id)
{
	if (id == get_network_manager()->get_local_player_id())
		return;
	remove_player(id);
	update_player_list();
}

VA(0x006e2c10, 0x182)
void t_network_setup::kick_player(int index)
{
	get_network_manager()->kick_player(m_player_ids[index]);
	drop_player(m_player_ids[index]);
}

// Retail bug: it counts messages and not rows. Long ones take several rows, and the newest can
// stand below the edge of the window.
VA(0x006e2da0, 0x15d)
void t_network_setup::add_chat_line(std::string const& line)
{
	if (m_chat_lines.size() > k_max_chat_lines)
		m_chat_lines.erase(m_chat_lines.begin());
	m_chat_lines.push_back(line);

	std::string text;

	for (std::list<std::string>::iterator it = m_chat_lines.begin(); it != m_chat_lines.end(); it++)
		text += *it;
	m_chat_window->set_start_at_bottom(true);
	m_chat_window->set_text(text);
	if (m_chat_lines.size() > m_visible_chat_lines)
		m_chat_window->set_scroll_position(m_chat_window->get_row_count() - m_visible_chat_lines);
}

void t_network_setup::add_chat_message(std::string const& name, std::string const& text)
{
	if (name.size() != 0 || text.size() != 0)
		add_chat_line(format_string("%s : %s\n", name.c_str(), text.c_str()));
}

VA(0x006e2f00, 0x315)
void t_network_setup::chat_entered(t_text_edit_window* window)
{
	std::string text = window->get_text();
	std::string name;

	get_network_manager()->get_player_name(get_network_manager()->get_local_player_id(), name);
	add_chat_message(name, text);
	window->set_text("");
	window->begin_edit();

	t_counted_ptr<t_network_message> message = new t_network_message(k_message_chat);

	write_string16(*message, text);
	get_network_manager()->send(k_all_network_players, message);
}

VA(0x006e3220, 0x16b6)
void t_network_setup::create_text()
{
	t_help_block const&     help = get_help_block("multiplayer_setup");
	t_counted_ptr<t_window> unused_window; // Dead in retail (never used): the game sets it to zero
	t_screen_rect           rect;
	t_text_window*          window;

	rect = m_bitmaps->find("Name_Title")->get_rect() + m_offset;
	window = new t_text_window(get_font(rect.height()), rect, m_background, k_text_name, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	window->set_center_horizontal();
	rect = m_bitmaps->find("Team_Title")->get_rect() + m_offset;
	window = new t_text_window(get_font(rect.height()), rect, m_background, k_text_team, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	window->set_center_horizontal();
	rect = m_bitmaps->find("Alignment_Title")->get_rect() + m_offset;
	window = new t_text_window(get_font(rect.height()), rect, m_background, k_text_alignment, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	window->set_center_horizontal();
	rect = m_bitmaps->find("Ready_Title")->get_rect() + m_offset;
	window = new t_text_window(get_font(rect.height()), rect, m_background, k_text_ready, t_pixel_24(0, 0, 0));
	window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	window->set_center_horizontal();
	rect = m_bitmaps->find("map_name_text")->get_rect() + m_offset;
	m_map_name_window = new t_text_window(get_font(rect.height()), rect, m_background, m_map_name, t_pixel_24(0, 0, 0));
	m_map_name_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	set_help(m_map_name_window, help, "map_name");
	rect = m_bitmaps->find("victory_loss_Condition")->get_rect() + m_offset;
	m_conditions_window = new t_text_window(get_font(16), rect, m_background, "Blah Blah...", t_pixel_24(0, 0, 0));
	m_conditions_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	set_help(m_conditions_window, help, "win_loss");
	rect = m_bitmaps->find("creature_guard_text")->get_rect() + m_offset;
	m_guards_window = new t_text_window(get_font(16), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_guards_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_guards_window->set_center_horizontal();
	set_guards_move(false);
	rect = m_bitmaps->find("Difficulty_Text")->get_rect() + m_offset;
	m_difficulty_text = new t_text_window(get_font(rect.height() / 2), rect, m_background,
	                                      k_difficult_balloon_help[m_difficulty], t_pixel_24(0, 0, 0));
	m_difficulty_text->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_difficulty_text->set_center_horizontal();
	m_difficulty_text->set_center_vertical();
	rect = m_bitmaps->find("ChatBoxOut")->get_rect() + m_offset;
	m_chat_window = new t_text_window(get_font(16), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_chat_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	set_help(m_chat_window, help, "chat_text");
	m_visible_chat_lines = rect.height() / 16.0f + 0.5;
	rect = m_bitmaps->find("ChatBoxIn")->get_rect() + m_offset;
	m_chat_edit = new t_text_edit_window(get_font(14), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_chat_edit->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	set_help(m_chat_edit, help, "chat_input");

	t_handler_1<t_text_edit_window*> chat_handler;

	chat_handler = bound_handler(*this, &t_network_setup::chat_entered);
	m_chat_edit->set_end_edit_handler(chat_handler);
	rect = m_bitmaps->find("turn_limit_text")->get_rect() + m_offset;
	m_turn_limit_window = new t_text_window(get_font(20), rect, m_background, "", t_pixel_24(0, 0, 0));
	m_turn_limit_window->set_drop_shadow(true, t_pixel_24(200, 200, 200));
	m_turn_limit_window->set_center_horizontal();
	m_turn_limit_window->set_center_vertical();
	set_help(m_turn_limit_window, help, "turn_time");
}

// Evidence: in the frame of the Mac version the objects of a function come first, then those of the
// functions that it has inline. The text for the picture of the difficulty comes behind the read
// failures of the two cases after it; in receive_setup, which calls set_difficulty itself, it comes
// before them. So a function of its own receives the difficulty, as for the other messages. The
// guards, the password and the turn limit have no such function.
//
// The manager of the first test for the local player is among the objects of the inline functions,
// that of the second among those written here. So the first test stands in a function, add_player,
// and the second does not.
VA(0x006e48e0, 0x76c)
bool t_network_setup::process_message(t_counted_ptr<t_network_message> message)
{
	t_network_message_type type = get<t_network_message_type>(*message);

	switch (type)
	{
	case k_message_disconnected:
		ok_dialog(k_text_kicked);
		close();
		return true;

	case k_message_alignment:
	{
		int index;
		int alignment;

		*message >> index;
		*message >> alignment;

		t_player_panel& panel = m_panels[index];

		panel.select_alignment(alignment);
		return true;
	}

	case k_message_chat:
	{
		std::string text;

		read_string16(*message, text);

		std::string name;

		if (get_network_manager()->get_player_name(message->get_sender_id(), name))
			add_chat_message(name, text);
		return true;
	}

	case k_message_player_joined:
	{
		unsigned long id = get<unsigned long>(*message);

		add_player(id);
		if (m_is_host && id != get_network_manager()->get_local_player_id())
			send_setup(id);
		return true;
	}

	case k_message_player_left:
	{
		unsigned long id = get<unsigned long>(*message);

		drop_player(id);
		if (id == m_host_id)
		{
			ok_dialog(k_text_host_dropped);
			close();
		}
		return true;
	}

	case k_message_setup:
		receive_setup(message);
		return true;

	case k_message_position_request:
		receive_position_request(message);
		return true;

	case k_message_position:
		receive_position(message);
		return true;

	case k_message_ready:
		receive_ready(message);
		return true;

	case k_message_difficulty:
		receive_difficulty(message);
		return true;

	case k_message_guards_move:
		set_guards_move(get<bool>(*message));
		return true;

	case k_message_password_protection:
		m_password_button->set_pressed(get<bool>(*message));
		return true;

	case k_message_turn_limit:
	{
		int turn_limit;

		*message >> turn_limit;
		set_turn_limit(turn_limit);
		return true;
	}

	case k_message_begin_game:
		begin(NULL);
		return true;

	case k_message_player_name:
		receive_name(message);
		return true;

	default:
		return false;
	}
}

// Evidence: receive_name() has a copy of it. The game asks there whether the address of a panel
// that it has just found is NULL, which only the answer of a function explains; with the loop
// written out the function is 92.54.
t_network_setup::t_player_panel* t_network_setup::find_panel(unsigned long id)
{
	for (int i = 0; i < m_player_count; i++)
	{
		t_player_panel& panel = m_panels[i + 1];

		if (panel.get_network_id() == id)
			return &panel;
	}
	return NULL;
}

VA(0x006e5050, 0x163)
void t_network_setup::receive_name(t_counted_ptr<t_network_message> message)
{
	unsigned long   id = message->get_sender_id();
	t_player_panel* panel = find_panel(id);

	if (panel == NULL)
		return;

	std::string name;

	read_string16(*message, name);
	panel->set_name(name);
}

// Retail bug: nothing calls update_begin_button() here. If the only player who was not ready
// leaves or is kicked, the host still cannot begin until somebody clicks on "ready" again.
//
// Evidence: this one does not call find_panel(). Its copy would ask here, too, whether the address
// is NULL, and the game does not.
VA(0x006e51c0, 0xaf)
void t_network_setup::remove_player(unsigned long id)
{
	for (int i = 0; i < m_player_count; i++)
	{
		t_player_panel& panel = m_panels[i + 1];

		if (panel.get_network_id() == id)
		{
			panel.set_ready(false);
			panel.set_human(false);
			break;
		}
	}
	lock_free_panels(m_local_panel != NULL);
}

VA(0x006e5270, 0x1c6)
void t_network_setup::update_player_list()
{
	t_network_peer* peer = get_network_manager()->get_peer();

	if (peer == NULL)
		return;
	peer->lock(true);

	t_network_peer::t_player_map const&          players = peer->get_players();
	unsigned long                                local_id = get_network_manager()->get_local_player_id();
	t_network_peer::t_player_map::const_iterator it = players.begin();
	t_network_peer::t_player_map::const_iterator end = players.end();
	int                                          i = 0;

	while (it != end)
	{
		if (it->first != local_id)
		{
			m_player_windows[i]->set_text(it->second.name);
			m_player_windows[i]->set_visible(true);
			m_kick_buttons[i]->set_visible(true);
			m_player_ids[i] = it->first;
			i++;
		}
		it++;
	}
	for (i = players.size() - 1; i < k_other_player_count; i++)
	{
		m_player_windows[i]->set_visible(false);
		m_kick_buttons[i]->set_visible(false);
		m_player_ids[i] = k_no_network_player;
	}
	peer->lock(false);
}

VA(0x006e5440, 0xd0)
void t_network_setup::store_player_setup()
{
	unsigned long local_id = get_network_manager()->get_local_player_id();

	for (int i = 0; i < k_max_players; i++)
	{
		if (m_panels[i + 1].get_network_id() == local_id)
		{
			t_player_setup* setup = m_player_setup;

			m_panels[i + 1].get_setup(*setup);
			for (int j = 1; j < k_panel_count; j++)
			{
				if (m_panels[j].get_network_id() != local_id)
				{
					setup++;
					m_panels[j].get_setup(*setup);
				}
			}
			return;
		}
	}
}

VA(0x006e5510, 0x7)
t_player_setup* t_network_setup::get_player_setup()
{
	return m_player_setup;
}

VA(0x006e5520, 0x7)
bool t_network_setup::get_guards_move() const
{
	return m_guards_move;
}

VA(0x006e5530, 0xe)
int t_network_setup::get_turn_time_limit() const
{
	return k_turn_times[m_turn_limit_index];
}

VA(0x006e5540, 0x7)
t_difficulty t_network_setup::get_difficulty() const
{
	return m_difficulty;
}

VA(0x006e5550, 0x39e)
bool t_network_setup::send_setup(unsigned long id)
{
	t_counted_ptr<t_network_message> message_ptr = new t_network_message(k_message_setup);
	t_network_message*               message = message_ptr;

	write_string16(*message, m_map_name_window->get_text());
	write_string16(*message, m_conditions_window->get_text());
	put(*message, m_difficulty);
	*message << m_host_id;
	*message << m_guards_move;
	*message << m_turn_limit_index;
	*message << m_password_button->is_pressed();
	*message << m_is_saved_game;
	*message << m_player_count;
	for (int i = 0; i < m_player_count; i++)
	{
		t_player_panel const& panel = m_panels[i + 1];

		panel.write(*message);
	}
	return get_network_manager()->send(id, message_ptr);
}

// Evidence: the message is read through a plain pointer, as send_setup() writes it. With the
// counted pointer in its place the function has other calls (90.05).
//
// Chosen for the match, not proven: the name for the panel in the last loop, which is written like
// the loop above it. With `m_panels[i].set_visible(false);` in both loops that hide panels the
// function costs 6 to 32 tuples too little, with both compilers. The name can stand in either loop.
VA(0x006e58f0, 0x418)
bool t_network_setup::receive_setup(t_counted_ptr<t_network_message> message_ptr)
{
	t_network_message* message = message_ptr;
	bool               is_password_protected;

	m_local_panel = NULL;
	if (!read_string16(*message, m_map_name))
		return false;
	m_map_name_window->set_text(m_map_name);

	std::string conditions;

	if (!read_string16(*message, conditions))
		return false;
	m_conditions_window->set_text(conditions);
	m_difficulty = get<t_difficulty>(*message);
	set_difficulty(m_difficulty);
	*message >> m_host_id;
	*message >> m_guards_move;
	set_guards_move(m_guards_move);
	*message >> m_turn_limit_index;
	set_turn_limit(m_turn_limit_index);
	*message >> is_password_protected;
	m_password_button->set_pressed(is_password_protected);
	*message >> m_is_saved_game;
	create_game_type_icon();
	*message >> m_player_count;

	if (m_player_count == 0)
	{
		for (int i = 1; i <= k_last_panel; i++)
			m_panels[i].set_visible(false);
		return true;
	}
	for (int i = 0; i < m_player_count; i++)
	{
		t_player_panel& panel = m_panels[i + 1];

		panel.reset();
		panel.set_visible(true);
		panel.read(*message);
	}
	for (i = m_player_count + 1; i <= k_last_panel; i++)
	{
		t_player_panel& panel = m_panels[i];

		panel.set_visible(false);
	}
	update_player_list();
	set_panel_handlers();
	return true;
}

// Only the host gets these.
//
// Retail bug: nobody asks whether the sender has a line already. Who clicks on a second one before
// the answer for the first has come gets both, and the game cannot begin until both are ready.
VA(0x006e5d10, 0x325)
void t_network_setup::receive_position_request(t_counted_ptr<t_network_message> message)
{
	int  index;
	bool taken;

	*message >> index;
	*message >> taken;

	t_player_panel& panel = m_panels[index];

	if (panel.can_be_human() && !panel.is_human())
	{
		panel.set_network_id(message->get_sender_id());
		panel.set_human(taken);

		t_counted_ptr<t_network_message> reply = new t_network_message(k_message_position);

		*reply << index;
		*reply << taken;
		put(*reply, message->get_sender_id());
		get_network_manager()->send(k_all_network_players, reply);
	}
	update_begin_button();
}

VA(0x006e6040, 0x2ba)
void t_network_setup::receive_position(t_counted_ptr<t_network_message> message)
{
	int           index;
	bool          taken;
	unsigned long id;

	*message >> index;
	*message >> taken;
	if (!taken)
		id = message->get_sender_id();
	else
		*message >> id;

	t_player_panel& panel = m_panels[index];
	bool            is_local = id == get_network_manager()->get_local_player_id();

	panel.set_network_id(id);
	panel.set_human(taken);
	if (m_local_panel != NULL)
		panel.set_human_button_locked(true);
	if (is_local)
	{
		m_local_panel = taken ? &panel : NULL;
		lock_free_panels(taken);
	}
	else if (m_local_panel != NULL)
		panel.set_human_button_locked(true);
	update_begin_button();
}

VA(0x006e6300, 0x173)
void t_network_setup::receive_ready(t_counted_ptr<t_network_message> message)
{
	int  index;
	bool is_ready;

	*message >> index;
	*message >> is_ready;

	t_player_panel& panel = m_panels[index];

	panel.set_ready(is_ready);
	panel.set_ready_button_locked(true);
	update_begin_button();
}

void t_network_setup::receive_difficulty(t_counted_ptr<t_network_message> const& message)
{
	t_difficulty difficulty = get<t_difficulty>(*message);

	set_difficulty(difficulty);
}

VA(0x006e6480, 0xd)
bool t_network_setup::is_password_checked() const
{
	return m_password_button->is_pressed();
}

VA(0x006e6490, 0x88)
t_cached_ptr<t_bitmap_group> t_network_setup::get_bitmaps() const
{
	return m_bitmaps;
}
