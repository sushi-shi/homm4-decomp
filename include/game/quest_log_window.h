// Shows the quests of a player, three at a time, each with a small map of its place.
//
// Evidence: the constructor describes every member; the debug map has the names of the functions and of t_quest_entry.
#ifndef QUEST_LOG_WINDOW_H
#define QUEST_LOG_WINDOW_H

#include "adv_map_point.h"
#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "window.h"

#include <vector>

class t_adventure_map;
class t_bitmap_layer_window;
class t_button;
class t_center_map_window;
class t_scrollbar;
class t_text_window;

class t_quest_log_window : public t_window, public t_adventure_frame_listener
{
public:
	t_quest_log_window(t_window* parent, t_adventure_frame* frame);

	virtual void close_dialog()
	{
		if (is_open())
			close(true);
	}

protected:
	struct t_quest_entry
	{
		char const*     text;
		t_adv_map_point position;
	};

	void close_clicked(t_button* button);
	void create_quests_windows();
	void gather_data();
	void mini_map_clicked(t_button* button, int index);
	void scrollbar_move(t_scrollbar* scrollbar, int position);
	void show_quests(int first);

	t_cached_ptr<t_bitmap_group>      m_bitmaps;
	int                               m_first_quest; // that is shown
	std::vector<t_quest_entry>        m_quests;
	t_adventure_map*                  m_map;
	std::vector<t_button*>            m_buttons; // under the maps
	t_window*                         m_frame_window;
	std::vector<t_window*>            m_markers; // of the places on the maps
	std::vector<t_center_map_window*> m_maps;
	std::vector<t_window*>            m_unknown_120; // Dead in retail (never used): neither 2002 nor Complete names it
	t_scrollbar*                      m_scrollbar; // unset if all quests fit
	std::vector<t_window*>            m_unknown_134; // Dead in retail (never used): neither 2002 nor Complete names it
	std::vector<t_text_window*>       m_text_windows;
};

#endif
