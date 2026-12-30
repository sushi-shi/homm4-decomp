// The checksum of zlib over any data, part by part.
#ifndef COMPUTE_CRC_H
#define COMPUTE_CRC_H

#include "fixed_ints.h"

u32 compute_crc(); // of nothing, to begin with
u32 compute_crc(u32 crc, void const* data, i32 size);

#endif
