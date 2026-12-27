// A window that shows a layer of an image and lets what lies behind it shine through.
#ifndef BLENDED_BITMAP_WINDOW_H
#define BLENDED_BITMAP_WINDOW_H

#include "fixed_ints.h"
#include "bitmap_layer_window.h"

class t_blended_bitmap_window : public t_bitmap_layer_window
{
public:
	// An alpha of 0 shows nothing, one of 15 all of the layer.
	t_blended_bitmap_window(t_bitmap_layer const* bitmap, t_screen_point point, t_window* parent, bool use_layer_origin,
                         i32 alpha);

	i32 get_alpha() const
	{
		return m_alpha;
	}

	virtual void paint(t_paint_surface& surface);
	void         set_alpha(i32 alpha);

protected:
	virtual void on_bitmap_changed();

	i32 m_alpha;
};

#endif
