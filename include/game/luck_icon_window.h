// The image for the luck of an army.
#ifndef LUCK_ICON_WINDOW_H
#define LUCK_ICON_WINDOW_H

#include "bitmap_group_window.h"
#include "screen_rect.h"

class t_creature_stack;

class t_luck_icon_display : public t_bitmap_group_window
{
public:
	t_luck_icon_display(t_screen_rect const& rect, t_window* parent, int luck);

	void set_value(int luck);
}; // SIZE(t_luck_icon_display, 0xdc)

// Shows the luck of one stack of an army.
class t_luck_icon_window : public t_luck_icon_display
{
public:
	t_luck_icon_window(t_screen_rect const& rect, t_window* parent)
		: t_luck_icon_display(rect, parent, 0)
	{
		m_creature = 0;
	}

	void set_creature(t_creature_stack const* creature);
	void update();

protected:
	t_creature_stack const* m_creature;
}; // SIZE(t_luck_icon_window, 0xe0)

#endif
