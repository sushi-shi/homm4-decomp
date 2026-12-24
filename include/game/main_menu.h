// The first menu of the game, and how a game starts.
#ifndef MAIN_MENU_H
#define MAIN_MENU_H

#include <streambuf>
#include <string>

#include "bitmap_group.h"
#include "bitmap_raw.h"
#include "button.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "game_application.h"
#include "handler.h"
#include "network_message_processor.h"
#include "screen_point.h"
#include "text_window.h"
#include "window.h"

class t_adventure_map;
class t_basic_dialog;
class t_campaign_file_header;
class t_campaign_file_ref;
class t_carryover_data;
class t_dialog_password;
class t_external_string;
class t_memory_buffer;
class t_network_address;
class t_network_message;
class t_sound_cache;
template <class t_type>
class t_owned_ptr;

struct t_network_game_info;
struct t_player_setup;

enum t_difficulty;
enum t_expansion_version;

extern t_sound_cache const k_main_menu_music;

// Tells the player that the file of the map or campaign cannot be read.
void file_open_failure(t_campaign_file_ref const& file);

class t_main_menu : public t_window, public t_network_message_processor
{
public:
	// One of the five lines of the menu.
	class t_item
	{
	public:
		t_item();

		void lock(bool is_locked)
		{
			m_is_locked = is_locked;
		}
		void set_selected(bool is_selected);
		void set_visible(bool is_visible)
		{
			if (m_button != 0)
				m_button->set_visible(is_visible);
			if (m_unknown_0 != 0)
				m_unknown_0->set_visible(is_visible);
			if (m_unknown_c != 0)
				m_unknown_c->set_visible(is_visible);
			if (m_text != 0)
				m_text->set_visible(is_visible);
		}
		void set(t_button* button, t_text_window* text)
		{
			m_button = button;
			m_text = text;
			m_is_locked = false;
		}

	private:
		t_window*      m_unknown_0; // not used
		t_button*      m_button;
		bool           m_is_locked; // the button stays as it is when the line is selected
		t_window*      m_unknown_c; // not used
		t_text_window* m_text;
	};

	enum
	{
		k_item_new_game,
		k_item_load_game,
		k_item_multiplayer,
		k_item_options,
		k_item_quit,
		k_item_count
	};

	t_main_menu(t_window* parent);
	virtual ~t_main_menu();

	virtual bool key_down(t_key_event event);
	virtual bool key_press(char key);
	void         process_command_line(t_game_application::t_argument_map const& arguments);
	virtual bool process_message(t_counted_ptr<t_network_message> message);
	void         select(int index) // none with -1
	{
		for (int i = 0; i < k_item_count; i++)
			m_items[i].set_selected(i == index);
	}

protected:
	void         create_buttons(int width);
	t_button*    create_group(std::string const& button_name, std::string const& text_layer, std::string const& text,
	                          t_item& item, int index, t_handler_1<t_button*> handler, std::string help);
	void         credits_clicked();
	void         high_score_clicked();
	void         host_game(bool is_lan);
	void         host_game_clicked();
	void         host_gamespy_clicked();
	void         host_lan_clicked();
	void         host_tcpip_clicked();
	void         join_game_clicked();
	void         launch_game(t_counted_ptr<t_adventure_map> map);
	void         load_game_clicked(t_button* button);
	virtual bool menu_click(int item);
	void         multiplayer_clicked(t_button* button);
	void         net_async_connected(long result);
	void         net_async_disconnected(long reason);
	void         net_choose_password(t_network_message* message);
	void         net_enter_password(t_network_message* message);
	void         net_host(bool is_new_game);
	void         net_join(std::string const& player_name, t_network_address const& address, std::string const& password);
	void         net_password_cancelled(t_network_message* message);
	void         net_start_receive_game(t_counted_ptr<t_network_message> message);
	void         net_wrong_password(t_network_message* message);
	void         new_game_clicked(t_button* button);
	virtual void on_size_change(t_screen_rect const& rect);
	void         options_clicked(t_button* button);
	void         quit_clicked(t_button* button);
	void         replay_intro_clicked(t_expansion_version version);
	void         set_resolution(int width);
	void         settings_clicked();
	void         start_campaign(t_expansion_version version);
	void         start_new_game(bool unknown);
	void         start_scenario();
	void         start_tutorial();

	t_cached_ptr<t_bitmap_raw_16>      m_background;
	t_cached_ptr<t_bitmap_group>       m_bitmaps;
	t_counted_ptr<t_network_game_info> m_game_info; // of the game that this computer offers
	t_item                             m_items[k_item_count];
	t_counted_ptr<t_basic_dialog>      m_message_dialog; // that is open while the other computers do something
	t_button*                          m_new_game_button;
	t_screen_point                     m_menu_position; // of the menu for several players
	t_button*                          m_multiplayer_button;
	t_counted_ptr<t_dialog_password>   m_password_dialog;
	t_counted_ptr<t_network_message>   m_setup_message; // that came before the dialog for it was open
};

void                           launch_new_game(t_counted_ptr<t_adventure_map> map);
void                           launch_saved_game(t_counted_ptr<t_adventure_map> map);
// Starts the program that finds games on the Internet, and ends this one.
void launch_gamespy_arcade();

t_counted_ptr<t_adventure_map> read_game_file(t_window* parent, t_campaign_file_header& header,
                                              t_campaign_file_ref const& file, int scenario, t_difficulty difficulty,
                                              t_player_setup const* setups, int turn_duration,
                                              t_counted_const_ptr<t_carryover_data> carryover, bool guards_can_move,
                                              bool is_password_protected);
// The result is 0 if the player has changed his mind.
t_counted_ptr<t_adventure_map> read_network_game(t_window* parent, unsigned long player_id, std::streambuf& stream,
                                                 t_owned_ptr<t_memory_buffer>& buffer);
t_counted_ptr<t_adventure_map> read_new_game(t_window* parent);
t_counted_ptr<t_adventure_map> read_next_scenario(t_window* parent, t_adventure_map& map, bool* is_finished);
t_counted_ptr<t_adventure_map> read_restarted_game(t_window* parent, t_adventure_map* map);
t_counted_ptr<t_adventure_map> read_saved_game(t_window* parent);
void                           set_local_player(unsigned long player_id, t_counted_ptr<t_adventure_map> map);
bool                           start_new_campaign(t_counted_ptr<t_adventure_map>& map, t_expansion_version version);
void                           verify_external_strings();

extern t_external_string const k_text_human;

#endif
