// The dialog with the options of a new map.
#ifndef NEW_MAP_OPTIONS_DIALOG_H
#define NEW_MAP_OPTIONS_DIALOG_H

#include <string>
#include <vector>

#include "bitmap_group.h"
#include "bitmap_group_window.h"
#include "bitmap_layer_window.h"
#include "button.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "difficulty.h"
#include "external_string.h"
#include "player_color.h"
#include "player_setup.h"
#include "string_vector.h"
#include "text_edit_window.h"
#include "text_window.h"
#include "toggle_button.h"
#include "window.h"

class t_map_header;

extern t_external_string const k_difficult_balloon_help[k_difficulty_count];
extern t_external_string const k_difficulty_help[k_difficulty_count];

// The pictures of a button, which have the color of a player.
struct t_color_button_images
{
	t_bitmap_layer_window* released;
	t_bitmap_layer_window* pressed;
	t_bitmap_layer_window* highlighted;
	t_bitmap_layer_window* disabled;
};

// The line of a player.
struct t_player_setup_controls
{
	t_toggle_button*       human_checkbox;
	t_bitmap_group_window* alignment_banner;
	t_button*              color_up_button;
	t_button*              color_down_button;
	t_bitmap_group_window* color_banner;
	t_button*              alignment_down_button;
	t_button*              alignment_up_button;
	t_color_button_images  color_down_images;
	t_color_button_images  color_up_images;
	int                    unknown_3c[4]; // Dead in retail (never used)
	t_bitmap_group_window* team_banner;
	t_bitmap_group_window* team_number;
	int                    unknown_54[2]; // Dead in retail (never used)
	t_text_edit_window*    name_window;
	t_window*              background; // t_window is chosen, not proven
	int                    unknown_64[2]; // Dead in retail (never used)
	t_window*              window;        // has all the others
}; // SIZE(t_player_setup_controls, 0x70)

class t_new_map_options_dialog : public t_window
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_cancel,
		k_result_begin
	};

	t_new_map_options_dialog(t_window* parent, t_map_header const& header);

	bool get_guards_move() const
	{
		return m_guards_move;
	}
	t_difficulty get_player_difficulty() const
	{
		return m_difficulty;
	}
	t_player_setup* get_player_setup()
	{
		return m_player_setup;
	}
	int get_turn_duration() const;

private:
	void           begin(t_button* button);
	void           cancel(t_button* button);
	void           change_alignment(t_button* button, int player, int change);
	void           change_color(t_button* button, int player, int change);
	void           create_controls();
	t_screen_point find_location(std::string const& name) const;
	void           guard_clicked(t_button* button);
	void           human_checkbox_click(t_button* button, int player);
	void           options_decrease_difficulty(t_button* button);
	void           options_increase_difficulty(t_button* button);
	void           set_alignment(int player, t_town_type alignment);
	void           set_color(int player, t_player_color color);
	void           set_controls();
	void           set_difficulty(t_difficulty difficulty);
	void           set_human(int player, bool human);

	t_cached_ptr<t_bitmap_group>         m_arrow_bitmaps;
	t_cached_ptr<t_bitmap_group>         m_bitmaps;
	t_counted_ptr<t_window>              m_background; // t_window is chosen, see create_controls
	t_counted_ptr<t_button>              m_begin_button;
	t_counted_ptr<t_button>              m_difficulty_left_button;
	t_counted_ptr<t_button>              m_difficulty_right_button;
	std::vector<t_color_button_images*>  m_unknown_e4; // Dead in retail (never used): shown by the constructor and the destructor
	std::vector<t_color_button_images*>  m_unknown_f4; // Dead in retail (never used): shown by the constructor and the destructor
	t_difficulty                         m_difficulty;
	t_cached_ptr<t_bitmap_group>         m_unknown_108; // Dead in retail (never read): only the constructor sets it to NULL
	t_bitmap_group_window*               m_difficulty_icon;
	t_text_window*                       m_difficulty_text;
	t_counted_ptr<t_text_window>         m_condition_text; // of the victory and of the loss
	bool                                 m_guards_move;
	t_text_window*                       m_guard_text;
	t_map_header const*                  m_header;
	t_counted_ptr<t_bitmap_layer_window> m_difficulty_box;
	t_string_vector                      m_names; // that no human player has now
	t_counted_ptr<t_text_window>         m_description_text;
	t_player_setup                       m_player_setup[k_max_players];
	t_player_setup_controls              m_controls[k_max_players];
	int                                  m_team_numbers[k_max_players]; // from 0, in the order of the players
	t_counted_ptr<t_window>              m_unknown_4b8; // Dead in retail (never read): only the constructor sets it to NULL
	t_counted_ptr<t_window>              m_unknown_4bc; // Dead in retail (never read): only the constructor sets it to NULL
	int                                  m_turn_duration_index;
}; // SIZE(t_new_map_options_dialog, 0x4c4)

extern t_external_string const k_text_player;
extern t_external_string const k_text_computer_player;

#endif
