// What a building of a town does and costs, with the button that buys it.
#ifndef BUY_BUILDING_DETAIL_H
#define BUY_BUILDING_DETAIL_H

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "town_building.h"
#include "window.h"

class t_adventure_frame;
class t_button;
class t_material_array;
class t_town;

class t_buy_building_detail : public t_window, public t_adventure_frame_listener
{
public:
	// The result of run_modal is 1 if the player buys the building.
	t_buy_building_detail(t_town* town, t_town_building building, t_window* parent, t_adventure_frame* frame);

	virtual void close_dialog();

protected:
	void buy(t_button* button);
	void cancel(t_button* button);
	void create_material_icons(t_material_array const& cost);

	t_cached_ptr<t_bitmap_group> m_building_icons;
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_cached_ptr<t_bitmap_group> m_material_icons;
}; // SIZE(t_buy_building_detail, 0xe4)

#endif
