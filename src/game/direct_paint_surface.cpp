#include "precompiled.h"

#include "direct_paint_surface.h"

#include "dib_section.h"
#include "direct_surface_16.h"
#include "shared_ptr.h"

t_direct_paint_surface::t_direct_paint_surface(t_screen_point surface_origin, t_abstract_bitmap<unsigned short>* surface,
                                               t_abstract_bitmap<unsigned short>* buffer, t_screen_point window_origin,
                                               t_screen_rect const& screen_rect)
	: t_paint_surface(surface_origin, surface, window_origin, screen_rect)
{
	m_buffer = buffer;
}

t_shared_ptr<t_abstract_bitmap<unsigned short> > t_direct_paint_surface::get_bitmap()
{
	t_shared_ptr<t_surface_adaptor_16> bitmap = new t_surface_adaptor_16(m_buffer, m_screen_rect.size());

	m_is_changed = true;
	return bitmap;
}

void t_direct_paint_surface::copy_buffer()
{
	if (!m_is_changed)
		return;

	t_screen_rect dest_rect = m_screen_rect - m_surface_origin;
	t_screen_rect source_rect = m_screen_rect - m_screen_rect.top_left();

	::draw(*m_surface, dest_rect.top_left(), *m_buffer, source_rect);
	m_is_changed = false;
}

t_buffered_direct_paint_surface::t_buffered_direct_paint_surface(t_screen_point surface_origin,
                                                                 t_abstract_bitmap<unsigned short>* surface,
                                                                 t_abstract_bitmap<unsigned short>* buffer,
                                                                 t_screen_point window_origin,
                                                                 t_screen_rect const& screen_rect)
	: t_direct_paint_surface(surface_origin, surface, buffer, window_origin, screen_rect)
{
}

void t_buffered_direct_paint_surface::draw_direct(t_screen_point const& point, t_dib_section<unsigned short> const& bitmap,
                                                  t_screen_rect const& rect)
{
	draw(point, bitmap, rect);
}
