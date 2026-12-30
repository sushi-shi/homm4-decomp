// The dialog in front of a scenario of a campaign and after it: the text and the voice that tell
// the story, the difficulty and the conditions of the map. The game uses only
// t_multi_scenario_dialog.
#ifndef DIALOG_CAMPAIGN_H
#define DIALOG_CAMPAIGN_H

#include "bitmap_group.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "difficulty.h"
#include "window.h"

#include <string>

class t_adventure_map;
class t_bitmap_group_window;
class t_button;
class t_campaign_file_header;
class t_external_string;
class t_multi_scenario_campaign_file_header;
class t_playing_sound;
class t_scrolling_text_window;
class t_text_window;
class t_toggle_button;

extern t_external_string const k_text_guards_move;
extern t_external_string const k_text_guards_dont_move;

class t_scenario_dialog : public t_window
{
public:
	enum t_result // what run_modal() returns; the names are ours
	{
		k_result_cancel,
		k_result_begin
	};

	t_scenario_dialog(t_window* parent, t_counted_ptr<t_campaign_file_header> header, int scenario, bool is_prologue,
	                  t_adventure_map* map);

	t_difficulty get_difficulty() const
	{
		return m_difficulty;
	}
	bool guards_can_move() const
	{
		return m_guards_can_move;
	}

protected:
	t_toggle_button* add_tab(char const* name, std::string const& text, std::string const& help_name, bool pressed);
	void             add_tab(char const* name, std::string const& text, std::string const& help_name,
	                         void (t_scenario_dialog::*handler)(t_button*), bool pressed);
	t_text_window*   add_text(std::string const& text, std::string const& layer_name, int size, bool size_is_height,
	                          bool centered, t_window* const parent);
	void             begin_clicked(t_button* button);
	void             cancel_clicked(t_button* button);
	void             create_buttons();
	void             create_icons();
	void             create_scenario_details_controls();
	void             create_scenario_info_controls();
	void             create_text();
	t_screen_point   find_location(std::string const& name) const;
	void             guard_clicked(t_button* button);
	void             init_voice_over();
	void             initialize();
	void             pause_clicked(t_button* button);
	void             play_voice_over_sound();
	void             replay_clicked(t_button* button);
	virtual void     scenario_details_clicked(t_button* button);
	virtual void     scenario_info_clicked(t_button* button);
	void             set_difficulty(t_difficulty difficulty);

	t_adventure_map*                      m_map;                     // NULL in front of the first scenario and after one
	t_counted_ptr<t_window>               m_background;
	t_difficulty                          m_difficulty;
	t_cached_ptr<t_bitmap_group>          m_difficulty_icons;
	t_counted_ptr<t_button>               m_difficulty_left_button;  // both only in front of the first scenario of a campaign
	t_counted_ptr<t_button>               m_difficulty_right_button;
	t_text_window*                        m_difficulty_text;
	t_counted_ptr<t_campaign_file_header> m_file_header;
	bool                                  m_guards_can_move;
	t_text_window*                        m_guards_text;
	bool                                  m_has_voice_over;
	t_cached_ptr<t_bitmap_group>          m_bitmaps;
	t_cached_ptr<t_bitmap_group>          m_picture_bitmaps;
	int                                   m_scenario;
	t_cached_ptr<t_bitmap_group>          m_map_size_icons;
	t_window*                             m_parent_window;
	bool                                  m_is_pause_pressed;
	t_counted_ptr<t_window>               m_player_difficulty_box;
	t_bitmap_group_window*                m_player_difficulty_icon;
	t_counted_ptr<t_window>               m_scenario_info_window;
	t_counted_ptr<t_window>               m_scenario_details_window;
	t_button_group                        m_tabs;
	t_counted_ptr<t_playing_sound>        m_voice_over;
	int                                   m_voice_over_time;         // in seconds
	bool                                  m_is_paused;
	t_scrolling_text_window*              m_voice_text;
	bool                                  m_is_prologue;             // it stands in front of the scenario
}; // SIZE(t_scenario_dialog, 0x14c)

class t_multi_scenario_dialog : public t_scenario_dialog
{
public:
	t_multi_scenario_dialog(t_window* parent, t_counted_ptr<t_multi_scenario_campaign_file_header> header, int scenario,
	                        bool is_prologue, t_adventure_map* map);

protected:
	void         add_tab(char const* name, std::string const& text, std::string const& help_name,
	                     void (t_multi_scenario_dialog::*handler)(t_button*), bool pressed);
	void         campaign_info_clicked(t_button* button);
	void         create_buttons();
	void         create_campaign_info_controls();
	void         create_icons();
	void         create_text();
	void         initialize();
	void         player_difficulty_left_clicked(t_button* button);
	void         player_difficulty_right_clicked(t_button* button);
	virtual void scenario_details_clicked(t_button* button);
	virtual void scenario_info_clicked(t_button* button);

	t_counted_ptr<t_window>                              m_campaign_info_window;
	t_counted_ptr<t_multi_scenario_campaign_file_header> m_multi_header;
}; // SIZE(t_multi_scenario_dialog, 0x154)

#endif
