// The list of the buildings that a town can have, where the player chooses one to buy.
#ifndef BUY_BUILDING_WINDOW_H
#define BUY_BUILDING_WINDOW_H

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "cached_ptr.h"
#include "material_display.h"
#include "window.h"

class t_adventure_frame;
class t_button;
class t_town;

extern t_bitmap_group_cache* g_building_thumbnails[]; // for each kind of town, one layer for each building

class t_buy_building_window : public t_window, public t_adventure_frame_listener
{
public:
	// The result of run_modal is the building, or -1.
	t_buy_building_window(t_town* town, t_window* parent, t_adventure_frame* frame);

	virtual void close_dialog();

protected:
	void building_click(t_button* button, int building);
	void close_click(t_button* button);
	void create_buttons(t_window* parent);
	void describe_building(t_button* button, int building);
	void disabled_building_click(t_button* button, int building);

	t_town*                      m_town;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_material_display           m_materials;
	t_cached_ptr<t_bitmap_group> m_building_icons;
}; // SIZE(t_buy_building_window, 0x124)

#endif
