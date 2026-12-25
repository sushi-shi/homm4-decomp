// The dialog that shows the whole adventure map in a small size, with icons for its objects.
//
// Evidence: the debug map has the names of the classes and their functions. Nothing below names
// adventure_map_window.h. With it the constants of tile_size.h stand at the numbers of the debug
// build in dialog_view_world, and the sort of the icons by depth (0x00702520) is the original's.
#ifndef DIALOG_VIEW_WORLD_H
#define DIALOG_VIEW_WORLD_H

#include "adventure_frame_listener.h"
#include "adventure_map_window.h"
#include "bitmap_layer_window.h"
#include "owned_ptr.h"
#include "screen_point.h"

class t_adventure_map;

class t_view_world_dialog : public t_bitmap_layer_window, public t_adventure_frame_listener
{
public:
	// The position is that of the middle of the view on the map.
	t_view_world_dialog(t_window* parent, t_adventure_map const& adventure_map, t_screen_point const& view_center, int level,
	                    int team);
	virtual ~t_view_world_dialog();

	virtual void close_dialog();

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
}; // SIZE(t_view_world_dialog, 0xd4)

#endif
