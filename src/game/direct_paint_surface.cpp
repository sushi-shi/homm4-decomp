#include "precompiled.h"

#include "direct_paint_surface.h"

#include <windows.h>
#include <ddraw.h>

#include "dib_section.h"
#include "direct_surface_16.h"
#include "shared_ptr.h"
#include "windows_rect.h"

#include "va.h"

VA(0x007052a0, 0x3b)
t_direct_paint_surface::t_direct_paint_surface(t_screen_point surface_origin, IDirectDrawSurface7* surface,
                                               IDirectDrawSurface7* buffer, t_screen_point window_origin,
                                               t_screen_rect const& screen_rect)
	: t_paint_surface(surface_origin, surface, window_origin, screen_rect)
{
	m_buffer = buffer;
}

VA(0x007052f0, 0xe8)
t_shared_ptr<t_abstract_bitmap<unsigned short> > t_direct_paint_surface::get_bitmap()
{
	t_shared_ptr<t_surface_adaptor_16> bitmap = new t_surface_adaptor_16(m_buffer, m_screen_rect.size());

	m_is_changed = true;
	return bitmap;
}

VA(0x007053e0, 0xb5)
void t_direct_paint_surface::copy_buffer()
{
	if (!m_is_changed)
		return;

	RECT dest_rect = to_windows_rect(m_screen_rect - m_surface_origin);
	RECT source_rect = to_windows_rect(m_screen_rect - m_screen_rect.top_left());

	// Waits only if the surface cannot do it at once.
	if (m_surface->Blt(&dest_rect, m_buffer, &source_rect, DDBLT_ASYNC, 0) != DD_OK)
		m_surface->Blt(&dest_rect, m_buffer, &source_rect, DDBLT_WAIT, 0);
	m_is_changed = false;
}

VA(0x007054a0, 0x3b)
t_buffered_direct_paint_surface::t_buffered_direct_paint_surface(t_screen_point surface_origin, IDirectDrawSurface7* surface,
                                                                 IDirectDrawSurface7* buffer, t_screen_point window_origin,
                                                                 t_screen_rect const& screen_rect)
	: t_direct_paint_surface(surface_origin, surface, buffer, window_origin, screen_rect)
{
}

VA(0x00705500, 0x17)
void t_buffered_direct_paint_surface::draw_direct(t_screen_point const& point, t_dib_section<unsigned short> const& bitmap,
                                                  t_screen_rect const& rect)
{
	draw(point, bitmap, rect);
}
