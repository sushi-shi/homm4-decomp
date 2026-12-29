#include "precompiled.h"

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
