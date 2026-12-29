// These two zlib wrappers need no C++ library headers. The next object supplies
// the one ctype initializer before convert_16_bit, along with its spell counts.
#include "va.h"

#include <stddef.h>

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
