// What the user drags with the mouse. It replaces the cursor until the user lets it go.
#ifndef DRAG_OBJECT_H
#define DRAG_OBJECT_H

#include "mouse_window.h"

class t_drag_object : public t_mouse_window
{
public:
	t_drag_object(t_screen_point hot_spot);

	virtual void      accepted(t_window* window);
	// Evidence: the name is ours.
	virtual t_window* get_drag_source() const = 0;
}; // SIZE(t_drag_object, 0xcc)

#endif
