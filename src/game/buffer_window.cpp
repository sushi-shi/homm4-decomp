#include "precompiled.h"

#include "buffer_window.h"

#include "convert_16_bit.h"
#include "dib_section.h"
#include "paint_surface.h"

#include "va.h"

VA(0x0059f270, 0xa)
t_image_buffer::t_image_buffer()
{
}

VA(0x0059f280, 0x21)
t_image_buffer::t_image_buffer(t_image_buffer const& other)
	: m_bitmap(other.m_bitmap)
{
}

VA(0x0059f2b0, 0x36)
t_image_buffer::~t_image_buffer()
{
}

VA(0x0059f2f0, 0x79)
t_image_buffer& t_image_buffer::operator=(t_image_buffer const& other)
{
	m_bitmap = other.m_bitmap;
	return *this;
}

VA(0x0059f370, 0x17f)
t_image_buffer::t_image_buffer(int width, int height)
	: m_bitmap(new t_dib_section<unsigned short>(width, height, g_red_16_bit_mask, g_green_16_bit_mask, g_blue_16_bit_mask))
{
}

t_dib_section<unsigned short> const* t_image_buffer::get_dib_section() const
{
	return m_bitmap.get();
}

VA(0x0059f4f0, 0x4)
t_abstract_bitmap<unsigned short>* t_image_buffer::get_bitmap() const
{
	return m_bitmap.get();
}

VA(0x0059f500, 0x4a)
t_buffer_window::t_buffer_window(t_screen_point point, t_window* parent)
	: t_window(t_screen_rect(point.x, point.y, point.x, point.y), k_opaque, parent)
{
}

VA(0x0059f600, 0x79)
void t_buffer_window::set_bitmap(t_image_buffer const& bitmap)
{
	if (bitmap.get_bitmap() == m_bitmap.get_bitmap())
		return;
	m_bitmap = bitmap;
	move_screen_rect(get_screen_rect().top_left() + bitmap.get_bitmap()->get_rect(), true);
	invalidate();
}

VA(0x0059f680, 0x45)
void t_buffer_window::paint(t_paint_surface& surface)
{
	surface.draw_direct(t_screen_point(0, 0), *m_bitmap.get_dib_section(), m_bitmap.get_dib_section()->get_rect());
}
