// The dialog that shows the whole adventure map in a small size, with icons for its objects.
#ifndef DIALOG_VIEW_WORLD_H
#define DIALOG_VIEW_WORLD_H

#include "fixed_ints.h"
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
	t_view_world_dialog(t_window* parent, t_adventure_map const& adventure_map, t_screen_point const& view_center, i32 level,
                     i32 team);
	virtual ~t_view_world_dialog();

	virtual void close_dialog();

private:
	class t_impl;

	t_owned_ptr<t_impl> m_impl;
};

#endif
