#include "precompiled.h"

#include "abstract_bitmap.h"
#include "dib_section.h"
// Ours, not proven: the place of this line among the others.
#include "paint_surface.h"
#include "shared_ptr.h"

t_paint_surface::t_paint_surface(t_screen_point surface_origin, t_abstract_bitmap<unsigned short>* surface,
                                 t_screen_point window_origin, t_screen_rect const& screen_rect)
{
	m_surface_origin = surface_origin;
	m_surface = surface;
	m_window_origin = window_origin;
	m_screen_rect = screen_rect;
	m_is_changed = false;
}

t_paint_surface::~t_paint_surface()
{
}

void t_paint_surface::draw(t_screen_point const& point, t_abstract_bitmap<unsigned short> const& bitmap,
                           t_screen_rect const& rect)
{
	t_shared_ptr<t_abstract_bitmap<unsigned short> > surface_bitmap = get_bitmap();
	t_screen_point                                   dest_point = point - get_rect().top_left();

	::draw(*surface_bitmap, dest_point, bitmap, rect);
}

// Copies the picture to the surface itself, past the bitmap that is being painted.
void t_paint_surface::draw_direct(t_screen_point const& point, t_dib_section<unsigned short> const& bitmap,
                                  t_screen_rect const& rect)
{
	t_screen_point offset = point + m_window_origin - m_surface_origin - rect.top_left();
	t_screen_rect  dest_rect = rect + offset;

	dest_rect = intersection(dest_rect, m_screen_rect - m_surface_origin);
	if (dest_rect.width() <= 0 || dest_rect.height() <= 0)
		return;
	else
		::draw(*m_surface, dest_rect.top_left(), bitmap, dest_rect - offset);
}
