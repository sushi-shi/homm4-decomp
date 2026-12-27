// Descriptions that Direct Draw makes a surface from.
#ifndef SURFACE_DESCRIPTION_H
#define SURFACE_DESCRIPTION_H

#include <string.h>

#include <windows.h>
#include <ddraw.h>

#include "fixed_ints.h"

inline void clear(DDSURFACEDESC2& description)
{
	memset(&description, 0, sizeof(description));
	description.dwSize = sizeof(description);
}

struct t_pixel_format : public DDPIXELFORMAT
{
	t_pixel_format()
	{
		dwSize = sizeof(DDPIXELFORMAT);
	}
};

struct t_surface_description : public DDSURFACEDESC2
{
	t_surface_description()
	{
		clear(*this);
	}
};

// A surface in the memory of the computer.
void set_bitmap_mode(DDSURFACEDESC2& description);
void set_capabilities(DDSURFACEDESC2& description, i32 capabilities);
void set_pixel_format(DDSURFACEDESC2& description, DDPIXELFORMAT& format);
void set_primary_surface(DDSURFACEDESC2& description);
void set_size(DDSURFACEDESC2& description, i32 width, i32 height);
void set_surface(DDSURFACEDESC2& description, void* data_ptr, i32 width, i32 height, i32 pitch, DDPIXELFORMAT& format);

#endif
