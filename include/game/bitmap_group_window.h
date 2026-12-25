// A window that shows one layer of an image, and another one when it is told to.
// The layers are the frames.
#ifndef BITMAP_GROUP_WINDOW_H
#define BITMAP_GROUP_WINDOW_H

#include "cached_ptr.h"
#include "screen_point.h"
#include "window.h"

#include <string>

class t_bitmap_group;
class t_bitmap_layer;

class t_bitmap_group_window : public t_window
{
public:
	t_bitmap_group_window(t_cached_ptr<t_bitmap_group> const& bitmaps, t_screen_point point, int frame, t_window* parent);
	t_bitmap_group_window(t_cached_ptr<t_bitmap_group> const& bitmaps, t_screen_point point, std::string const& frame_name,
	                      t_window* parent);

	t_cached_ptr<t_bitmap_group> get_bitmaps() const
	{
		return m_bitmaps;
	}
	int          get_frame_count() const;
	virtual bool is_contained(t_screen_point point) const;
	virtual void paint(t_paint_surface& surface);
	void         set_bitmaps(t_cached_ptr<t_bitmap_group> const& bitmaps, int frame);
	void         set_frame(int frame);
	// Does nothing if there is no layer with that name.
	void set_frame(std::string const& frame_name);
	// The window has the size of the whole image before.
	void set_size_from_frame();

protected:
	t_cached_ptr<t_bitmap_group> m_bitmaps;
	int                          m_frame;
	t_screen_point               m_origin; // what stands in the upper left corner of the window
	t_bitmap_layer const*        m_bitmap;
}; // SIZE(t_bitmap_group_window, 0xdc)

#endif
