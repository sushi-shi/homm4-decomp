// The checksum of zlib over any data, part by part.
#ifndef COMPUTE_CRC_H
#define COMPUTE_CRC_H

unsigned long compute_crc(); // of nothing, to begin with
unsigned long compute_crc(unsigned long crc, void const* data, int size);

#endif
