#include "precompiled.h"

#include "help_balloon.h"

#include "abstract_bitmap.h"
#include "convert_16_bit.h"
#include "font.h"
#include "paint_surface.h"
#include "shared_ptr.h"
#include "standard_fonts.h"

int const k_border_size = 4;

VA(0x00727490, 0x1eb)
t_help_balloon::t_help_balloon(t_screen_point point, char const* text)
	: t_text_window(::get_font(17), NULL, text, t_pixel_24(0, 0, 0))
{
	m_transparency = k_opaque;
	m_has_drop_shadow = false;
	m_justification = k_justify_center;
	m_center_vertical = true;

	t_screen_rect rect;
	t_screen_rect main_rect = get_main_window()->get_client_rect();

	m_text_width = get_parent()->get_width() - 2 * k_border_size;
	m_text_width = m_font->wrap_text(m_wrapped_text, text, m_text_width);
	rect.top = 0;
	rect.left = 0;
	rect.right = m_text_width + 2 * k_border_size;
	rect.bottom = m_wrapped_text.size() * m_font->get_height() + 2 * k_border_size;
	if (rect.height() > point.y)
		rect = rect + point + t_screen_point(0, 20);
	else
		rect = rect + point - t_screen_point(0, rect.bottom);
	if (rect.right > main_rect.right)
		rect = rect + t_screen_point(main_rect.right - rect.right, 0);
	init(rect);
}

static void draw_horizontal(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int right, unsigned short color)
{
	t_screen_rect   rect = bitmap.get_rect();
	unsigned short* pixel;
	int             count;

	if (point.y < rect.top)
		return;
	if (point.y >= rect.bottom)
		return;
	if (point.x < rect.left)
		point.x = rect.left;
	if (right >= rect.right)
		right = rect.right;
	if (right <= point.x)
		return;
	count = right - point.x;
	pixel = bitmap.advance_line(bitmap.get_data_ptr() + point.x, point.y);
	while (count--)
		*pixel++ = color;
}

// Retail bug: the second test compares the y with the right edge, and not the x. A balloon that is
// wider than the paint buffer is painted in parts. There the right border is drawn into the left
// part, too, but the background covers it.
VA(0x00727b00, 0x59)
static void draw_vertical(t_abstract_bitmap<unsigned short>& bitmap, t_screen_point point, int bottom, unsigned short color)
{
	t_screen_rect   rect = bitmap.get_rect();
	unsigned short* pixel;
	int             count;

	if (point.x < rect.left)
		return;
	if (point.y >= rect.right)
		return;
	if (point.y < rect.top)
		point.y = rect.top;
	if (bottom >= rect.bottom)
		bottom = rect.bottom;
	if (bottom <= point.y)
		return;
	count = bottom - point.y;
	pixel = bitmap.advance_line(bitmap.get_data_ptr() + point.x, point.y);
	while (count--)
	{
		*pixel = color;
		pixel = bitmap.advance_line(pixel);
	}
}

VA(0x007277e0, 0x313)
void t_help_balloon::paint(t_paint_surface& surface)
{
	// The bitmap may lock the surface, so it is given back before the text takes it again.
	{
		t_screen_rect                                    rect = get_client_rect();
		t_screen_rect                                    surface_rect = surface.get_rect();
		t_shared_ptr<t_abstract_bitmap<unsigned short> > bitmap = surface.get_bitmap();

		rect -= surface_rect.top_left();
		draw_horizontal(*bitmap, rect.top_left(), rect.right, k_black);
		draw_vertical(*bitmap, rect.top_left(), rect.bottom, k_black);
		draw_horizontal(*bitmap, rect.bottom_left() - t_screen_point(0, 1), rect.right, k_black);
		draw_vertical(*bitmap, rect.top_right() - t_screen_point(1, 0), rect.bottom, k_black);
		++rect.left;
		++rect.top;
		--rect.right;
		--rect.bottom;
		rect = intersection(rect, bitmap->get_rect());
		if (rect.width() > 0 && rect.height() > 0)
			fill(*bitmap, rect, convert_to_16_bit(t_pixel_24(255, 255, 216)));
	}
	t_text_window::paint(surface);
}
