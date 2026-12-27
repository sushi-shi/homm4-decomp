#include "precompiled.h"

#include "direct_surface_16.h"

t_direct_surface_16::t_direct_surface_16(int width, int height)
	: m_surface(width, height)
{
	m_width = width;
	m_height = height;
}

t_direct_surface_16::~t_direct_surface_16()
{
}

t_surface_adaptor_16::t_surface_adaptor_16(t_abstract_bitmap<unsigned short>* surface, t_screen_point size)
{
	if (size.x > surface->get_width())
		size.x = surface->get_width();
	if (size.y > surface->get_height())
		size.y = surface->get_height();
	init(size.x, size.y, surface->get_pitch(), surface->get_data_ptr());
}

t_surface_adaptor_16::~t_surface_adaptor_16()
{
}
