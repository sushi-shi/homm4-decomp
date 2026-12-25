// The window of the adventure screen that describes the scenario: its goals, its
// difficulty and the teams.
#ifndef SCENARIO_INFO_WINDOW_H
#define SCENARIO_INFO_WINDOW_H

#include <string>

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "cached_ptr.h"
#include "window.h"

class t_adventure_map;
class t_button;
class t_external_string;

extern t_bitmap_group_cache    g_difficulty_60_icons;
extern t_external_string const k_text_map_description_title;

class t_scenario_info_window : public t_window, public t_adventure_frame_listener
{
public:
	t_scenario_info_window(t_adventure_frame* frame, t_adventure_map* map);

	virtual void close_dialog();

protected:
	void back_click(t_button* button);
	// Shows a text in the rectangle with that name. Without a size the font is as
	// high as the rectangle.
	void set_text(char const* name, std::string text, int font_size, bool centered);
	void show_team_flags(t_adventure_map* map);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_cached_ptr<t_bitmap_group> m_difficulty_icons;
}; // SIZE(t_scenario_info_window, 0xdc)

#endif
