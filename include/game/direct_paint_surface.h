// Painting on a surface that is copied to the one the player sees.
#ifndef DIRECT_PAINT_SURFACE_H
#define DIRECT_PAINT_SURFACE_H

#include "paint_surface.h"

class t_direct_paint_surface : public t_paint_surface
{
public:
	// The buffer is what the bitmap shows, and the surface what the user sees.
	t_direct_paint_surface(t_screen_point surface_origin, t_abstract_bitmap<unsigned short>* surface,
	                       t_abstract_bitmap<unsigned short>* buffer, t_screen_point window_origin,
	                       t_screen_rect const& screen_rect);

	virtual void                                             copy_buffer();
	virtual t_shared_ptr<t_abstract_bitmap<unsigned short> > get_bitmap();

protected:
	t_abstract_bitmap<unsigned short>* m_buffer;
};

// The same, where nothing goes around the buffer.
class t_buffered_direct_paint_surface : public t_direct_paint_surface
{
public:
	t_buffered_direct_paint_surface(t_screen_point surface_origin, t_abstract_bitmap<unsigned short>* surface,
	                                t_abstract_bitmap<unsigned short>* buffer, t_screen_point window_origin,
	                                t_screen_rect const& screen_rect);

	virtual void draw_direct(t_screen_point const& point, t_dib_section<unsigned short> const& bitmap, t_screen_rect const& rect);
};

#endif
