// The column of the armies of a player. This header has only what the dialog of an army uses.
#ifndef ARMY_LIST_WINDOW_H
#define ARMY_LIST_WINDOW_H

#include "bitmap_group_cache.h"
#include "handler.h"
#include "window.h"

class t_army;
class t_army_array;
class t_scrollbar;

class t_army_list_window : public t_window
{
public:
	t_army_list_window(t_screen_rect const& rect, t_window* parent, bool unknown);

	void attach(t_scrollbar* scrollbar);
	void move_list(int distance)
	{
		set_first_visible(m_first_visible + distance);
	}
	void select_army(t_army* army);
	void set_army_array(t_army_array* armies);
	void set_double_click_handler(t_handler_1<t_army*> handler)
	{
		m_double_click_handler = handler;
	}
	void set_limit_handler(t_handler_1<int> handler)
	{
		m_limit_handler = handler;
	}
	void set_select_handler(t_handler_1<t_army*> handler)
	{
		m_select_handler = handler;
	}
	void update();

protected:
	void set_first_visible(int index);

	char                 m_unknown_c4[0x24];
	int                  m_first_visible;
	t_handler_1<int>     m_limit_handler; // gets a flag for each end that is in sight
	char                 m_unknown_f0[4];
	t_handler_1<t_army*> m_select_handler;
	t_handler_1<t_army*> m_double_click_handler;
	char                 m_unknown_fc[4];
};

extern t_bitmap_group_cache g_army_rings;

#endif
