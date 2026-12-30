// Shows the quests of a player, three at a time, each with a small map of its place.
#ifndef QUEST_LOG_WINDOW_H
#define QUEST_LOG_WINDOW_H

#include "fixed_ints.h"
#include "adv_map_point.h"
#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "window.h"

#include <vector>

class t_adventure_map;
class t_button;
class t_center_map_window;
class t_scrollbar;
class t_text_window;

class t_quest_log_window : public t_window, public t_adventure_frame_listener
{
public:
	t_quest_log_window(t_window* parent, t_adventure_frame* frame);

	virtual void close_dialog();

protected:
	struct t_quest_entry
	{
		std::string     text; // its own copy: the name that it comes from is a temporary
		t_adv_map_point position;
	};

	void close_clicked(t_button* button);
	void create_quests_windows();
	void gather_data();
	void mini_map_clicked(t_button* button, i32 index);
	void scrollbar_move(t_scrollbar* scrollbar, i32 position);
	void show_quests(i32 first);

	t_cached_ptr<t_bitmap_group>      m_bitmaps;
	i32                               m_first_quest; // that is shown
	std::vector<t_quest_entry>        m_quests;
	t_adventure_map*                  m_map;
	std::vector<t_button*>            m_buttons; // under the maps
	t_window*                         m_frame_window;
	std::vector<t_window*>            m_markers; // of the places on the maps
	std::vector<t_center_map_window*> m_mini_maps;
	std::vector<t_window*>            m_unknown_120; // Unused
	t_scrollbar*                      m_scrollbar; // unset if all quests fit
	std::vector<t_window*>            m_unknown_134; // Unused
	std::vector<t_text_window*>       m_text_windows;
};

#endif
