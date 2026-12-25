#include "precompiled.h"

#include "dib_section.h"

#include "device_context.h"

#include "va.h"

#include <assert.h>

VA(0x00704bf0, 0xb3)
void construct_dib_section16(int width, int height, int red_mask, int green_mask, int blue_mask, HBITMAP& handle,
                             void*& data_ptr, int& pitch)
{
	assert(width > 0);
	assert(height > 0);

	BITMAPV4HEADER header;

	header.bV4Size = sizeof(header);
	header.bV4Width = width;
	header.bV4Height = -height; // the first line is the upper one
	header.bV4Planes = 1;
	header.bV4BitCount = 16;
	header.bV4V4Compression = BI_BITFIELDS;
	header.bV4SizeImage = 0;
	header.bV4XPelsPerMeter = 0;
	header.bV4YPelsPerMeter = 0;
	header.bV4ClrUsed = 0;
	header.bV4ClrImportant = 0;
	header.bV4RedMask = red_mask;
	header.bV4GreenMask = green_mask;
	header.bV4BlueMask = blue_mask;

	t_client_dc dc(0);

	handle = CreateDIBSection(dc, reinterpret_cast<BITMAPINFO*>(&header), DIB_RGB_COLORS, &data_ptr, 0, 0);

	int bytes_per_line = width * sizeof(unsigned short) + 3;

	pitch = bytes_per_line - (bytes_per_line & 3);
}
