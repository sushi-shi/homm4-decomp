// The image for the luck of an army.
#ifndef LUCK_ICON_WINDOW_H
#define LUCK_ICON_WINDOW_H

#include "bitmap_group_window.h"
#include "screen_rect.h"

class t_luck_icon_display : public t_bitmap_group_window
{
public:
	t_luck_icon_display(t_screen_rect const& rect, t_window* parent, int luck);

	void set_value(int luck);
};

#endif
