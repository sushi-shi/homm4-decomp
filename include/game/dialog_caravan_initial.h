// The dialog that asks what the player wants to do with the caravans of a town.
#ifndef DIALOG_CARAVAN_INITIAL_H
#define DIALOG_CARAVAN_INITIAL_H

#include "adventure_frame_listener.h"
#include "bitmap_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "town.h"
#include "window.h"

class t_button;
class t_town_window;

class t_dialog_caravan_initial : public t_window, public t_adventure_frame_listener
{
public:
	enum t_result // what run_modal() returns
	{
		k_result_close,
		k_result_create,
		k_result_view,
		k_result_arrived
	};

	t_dialog_caravan_initial(t_town_window* town_window, t_town* town);

	virtual void close_dialog();

private:
	void on_button(t_button* button, t_result result);

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	t_counted_ptr<t_town>        m_town;
}; // SIZE(t_dialog_caravan_initial, 0xd8)

#endif
