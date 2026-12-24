// The towns of the player on the adventure screen, each with its picture.
//
// Partial: the functions that other units call. The sizes are those of the constructor (0x008a3970).
#ifndef TOWN_LIST_WINDOW_H
#define TOWN_LIST_WINDOW_H

#include "bitmap_group_cache.h"
#include "handler.h"
#include "list_viewer.h"
#include "window.h"

class t_adventure_map;
class t_scrollbar;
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
	t_town*      move_selection(int distance, bool wraps);
	void         move_selection_and_select(int distance, bool wraps);
	virtual void removed(int index);
	void         select_town(t_town* town);
	void         set_double_click_handler(t_handler_1<t_town*> handler)
	{
		m_double_click_handler = handler;
	}
	void set_map(t_adventure_map const& map);
	void set_select_handler(t_handler_1<t_town*> handler)
	{
		m_select_handler = handler;
	}
	void set_town_list(t_town_list* towns, int team);
	void update();

protected:
	virtual void on_visibility_change();

	char                 m_unknown_c8[0x10];
	t_adventure_map const* m_map;
	char                 m_unknown_dc[0x2c];
	t_handler_1<t_town*> m_select_handler;
	t_handler_1<t_town*> m_double_click_handler;
	char                 m_unknown_110[0x10];
};

extern t_bitmap_group_cache g_small_town_list_bitmaps;

#endif
