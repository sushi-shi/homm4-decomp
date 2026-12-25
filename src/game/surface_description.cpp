#include "precompiled.h"

#include "surface_description.h"

void set_bitmap_mode(DDSURFACEDESC2& description)
{
	set_capabilities(description, DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY);
}

void set_capabilities(DDSURFACEDESC2& description, int capabilities)
{
	description.dwFlags |= DDSD_CAPS;
	description.ddsCaps.dwCaps = capabilities;
}

void set_pixel_format(DDSURFACEDESC2& description, DDPIXELFORMAT& format)
{
	set_bitmap_mode(description);
	description.dwFlags |= DDSD_PIXELFORMAT;
	description.ddpfPixelFormat = format;
}

void set_primary_surface(DDSURFACEDESC2& description)
{
	set_capabilities(description, DDSCAPS_PRIMARYSURFACE);
}

void set_size(DDSURFACEDESC2& description, int width, int height)
{
	description.dwFlags |= DDSD_WIDTH | DDSD_HEIGHT;
	description.dwHeight = height;
	description.dwWidth = width;
}

// Never called.
void set_surface(DDSURFACEDESC2& description, void* data_ptr, int width, int height, int pitch, DDPIXELFORMAT& format)
{
	set_bitmap_mode(description);
	set_size(description, width, height);
	description.dwFlags |= DDSD_LPSURFACE | DDSD_PITCH | DDSD_PIXELFORMAT;
	description.lpSurface = data_ptr;
	description.lPitch = pitch;
	description.ddpfPixelFormat = format;
}
