#include "precompiled.h"

#include "blended_bitmap_window.h"

#include "abstract_bitmap.h"
#include "bitmap_layer.h"
#include "paint_surface.h"
#include "shared_ptr.h"

#include "va.h"

static int const k_opaque_alpha = 15; // from this on the bitmap hides all that is behind it

VA(0x0059ee20, 0xb6)
t_blended_bitmap_window::t_blended_bitmap_window(t_bitmap_layer const* bitmap, t_screen_point point, t_window* parent,
                                                 bool use_layer_origin, int alpha)
	: t_bitmap_layer_window(bitmap, point, parent, use_layer_origin)
{
	m_alpha = -1;
	set_alpha(alpha);
}

VA(0x0059eee0, 0x15d)
void t_blended_bitmap_window::paint(t_paint_surface& surface)
{
	if (m_alpha >= k_opaque_alpha)
	{
		t_bitmap_layer_window::paint(surface);
		return;
	}
	if (m_alpha == 0)
		return;

	t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();
	t_screen_point                                   point = -surface.get_rect().top_left();

	m_bitmap->draw_to(m_bitmap->get_rect(), *bitmap, point, m_alpha);
}

VA(0x0059f040, 0x48)
void t_blended_bitmap_window::on_bitmap_changed()
{
	if (m_bitmap == 0)
		m_transparency = k_invisible;
	else if (m_alpha == 0)
		m_transparency = k_invisible;
	else if (m_alpha < k_opaque_alpha)
		m_transparency = k_transparent;
	else if (m_bitmap->get_alpha_depth() > 0)
		m_transparency = k_transparent;
	else
		m_transparency = k_opaque;
}

VA(0x0059f090, 0x53)
void t_blended_bitmap_window::set_alpha(int alpha)
{
	if (alpha < 0)
		alpha = 0;
	else if (alpha > k_opaque_alpha)
		alpha = k_opaque_alpha;
	if (alpha != m_alpha)
	{
		bool was_visible = is_visible();

		set_visible(false);
		m_alpha = alpha;
		on_bitmap_changed();
		set_visible(was_visible);
	}
}
