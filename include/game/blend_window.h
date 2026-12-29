// A window that shows what lies behind it mixed with a color, such as a drop shadow.
#ifndef BLEND_WINDOW_H
#define BLEND_WINDOW_H

#include "pixel_24.h"
#include "window.h"

int const k_selection_opacity = 8; // of the bar on a chosen line

class t_blend_window : public t_window
{
public:
	t_blend_window(t_pixel_24 color, unsigned char opacity, t_screen_rect const& rect, t_window* parent);

	virtual void paint(t_paint_surface& surface);

protected:
	unsigned char  m_opacity; // 0 to 15
	unsigned short m_color;
}; // SIZE(t_blend_window, 0xc8)

#endif
