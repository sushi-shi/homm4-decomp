// These two zlib wrappers need no C++ library headers. The next object supplies
// the one ctype initializer before convert_16_bit, along with its spell counts.

#include <stddef.h>

#include "compute_crc.h"

#include "zlib.h"

unsigned long compute_crc()
{
	return crc32(0, NULL, 0);
}

unsigned long compute_crc(unsigned long crc, void const* data, int size)
{
	return crc32(crc, static_cast<Bytef const*>(data), size);
}
