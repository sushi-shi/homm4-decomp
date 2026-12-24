// The dialog in which the players of a network game choose their colors and alignments before the game begins.
//
// Evidence: the names of the functions are those of homm4-symbols.
#ifndef NETWORK_SETUP_H
#define NETWORK_SETUP_H

#include <bitset>
#include <streambuf>
#include <string>
#include <vector>

#include "bitmap_group.h"
#include "cached_ptr.h"
#include "network_message_processor.h"
#include "player_color.h"
#include "screen_point.h"
#include "screen_rect.h"
#include "window.h"

class t_bitmap_group_window;
class t_bitmap_layer_window;
class t_button;
class t_help_block;
class t_text_edit_window;
class t_toggle_button;
struct t_player_setup;

class t_network_setup : public t_window, public t_network_message_processor
{
public:
	// The line of the dialog that shows a player.
	class t_player_panel
	{
	public:
		t_player_panel();

		void            add_alignment(int alignment);
		bool            can_be_human() const;
		void            clear_alignments();
		void            create_windows(t_network_setup* setup, t_screen_point const& position, t_help_block const& help);
		void            enable_alignment_buttons(bool enabled);
		t_button*       get_alignment_down_button() const;
		t_button*       get_alignment_up_button() const
		{
			return m_alignment_up_button;
		}
		t_player_color  get_color() const;
		t_toggle_button* get_human_button() const
		{
			return m_human_button;
		}
		t_text_edit_window* get_name_window() const
		{
			return m_name_window;
		}
		unsigned long get_network_id() const
		{
			return m_network_id;
		}
		t_toggle_button* get_ready_button() const;
		void             get_setup(t_player_setup& setup) const;
		int              get_team() const
		{
			return m_team;
		}
		bool is_local() const
		{
			return m_is_local;
		}
		bool is_ready() const;
		bool is_taken() const;
		bool is_visible() const
		{
			return m_is_visible;
		}
		void next_alignment();
		void previous_alignment();
		bool read(std::streambuf& stream);
		void reset();
		void select_alignment(int index);
		void set_alignments(std::bitset<6> alignments);
		void set_can_be_human(bool can_be_human);
		void set_color(t_player_color color);
		void set_human_button_locked(bool locked);
		void set_name(std::string name);
		void set_name_dimmed(bool dimmed);
		void set_network_id(unsigned long id);
		void set_ready(bool ready);
		void set_ready_button_locked(bool locked);
		void set_taken(bool taken);
		void set_team(int team);
		void set_visible(bool visible);
		bool write(std::streambuf& stream) const;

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
		bool                   m_is_taken; // by a person
		bool                   m_can_be_human;
		bool                   m_is_local; // the player sits at this computer
		bool                   m_is_ready;
		bool                   m_is_visible;
		int                    m_unknown_34; // is neither set nor used
		unsigned long          m_network_id;
		t_text_edit_window*    m_name_window;
		t_bitmap_layer_window* m_name_background;
		t_toggle_button*       m_ready_button;
		t_player_color         m_color;
		int                    m_team;
		t_bitmap_group_window* m_team_color_window;
		t_bitmap_group_window* m_team_window;
	};

	t_screen_rect                find_rect(std::string const& name) const;
	t_cached_ptr<t_bitmap_group> get_bitmaps() const;
};

#endif
