// Lets the player choose the exit of a teleporter on a small map.
//
// Evidence: only what the gateways need is described; the debug map has the names. In the debug build init_dialog has the frame of
// the adventure screen as another first argument.
#ifndef DIALOG_TELEPORTER_ENTRANCE_H
#define DIALOG_TELEPORTER_ENTRANCE_H

#include <list>
#include <string>
#include <vector>

#include "adv_map_point.h"
#include "window.h"

class t_adventure_frame;

class t_level_map_point_2d_list : public std::list<t_level_map_point_2d>
{
};

class t_dialog_teleporter_entrance : public t_window
{
public:
	t_dialog_teleporter_entrance(t_window* parent);

	int  get_selected_exit(); // -1 if the player chose none
	void init_dialog(t_level_map_point_2d_list exits, std::vector<std::string> names, int selected, std::string const& title,
	                 std::string const& text);

private:
	char m_unknown_c4[0xac];
};

#endif
