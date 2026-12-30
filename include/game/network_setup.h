// The dialog in which the players of a network game choose their colors and
// alignments before the game begins.
//
// Evidence: the names of the functions are those of homm4-symbols.
#ifndef NETWORK_SETUP_H
#define NETWORK_SETUP_H

#include <bitset>
#include <list>
#include <map>
#include <streambuf>
#include <string>
#include <vector>

#include "bitmap_group.h"
#include "bitmap_layer_window.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "difficulty.h"
#include "network_message_processor.h"
#include "player_color.h"
#include "player_setup.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "toggle_button.h"
#include "town_type_set.h"
#include "window.h"

class t_bitmap_group_window;
class t_button;
class t_help_block;
class t_text_edit_window;
class t_map_header;
class t_scrollbar;
class t_text_window;
struct t_saved_game_header;

class t_network_setup : public t_window, public t_network_message_processor
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_back, // also if the player is excluded or the host has left
		k_result_begin
	};

	// The line of the dialog that shows a player.
	class t_player_panel
	{
	public:
		t_player_panel();

		void                add_alignment(int alignment);
		bool                can_be_human() const;
		void                clear_alignments();
		void                create_windows(t_network_setup* setup, t_screen_point const& position, t_help_block const& help);
		void                enable_alignment_buttons(bool enabled);
		void                show_alignment_buttons(bool visible); // and enables them with it
		int                 get_alignment() const; // the index of the chosen one
		t_button*           get_alignment_down_button() const;
		t_button*           get_alignment_up_button() const;
		t_player_color      get_color() const;
		t_toggle_button*    get_human_button() const;
		t_text_edit_window* get_name_window() const;
		unsigned long       get_network_id() const;
		t_toggle_button*    get_ready_button() const;
		void                get_setup(t_player_setup& setup) const;
		bool                is_ready() const;
		bool                is_human() const;
		void                next_alignment();
		void                previous_alignment();
		bool                read(std::streambuf& stream);
		void                reset();
		void                select_alignment(int index);
		void                set_alignments(t_town_type_set alignments);
		void                set_can_be_human(bool can_be_human);
		void                set_color(t_player_color color);
		void                set_human_button_locked(bool locked);
		void                set_name(std::string name);
		void                set_name_dimmed(bool dimmed);
		void                set_network_id(unsigned long id);
		void                set_ready(bool ready);
		void                set_ready_button_locked(bool locked);
		void                set_human(bool is_human);
		void                set_team(int team);
		void                set_visible(bool visible);
		bool                write(std::streambuf& stream) const;

	private:
		static std::vector<std::string> g_alignment_frames;
		static std::vector<std::string> g_color_frames;
		static std::vector<std::string> g_team_frames;

		static void initialize_frame_names();

		t_bitmap_group_window* m_color_window;
		t_button*              m_alignment_down_button;
		int                    m_alignment; // the index in m_alignments
		t_bitmap_group_window* m_alignment_window;
		t_button*              m_alignment_up_button;
		std::vector<int>       m_alignments; // that can be chosen; -1 is a random one
		t_window*              m_window;     // the parent of the others
		t_toggle_button*       m_human_button;
		bool                   m_is_human; // a person has the line
		bool                   m_can_be_human;
		bool                   m_is_local; // the player sits at this computer
		bool                   m_is_ready;
		bool                   m_is_visible;
		int                    m_unknown_34; // Dead in retail (never used): only its place is known
		unsigned long          m_network_id;
		t_text_edit_window*    m_name_window;
		t_bitmap_layer_window* m_name_background;
		t_toggle_button*       m_ready_button;
		t_player_color         m_color;
		int                    m_team;
		t_bitmap_group_window* m_team_color_window;
		t_bitmap_group_window* m_team_window;
	}; // SIZE(t_player_panel, 0x58)

	t_network_setup(t_window* parent);
	t_network_setup(t_window* parent, t_map_header const& header, std::string const& player_name, bool shows_address);
	t_network_setup(t_window* parent, t_saved_game_header const& header, std::string const& player_name,
	                bool shows_address);
	virtual ~t_network_setup();

	t_screen_rect                find_rect(std::string const& name) const;
	t_cached_ptr<t_bitmap_group> get_bitmaps() const;
	t_difficulty                 get_difficulty() const;
	bool                         get_guards_move() const;
	t_player_setup*              get_player_setup(); // six of them, that of this computer in front
	int                          get_turn_time_limit() const;
	bool                         is_password_checked() const;
	virtual void                 on_close();
	virtual bool                 process_message(t_counted_ptr<t_network_message> message);

private:
	// A player of the map, for the order of the lines.
	struct t_player_position
	{
		int team;
		int color;
	};

	struct t_sort_by_team
	{
		bool operator()(t_player_position const& left, t_player_position const& right) const
		{
			return left.team < right.team;
		}
	};

	// 16 bytes with a string in front, which its destructor shows.
	struct t_unknown_item
	{
		std::string text;
	};

	enum
	{
		k_last_panel = k_max_players, // the first one is not used
		k_panel_count,
		k_other_player_count = k_max_players - 1
	};

	void            add_chat_line(std::string const& line);
	void            add_chat_message(std::string const& name, std::string const& text);
	void            back_clicked(t_button* button);
	void            begin(t_button* button);
	void            chat_entered(t_text_edit_window* window);
	void            create_buttons();
	void            create_controls();
	void            create_game_type_icon();
	void            create_kick_buttons();
	void            create_text();
	void            decrease_difficulty(t_button* button);
	t_screen_point  find_location(std::string const& name) const;
	t_player_panel* find_panel(unsigned long id);
	void            guards_clicked(t_button* button);
	void            human_clicked(int index, t_button* button);
	void            increase_difficulty(t_button* button);
	void            initialize(t_window* parent);
	void            kick_clicked(int index, t_button* button);
	void            kick_player(int index);
	void            lock_free_panels(bool locked);
	void            name_edited(int index, t_text_edit_window* window);
	void            next_alignment_clicked(int index, t_button* button);
	void            password_clicked(t_button* button);
	void            previous_alignment_clicked(int index, t_button* button);
	void            ready_clicked(int index, t_button* button);
	void            receive_difficulty(t_counted_ptr<t_network_message> const& message);
	void            receive_name(t_counted_ptr<t_network_message> message);
	void            receive_position(t_counted_ptr<t_network_message> message);
	void            receive_position_request(t_counted_ptr<t_network_message> message);
	void            receive_ready(t_counted_ptr<t_network_message> message);
	bool            receive_setup(t_counted_ptr<t_network_message> message_ptr);
	void            add_player(unsigned long id);
	void            drop_player(unsigned long id);
	void            remove_player(unsigned long id);
	bool            send_setup(unsigned long id);
	void            set_difficulty(t_difficulty difficulty);
	void            set_guards_move(bool guards_move);
	void            set_map_header(t_map_header const& header);
	void            set_panel_handlers();
	void            set_saved_game_header(t_saved_game_header const& header);
	void            set_turn_limit(int index);
	void            store_player_setup();
	void            turn_limit_scrollbar_move(t_scrollbar* scrollbar, int position);
	void            update_begin_button();
	void            update_player_list();

	t_counted_ptr<t_bitmap_layer_window> m_background;
	t_cached_ptr<t_bitmap_group>         m_bitmaps;
	std::list<std::string>               m_chat_lines;
	t_text_window*                       m_chat_window;
	t_text_edit_window*                  m_chat_edit;
	int                                  m_visible_chat_lines;
	t_button*                            m_begin_button;
	t_button*                            m_decrease_difficulty_button;
	t_difficulty                         m_difficulty;
	t_bitmap_group_window*               m_difficulty_icon;
	t_text_window*                       m_difficulty_text;
	unsigned long                        m_host_id;
	t_button*                            m_increase_difficulty_button;
	bool                                 m_is_host;
	bool                                 m_is_saved_game;
	t_window*                            m_game_type_icon;
	t_player_panel*                      m_local_panel; // that of the player at this computer, or NULL
	std::string                          m_map_name;
	t_text_window*                       m_map_name_window;
	bool                                 m_guards_move;
	t_screen_point                       m_offset; // from the pictures to the dialog
	t_counted_ptr<t_toggle_button>       m_password_button;
	std::vector<t_player_panel>          m_panels;
	int                                  m_player_count; // of the map
	std::vector<t_unknown_item>          m_unknown_14c; // Dead in retail (never used): the constructor and the destructor show these two
	std::map<unsigned long, std::string> m_unknown_15c; // Dead in retail (never used)
	std::vector<t_button*>               m_kick_buttons;
	std::vector<t_text_window*>          m_player_windows; // the names of the other players
	std::vector<unsigned long>           m_player_ids;
	std::string                          m_unknown_19c; // Dead in retail (never used)
	t_player_setup                       m_player_setup[k_max_players];
	bool                                 m_shows_address;    // of this computer, for those that shall join
	int                                  m_turn_limit_index; // in the list of the times
	t_text_window*                       m_turn_limit_window;
	t_scrollbar*                         m_turn_limit_scrollbar;
	t_text_window*                       m_conditions_window;
	t_toggle_button*                     m_guards_button;
	t_text_window*                       m_guards_window;
}; // SIZE(t_network_setup, 0x288)

int  get_turn_time_limit(int index); // in thousandths of a second
void set_pressed(t_button* button, bool pressed); // does not call the handler of the button

#endif
