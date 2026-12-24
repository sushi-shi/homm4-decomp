#include "precompiled.h"

#include "window_paint_surface.h"

#include "device_context.h"
#include "direct_device_context.h"

#include "va.h"

VA(0x008cfe90, 0x140)
t_window_paint_surface::t_window_paint_surface(t_screen_point surface_origin, IDirectDrawSurface7* surface,
                                               t_screen_point window_origin, t_screen_rect const& screen_rect,
                                               t_shared_ptr<t_dib_section<unsigned short> > bitmap)
	: t_paint_surface(surface_origin, surface, window_origin, screen_rect)
{
	m_bitmap = bitmap;
}

VA(0x008d0070, 0x30)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_window_paint_surface::get_bitmap()
{
	m_is_changed = true;
	return m_bitmap;
}

VA(0x008d00a0, 0x9e)
void t_window_paint_surface::copy_buffer()
{
	if (!m_is_changed)
		return;

	t_direct_device_context surface_dc(m_surface);
	t_compatible_dc         bitmap_dc(surface_dc);

	{
		t_gdi_selector<HBITMAP> selector(bitmap_dc, m_bitmap->get_handle());

		BitBlt(surface_dc, m_screen_rect.left - m_surface_origin.x, m_screen_rect.top - m_surface_origin.y,
		       m_screen_rect.width(), m_screen_rect.height(), bitmap_dc, 0, 0, SRCCOPY);
	}
	m_is_changed = false;
}

VA(0x008d0140, 0xe3)
t_buffered_window_paint_surface::t_buffered_window_paint_surface(t_screen_point surface_origin, IDirectDrawSurface7* surface,
                                                                 t_screen_point window_origin,
                                                                 t_screen_rect const& screen_rect,
                                                                 t_shared_ptr<t_dib_section<unsigned short> > bitmap)
	: t_window_paint_surface(surface_origin, surface, window_origin, screen_rect, bitmap)
{
}

void t_buffered_window_paint_surface::draw_direct(t_screen_point const& point, t_dib_section<unsigned short> const& bitmap,
                                                  t_screen_rect const& rect)
{
	draw(point, bitmap, rect);
}
