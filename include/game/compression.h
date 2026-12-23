// How a resource is stored. The number stands in the directory of the .h4r archives.
#ifndef COMPRESSION_H
#define COMPRESSION_H

enum
{
	k_uncompressed = 1,              // the bytes as they are, without header and trailer
	k_fastest_compression = 2,
	k_default_compression = 3,
	k_best_compression = 4
};

#endif
