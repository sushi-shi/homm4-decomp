#include "precompiled.h"

#include "abstract_bitmap.h"
#include "device_context.h"
#include "dib_section.h"
#include "direct_device_context.h"
// Chosen for the match, not proven: the place of this line among the others.
#include "paint_surface.h"
#include "shared_ptr.h"

VA(0x007d7a30, 0x68)
t_paint_surface::t_paint_surface(t_screen_point surface_origin, IDirectDrawSurface7* surface, t_screen_point window_origin,
                                 t_screen_rect const& screen_rect)
{
	m_surface_origin = surface_origin;
	m_surface = surface;
	m_window_origin = window_origin;
	m_screen_rect = screen_rect;
	m_is_changed = false;
}

VA(0x007d7ac0, 0x7)
t_paint_surface::~t_paint_surface()
{
}

VA(0x007d7ad0, 0xe6)
void t_paint_surface::draw(t_screen_point const& point, t_abstract_bitmap<unsigned short> const& bitmap,
                           t_screen_rect const& rect)
{
	t_shared_ptr<t_abstract_bitmap<unsigned short> > surface_bitmap = get_bitmap();
	t_screen_point                                   dest_point = point - get_rect().top_left();

	::draw(*surface_bitmap, dest_point, bitmap, rect);
}

VA(0x007d7bc0, 0x22b)
void t_paint_surface::draw_direct(t_screen_point const& point, t_dib_section<unsigned short> const& bitmap,
                                  t_screen_rect const& rect)
{
	t_screen_point offset = point + m_window_origin - m_surface_origin - rect.top_left();
	t_screen_rect  dest_rect = rect + offset;

	dest_rect = intersection(dest_rect, m_screen_rect - m_surface_origin);
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;
	else
	{
		t_direct_device_context surface_dc(m_surface);
		t_compatible_dc         bitmap_dc(surface_dc);
		t_gdi_selector<HBITMAP> selector(bitmap_dc, bitmap.get_handle());

		BitBlt(surface_dc, dest_rect.left, dest_rect.top, dest_rect.width(), dest_rect.height(), bitmap_dc,
		       dest_rect.left - offset.x, dest_rect.top - offset.y, SRCCOPY);
	}
}
