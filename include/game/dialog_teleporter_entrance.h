// Lets the player choose the exit of a teleporter on mini maps. Three exits are seen at a time.
#ifndef DIALOG_TELEPORTER_ENTRANCE_H
#define DIALOG_TELEPORTER_ENTRANCE_H

#include <string>
#include <vector>

#include "fixed_ints.h"
#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "level_map_point_2d_list.h"
#include "window.h"

class t_adventure_frame;
class t_bitmap_layer;
class t_button;
class t_mini_map_marker_window;
class t_scrollbar;
class t_text_window;

class t_dialog_teleporter_entrance : public t_window, public t_adventure_frame_listener
{
public:
	enum
	{
		k_no_exit = -1 // is chosen by the player
	};

	t_dialog_teleporter_entrance(t_adventure_frame* frame);

	virtual void close_dialog();
	i32          get_selected_exit(); // k_no_exit if the player chose none
	void         init_dialog(t_level_map_point_2d_list exits, std::vector<std::string> names, i32 selected,
                          std::string const& title, std::string const& text);

protected:
	void         close_click(t_button* button);
	virtual void left_button_down(t_mouse_event const& event);
	void         map_clicked(t_button* button, i32 index);
	void         map_scrollbar_move(t_scrollbar* scrollbar, i32 position);
	void         ok_click(t_button* button);
	void         show_exits(i32 first);

	// Of each exit there is a level, a name and a place on the map; of each map
	// there are the windows.
	t_cached_ptr<t_bitmap_group>           m_bitmaps;
	std::vector<i32>                       m_levels;
	t_bitmap_layer*                        m_marker_layer;
	std::vector<std::string>               m_names;
	std::vector<t_text_window*>            m_name_windows;
	std::vector<t_screen_point>            m_frame_positions; // where the frame goes when the map is chosen
	std::vector<t_button*>                 m_buttons;
	i32                                    m_unknown_128; // Unused
	t_bitmap_layer*                        m_frame_layer;
	t_window*                              m_frame_window; // around the chosen map
	std::vector<t_mini_map_marker_window*> m_maps;
	i32                                    m_first_exit; // the one that the first map shows
	std::vector<t_window*>                 m_markers;
	std::vector<t_screen_point>            m_marker_positions;
	t_scrollbar*                           m_scrollbar;
	i32                                    m_selected_map;
};

#endif
