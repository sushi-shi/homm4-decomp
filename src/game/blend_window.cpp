#include "precompiled.h"

#include "blend_window.h"

#include "abstract_bitmap.h"
#include "bitmap_layer.h"
#include "convert_16_bit.h"
#include "paint_surface.h"
#include "shared_ptr.h"

VA(0x0059ebc0, 0xb6)
t_blend_window::t_blend_window(t_pixel_24 color, unsigned char opacity, t_screen_rect const& rect, t_window* parent)
	: t_window(k_transparent, parent)
{
	m_color = convert_to_16_bit(color);
	m_opacity = opacity;
	// Dead in retail (never reached): the opacity has no sign.
	if (m_opacity < 0)
		m_opacity = 0;
	if (m_opacity > k_opaque_alpha)
		m_opacity = k_opaque_alpha;
	init(rect);
}

VA(0x0059ec80, 0x174)
void t_blend_window::paint(t_paint_surface& surface)
{
	t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();
	t_screen_rect                                    rect = surface.get_screen_rect();

	rect = intersection(rect, get_screen_rect());
	if (rect.width() <= 0 || rect.height() <= 0)
		return;
	rect -= rect.top_left();
	fill(*bitmap, rect, m_color, m_opacity);
}
