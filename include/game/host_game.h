// The dialog for a new network game.
#ifndef HOST_GAME_H
#define HOST_GAME_H

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "network_game_info.h"
#include "window.h"

#include <string>

class t_button;
class t_external_string;
class t_scrollbar;
class t_text_edit_window;
class t_text_window;

extern t_external_string const k_text_valid_player_name;

class t_host_game : public t_window
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_cancel,
		k_result_new_game,
		k_result_load_game
	};

	t_host_game(t_window* parent, bool hide_port);

	t_counted_ptr<t_network_game_info> get_game_info() const;

protected:
	void           cancel_clicked(t_button* button);
	bool           create_game_info();
	void           create_windows(t_window* parent);
	t_screen_point find_location(std::string const& name) const;
	t_screen_rect  find_rect(std::string const& name) const;
	void           load_saved_game_clicked(t_button* button);
	void           ok_clicked(t_button* button);
	void           scrollbar_move(t_scrollbar* scrollbar, int position);

	t_counted_ptr<t_window>            m_background;
	t_cached_ptr<t_bitmap_group>       m_bitmaps;
	t_text_edit_window*                m_port_window;
	bool                               m_hide_port;
	t_text_window*                     m_max_players_window;
	t_text_edit_window*                m_player_name_window;
	t_text_edit_window*                m_session_name_window;
	t_text_edit_window*                m_password_window;
	t_scrollbar*                       m_max_players_scrollbar;
	t_counted_ptr<t_network_game_info> m_game_info;
}; // SIZE(t_host_game, 0xf0)

#endif
