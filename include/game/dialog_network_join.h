// The dialog that lists the games of the network, so that a player can join one.
//
// Evidence: the names of the functions are those of homm4-symbols.
#ifndef DIALOG_NETWORK_JOIN_H
#define DIALOG_NETWORK_JOIN_H

#include <string>
#include <vector>
#include <windows.h>

#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "difficulty.h"
#include "network_address.h"
#include "network_message_processor.h"
#include "owned_ptr.h"
#include "pixel_24.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "window.h"

class t_bitmap_group_window;
class t_button;
class t_scrollbar;
class t_text_edit_window;
class t_text_window;

// A game that waits for players.
struct t_server_info
{
	t_server_info();

	t_network_address address;
	int               player_count;
	bool              has_password;
	int               ping; // in thousandths of a second
	std::string       description;
	t_difficulty      map_difficulty;
	int               id; // a number of the dialog
	std::string       server_name;
	std::string       map_name;
	GUID              session_id;
	int               expansion; // the t_expansion_version that the map needs
}; // SIZE(t_server_info, 0x60)

class t_network_join : public t_window, public t_network_message_processor
{
public:
	enum t_result // what run_modal() returns, 0 without a game to join; the name is ours
	{
		k_result_join = 1
	};

	t_network_join(t_window* parent);

	std::string const& get_password() const;
	bool               get_selected_address(t_network_address& address) const;
	bool               is_tcp_ip() const;
	virtual void       on_close();
	virtual bool       process_message(t_counted_ptr<t_network_message> message);

private:
	enum
	{
		k_visible_row_count = 6, // the numbers of the rows begin with 1
		k_row_array_size
	};

	// The id in a row without a game, and while no game is selected. The name is ours.
	enum
	{
		k_no_server = 0
	};

	void           back_clicked(t_button* button);
	void           clear_servers();
	void           create_buttons();
	void           create_server_rows();
	void           create_text();
	void           difficulty_clicked(t_button* button);
	void           enumerate_servers();
	t_screen_point find_location(std::string const& name) const;
	t_screen_rect  find_rect(std::string const& name) const;
	t_server_info  get_server(int id) const;
	void           internet_clicked(t_button* button);
	void           join_clicked(t_button* button);
	void           lan_clicked(t_button* button);
	void           map_name_clicked(int index);
	void           ping_clicked(int index);
	void           players_clicked(t_button* button);
	void           refresh_clicked(t_button* button);
	void           scrollbar_move(t_scrollbar* scrollbar, int position);
	void           select_server(int row);
	void           server_double_clicked(int row);
	void           server_name_clicked(int index);
	void           show_server(t_server_info const& server, int row);
	void           show_password(bool is_visible);
	void           show_servers(int first);
	void           specific_ip_clicked(t_button* button);
	void           update_servers();

	t_owned_ptr<t_network_address>       m_address; // where the games are looked for
	t_counted_ptr<t_bitmap_layer_window> m_background;
	t_cached_ptr<t_bitmap_group>         m_bitmaps;
	int                                  m_first_server; // the number of the one in the first row, from 1
	t_text_window*                       m_description_window;
	int                                  m_unknown_e0; // Dead in retail (never used): only the places of these two are known
	int                                  m_unknown_e4; // Dead in retail (never used)
	std::vector<t_bitmap_group_window*>  m_difficulty_windows;
	bool                                 m_is_tcp_ip;
	std::vector<int>                     m_server_ids; // of the rows
	t_screen_point                       m_offset;     // from the pictures to the dialog
	std::string                          m_password;
	t_text_edit_window*                  m_password_edit;
	t_bitmap_layer_window*               m_password_background;
	t_text_window*                       m_password_label;
	t_text_edit_window*                  m_player_name_edit;
	int                                  m_unknown_134; // Dead in retail (never used): only its place is known
	t_scrollbar*                         m_scrollbar;
	int                                  m_selected_row; // 0 if the selected game is not visible
	int                                  m_selected_id;
	t_counted_ptr<t_bitmap_layer_window> m_selection;
	std::vector<t_screen_point>          m_selection_positions;
	std::vector<t_server_info>           m_servers;
	t_pixel_24                           m_text_color;
	t_pixel_24                           m_shadow_color;
	t_pixel_24                           m_selected_text_color;
	t_pixel_24                           m_selected_shadow_color;
	std::vector<t_text_window*>          m_map_name_windows;
	std::vector<t_text_window*>          m_ping_windows;
	std::vector<t_text_window*>          m_player_count_windows;
	std::vector<t_text_window*>          m_server_name_windows;
}; // SIZE(t_network_join, 0x1b4)

#endif
