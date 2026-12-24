// The image for the morale of an army.
#ifndef MORALE_ICON_WINDOW_H
#define MORALE_ICON_WINDOW_H

#include "bitmap_group_window.h"
#include "screen_rect.h"

class t_morale_icon_display : public t_bitmap_group_window
{
public:
	t_morale_icon_display(t_screen_rect const& rect, t_window* parent, int morale);

	void set_value(int morale);
};

#endif
