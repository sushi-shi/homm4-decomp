// A window that shows a picture without transparency.
#ifndef BITMAP_RAW_WINDOW_H
#define BITMAP_RAW_WINDOW_H

#include "cached_ptr.h"
#include "screen_point.h"
#include "window.h"

class t_bitmap_raw_16;

class t_bitmap_raw_window : public t_window
{
public:
	// The window keeps only the address: who opens it must hold the picture.
	t_bitmap_raw_window(t_cached_ptr<t_bitmap_raw_16> const& bitmap, t_screen_point point, t_window* parent,
	                    bool use_bitmap_origin);

	virtual bool is_contained(t_screen_point point) const;
	virtual void paint(t_paint_surface& surface);
	void         set_bitmap(t_bitmap_raw_16 const* bitmap, bool use_bitmap_origin);
	void         set_bitmap(t_bitmap_raw_16 const* bitmap, t_screen_point point);

protected:
	virtual void on_bitmap_changed();

	t_bitmap_raw_16 const* m_bitmap;
}; // SIZE(t_bitmap_raw_window, 0xc8)

#endif
