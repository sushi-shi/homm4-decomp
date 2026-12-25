// The small text that appears beside the mouse when it rests on a window.
#ifndef HELP_BALLOON_H
#define HELP_BALLOON_H

#include "text_window.h"

class t_help_balloon : public t_text_window
{
public:
	t_help_balloon(t_screen_point point, char const* text);

	virtual void paint(t_paint_surface& surface);
}; // SIZE(t_help_balloon, 0x120)

#endif
