#include "precompiled.h"

#include "pixel_format.h"

#include <windows.h>

#include <ddraw.h>

#include "va.h"

// Dead in retail (never called).
void set_paletted(DDPIXELFORMAT& format)
{
	format.dwFlags = DDPF_RGB | DDPF_PALETTEINDEXED8;
	format.dwRGBBitCount = 8;
	format.dwRBitMask = 0;
	format.dwGBitMask = 0;
	format.dwBBitMask = 0;
}

VA(0x007dc2e0, 0x28)
void set_16_bit(DDPIXELFORMAT& format, int red_mask, int green_mask, int blue_mask)
{
	format.dwFlags = DDPF_RGB;
	format.dwRBitMask = red_mask;
	format.dwGBitMask = green_mask;
	format.dwBBitMask = blue_mask;
	format.dwRGBBitCount = 16;
}

// Dead in retail (never called).
void set_24_bit(DDPIXELFORMAT& format)
{
	format.dwFlags = DDPF_RGB;
	format.dwRGBBitCount = 24;
	format.dwRBitMask = 0xff0000;
	format.dwGBitMask = 0x00ff00;
	format.dwBBitMask = 0x0000ff;
}

// Dead in retail (never called).
void set_32_bit(DDPIXELFORMAT& format)
{
	format.dwFlags = DDPF_RGB;
	format.dwRGBBitCount = 32;
	format.dwRBitMask = 0xff0000;
	format.dwGBitMask = 0x00ff00;
	format.dwBBitMask = 0x0000ff;
}
