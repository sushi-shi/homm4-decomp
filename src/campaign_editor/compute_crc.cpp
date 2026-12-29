#include "stdafx.h"

#include "compute_crc.h"

#include "zlib.h"

VA(0x004966e0, 0xc)
unsigned long compute_crc()
{
	return crc32(0, NULL, 0);
}

VA(0x004966f0, 0xd)
unsigned long compute_crc(unsigned long crc, void const* data, int size)
{
	return crc32(crc, static_cast<Bytef const*>(data), size);
}
