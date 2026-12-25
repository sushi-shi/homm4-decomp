// A window that shows one layer of an image.
#ifndef BITMAP_LAYER_WINDOW_H
#define BITMAP_LAYER_WINDOW_H

#include "screen_point.h"
#include "window.h"

class t_bitmap_layer;

class t_bitmap_layer_window : public t_window
{
public:
	// The point is that of the whole image if use_layer_origin is set, otherwise that of the layer.
	t_bitmap_layer_window(t_bitmap_layer const* bitmap, t_screen_point point, t_window* parent, bool use_layer_origin = true);

	t_bitmap_layer const* get_bitmap() const
	{
		return m_bitmap;
	}
	virtual bool is_contained(t_screen_point point) const;
	virtual void paint(t_paint_surface& surface);
	void         set_bitmap(t_bitmap_layer const* bitmap, bool use_layer_origin);
	void         set_bitmap(t_bitmap_layer const* bitmap, t_screen_point point);

protected:
	virtual void on_bitmap_changed();

	t_bitmap_layer const* m_bitmap;
}; // SIZE(t_bitmap_layer_window, 0xc8)

#endif
