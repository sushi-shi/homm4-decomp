// The portraits of the heroes and creatures of an army, each with a ring, to select from.
#ifndef CREATURE_SELECT_WINDOW_H
#define CREATURE_SELECT_WINDOW_H

#include "bitmap_group.h"
#include "bitmap_group_cache.h"
#include "button_group.h"
#include "cached_ptr.h"
#include "counted_ptr.h"
#include "handler.h"
#include "screen_point.h"
#include "window.h"

#include <string>
#include <vector>

class t_button;
class t_creature_stack;
class t_toggle_button;

extern t_bitmap_group_cache const k_creature_select_bitmaps;

class t_creature_select_window : public t_window
{
public:
	// If only one can be selected at a time, a click on it does not take the selection back.
	t_creature_select_window(t_screen_point point, bool select_one, t_window* parent);

	void add(t_creature_stack const* creature, bool released_only, bool as_living);
	void enable(int index, bool enabled);
	int  get_count() const
	{
		return m_buttons.size();
	}
	t_creature_stack* get_creature(int index) const
	{
		return m_creatures[index];
	}
	bool is_enabled(int index) const;
	bool is_selected(int index) const;
	void select(int index);
	void select_all();
	void select_first();
	void select_none();
	void set_handler(t_handler_2<t_creature_select_window*, t_creature_stack*> handler)
	{
		m_handler = handler;
	}
	void set_help_text(int index, std::string const& text);

protected:
	void button_click(t_button* button, t_creature_stack* creature);

	t_cached_ptr<t_bitmap_group>                              m_bitmaps;
	std::vector<t_toggle_button*>                             m_buttons;
	t_button_group                                            m_button_group;
	std::vector<t_creature_stack*>                            m_creatures;
	t_handler_2<t_creature_select_window*, t_creature_stack*> m_handler;
	std::vector<t_counted_ptr<t_window> >                     m_unknown_100; // Dead in retail (never used): the destructor shows it, nothing names it
	bool                                                      m_select_one;
}; // SIZE(t_creature_select_window, 0x114)

// One creature at a time is selected.
class t_creature_toggle_window : public t_creature_select_window
{
public:
	t_creature_toggle_window(t_screen_point point, t_window* parent);

protected:
	void button_click(t_button* button, t_creature_stack* creature);
}; // SIZE(t_creature_toggle_window, 0x114)

#endif
