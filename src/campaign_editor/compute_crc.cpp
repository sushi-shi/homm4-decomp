// These two zlib wrappers need no C++ library headers. The next object supplies
// the one ctype initializer before convert_16_bit, along with its spell counts.

#include <stddef.h>

#include "fixed_ints.h"
#include "compute_crc.h"

#include "zlib.h"

u32 compute_crc()
{
	return crc32(0, NULL, 0);
}

u32 compute_crc(u32 crc, void const* data, i32 size)
{
	return crc32(crc, static_cast<Bytef const*>(data), size);
}
