// Lets the player choose the exit of a teleporter on mini maps. Three exits are seen at a time.
//
// Evidence: the debug map has the names of the functions. In the debug build init_dialog has the
// frame of the adventure screen as another first argument.
#ifndef DIALOG_TELEPORTER_ENTRANCE_H
#define DIALOG_TELEPORTER_ENTRANCE_H

#include <string>
#include <vector>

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
		k_no_exit = -1 // is chosen by the player; the name is ours
	};

	t_dialog_teleporter_entrance(t_adventure_frame* frame);

	virtual void close_dialog();
	int          get_selected_exit(); // k_no_exit if the player chose none
	void         init_dialog(t_level_map_point_2d_list exits, std::vector<std::string> names, int selected,
	                         std::string const& title, std::string const& text);

protected:
	void         close_click(t_button* button);
	virtual void left_button_down(t_mouse_event const& event);
	void         map_clicked(t_button* button, int index);
	void         map_scrollbar_move(t_scrollbar* scrollbar, int position);
	void         ok_click(t_button* button);
	void         show_exits(int first);

	// Of each exit there is a level, a name and a place on the map; of each map
	// there are the windows.
	t_cached_ptr<t_bitmap_group>           m_bitmaps;
	std::vector<int>                       m_levels;
	t_bitmap_layer*                        m_marker_layer;
	std::vector<std::string>               m_names;
	std::vector<t_text_window*>            m_name_windows;
	std::vector<t_screen_point>            m_frame_positions; // where the frame goes when the map is chosen
	std::vector<t_button*>                 m_buttons;
	int                                    m_unknown_128; // Dead in retail (never used): neither the debug build nor Complete names it
	t_bitmap_layer*                        m_frame_layer;
	t_window*                              m_frame_window; // around the chosen map
	std::vector<t_mini_map_marker_window*> m_maps;
	int                                    m_first_exit; // the one that the first map shows
	std::vector<t_window*>                 m_markers;
	std::vector<t_screen_point>            m_marker_positions;
	t_scrollbar*                           m_scrollbar;
	int                                    m_selected_map;
}; // SIZE(t_dialog_teleporter_entrance, 0x170)

#endif
