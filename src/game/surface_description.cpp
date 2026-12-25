#include "precompiled.h"

#include "surface_description.h"

#include "va.h"

void set_bitmap_mode(DDSURFACEDESC2& description)
{
	set_capabilities(description, DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY);
}

VA(0x0087d770, 0x15)
void set_capabilities(DDSURFACEDESC2& description, int capabilities)
{
	description.dwFlags |= DDSD_CAPS;
	description.ddsCaps.dwCaps = capabilities;
}

VA(0x0087d790, 0x2a)
void set_pixel_format(DDSURFACEDESC2& description, DDPIXELFORMAT& format)
{
	set_bitmap_mode(description);
	description.dwFlags |= DDSD_PIXELFORMAT;
	description.ddpfPixelFormat = format;
}

VA(0x0087d7c0, 0x15)
void set_primary_surface(DDSURFACEDESC2& description)
{
	set_capabilities(description, DDSCAPS_PRIMARYSURFACE);
}

VA(0x0087d7e0, 0x1c)
void set_size(DDSURFACEDESC2& description, int width, int height)
{
	description.dwFlags |= DDSD_WIDTH | DDSD_HEIGHT;
	description.dwHeight = height;
	description.dwWidth = width;
}

// Dead in retail (never called).
void set_surface(DDSURFACEDESC2& description, void* data_ptr, int width, int height, int pitch, DDPIXELFORMAT& format)
{
	set_bitmap_mode(description);
	set_size(description, width, height);
	description.dwFlags |= DDSD_LPSURFACE | DDSD_PITCH | DDSD_PIXELFORMAT;
	description.lpSurface = data_ptr;
	description.lPitch = pitch;
	description.ddpfPixelFormat = format;
}
