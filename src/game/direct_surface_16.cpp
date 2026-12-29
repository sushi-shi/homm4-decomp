#include "precompiled.h"

#include "direct_surface_16.h"

#include "pixel_format.h"
#include "surface_description.h"

VA(0x00705540, 0xb8)
t_direct_surface_16::t_direct_surface_16(int width, int height, IDirectDraw7* direct_draw, int red_mask, int green_mask,
                                         int blue_mask)
{
	t_surface_description description;
	t_pixel_format        format;

	m_width = width;
	m_height = height;
	set_16_bit(format, red_mask, green_mask, blue_mask);
	set_size(description, width, height);
	set_pixel_format(description, format);
	m_surface = NULL;
	if (direct_draw->CreateSurface(&description, &m_surface, NULL) != DD_OK)
		m_surface = NULL;
}

t_direct_surface_16::~t_direct_surface_16()
{
	if (m_surface != NULL)
		m_surface->Release();
}

VA(0x00705630, 0xc6)
t_surface_adaptor_16::t_surface_adaptor_16(IDirectDrawSurface7* surface, t_screen_point size)
	: m_surface(surface)
{
	t_surface_description description;

	if (surface->Lock(NULL, &description, DDLOCK_WAIT | DDLOCK_NOSYSLOCK, NULL) == DD_OK)
	{
		if (size.x > description.dwWidth)
			size.x = description.dwWidth;
		if (size.y > description.dwHeight)
			size.y = description.dwHeight;
		init(size.x, size.y, description.lPitch, static_cast<unsigned short*>(description.lpSurface));
	}
}

VA(0x00705720, 0x56)
t_surface_adaptor_16::~t_surface_adaptor_16()
{
	if (get_data_ptr() != NULL)
		m_surface->Unlock(NULL);
}

// Dead in retail (never called).
IDirectDraw7* get_direct_draw(IDirectDrawSurface7* surface)
{
	IDirectDraw7* result;

	if (surface->GetDDInterface(reinterpret_cast<void**>(&result)) != DD_OK)
		return NULL;
	return result;
}
