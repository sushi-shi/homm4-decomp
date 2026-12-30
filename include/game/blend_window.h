// A window that shows what lies behind it mixed with a color, such as a drop shadow.
#ifndef BLEND_WINDOW_H
#define BLEND_WINDOW_H

#include "fixed_ints.h"
#include "pixel_24.h"
#include "window.h"

i32 const k_selection_opacity = 8; // of the bar on a chosen line

class t_blend_window : public t_window
{
public:
	t_blend_window(t_pixel_24 color, u8 opacity, t_screen_rect const& rect, t_window* parent);

	virtual void paint(t_paint_surface& surface);

protected:
	u8  m_opacity; // 0 to 15
	u16 m_color;
};

#endif
