#include "precompiled.h"

#include "dib_section.h"

#include "device_context.h"

#include <assert.h>

// Dead in retail (never called): the campaign editor uses it.
//
// Evidence: our text gives every byte of it there, and the size and the seven calls of the debug
// build. The reference and the variable for the bytes show in the debug build only.
void construct_dib_section(int width, int height, unsigned int pixel_size, HBITMAP& handle, void*& data_ptr,
                           int& pitch)
{
	assert(width > 0);
	assert(height > 0);

	BITMAPINFO        info;
	BITMAPINFOHEADER& header = info.bmiHeader;

	header.biSize = sizeof(header);
	header.biWidth = width;
	header.biHeight = -height; // the first line is the upper one
	header.biPlanes = 1;
	header.biBitCount = pixel_size * 8;
	header.biCompression = BI_RGB;
	header.biSizeImage = 0;
	header.biXPelsPerMeter = 0;
	header.biYPelsPerMeter = 0;
	header.biClrUsed = 0;
	header.biClrImportant = 0;

	t_client_dc dc(NULL);

	handle = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &data_ptr, NULL, 0);

	int bytes_per_line = width * pixel_size;

	pitch = bytes_per_line + 3;
	pitch -= pitch & 3;
}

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

	t_client_dc dc(NULL);

	handle = CreateDIBSection(dc, reinterpret_cast<BITMAPINFO*>(&header), DIB_RGB_COLORS, &data_ptr, NULL, 0);

	int bytes_per_line = width * sizeof(unsigned short) + 3;

	pitch = bytes_per_line - (bytes_per_line & 3);
}
