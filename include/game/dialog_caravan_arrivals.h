// The dialog with the caravans that have reached a town.
#ifndef DIALOG_CARAVAN_ARRIVALS_H
#define DIALOG_CARAVAN_ARRIVALS_H

#include "adventure_frame_listener.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "window.h"

#include <vector>

class t_adventure_map;
class t_bitmap_group;
class t_button;
class t_caravan;
class t_creature_array;
class t_creature_array_window;
class t_scrollbar;
class t_town;
class t_town_window;

class t_dialog_caravan_arrivals : public t_window, public t_adventure_frame_listener
{
public:
	t_dialog_caravan_arrivals(t_town_window* town_window, t_town* town, t_adventure_map* map);

	virtual void close_dialog();
	bool         init_dialog(t_creature_array* visiting_army); // false, after a message, if no caravan has arrived

private:
	enum
	{
		k_visible_count = 3
	};

	void move_garrison_clicked();
	void move_to_garrison_clicked(int index);
	void move_to_visiting_clicked(int index);
	void move_visiting_clicked();
	void ok_clicked(t_button* button);
	void scroll(t_scrollbar* scrollbar, int position);

	t_cached_ptr<t_bitmap_group>           m_bitmaps;
	std::vector<t_counted_ptr<t_caravan> > m_caravans;
	t_counted_ptr<t_creature_array_window> m_garrison_window;
	t_adventure_map*                       m_map;
	t_counted_ptr<t_town>                  m_town;
	t_town_window*                         m_town_window; // Dead in retail (never read)
	t_counted_ptr<t_creature_array_window> m_visible_caravan_windows[k_visible_count];
	t_counted_ptr<t_creature_array_window> m_visiting_window;
}; // SIZE(t_dialog_caravan_arrivals, 0x104)

#endif
