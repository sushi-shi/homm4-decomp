// Painting on a bitmap that is copied to a surface of Direct Draw.
#ifndef WINDOW_PAINT_SURFACE_H
#define WINDOW_PAINT_SURFACE_H

#include "fixed_ints.h"
#include "dib_section.h"
#include "paint_surface.h"
#include "shared_ptr.h"

class t_window_paint_surface : public t_paint_surface
{
public:
	t_window_paint_surface(t_screen_point surface_origin, IDirectDrawSurface7* surface, t_screen_point window_origin,
                        t_screen_rect const& screen_rect, t_shared_ptr<t_dib_section<u16> > bitmap);

	virtual void                                             copy_buffer();
	virtual t_shared_ptr<t_abstract_bitmap<u16> > get_bitmap();

protected:
	t_shared_ptr<t_dib_section<u16> > m_bitmap;
};

// The same, where nothing goes around the bitmap.
class t_buffered_window_paint_surface : public t_window_paint_surface
{
public:
	t_buffered_window_paint_surface(t_screen_point surface_origin, IDirectDrawSurface7* surface, t_screen_point window_origin,
                                 t_screen_rect const& screen_rect, t_shared_ptr<t_dib_section<u16> > bitmap);

	virtual void draw_direct(t_screen_point const& point, t_dib_section<u16> const& bitmap, t_screen_rect const& rect);
};

#endif
