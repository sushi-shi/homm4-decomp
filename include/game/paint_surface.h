// The part of the screen that a window paints itself on.
//
// Evidence: battlefield_window has the members of t_abstract_bitmap for 16 bits, with the
// constructor that only t_dib_section asks for, in front of those of its own first class. So this
// header brings the whole t_dib_section, and battlefield_window.h includes it.
#ifndef PAINT_SURFACE_H
#define PAINT_SURFACE_H

#include "abstract_bitmap.h"
#include "dib_section.h"
#include "screen_point.h"
#include "screen_rect.h"

struct IDirectDrawSurface7;
template <class t_type> class t_shared_ptr;

class t_paint_surface
{
public:
	t_paint_surface(t_screen_point surface_origin, IDirectDrawSurface7* surface, t_screen_point window_origin,
	                t_screen_rect const& screen_rect);
	virtual ~t_paint_surface();

	// Shows what has been painted.
	virtual void copy_buffer() = 0;
	void         draw(t_screen_point const& point, t_abstract_bitmap<unsigned short> const& bitmap, t_screen_rect const& rect);
	void         draw(t_abstract_bitmap<unsigned short> const& bitmap) // all of it
	{
		draw(t_screen_point(0, 0), bitmap, bitmap.get_rect());
	}
	virtual void draw_direct(t_screen_point const& point, t_dib_section<unsigned short> const& bitmap, t_screen_rect const& rect);
	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > get_bitmap() = 0;
	// In the coordinates of the window.
	t_screen_rect get_rect() const
	{
		return m_screen_rect - m_window_origin;
	}
	t_screen_rect const& get_screen_rect() const
	{
		return m_screen_rect;
	}
	t_screen_point const& get_window_origin() const
	{
		return m_window_origin;
	}
	void set_screen_rect(t_screen_rect const& rect)
	{
		m_is_changed = false;
		m_screen_rect = rect;
	}
	void set_window_origin(t_screen_point const& origin)
	{
		m_window_origin = origin;
	}

protected:
	IDirectDrawSurface7* m_surface;
	t_screen_point       m_window_origin;
	t_screen_point       m_surface_origin;
	bool                 m_is_changed; // someone has asked for the bitmap since it was shown
	t_screen_rect        m_screen_rect;
}; // SIZE(t_paint_surface, 0x2c)

#endif
