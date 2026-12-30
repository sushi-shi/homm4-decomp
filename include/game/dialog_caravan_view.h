// The dialog with the caravans to one town, or with all of the player and all that others send to
// the player's towns; also those that have arrived.
#ifndef DIALOG_CARAVAN_VIEW_H
#define DIALOG_CARAVAN_VIEW_H

#include "adventure_frame_listener.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "window.h"

#include <vector>

class t_adventure_map;
class t_bitmap_group;
class t_bitmap_layer_window;
class t_button;
class t_caravan;
class t_creature_info_window;
class t_scrollbar;
class t_text_window;
class t_town;

class t_dialog_caravan_view : public t_window, public t_adventure_frame_listener
{
public:
	t_dialog_caravan_view(t_window* parent, t_adventure_frame* frame, t_adventure_map& map);

	virtual void close_dialog();
	bool         init_dialog(t_town* town); // NULL: for all towns; false, after a message, if there are no caravans

private:
	enum
	{
		k_visible_count = 3
	};

	struct t_visible_caravan
	{
		t_counted_ptr<t_bitmap_layer_window>  flag;
		t_counted_ptr<t_text_window>          days;
		t_counted_ptr<t_text_window>          days_subtext;
		t_counted_ptr<t_text_window>          location;
		t_counted_ptr<t_creature_info_window> creatures;
	}; // SIZE(t_visible_caravan, 0x14)

	void add_caravans_for_town(t_town* town, int excluded_player); // or k_no_excluded_player
	void close_clicked(t_button* button);
	void scroll(t_scrollbar* scrollbar, int position);
	void selection_changed(t_creature_info_window* window, int slot, int index);
	void update_visible(int index);

	t_cached_ptr<t_bitmap_group>  m_bitmaps;
	std::vector<t_caravan const*> m_caravans;
	int                           m_first_visible; // of the first caravan that is shown
	t_cached_ptr<t_bitmap_group>  m_banners;
	t_adventure_map&              m_map;
	t_counted_ptr<t_town>         m_town;
	t_visible_caravan             m_visible_caravans[k_visible_count];
}; // SIZE(t_dialog_caravan_view, 0x134)

#endif
