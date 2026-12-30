// The column of the armies of a player: a ring for each, with bars for its
// movement and its strength.
#ifndef ARMY_LIST_WINDOW_H
#define ARMY_LIST_WINDOW_H

#include "army_array.h"
#include "bitmap_layer_cache_window.h"
#include "button.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "handler.h"
#include "list_viewer.h"
#include "window.h"

#include <vector>

class t_army;
class t_bitmap_group;
class t_bitmap_group_cache;
class t_bitmap_layer;
class t_scrollbar;

// The bar for the movement of an army is full with 15 cells, here and in the kingdom overview. The
// name is ours.
int const k_full_bar_movement = 1500;

class t_army_list_window : public t_window, public t_list_viewer
{
public:
	// The bits that the limit handler gets. The names are ours.
	enum
	{
		k_shows_first_army = 1,
		k_shows_last_army = 2
	};

	t_army_list_window(t_screen_rect const& rect, t_window* parent, bool hide_empty_rings);
	virtual ~t_army_list_window();

	void         attach(t_scrollbar* scrollbar);
	virtual void detach();
	int          get_num_rings();
	int          get_num_armies();
	virtual void inserted(int index);
	virtual bool key_down(t_key_event event);
	void         move_list(int distance);
	t_army*      move_selection(int distance, bool wrap); // the army that is selected then
	void         move_selection_over_sleepers(int distance, bool wrap);
	virtual void removed(int index);
	void         select_army(t_army* army);
	void         set_army_array(t_army_array* armies);
	void         set_double_click_handler(t_handler_1<t_army*> handler);
	void         set_limit_handler(t_handler_1<int> handler);
	void         set_select_handler(t_handler_1<t_army*> handler);
	void         update();

protected:
	enum
	{
		k_no_army = -1 // chosen in the list; the name is ours
	};

	// The windows of a ring.
	//
	// Evidence: the debug build copies a counted pointer to a t_bitmap_layer_window with an item,
	// and the code of add_item allows one or two of them. Frame and highlight are chosen after
	// t_dialog_booty, which has both as such pointers.
	struct t_item
	{
		t_army*                                    army; // NULL for an empty ring
		t_button*                                  button;
		t_counted_ptr<t_window>                    background; // of an empty ring
		t_counted_ptr<t_bitmap_layer_window>       highlight;
		t_counted_ptr<t_bitmap_layer_window>       frame;
		t_counted_ptr<t_window>                    move_window;
		t_counted_ptr<t_window>                    move_image;
		t_counted_ptr<t_window>                    move_bar; // cuts the image off at its height
		t_counted_ptr<t_bitmap_layer_cache_window> portrait;
		t_counted_ptr<t_window>                    strength_window;
		t_counted_ptr<t_window>                    strength_image;
		t_counted_ptr<t_window>                    strength_bar;
	}; // SIZE(t_item, 0x30)

	void add_item(t_screen_point point, t_bitmap_layer const* move_image, t_bitmap_layer const* strength_image,
	              t_screen_point portrait_point, t_bitmap_layer const* frame, t_bitmap_layer const* highlight,
	              t_bitmap_layer const* background);
	void         double_click(t_button* button, int index);
	int          get_max_index();
	void         on_scroll(t_scrollbar* scrollbar, int position);
	virtual void on_visibility_change();
	void         select(t_button* button, int index);
	void         set_first_visible(int index);
	void         set_highlight(int index); // among all armies
	void         set_scrollbar();

	t_cached_ptr<t_bitmap_group> m_bitmaps;
	bool                         m_hide_empty_rings; // all but the first
	std::vector<t_item>          m_items;
	t_counted_ptr<t_army_array>  m_armies;
	int                          m_first_visible;
	t_handler_1<int>             m_limit_handler; // gets a flag for each end that is in sight
	int                          m_selected;      // or k_no_army
	t_handler_1<t_army*>         m_select_handler;
	t_handler_1<t_army*>         m_double_click_handler;
	t_counted_ptr<t_scrollbar>   m_scrollbar; // NULL if there is none
}; // SIZE(t_army_list_window, 0x100)

inline int t_army_list_window::get_num_rings()
{
	return m_items.size();
}

inline int t_army_list_window::get_num_armies()
{
	if (m_armies)
		return m_armies->size();
	return 0;
}

inline void t_army_list_window::move_list(int distance)
{
	set_first_visible(m_first_visible + distance);
}

inline void t_army_list_window::set_limit_handler(t_handler_1<int> handler)
{
	m_limit_handler = handler;
}

inline void t_army_list_window::set_select_handler(t_handler_1<t_army*> handler)
{
	m_select_handler = handler;
}

inline void t_army_list_window::set_double_click_handler(t_handler_1<t_army*> handler)
{
	m_double_click_handler = handler;
}

inline int t_army_list_window::get_max_index()
{
	int result = get_num_armies() - get_num_rings();

	if (result < 0)
		return 0;
	return result;
}

extern t_bitmap_group_cache g_army_rings;

#endif
