// The column of the towns of a player, with a small map around each. The adventure
// screen has a narrow one.
#ifndef TOWN_LIST_WINDOW_H
#define TOWN_LIST_WINDOW_H

#include "adv_object_list_image.h"
#include "bitmap_group_cache.h"
#include "bitmap_layer_window.h"
#include "buffer_window.h"
#include "button.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "handler.h"
#include "list_viewer.h"
#include "micro_map_window.h"
#include "screen_point.h"
#include "scrollbar.h"
#include "window.h"

#include <vector>

class t_adventure_map;
class t_bitmap_group;
class t_bitmap_layer;
class t_town;
class t_town_list;

class t_town_list_window : public t_window, public t_list_viewer
{
public:
	t_town_list_window(t_screen_rect const& rect, t_window* parent, bool is_small);
	virtual ~t_town_list_window();

	void         attach(t_scrollbar* scrollbar);
	virtual void detach();
	virtual void inserted(int index);
	virtual bool key_down(t_key_event event);
	t_town*      move_selection(int distance, bool wrap); // the town that is selected then
	void         move_selection_and_select(int distance, bool wrap);
	virtual void removed(int index);
	void         select_town(t_town* town);
	void         set_map(t_adventure_map const& map);
	void         set_select_handler(t_handler_1<t_town*> handler);
	void         set_double_click_handler(t_handler_1<t_town*> handler);
	void         set_town_list(t_town_list* towns, int team);
	void         update();

protected:
	enum
	{
		k_no_town = -1 // chosen in the list; the name is ours
	};

	// The windows of a town.
	struct t_item
	{
		t_counted_ptr<t_town>                town; // Dead in retail (never read): always NULL
		t_button*                            button;
		t_bitmap_layer_window*               highlight;
		t_bitmap_layer_window*               frame;
		t_buffer_window*                     picture;
		t_micro_map_window*                  map;
		t_counted_ptr<t_bitmap_layer_window> built; // marks a town that has built today; NULL if the image has no mark
	}; // SIZE(t_item, 0x1c)

	void         double_click(t_button* button, int index);
	virtual void on_visibility_change();
	void         scroll_list(t_scrollbar* scrollbar, int position);
	void         select(t_button* button, int index);
	void         set_highlight(int selected); // among all towns
	void         set_scrollbar();

	std::vector<t_adv_object_list_image> m_images; // of all towns
	t_adventure_map const*               m_map;
	t_cached_ptr<t_bitmap_layer>         m_marker;
	t_cached_ptr<t_bitmap_group>         m_bitmaps;
	std::vector<t_item>                  m_items;
	t_counted_ptr<t_town_list>           m_towns;
	int                                  m_first_visible;
	int                                  m_selected; // or k_no_town
	t_handler_1<t_town*>                 m_select_handler;
	t_handler_1<t_town*>                 m_double_click_handler;
	t_counted_ptr<t_scrollbar>           m_scrollbar; // NULL if there is none
	int                                  m_team; // that sees the maps
	t_screen_point                       m_map_size;
}; // SIZE(t_town_list_window, 0x120)

inline void t_town_list_window::set_select_handler(t_handler_1<t_town*> handler)
{
	m_select_handler = handler;
}

inline void t_town_list_window::set_double_click_handler(t_handler_1<t_town*> handler)
{
	m_double_click_handler = handler;
}

extern t_bitmap_group_cache g_small_town_list_bitmaps;

#endif
