// The checksum of zlib over any data, part by part.
//
// Evidence: 0x004966e0 and 0x004966f0, which only pass their arguments on. The name of the file is
// ours: its object stands between compressed_filter and conservatory_spell_counts.
#ifndef COMPUTE_CRC_H
#define COMPUTE_CRC_H

unsigned long compute_crc(); // of nothing, to begin with
unsigned long compute_crc(unsigned long crc, void const* data, int size);

#endif
